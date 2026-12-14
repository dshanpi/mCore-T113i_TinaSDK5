// SPDX-License-Identifier: GPL-3.0-only
#include "airplay/server.h"
#include "port/media.h"
#include "bt_task.h"
#include "posix/posix.h"
#include "projection-output.h"
#include <fstream>
#include <mutex>
#include <signal.h>
#include <sys/stat.h>
#include <unistd.h>
#include <fcntl.h>
#include <cstring>

static volatile sig_atomic_t stopping;
static void quit(int){ stopping=1; }
class Video final : public core::IVideoOutput {
    std::mutex lock;
    std::unique_ptr<Output> output;
    std::vector<uint8_t> header;
    bool needHeader=true;
    unsigned frames=0;
public:
    void configure(core::VideoCodec c,int w,int h,const std::vector<uint8_t>& d) override {
        std::lock_guard<std::mutex> guard(lock);
        output.reset(); header.clear(); needHeader=true;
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
        header.swap(tmp);
        fprintf(stderr,"H264 config %dx%d\n",w,h);
    }
    bool feedAnnexB(const uint8_t* data,size_t n) override {
        std::lock_guard<std::mutex> guard(lock);
        if(header.empty() || !n || n>2*1024*1024) return false;
        try {
            if(!output) output.reset(new Output);
            if(needHeader) {output->video(header.data(),header.size());needHeader=false;}
            output->video(data,n);
            output->finishUnit();
            ++frames;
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
    if(!bench && !bt) {fprintf(stderr,"Use --bench or --paired BT_ADDRESS\n"); return 2;}
    umask(0077);
    signal(SIGPIPE,SIG_IGN);signal(SIGTERM,quit);signal(SIGINT,quit);
    Video video;
    auto services=allplay::posix::makePlatformServices();
    core::airplay::Receiver rx;
    core::airplay::ReceiverConfig cfg;
    cfg.ifname="wlan0";cfg.bindAddr="192.168.53.1";cfg.name="T113i-Drive";
    cfg.width=1920;cfg.height=1080;cfg.fps=30;cfg.video=&video;
    cfg.stateDir=bench?"/run/t113-wireless/bench":"/etc/t113-pairing";
    cfg.mfiDir=bench?"":"/etc/t113-mfi";
    cfg.btMac=allplay::posix::controllerAddress();
    if(bt && (access("/etc/t113-mfi/identity.pk8",R_OK)||access("/etc/t113-mfi/certificate.p7b",R_OK))){
        fprintf(stderr,"Missing accessory identity\n");return 3;
    }
    std::string err;
    if(!rx.start(cfg,services,&err)){fprintf(stderr,"%s\n",err.c_str());return 1;}
    allplay::BtTask task;
    if(bt){
        allplay::BtTaskOptions o;
        o.name=cfg.name;o.deviceAddress=argv[2];o.identityDir=cfg.mfiDir;
        std::ifstream conf("/run/t113-wireless/ap.conf");
        std::string line;
        while(std::getline(conf,line)){
            if(line.find("ssid=")==0) o.ssid=line.substr(5);
            if(line.find("wpa_passphrase=")==0) o.passphrase=line.substr(15);
        }
        if(o.ssid.empty()||o.passphrase.size()<8||!task.start(rx,o,{})) return 4;
    }
    const char* fifo="/run/t113-wireless/input";
    unlink(fifo); if(mkfifo(fifo,0600))return 5;
    int fd=open(fifo,O_RDWR|O_NONBLOCK|O_CLOEXEC);
    if(fd<0)return 5;
    fprintf(stderr,"Ready %s tcp/%d mdns=%s\n",bench?"BENCH":"PAIRED",rx.port(),rx.avahiError().empty()?"on":"failed");
    std::string buf;
    bool wasActive=false;
    while(!stopping){
        bool active=rx.sessionActive();
        if(wasActive && !active) video.reset();
        wasActive=active;
        char b[128];ssize_t n=read(fd,b,sizeof b);
        if(n>0)buf.append(b,n);
        size_t pos;
        while((pos=buf.find('\n'))!=std::string::npos){
            int x,y,down;
            if(sscanf(buf.c_str(),"%d %d %d",&x,&y,&down)==3 && x>=0 && x<1920 && y>=0 && y<1080)
                rx.sendTouch({{x/1919.f,y/1079.f,down!=0}});
            buf.erase(0,pos+1);
        }
        if(buf.size()>512)buf.clear();
        usleep(16000);
    }
    close(fd);unlink(fifo);task.stop();rx.stop();
}
