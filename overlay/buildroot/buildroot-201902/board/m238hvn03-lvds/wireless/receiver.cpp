// SPDX-License-Identifier: GPL-3.0-only
#include "airplay/server.h"
#include "port/media.h"
#include "bt_task.h"
#include "iap2/wireless_client.h"
#include "posix/posix.h"
#include "projection-output.h"
#include "audio-output.h"
#include "h264-config.h"
#include "receiver-lifecycle.h"
#include <chrono>
#include <fstream>
#include <mutex>
#include <signal.h>
#include <sys/stat.h>
#include <unistd.h>
#include <fcntl.h>
#include <cstring>
#include <poll.h>
#include <sys/socket.h>
#include <cerrno>
#include <cstdlib>

static volatile sig_atomic_t stopping;
static void quit(int){ stopping=1; }
static void publishState(const char* value,bool terminal=false){
    static std::mutex lock;
    static bool finalized=false;
    std::lock_guard<std::mutex> guard(lock);
    if(finalized)return;
    const char* path="/run/t113-wireless/state";
    std::string tmp=std::string(path)+".tmp";
    { std::ofstream out(tmp); out<<value<<"\n"; if(!out)return; }
    rename(tmp.c_str(),path);
    if(terminal)finalized=true;
}
static void progress(const std::string& line){
    if(line.find("Target device:")==0)return;
    fprintf(stderr,"[bt] %s\n",line.c_str());
    if(line.find("authentication passed")!=std::string::npos)publishState("authenticated");
    if(line.find("sent 0x5703")!=std::string::npos)publishState("wifi");
    // BtTask may retry these failures. Publish terminal failure only on exit,
    // so discovery cannot reap an in-progress retry as a stale receiver.
}
class IncomingStream final : public core::IByteStream {
    int fd;
public:
    explicit IncomingStream(int value):fd(value){}
    ~IncomingStream(){::close(fd);}
    int read(uint8_t* b,size_t n,int timeout) override {
        pollfd p{fd,POLLIN,0};
        int ready=poll(&p,1,timeout);
        if(ready==0 || (ready<0 && errno==EINTR))return 0;
        if(ready<0 || !(p.revents&POLLIN))return -1;
        ssize_t count=recv(fd,b,n,MSG_DONTWAIT);
        if(count<0 && (errno==EINTR||errno==EAGAIN))return 0;
        return count>0?int(count):-1;
    }
    bool writeAll(const uint8_t* b,size_t n) override {
        while(n){
            pollfd p{fd,POLLOUT,0};
            if(poll(&p,1,3000)<=0)return false;
            ssize_t count=send(fd,b,n,MSG_NOSIGNAL|MSG_DONTWAIT);
            if(count<0 && (errno==EINTR||errno==EAGAIN))continue;
            if(count<=0)return false;
            b+=count;n-=count;
        }
        return true;
    }
    void close() override {shutdown(fd,SHUT_RDWR);}
};
class Video final : public core::IVideoOutput {
    std::mutex lock;
    ProjectionDisplaySize displaySize;
    std::unique_ptr<Output> output;
    std::vector<uint8_t> header;
    std::vector<uint8_t> configuration;
    bool needHeader=true;
    unsigned frames=0;
    int configuredWidth=0,configuredHeight=0;
public:
    explicit Video(ProjectionDisplaySize size):displaySize(size){}

    void configure(core::VideoCodec c,int w,int h,const std::vector<uint8_t>& d) override {
        std::lock_guard<std::mutex> guard(lock);
        if(c!=core::VideoCodec::H264 || d.size()<7 || d[0]!=1) return;
        size_t i=6;
        std::vector<uint8_t> tmp;
        for(unsigned part=0;part<2;part++){
            if(i>=d.size()) return;
            unsigned count=part?d[i++]:d[5]&31;
            if(!count) return;
            while(count--){
                if(i+2>d.size()) return;
                size_t n=(d[i]<<8)|d[i+1];i+=2;
                if(!n || i+n>d.size()) return;
                tmp.insert(tmp.end(),{0,0,0,1});
                tmp.insert(tmp.end(),d.begin()+i,d.begin()+i+n);
                i+=n;
            }
        }
        if(d==configuration && w==configuredWidth && h==configuredHeight)return;
        // iPhone can switch only level_idc while leaving the coded picture and
        // PPS unchanged. Resending that SPS must not tear down the DE layer.
        const bool keepDecoder=h264CanKeepDecoderForLevelUpdate(
            configuration,d,configuredWidth,configuredHeight,w,h);
        if(!keepDecoder) output.reset();
        needHeader=true;
        configuration=d;
        header.swap(tmp);configuredWidth=w;configuredHeight=h;
        fprintf(stderr,"H264 config %dx%d%s\n",w,h,
                keepDecoder?"; level-only update, keeping decoder":"; decoder reset");
    }
    bool feedAnnexB(const uint8_t* data,size_t n) override {
        std::lock_guard<std::mutex> guard(lock);
        if(header.empty() || !n || n>2*1024*1024) return false;
        try {
            bool first=!output;
            if(first) output.reset(new Output(displaySize));
            if(needHeader) {output->video(header.data(),header.size());needHeader=false;}
            output->video(data,n);
            output->finishUnit();
            ++frames;
            if(first)publishState("streaming");
            if(frames==1 || frames%30==0) fprintf(stderr,"Submitted access units: %u\n",frames);
            return true;
        }catch(const std::exception& ex){
            fprintf(stderr,"Decoder error: %s\n",ex.what());output.reset();needHeader=true;return false;
        }
    }
    void reset() override {
        std::lock_guard<std::mutex> guard(lock);
        output.reset();needHeader=true;
    }
    void flush() override { reset(); }
    ~Video(){ fprintf(stderr,"Total access units submitted: %u\n",frames); }
};
int main(int argc,char**argv){
    bool bench=argc==2 && !strcmp(argv[1],"--bench");
    bool bt=argc==3 && !strcmp(argv[1],"--paired");
    bool incoming=argc==3 && !strcmp(argv[1],"--incoming-fd");
    int incomingFd=-1;
    if(incoming){
        char* end=nullptr;
        long value=strtol(argv[2],&end,10);
        if(*end || value<3 || value>65535 || fcntl(int(value),F_GETFD)<0)return 2;
        incomingFd=int(value);
    }
    if(!bench && !bt && !incoming) {fprintf(stderr,"Use --bench, --paired BT_ADDRESS or --incoming-fd FD\n"); return 2;}
    umask(0077);
    publishState("connecting");
    signal(SIGPIPE,SIG_IGN);signal(SIGTERM,quit);signal(SIGINT,quit);
    const ProjectionDisplaySize display=projectionDisplaySize();
    Video video(display);
    AnalogAudio audio;
    auto services=allplay::posix::makePlatformServices();
    core::airplay::Receiver rx;
    core::airplay::ReceiverConfig cfg;
    cfg.ifname="wlan0";cfg.bindAddr="192.168.53.1";cfg.name="T113i-Drive";
    cfg.width=display.width;cfg.height=display.height;cfg.fps=30;cfg.video=&video;
    fprintf(stderr,"CarPlay advertised display: %dx%d @ %d fps\n",
            cfg.width,cfg.height,cfg.fps);
    cfg.audio=&audio;
    cfg.stateDir=bench?"/run/t113-wireless/bench":"/etc/t113-pairing";
    cfg.mfiDir=bench?"":"/etc/t113-mfi";
    cfg.btMac=allplay::posix::controllerAddress();
    if(!bench && (access("/etc/t113-mfi/identity.pk8",R_OK)||access("/etc/t113-mfi/certificate.p7b",R_OK))){
        fprintf(stderr,"Missing accessory identity\n");return 3;
    }
    std::string err;
    if(!rx.start(cfg,services,&err)){fprintf(stderr,"%s\n",err.c_str());return 1;}
    allplay::BtTask task;
    allplay::BtTaskOptions o;
    if(!bench){
        o.name=cfg.name;o.deviceAddress=bt?argv[2]:"";o.identityDir=cfg.mfiDir;
        std::ifstream conf("/run/t113-wireless/ap.conf");
        std::string line;
        while(std::getline(conf,line)){
            if(line.find("ssid=")==0) o.ssid=line.substr(5);
            if(line.find("wpa_passphrase=")==0) o.passphrase=line.substr(15);
            if(line.find("channel=")==0) {
                char* end=nullptr;
                long channel=strtol(line.c_str()+8,&end,10);
                if(*end || channel<1 || channel>196) return 4;
                o.channel=int(channel);
            }
        }
        if(o.ssid.empty()||o.passphrase.size()<8||!o.channel)return 4;
    }
    const char* fifo="/run/t113-wireless/input";
    unlink(fifo); if(mkfifo(fifo,0600))return 5;
    int fd=open(fifo,O_RDWR|O_NONBLOCK|O_CLOEXEC);
    if(fd<0)return 5;
    std::unique_ptr<IncomingStream> incomingStream;
    std::atomic<bool> cancel{false},ended{false};
    std::thread incomingThread;
    if(bt && !task.start(rx,o,progress))return 4;
    if(incoming){
        incomingStream.reset(new IncomingStream(incomingFd));
        core::iap2::WirelessTriggerConfig c;
        c.name=cfg.name;c.model="T113i";c.manufacturer="Dshan";
        c.serial=rx.info().deviceId;c.btMac=cfg.btMac;
        c.ssid=o.ssid;c.passphrase=o.passphrase;c.channel=o.channel;
        c.ipAddresses={rx.ip()};c.airPlayPort=rx.port();
        c.deviceIdentifier=rx.info().deviceId;c.publicKeyHex=rx.info().pkHex;
        c.mfiDir=cfg.mfiDir;c.timeoutMs=90000;c.cancel=&cancel;
        incomingThread=std::thread([&,c]{
            core::iap2::WirelessTrigger trigger(incomingStream.get(),c);
            trigger.setProgress(progress);
            if(!trigger.run())progress("Trigger failed: "+trigger.error());
            ended=true;
        });
        fprintf(stderr,"Accepted authenticated BlueZ RFCOMM transport\n");
    }
    fprintf(stderr,"Ready %s tcp/%d mdns=%s\n",bench?"BENCH":"PAIRED",rx.port(),rx.avahiError().empty()?"on":"failed");
    std::string buf;
    bool wasActive=false,everActive=false;
    ReceiverSessionIdleExit idleExit;
    const char* finalState="disconnected";
    while(!stopping){
        bool active=rx.sessionActive();
        everActive=everActive || active;
        if(wasActive && !active) {video.reset();audio.reset();publishState("connecting");}
        wasActive=active;
        const auto now=std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now().time_since_epoch()).count();
        // RFCOMM can remain alive after RTSP ends. Conversely, its trigger
        // ending must not tear down a still-active or negotiating Wi-Fi session.
        const bool triggerDone=bt?task.done():ended.load();
        if((bt || incoming) && idleExit.shouldExit(triggerDone,active,rx.connecting(),uint64_t(now))){
            finalState=everActive?"disconnected":"failed";
            fprintf(stderr,"Wireless session idle for 5s (established=%d trigger_done=%d); cleaning up receiver\n",
                    everActive?1:0,triggerDone?1:0);
            break;
        }
        char b[128];ssize_t n=read(fd,b,sizeof b);
        if(n>0)buf.append(b,n);
        size_t pos;
        while((pos=buf.find('\n'))!=std::string::npos){
            int x,y,down;
            // Control FIFO stays in its existing 1920x1080 logical coordinates.
            // sendTouch maps these normalized values to the advertised display.
            if(sscanf(buf.c_str(),"%d %d %d",&x,&y,&down)==3 && x>=0 && x<1920 && y>=0 && y<1080)
                rx.sendTouch({{x/1919.f,y/1079.f,down!=0}});
            buf.erase(0,pos+1);
        }
        if(buf.size()>512)buf.clear();
        usleep(16000);
    }
    cancel=true;
    if(incomingStream)incomingStream->close();
    if(incomingThread.joinable())incomingThread.join();
    close(fd);unlink(fifo);task.stop();rx.stop();publishState(finalState,true);
}
