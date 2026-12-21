/* A single enrolled HDMI pair, on an isolated WPA2-CCMP group. Linux and
 * supplicant own Wi-Fi framing, association and link-layer retransmission.
 * No IPv4/IPv6 sockets. No data requests, per-frame ACKs or media retries. */
#define _GNU_SOURCE
#include "pair.h"
#include "fragments.h"
#include <errno.h>
#include <time.h>
#include <poll.h>
#include <ifaddrs.h>
#include <signal.h>
#include <sys/socket.h>
#include <netpacket/packet.h>
#include <sys/time.h>
#include <arpa/inet.h>
#include <openssl/rand.h>

typedef unsigned char u8;
static struct sockaddr_ll other;
static int channel;
static uint64_t sent, latest, total, missed, bad, report_at, next_check, socket_loss, next_us;
static u8 session_key[32], auth[32], challenge[68];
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
    other.sll_protocol=htons(0x88b5);
    other.sll_halen=6;
    memcpy(other.sll_addr,peer_mac,6);
    check_group();
    channel=socket(AF_PACKET,SOCK_DGRAM|SOCK_CLOEXEC,htons(0x88b5));
    struct sockaddr_ll local={.sll_family=AF_PACKET,.sll_protocol=htons(0x88b5),
                              .sll_ifindex=other.sll_ifindex};
    require(channel>=0 && !bind(channel,(struct sockaddr*)&local,sizeof local),"media endpoint");
    int n=1048576;
    setsockopt(channel,SOL_SOCKET,SO_RCVBUF,&n,sizeof n);
    setsockopt(channel,SOL_SOCKET,SO_SNDBUF,&n,sizeof n);
    if (!tx) {
        int r=2*1024*1024;
        if(setsockopt(channel,SOL_SOCKET,SO_RCVBUFFORCE,&r,sizeof r))
            fprintf(stderr,"using system receive buffer\n");
    }
    struct timeval limit={.tv_usec=20000};
    setsockopt(channel,SOL_SOCKET,SO_SNDTIMEO,&limit,sizeof limit);
}
static int push(const u8 *p,unsigned n)
{
    return sendto(channel,p,n,MSG_NOSIGNAL,(struct sockaddr*)&other,sizeof other)==(int)n;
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
static void sign_pair(const u8 *p,u8 *out)
{
    unsigned n=0;
    require(HMAC(EVP_sha256(),auth,32,p,68,out,&n)!=NULL && n==32,"pair hmac");
}
static void hello(unsigned step)
{
    u8 b[100];memcpy(b,challenge,68);b[3]=step;
    sign_pair(b,b+68);
    push(b,sizeof b);
}
static int valid_hello(const u8 *p,int n)
{
    u8 h[32];
    if(n!=100 || memcmp(p,"DGP",3))return 0;
    sign_pair(p,h);
    return !CRYPTO_memcmp(h,p+68,32);
}
/* The peer proof runs only at startup. Both random contributions bind
 * the directional GCM key to this particular live session. */
static void handshake(void)
{
    memcpy(challenge,"DGP\0",4);
    require(RAND_bytes(challenge+(tx?4:36),32)==1,"entropy");
    derive_label("DsKVM direct pair v2 24+8",auth);
    uint64_t end=ms()+90000, again=0;
    while(!done && ms()<end){
        check_group();
        if(tx && ms()>=again){hello(1);again=ms()+300;}
        u8 p[128];
        if(!valid_hello(p,pull(p,sizeof p,200)))continue;
        if(!tx && p[3]==1){memcpy(challenge+4,p+4,32);hello(2);continue;}
        if(tx && p[3]==2 && !memcmp(p+4,challenge+4,32)){
            memcpy(challenge+36,p+36,32);
            for(int i=0;i<3;i++)hello(3);
        }else if(tx || p[3]!=3 || memcmp(p+4,challenge+4,64))continue;
        derive_label("DsKVM direct HDMI TX GCM v2 24+8",auth);
        sign_pair(challenge,session_key);
        OPENSSL_cleanse(seed,sizeof seed);
        OPENSSL_cleanse(auth,sizeof auth);
        fprintf(stderr,"pair=confirmed frequency=5805 ip=0\n");
        report_at=ms()+5000;
        return;
    }
    require(0,"pair timeout");
}
static int emit(const u8 *, unsigned);
static int send_one(const u8 *,unsigned);
#include "window.h"
static void stats(void)
{
    if(!done && ms()<report_at)return;
    struct {unsigned packets,drops;} info={0};
    socklen_t ilen=sizeof info;
    if(!getsockopt(channel,SOL_PACKET,PACKET_STATISTICS,&info,&ilen)) socket_loss+=info.drops;
    fprintf(stderr,"t=%llu video=%llu audio=%llu bytes=%llu packet_loss=%llu invalid=%llu drop_v=%llu drop_a=%llu malformed=%llu socket_loss=%llu repaired=%llu lost=%llu media=%llu\n",
        (unsigned long long)ms(),(unsigned long long)(tx?dsav_stats.sent_video:dsav_stats.video),
        (unsigned long long)(tx?dsav_stats.sent_audio:dsav_stats.audio),(unsigned long long)total,
        (unsigned long long)missed,(unsigned long long)bad,(unsigned long long)dsav_stats.dropped_video,
        (unsigned long long)dsav_stats.dropped_audio,(unsigned long long)dsav_stats.errors,
        (unsigned long long)socket_loss,(unsigned long long)win.restored,(unsigned long long)win.lost,(unsigned long long)win.media);
    report_at=ms()+5000;
}
static EVP_CIPHER_CTX *ctx;
static int send_one(const u8 *p,unsigned len)
{
    u8 msg[12+SYMBOL+16]={'D','G','F',1};
    uint64_t counter=++sent;
    if(!counter || len>SYMBOL || done)return -1;
    for(int i=11;i>=4;i--){msg[i]=counter;counter>>=8;}
    int n=0,k=0;
    require(EVP_EncryptInit_ex(ctx,EVP_aes_256_gcm(),NULL,session_key,msg)==1 &&
        EVP_EncryptUpdate(ctx,msg+12,&n,p,(int)len)==1 &&
        EVP_EncryptFinal_ex(ctx,msg+12+n,&k)==1 && n+k==(int)len &&
        EVP_CIPHER_CTX_ctrl(ctx,EVP_CTRL_GCM_GET_TAG,16,msg+12+len)==1,"GCM");
    /* Cap IDR bursts at about 8 Mbit/s. Never retry or wait for media ACKs. */
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC,&t);
    uint64_t now=(uint64_t)t.tv_sec*1000000+t.tv_nsec/1000;
    if (now<next_us) {
        t.tv_sec=next_us/1000000;
        t.tv_nsec=(next_us%1000000)*1000;
        clock_nanosleep(CLOCK_MONOTONIC,TIMER_ABSTIME,&t,NULL);
    } else next_us=now;
    next_us+=len+68;
    if(push(msg,28+len))total+=len;
    else ++missed;
    return 0;
}
static int emit(const u8 *p,unsigned n)
{
    while(n && !done){
        ssize_t w=write(STDOUT_FILENO,p,n);
        if(w<0 && errno==EINTR)continue;
        if(w<=0)return -1;
        p+=w;n-=w;
    }
    return done?-1:0;
}
static int input(u8 *p,unsigned n)
{
    while(n && !done){
        check_group();
        struct pollfd f={STDIN_FILENO,POLLIN,0};
        if(poll(&f,1,500)<=0)continue;
        ssize_t got=read(STDIN_FILENO,p,n);
        if(got<=0)return 0;
        p+=got;n-=got;
    }
    return !done;
}
static void stream(void)
{
    static u8 rec[24+DSAV_VIDEO_LIMIT];
    while(!done && input(rec,24)){
        unsigned len=dsav_size(rec);
        require(len>0,"media header");
        if(!input(rec+24,len) || dsav_send(rec,24+len,encode_part)<0)break;
        stats();
    }
}
static void receive(void)
{
    uint64_t last=ms();
    while(!done && ms()-last<20000){
        check_group();
        u8 p[12+SYMBOL+16],plain[SYMBOL];
        int len=pull(p,sizeof p,250);
        if(len<=28 || memcmp(p,"DGF\1",4))continue;
        uint64_t counter=0;
        for(int i=4;i<12;i++)counter=(counter<<8)|p[i];
        if(counter<=latest)continue;
        int n=0,k=0;
        if(EVP_DecryptInit_ex(ctx,EVP_aes_256_gcm(),NULL,session_key,p)!=1 ||
           EVP_DecryptUpdate(ctx,plain,&n,p+12,len-28)!=1 ||
           EVP_CIPHER_CTX_ctrl(ctx,EVP_CTRL_GCM_SET_TAG,16,p+len-16)!=1 ||
           EVP_DecryptFinal_ex(ctx,plain+n,&k)!=1 || n+k!=len-28){++bad;continue;}
        missed+=counter-latest-1;latest=counter;total+=n;last=ms();
        if(receive_part(counter,plain,(unsigned)n)<0)break;
        stats();
    }
    dsav_finish();
}
int main(int argc,char **argv)
{
    umask(077);
    pair_read();
    if(argc==2 && !strcmp(argv[1],"config")){pair_conf();return 0;}
    require(argc==2 && !strcmp(argv[1],tx?"tx":"rx"),"profile role");
    struct stat st;
    require(!fstat(tx?0:1,&st) && S_ISFIFO(st.st_mode),"use media pipe");
    signal(SIGPIPE,SIG_IGN);signal(SIGINT,quit);signal(SIGTERM,quit);
    connect_pair();
    handshake();
    ctx=EVP_CIPHER_CTX_new();
    require(ctx!=NULL,"media cipher");
    if(tx)stream();else receive();
    done=1;stats();
    EVP_CIPHER_CTX_free(ctx);
    OPENSSL_cleanse(session_key,sizeof session_key);
    close(channel);
    return 0;
}
