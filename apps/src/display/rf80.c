/* A single enrolled HDMI pair, on an isolated WPA2-CCMP group. Linux and
 * supplicant own Wi-Fi framing, association and link-layer retransmission.
 * No IPv4/IPv6 sockets. No data requests, per-frame ACKs or media retries. */
#define _GNU_SOURCE
#include "pair.h"

#include <errno.h>
#include <time.h>
#include <poll.h>
#include <ifaddrs.h>
#include <signal.h>
#include <sys/socket.h>
#include <netpacket/packet.h>
#include <arpa/inet.h>
#include <openssl/rand.h>

typedef unsigned char u8;
static struct sockaddr_ll other;
static int channel;
static uint64_t next_check;
static u8 auth[32];
static volatile sig_atomic_t done;
static void quit(int sig){(void)sig;done=1;}
static uint64_t ms(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC,&t);
    return (uint64_t)t.tv_sec*1000+t.tv_nsec/1000000;
}
static void check_group(void)
{
    if(ms()<next_check) return;
    next_check=ms()+750;
    struct stat st;
    FILE *f=fopen("group.status","r");
    char line[100];
    require(f && fgets(line,sizeof line,f) && !strcmp(line,tx?
        "connected role=TX mhz=5805\n":"connected role=RX mhz=5805\n"),"private group disconnected");
    fclose(f);
    require(lstat("/sys/class/net/wlan0/master",&st)<0 && errno==ENOENT,"bridge");
    struct ifaddrs *list=NULL;
    require(!getifaddrs(&list),"interfaces");
    int found=0;
    for(struct ifaddrs *p=list;p;p=p->ifa_next){
        if(strcmp(p->ifa_name,"wlan0") || !p->ifa_addr) continue;
        require(p->ifa_addr->sa_family!=AF_INET && p->ifa_addr->sa_family!=AF_INET6,"address assigned");
        if(p->ifa_addr->sa_family==AF_PACKET && (p->ifa_flags&IFF_UP) &&
           (p->ifa_flags&IFF_RUNNING) &&
           ((struct sockaddr_ll *)p->ifa_addr)->sll_ifindex==other.sll_ifindex) found++;
    }
    freeifaddrs(list);
    require(found==1,"dedicated interface not ready");
}
static void connect_pair(void)
{
    other.sll_family=AF_PACKET;
    other.sll_ifindex=if_nametoindex("wlan0");
    other.sll_protocol=htons(0x88b6);
    other.sll_halen=6;
    memcpy(other.sll_addr,peer_mac,6);
    check_group();
    channel=socket(AF_PACKET,SOCK_DGRAM|SOCK_CLOEXEC,htons(0x88b6));
    struct sockaddr_ll local={.sll_family=AF_PACKET,.sll_protocol=htons(0x88b6),
                              .sll_ifindex=other.sll_ifindex};
    require(channel>=0 && !bind(channel,(struct sockaddr*)&local,sizeof local),"media endpoint");
    int n=1048576;
    setsockopt(channel,SOL_SOCKET,SO_RCVBUF,&n,sizeof n);
    setsockopt(channel,SOL_SOCKET,SO_SNDBUF,&n,sizeof n);
}
static int push(const u8 *p,unsigned n)
{
    return sendto(channel,p,n,MSG_DONTWAIT|MSG_NOSIGNAL,(struct sockaddr*)&other,sizeof other)==(int)n;
}
static int pull(u8 *p,unsigned size,int timeout)
{
    struct pollfd f={channel,POLLIN,0};
    if(poll(&f,1,timeout)<=0)return 0;
    struct sockaddr_ll a={0};socklen_t len=sizeof a;
    int n=recvfrom(channel,p,size,MSG_TRUNC|MSG_DONTWAIT,(struct sockaddr*)&a,&len);
    if(n<=0 || n>(int)size || a.sll_ifindex!=other.sll_ifindex || a.sll_halen!=6 ||
       a.sll_pkttype!=PACKET_HOST || memcmp(a.sll_addr,peer_mac,6))return 0;
    return n;
}
static int local_rssi(void)
{
    FILE *f=fopen("d80.signal","r");
    unsigned long long t=0;int v=0;
    if(!f)return 0;
    int ok=fscanf(f,"%llu%d",&t,&v)==2;
    fclose(f);
    uint64_t now=ms()/1000;
    return ok && t<=now && now-t<=4 && v<0 && v>=-125?v:0;
}

/* Optional side channel, also runs with older media programs. RX polls with
 * a fresh random challenge, no ambient broadcasts or data from third parties. */
static int check_tag(u8 *p,int set)
{
    unsigned n=0;u8 out[32];
    require(HMAC(EVP_sha256(),auth,32,p,24,out,&n)!=NULL && n==32,"status");
    if(set)memcpy(p+24,out,32);
    return set || CRYPTO_memcmp(out,p+24,32)==0;
}
static uint64_t rbytes(void)
{
    unsigned long long count=0;
    FILE *file=fopen("/sys/class/net/wlan0/statistics/rx_bytes","r");
    if(file){if(fscanf(file,"%llu",&count)!=1)count=0;fclose(file);}
    return count;
}
int main(void)
{
    umask(077);pair_read();
    signal(SIGPIPE,SIG_IGN);signal(SIGINT,quit);signal(SIGTERM,quit);
    connect_pair();derive_label("DsKVM private pair RSSI query v1",auth);
    OPENSSL_cleanse(seed,sizeof seed);
    u8 p[56],nonce[16]={0};
    uint64_t next=0,prev=0,bytes=0,seen=0,reply=0;
    int remote=0,waiting=0;
    while(!done){
        check_group();
        uint64_t now=ms();
        if(!tx && now>=next){
            uint64_t v=rbytes();
            unsigned rate=prev && v>=bytes?(unsigned)((v-bytes)*8/(now-prev)):0;
            next=now+1000;prev=now;bytes=v;
            int fd=open("rf.tmp",O_WRONLY|O_CREAT|O_TRUNC|O_CLOEXEC|O_NOFOLLOW,0600);
            if(fd>=0){
                int ok=dprintf(fd,"%llu %u %d %d\n",(unsigned long long)(now/1000),rate,
                               now-seen>3900?0:remote,local_rssi());
                if(close(fd)==0 && ok>0)rename("rf.tmp","osd.stats");
            }
            require(RAND_bytes(nonce,sizeof nonce)==1,"random");
            memset(p,0,sizeof p);memcpy(p,"DRQ\1",4);memcpy(p+4,nonce,16);
            check_tag(p,1);waiting=push(p,sizeof p);
        }
        int n=pull(p,sizeof p,200);
        if(n!=56 || !check_tag(p,0))continue;
        if(tx && now>=reply && !memcmp(p,"DRQ\1",4)){
            p[2]='S';p[20]=(u8)(-local_rssi());check_tag(p,1);push(p,sizeof p);reply=now+250;
        }else if(!tx && waiting && !memcmp(p,"DRS\1",4) &&
                 !CRYPTO_memcmp(p+4,nonce,16) && p[20]<=125){
            waiting=0;remote=-(int)p[20];seen=ms();
        }
    }
    close(channel);OPENSSL_cleanse(auth,sizeof auth);return 0;
}
