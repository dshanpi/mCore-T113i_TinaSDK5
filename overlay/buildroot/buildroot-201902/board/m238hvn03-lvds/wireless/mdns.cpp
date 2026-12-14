// SPDX-License-Identifier: GPL-3.0-only
// Minimal IPv4 DNS-SD announcer for one private, fixed-address WLAN.
#include "posix/posix.h"
#include "port/mdns.h"
#include <arpa/inet.h>
#include <atomic>
#include <thread>
#include <poll.h>
#include <unistd.h>
#include <cstring>
namespace allplay::posix {
using Data=std::vector<uint8_t>;
static void word(Data& b,unsigned v){b.push_back(v>>8);b.push_back(v);}
static void label(Data& b,const std::string& s){b.push_back(s.size());b.insert(b.end(),s.begin(),s.end());}
static void name(Data& b,const std::string& s){
    size_t i=0;
    for(;;){auto j=s.find('.',i); label(b,s.substr(i,j-i)); if(j==std::string::npos)break;i=j+1;}
    b.push_back(0);
}
class Announce final:public core::IMdnsAdvertiser {
    int fd=-1;
    std::atomic<bool> run{false};
    std::thread th;
    sockaddr_in dest{};
    Data reply;
    std::vector<size_t> ttls;
    void record(const std::string& n,unsigned type,const Data& body){
        name(reply,n);word(reply,type);word(reply,type==12?1:0x8001);
        word(reply,0);word(reply,120);ttls.push_back(reply.size()-1);
        word(reply,body.size());reply.insert(reply.end(),body.begin(),body.end());
    }
    void sendReply(){sendto(fd,reply.data(),reply.size(),0,(sockaddr*)&dest,sizeof dest);}
public:
    bool start(const std::string& service,uint16_t port,const std::vector<std::string>& txt,std::string* err) override {
        const std::string type="_airplay._tcp.local",host="t113i-drive.local",instance=service+"."+type;
        reply={0,0,0x84,0,0,0,0,4,0,0,0,0};
        Data ptr,srv(4),text;
        name(ptr,instance);word(srv,port);name(srv,host);
        for(auto&s:txt)if(s.size()<256)label(text,s);
        record(type,12,ptr);record(instance,33,srv);record(instance,16,text);record(host,1,{192,168,53,1});
        dest.sin_family=AF_INET;dest.sin_port=htons(5353);dest.sin_addr.s_addr=inet_addr("224.0.0.251");
        ip_mreq m{dest.sin_addr,{inet_addr("192.168.53.1")}};
        int one=1,ttl=255;
        auto local=dest; local.sin_addr.s_addr=INADDR_ANY;
        fd=socket(AF_INET,SOCK_DGRAM|SOCK_CLOEXEC,0);
        if(fd<0||setsockopt(fd,SOL_SOCKET,SO_REUSEADDR,&one,sizeof one)||
           setsockopt(fd,SOL_SOCKET,SO_BINDTODEVICE,"wlan0",6)||
           bind(fd,(sockaddr*)&local,sizeof local)||
           setsockopt(fd,IPPROTO_IP,IP_MULTICAST_IF,&m.imr_interface,sizeof(in_addr))||
           setsockopt(fd,IPPROTO_IP,IP_MULTICAST_TTL,&ttl,sizeof ttl)||
           setsockopt(fd,IPPROTO_IP,IP_ADD_MEMBERSHIP,&m,sizeof m)){
            if(err)*err=strerror(errno);stop();return false;
        }
        run=true;
        th=std::thread([this]{
            pollfd f{fd,POLLIN,0};int ticks=0;
            while(run){
                if(ticks++%240==0)sendReply();
                if(poll(&f,1,250)<=0)continue;
                unsigned char buf[1500];auto n=recv(fd,buf,sizeof buf,0);
                if(n<=12||(buf[2]&128)||(!buf[4]&&!buf[5]))continue;
                std::string q((char*)buf+12,n-12);
                if(q.find("_airplay")!=std::string::npos||q.find("t113i-drive")!=std::string::npos){
                    sendReply();usleep(50000);
                }
            }
        });
        return true;
    }
    void stop() override {
        run=false;
        if(th.joinable()){th.join();for(auto i:ttls)reply[i]=0;sendReply();}
        if(fd>=0)close(fd);fd=-1;
    }
    ~Announce(){stop();}
};
std::unique_ptr<core::IMdnsAdvertiser> makeMdnsAdvertiser(){return std::make_unique<Announce>();}
}
