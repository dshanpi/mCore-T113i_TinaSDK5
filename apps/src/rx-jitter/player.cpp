// DsKVM RX for the TEST PLUS D320. One local stream per authenticated session.
#include <alsa/asoundlib.h>
#include <opus/opus.h>
#include <sdk_player/AWStreamPlayer.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/un.h>
#include <sys/file.h>
#include <unistd.h>
#include <fcntl.h>
#include <signal.h>
#include <chrono>
#include <thread>
#include <vector>
#include <stdexcept>
#include <algorithm>
#include <cstring>
#include <cstdio>
using namespace awstreamplayer;
using Bytes=std::vector<unsigned char>;
using Clock=std::chrono::steady_clock;
using Micros=std::chrono::microseconds;
static volatile sig_atomic_t done;
static void stop(int){done=1;}
static void check(bool ok,const char *what){if(!ok)throw std::runtime_error(what);}
static uint64_t be(const unsigned char *p,int n){
    uint64_t v=0;
    while(n--)v=(v<<8)|*p++;
    return v;
}
static bool readFull(int fd,unsigned char *p,size_t n,bool header=false){
    size_t off=0;
    while(off<n && !done){
        ssize_t k=read(fd,p+off,n-off);
        if(k<0 && errno==EINTR)continue;
        if(!k && !off && header)return false;
        check(k>0,"truncated or idle DSAV stream");
        off+=k;
    }
    return off==n;
}

struct Nal {size_t pos; int kind;};
static std::vector<Nal> split(const Bytes &b){
    std::vector<Nal> nal;
    size_t zeros=0;
    for(size_t i=0;i<b.size();++i){
        if(b[i]==0){++zeros;continue;}
        if(b[i]==1 && zeros>=2){
            check(i+1<b.size() && !(b[i+1]&128) && (b[i+1]&31)>0,"bad H264 NAL");
            check(nal.size()<4096,"too many NALs");
            nal.push_back({i-std::min<size_t>(3,zeros),b[i+1]&31});
        }else check(!nal.empty(),"expected Annex-B");
        zeros=0;
    }
    check(!nal.empty(),"empty access unit");
    return nal;
}
class Player {
    bool dry,ready=false,haveV=false,haveA=false;
    uint32_t vs=0,as=0;
    uint64_t start=0,vpts=0,apts=0;
    Clock::time_point origin;
    AWStreamPlayer *ve=nullptr;
    OpusDecoder *opus=nullptr;
    snd_pcm_t *pcm=nullptr;
    unsigned video=0,audio=0,idrs=0,gaps=0,skip=0,audioErrors=0,pcmFrames=0;
    void dropAudio(){
        if(pcm){snd_pcm_drop(pcm);snd_pcm_close(pcm);pcm=nullptr;}
        if(opus)opus_decoder_ctl(opus,OPUS_RESET_STATE);
    }
    void dropVideo(){
        if(ve){ve->resetPPS();AWStreamPlayer::destroy(ve);ve=nullptr;}
        ready=false;
    }
    void pace(uint64_t pts,bool sound){
        if(dry || pts<start)return;
        auto now=Clock::now();
        auto offset=Micros(pts-start);
        auto target=origin+offset;
        // Rebase on a stalled producer or a discontinuity; never queue seconds of latency.
        if(target>now+Micros(100000) || target+Micros(100000)<now){
            origin=now-offset;return;
        }
        std::this_thread::sleep_until(target-Micros(sound?15000:0));
    }
    void play(const Bytes &b){
        int16_t samples[960*2];
        if(opus_decode(opus,b.data(),b.size(),samples,960,0)!=960){++audioErrors;return;}
        ++audio;
        if(dry)return;
        if(!pcm){
            if(snd_pcm_open(&pcm,"hw:0,0",SND_PCM_STREAM_PLAYBACK,SND_PCM_NONBLOCK)<0){
                pcm=nullptr;++audioErrors;return;
            }
            if(snd_pcm_set_params(pcm,SND_PCM_FORMAT_S16_LE,SND_PCM_ACCESS_RW_INTERLEAVED,2,48000,0,40000)<0){
                ++audioErrors;dropAudio();return;
            }
        }
        int pos=0;
        for(int tries=0;pos<960 && tries<4;tries++){
            auto n=snd_pcm_writei(pcm,samples+pos*2,960-pos);
            if(n>0)pos+=n;
            else if(n==-EAGAIN || !n)snd_pcm_wait(pcm,3);
            else if(n==-EPIPE && snd_pcm_prepare(pcm)>=0)++audioErrors;
            else {dropAudio();break;}
        }
        if(pos==960)++pcmFrames;else ++audioErrors;
    }
    void submit(Bytes &b,bool key,uint64_t pts){
        auto nal=split(b);
        bool sps=false,pps=false,idr=false,vcl=false;
        for(const auto &n:nal){
            if(n.kind==7)sps=true;
            if(n.kind==8 && sps)pps=true;
            if(n.kind==5){idr=true;check(pps,"IDR lacks SPS/PPS");}
            if(n.kind==1 || n.kind==5)vcl=true;
        }
        check(vcl && key==idr,"IDR or access unit mismatch");
        if(!ready && !key){++skip;return;}
        if(!ready){
            start=pts;origin=Clock::now()+Micros(15000);
            if(!dry){
                PlayerParam p{};
                p.dispW=1024;p.dispH=576;p.dispX=0;p.dispY=96;
                p.zorder=20;p.codecType=CODEC_H264;
                ve=AWStreamPlayer::create(&p);
                check(ve,"VE creation failed");
            }
            ready=true;
        }
        pace(pts,false);
        if(ve)for(size_t i=0;i<nal.size();i++){
            auto end=i+1==nal.size()?b.size():nal[i+1].pos;
            // SDK has no reliable return value here. Count submissions only.
            ve->decodeFrameDrectly(b.data()+nal[i].pos,end-nal[i].pos);
        }
        ++video;
        if(key)++idrs;
        if(video==1 || video%300==0)stats();
    }
public:
    explicit Player(bool test):dry(test){
        int e;
        opus=opus_decoder_create(48000,2,&e);
        check(opus && e==OPUS_OK,"Opus initialization");
    }
    ~Player(){dropVideo();dropAudio();opus_decoder_destroy(opus);}
    void stats(){
        fprintf(stderr,"DSAV dry=%d video=%u idr=%u audio_decoded=%u pcm_written=%u gaps=%u skipped=%u audio_errors=%u\n",
          dry,video,idrs,audio,pcmFrames,gaps,skip,audioErrors);
    }
    void run(int fd){
        unsigned char h[24];
        Bytes b;
        while(readFull(fd,h,sizeof(h),true)){
            bool v=h[5]==1;
            check(!memcmp(h,"DSAV\1",5) && (v||h[5]==2) && h[6]<=int(v) && h[7]==0,"invalid DSAV header");
            uint32_t seq=be(h+8,4),len=be(h+20,4);
            uint64_t pts=be(h+12,8);
            check(len && len<=(v?4194304u:4096u) && pts<(1ULL<<52),"DSAV limits");
            b.resize(len);
            if(!readFull(fd,b.data(),len))break;
            if(v){
                if(haveV && (seq!=vs+1 || pts<vpts)){
                    ++gaps;dropVideo();dropAudio();
                }
                haveV=true;vs=seq;vpts=pts;
                submit(b,h[6],pts);
            }else{
                if(haveA && (seq!=as+1 || pts<apts)){++gaps;dropAudio();}
                haveA=true;as=seq;apts=pts;
                if(ready && pts>=start && pts+100000>=vpts && pts<=vpts+100000){
                    pace(pts,true);play(b);
                }else ++skip;
            }
        }
        stats();
        if(dry)check(video && audio && !audioErrors,"no valid A/V or Opus error");
    }
};

static void serve(){
    const char *dir="/run/aitvbox";
    const char *path="/run/aitvbox/link-rx.sock";
    umask(0077);
    struct stat st{};
    check(!mkdir(dir,0700)||errno==EEXIST,"mkdir");
    check(!lstat(dir,&st) && S_ISDIR(st.st_mode) && !st.st_uid && !(st.st_mode&0077),"unsafe socket directory");
    int lock=open("/run/aitvbox/player.lock",O_CREAT|O_RDWR|O_NOFOLLOW|O_CLOEXEC,0600);
    check(lock>=0 && flock(lock,LOCK_EX|LOCK_NB)==0,"player already running");
    sockaddr_un a{};a.sun_family=AF_UNIX;strcpy(a.sun_path,path);
    int server=socket(AF_UNIX,SOCK_STREAM|SOCK_CLOEXEC,0);
    check(server>=0,"socket");
    if(!lstat(path,&st)){
        check(S_ISSOCK(st.st_mode) && !st.st_uid && connect(server,(sockaddr*)&a,sizeof(a))<0 && errno==ECONNREFUSED,"socket in use");
        check(!unlink(path),"stale socket");
    }
    check(!bind(server,(sockaddr*)&a,sizeof(a)) && !chmod(path,0600) && !listen(server,1),"bind/listen");
    fprintf(stderr,"DsKVM RX listening %s\n",path);
    while(!done){
        int fd=accept(server,nullptr,nullptr);
        if(fd<0 && errno==EINTR)continue;
        check(fd>=0,"accept");
        ucred who{};socklen_t size=sizeof(who);
        if(!getsockopt(fd,SOL_SOCKET,SO_PEERCRED,&who,&size) && !who.uid){
            timeval limit{10,0};setsockopt(fd,SOL_SOCKET,SO_RCVTIMEO,&limit,sizeof(limit));
            try{Player(false).run(fd);}catch(const std::exception &e){fprintf(stderr,"session: %s\n",e.what());}
        }
        close(fd);
    }
    close(server);unlink(path);close(lock);
}
int main(int argc,char **argv){
    try{
        struct sigaction sa{};sa.sa_handler=stop;
        sigaction(SIGTERM,&sa,nullptr);sigaction(SIGINT,&sa,nullptr);
        if(argc==2 && !strcmp(argv[1],"--test"))Player(true).run(0);
        else if(argc==2 && !strcmp(argv[1],"--local"))Player(false).run(0);
        else {check(argc==1 && !geteuid(),"root required or use --test");serve();}
        return 0;
    }catch(const std::exception &e){fprintf(stderr,"player: %s\n",e.what());return 1;}
}
