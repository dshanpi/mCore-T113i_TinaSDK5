/* A single enrolled HDMI pair, on an isolated WPA2-CCMP group. Linux and
 * supplicant own Wi-Fi framing, association and link-layer retransmission.
 * No IPv4/IPv6 sockets. Authenticated bounded fragment repair on the paired link. */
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
#include <arpa/inet.h>
#include <openssl/rand.h>

typedef unsigned char u8;
static struct sockaddr_ll other;
static int channel;
static uint64_t sent, total, missed, bad, report_at, next_check;
static u8 feedback_key[32];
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
    derive_label("DsKVM direct repair81 pair v1",auth);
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
        derive_label("DsKVM direct HDMI TX GCM v1",auth);
        sign_pair(challenge,session_key);
        derive_label("DsKVM Direct80 control v1",auth);
        sign_pair(challenge,feedback_key);
        OPENSSL_cleanse(seed,sizeof seed);
        OPENSSL_cleanse(auth,sizeof auth);
        fprintf(stderr,"pair=confirmed frequency=5805 ip=0\n");
        report_at=ms()+5000;
        return;
    }
    require(0,"pair timeout");
}
/* The reverse path carries only session-authenticated repair requests.
 * The single TX event loop also drains them between successive fragments. */
#include "repair81.h"
static uint64_t feedback_seq, resent, retries, send_busy, sockdrops, repair_miss;
static uint64_t rx_wire, next_wire;
static int last_errno;
static uint64_t us(void)
{
    struct timespec t; clock_gettime(CLOCK_MONOTONIC,&t);
    return (uint64_t)t.tv_sec*1000000+t.tv_nsec/1000;
}
static void store64(u8 *p,uint64_t v)
{
    for(int i=7;i>=0;i--){p[i]=v;v>>=8;}
}
static uint64_t load64(const u8 *p)
{
    uint64_t v=0;
    for(int i=0;i<8;i++)v=(v<<8)|p[i];
    return v;
}
static void feedback_tag(const u8 *p,u8 *tag)
{
    unsigned n=0;
    require(HMAC(EVP_sha256(),feedback_key,32,p,28,tag,&n)!=NULL && n==32,"feedback");
}
static void repair_nack(uint64_t base,uint64_t mask)
{
    u8 p[60]={'D','N','K',1};
    if(!base || done)return;
    store64(p+4,++feedback_seq);store64(p+12,base);store64(p+20,mask);
    feedback_tag(p,p+28);
    if(!push(p,sizeof p))++send_busy;
}
static void pace_send(unsigned bytes)
{
    /* Token spacing at 9 Mbit/s. Do not accrue a large burst after idle. */
    uint64_t now=us();
    if(now<next_wire)usleep((unsigned)(next_wire-now));
    now=us();
    next_wire=(next_wire+250<now?now:next_wire)+(uint64_t)bytes*8/9;
}
static int wire_send(const u8 *p,unsigned n,unsigned timeout_ms)
{
    pace_send(n);
    uint64_t deadline=ms()+timeout_ms;
    while(!done){
        if(push(p,n)){rx_wire+=n;return 1;}
        last_errno=errno; ++send_busy;
        if((errno!=EAGAIN && errno!=EWOULDBLOCK && errno!=ENOBUFS && errno!=EINTR)
            || ms()>=deadline)break;
        ++retries;
        usleep(650);
    }
    return 0;
}
static uint64_t acknowledged, pending[512], previous[512], issued[512];
static unsigned waiting_retries;
static uint64_t last_report;
static void report_credit(void)
{
    uint64_t now=ms();
    if(!repair_high || now-last_report<12)return;
    last_report=now;
    repair_nack(repair_high,0);
}
static void feedback(void)
{
    u8 msg[64],tag[32];
    for(int loop=0;loop<12 && !done;loop++){
        int n=pull(msg,sizeof msg,0);
        if(!n)break;
        if(n!=60 || memcmp(msg,"DNK\1",4))continue;
        feedback_tag(msg,tag);
        if(CRYPTO_memcmp(tag,msg+28,32)){++bad;continue;}
        uint64_t id=load64(msg+4),base=load64(msg+12),mask=load64(msg+20);
        if(id<=feedback_seq || !base || base>sent)continue;
        feedback_seq=id;
        if(!mask){
            if(base>acknowledged){acknowledged=base;}
            continue;
        }
        for(unsigned i=0;i<64 && (mask>>i);i++){
            if(!((mask>>i)&1) || base+i>sent)continue;
            uint64_t seq=base+i;
            unsigned j=seq%512;
            if(!pending[j] && ms()>=previous[j]+45 && seq+512>sent){
                pending[j]=seq;++waiting_retries;
            }
        }
    }
    if(!waiting_retries)return;
    /* First missing fragment first, at most one repair before resuming media. */
    uint64_t now=ms(),oldest=UINT64_MAX;
    for(unsigned i=0;i<512;i++){
        if(!pending[i])continue;
        if(pending[i]+512<=sent || now>issued[i]+335){
            pending[i]=0;--waiting_retries;++repair_miss;
        }else if(pending[i]<oldest)oldest=pending[i];
    }
    if(oldest==UINT64_MAX)return;
    unsigned j=oldest%512;
    pending[j]=0;--waiting_retries;
    const u8 *wire=NULL;
    int sz=repair_get(oldest,&wire);
    if(sz<=0){++repair_miss;return;}
    previous[j]=now;
    if(wire_send(wire,sz,3))++resent;
}
static void credit(void)
{
    uint64_t now=ms();
    /* Bound kernel + firmware backlog. Probe again even if a reverse
     * report was lost. Recovery packets bypass the fresh-data window. */
    while(!done && sent>=acknowledged+32 && ms()-now<45){
        struct pollfd p={channel,POLLIN,0};
        if(!waiting_retries)poll(&p,1,4);
        feedback();
    }
}
static uint64_t media_bytes;
static void stats(void)
{
    if(!done && ms()<report_at)return;
    struct {unsigned packets,drops;} st; socklen_t sl=sizeof st;
    if(!getsockopt(channel,SOL_PACKET,PACKET_STATISTICS,&st,&sl)) sockdrops+=st.drops;
    if(!tx)missed=repair_lost;
    fprintf(stderr,"t=%llu video=%llu audio=%llu bytes=%llu packet_loss=%llu invalid=%llu drop_v=%llu drop_a=%llu malformed=%llu\n",
        (unsigned long long)ms(),(unsigned long long)(tx?dsav_stats.sent_video:dsav_stats.video),
        (unsigned long long)(tx?dsav_stats.sent_audio:dsav_stats.audio),(unsigned long long)total,
        (unsigned long long)missed,(unsigned long long)bad,(unsigned long long)dsav_stats.dropped_video,
        (unsigned long long)dsav_stats.dropped_audio,(unsigned long long)dsav_stats.errors);
    fprintf(stderr,"n=%llu fixed=%llu late=%llu requested=%llu resent=%llu miss=%llu busy=%llu retries=%llu errno=%d kernel=%llu media=%llu wire=%llu\n",
        (unsigned long long)(tx?sent:repair_head),(unsigned long long)repair_fixed,(unsigned long long)repair_late,(unsigned long long)repair_requested,
        (unsigned long long)resent,(unsigned long long)repair_miss,(unsigned long long)send_busy,(unsigned long long)retries,last_errno,
        (unsigned long long)sockdrops,(unsigned long long)media_bytes,(unsigned long long)rx_wire);
    fprintf(stderr,"progress=%llu backlog=%llu pending=%u\n",(unsigned long long)acknowledged,(unsigned long long)(sent-acknowledged),waiting_retries);
    report_at=ms()+5000;
}
static EVP_CIPHER_CTX *ctx;
static int send_one(const u8 *p,unsigned len)
{
    u8 msg[12+DSAV_MTU+16]={'D','G','M',1};
    credit();
    uint64_t counter=++sent;
    if(!counter || len>DSAV_MTU || done)return -1;
    for(int i=11;i>=4;i--){msg[i]=counter;counter>>=8;}
    int n=0,k=0;
    require(EVP_EncryptInit_ex(ctx,EVP_aes_256_gcm(),NULL,session_key,msg)==1 &&
        EVP_EncryptUpdate(ctx,msg+12,&n,p,(int)len)==1 &&
        EVP_EncryptFinal_ex(ctx,msg+12+n,&k)==1 && n+k==(int)len &&
        EVP_CIPHER_CTX_ctrl(ctx,EVP_CTRL_GCM_GET_TAG,16,msg+12+len)==1,"GCM");
    issued[sent%512]=ms();
    repair_save(sent,msg,28+len);
    if(wire_send(msg,28+len,12))total+=len;
    else ++missed;
    feedback();
    return 0;
}
#include "playout.h"
static int output_record(const u8 *p,unsigned n)
{
    while(n && !done){
        ssize_t w=write(STDOUT_FILENO,p,n);
        if(w<0 && errno==EINTR)continue;
        if(w<=0)return -1;
        p+=w;n-=w;
    }
    return done?-1:0;
}
static int emit(const u8 *p,unsigned n){media_bytes+=n-DSAV_RECORD_HEADER;return playout_put(p,n);}
static int repair_emit(const u8 *p,unsigned n){total+=n;return dsav_receive(p,n,emit);}
static int input(u8 *p,unsigned n)
{
    while(n && !done){
        check_group();
        struct pollfd f[2]={{STDIN_FILENO,POLLIN,0},{channel,POLLIN,0}};
        if(poll(f,2,waiting_retries?1:150)<=0){if(waiting_retries)feedback();continue;}
        if(f[1].revents&POLLIN)feedback();
        if(!f[0].revents)continue;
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
        if(!input(rec+24,len) || dsav_send(rec,24+len,send_one)<0)break;
        stats();
    }
}
static void receive(void)
{
    uint64_t last=ms();
    while(!done && !playout_failed() && ms()-last<20000){
        check_group();
        u8 p[12+DSAV_MTU+16],plain[DSAV_MTU];
        report_credit();
        int len=pull(p,sizeof p,repair_waiting()?4:14);
        if(len<=28 || memcmp(p,"DGM\1",4)){
            if(repair_tick(ms())<0)break;
            continue;
        }
        uint64_t counter=0;
        for(int i=4;i<12;i++)counter=(counter<<8)|p[i];
        if(!counter)continue;
        int n=0,k=0;
        if(EVP_DecryptInit_ex(ctx,EVP_aes_256_gcm(),NULL,session_key,p)!=1 ||
           EVP_DecryptUpdate(ctx,plain,&n,p+12,len-28)!=1 ||
           EVP_CIPHER_CTX_ctrl(ctx,EVP_CTRL_GCM_SET_TAG,16,p+len-16)!=1 ||
           EVP_DecryptFinal_ex(ctx,plain+n,&k)!=1 || n+k!=len-28){++bad;continue;}
        last=ms();rx_wire+=len;
        if(repair_accept(counter,plain,(unsigned)n,last)<0)break;
        stats();
    }
    dsav_finish();
    playout_close();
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
    repair_reset();
    if(tx)stream();else receive();
    done=1;stats();
    EVP_CIPHER_CTX_free(ctx);
    OPENSSL_cleanse(session_key,sizeof session_key);
    OPENSSL_cleanse(feedback_key,sizeof feedback_key);
    close(channel);
    return 0;
}
