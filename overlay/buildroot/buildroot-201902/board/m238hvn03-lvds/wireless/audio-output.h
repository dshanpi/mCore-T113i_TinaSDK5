// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "port/media.h"
#include <alsa/asoundlib.h>
#include <neaacdec.h>
#include <opus/opus.h>
#include <atomic>
#include <condition_variable>
#include <chrono>
#include <deque>
#include <mutex>
#include <thread>
#include <vector>

// The current AllPlay API exposes one output, not independent stream mixers.
// A format change replaces that output. Concurrent music/voice mixing is not
// implemented here; media playback uses AAC-LC stereo.
class AnalogAudio final : public core::IAudioOutput {
    std::mutex mutex;
    std::condition_variable ready;
    std::deque<std::vector<uint8_t>> queue;
    std::atomic<bool> stop{true};
    std::atomic<unsigned> dropped{0};
    std::thread worker;
    core::AudioCodec codec{};
    int rate=0, channels=0;

    void run() {
        NeAACDecHandle aac=nullptr;
        OpusDecoder* opus=nullptr;
        snd_pcm_t* pcm=nullptr;
        unsigned decoded=0,errors=0,xruns=0,peak=0;
        uint64_t written=0;
        auto cleanup=[&]{
            if(pcm){snd_pcm_drop(pcm);snd_pcm_close(pcm);}
            if(aac)NeAACDecClose(aac);
            if(opus)opus_decoder_destroy(opus);
            fprintf(stderr,"Audio stopped: decoded=%u frames=%llu errors=%u xruns=%u dropped=%u\n",
                    decoded,(unsigned long long)written,errors,xruns,dropped.load());
        };
        if(codec==core::AudioCodec::AAC_LC){
            const int rates[]={96000,88200,64000,48000,44100,32000,24000,22050,16000,12000,11025,8000};
            unsigned index=0;
            while(index<12 && rates[index]!=rate)++index;
            if(index==12)return;
            aac=NeAACDecOpen();
            if(!aac)return;
            auto config=NeAACDecGetCurrentConfiguration(aac);
            config->outputFormat=FAAD_FMT_16BIT;
            if(!NeAACDecSetConfiguration(aac,config)){cleanup();return;}
            unsigned asc=(2u<<11)|(index<<7)|(unsigned(channels)<<3);
            unsigned char bytes[]={uint8_t(asc>>8),uint8_t(asc)};
            unsigned long actualRate=0;unsigned char actualChannels=0;
            if(NeAACDecInit2(aac,bytes,2,&actualRate,&actualChannels)<0 ||
               actualRate!=unsigned(rate) || actualChannels!=channels){
                fprintf(stderr,"AAC configuration rejected\n");cleanup();return;
            }
        }else if(codec==core::AudioCodec::OPUS){
            int err=0;opus=opus_decoder_create(rate,channels,&err);
            if(!opus || err){cleanup();return;}
        }
        int err=snd_pcm_open(&pcm,"hw:0,0",SND_PCM_STREAM_PLAYBACK,SND_PCM_NONBLOCK);
        if(err>=0)err=snd_pcm_set_params(pcm,SND_PCM_FORMAT_S16_LE,
                SND_PCM_ACCESS_RW_INTERLEAVED,2,rate,0,200000);
        if(err<0){fprintf(stderr,"Audio ALSA: %s\n",snd_strerror(err));cleanup();return;}
        fprintf(stderr,"Audio ALSA ready: codec=%d %dHz %dch -> stereo LINEOUT\n",int(codec),rate,channels);
        bool prefill=true;
        while(!stop){
            std::vector<uint8_t> packet;
            {
                std::unique_lock<std::mutex> guard(mutex);
                ready.wait(guard,[&]{return stop || !queue.empty();});
                if(stop)break;
                // This phone sends AAC in ~18-packet / 384 ms bursts. Start
                // with ~512 ms queued, instead of underrunning between bursts.
                if(prefill && codec==core::AudioCodec::AAC_LC){
                    ready.wait_for(guard,std::chrono::milliseconds(800),
                                   [&]{return stop || queue.size()>=24;});
                    if(stop)break;
                    prefill=false;
                }
                packet=std::move(queue.front());queue.pop_front();
            }
            std::vector<int16_t> samples;
            if(aac){
                // Short AAC access units can encode silence; dropping them
                // removes time from the stream and causes ALSA underruns.
                NeAACDecFrameInfo frame{};
                auto data=static_cast<int16_t*>(NeAACDecDecode(aac,&frame,packet.data(),packet.size()));
                if(frame.error){
                    if(++errors<=5)fprintf(stderr,"AAC error: %s\n",NeAACDecGetErrorMessage(frame.error));
                    continue;
                }
                if(!data || !frame.samples)continue;
                if(frame.channels!=channels || frame.samplerate!=unsigned(rate)){++errors;continue;}
                samples.assign(data,data+frame.samples);
            }else if(opus){
                samples.resize(size_t(rate)*120/1000*channels);
                int n=opus_decode(opus,packet.data(),packet.size(),samples.data(),rate*120/1000,0);
                if(n<0){++errors;continue;}
                samples.resize(size_t(n)*channels);
            }else{
                // RTP LPCM is signed 16-bit network byte order.
                if(packet.size()%(2*channels)){++errors;continue;}
                samples.resize(packet.size()/2);
                for(size_t i=0;i<samples.size();++i)
                    samples[i]=int16_t((uint16_t(packet[2*i])<<8)|packet[2*i+1]);
            }
            if(channels==1){
                const size_t n=samples.size();samples.resize(n*2);
                for(size_t i=n;i>0;--i)samples[2*i-1]=samples[2*i-2]=samples[i-1];
            }
            ++decoded;
            for(auto s:samples)peak=std::max(peak,unsigned(s<0?-int(s):s));
            size_t offset=0;
            while(offset<samples.size()/2 && !stop){
                auto n=snd_pcm_writei(pcm,samples.data()+offset*2,samples.size()/2-offset);
                if(n>0){offset+=size_t(n);written+=n;}
                else if(n==-EAGAIN || n==0)snd_pcm_wait(pcm,50);
                else if(n==-EINTR)continue;
                else if(n==-EPIPE || n==-ESTRPIPE){
                    ++xruns;
                    if(snd_pcm_prepare(pcm)<0){stop=true;break;}
                }else{fprintf(stderr,"Audio write: %s\n",snd_strerror(int(n)));stop=true;break;}
            }
            if(decoded==1 || decoded%500==0){
                fprintf(stderr,"Audio decoded=%u frames=%llu peak=%u errors=%u xruns=%u dropped=%u\n",
                    decoded,(unsigned long long)written,peak,errors,xruns,dropped.load());peak=0;
            }
        }
        cleanup();
    }
public:
    void configure(core::AudioCodec c,int r,int ch) override {
        reset();
        if(r<8000 || r>96000 || ch<1 || ch>2)return;
        codec=c;rate=r;channels=ch;dropped=0;stop=false;
        worker=std::thread([this]{run();});
    }
    void feed(const uint8_t* p,size_t n,uint32_t) override {
        if(!p || !n || n>4096)return;
        std::lock_guard<std::mutex> guard(mutex);
        if(stop)return;
        // Bound latency/memory and never stall the RTP receive thread on ALSA.
        if(queue.size()>=64){queue.pop_front();++dropped;}
        queue.emplace_back(p,p+n);ready.notify_one();
    }
    void reset() override {
        {std::lock_guard<std::mutex> guard(mutex);stop=true;}
        ready.notify_all();
        if(worker.joinable())worker.join();
        std::lock_guard<std::mutex> guard(mutex);queue.clear();
    }
    ~AnalogAudio(){reset();}
};
