/* D320 DE layer observer. Does not capture pixels or open any writable device.
 * Count changes in the configured buffer tuple. Reused buffers and updates
 * between polls can be missed. These are not decoder or panel FPS counters.
 * Usage: ./deprobe [seconds]    (1..300, default 20)
 */
#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

enum { PERIOD=3500, WINDOW=5000000 };
static const char path[]="/sys/class/disp/disp/attr/sys";
static volatile sig_atomic_t stopped;
static void stop(int signo){ (void)signo; stopped=1; }
static int64_t now_us(void)
{
    struct timespec ts;
    if(clock_gettime(CLOCK_MONOTONIC,&ts)){perror("clock");exit(1);}
    return (int64_t)ts.tv_sec*1000000+ts.tv_nsec/1000;
}

typedef struct { unsigned long long p[3]; } Buffer;
/* Return 1 for valid, 0 for layer absent and -1 for a bad address tuple. */
static int parse_layer(const char *buf,Buffer *out)
{
    const char *p=strstr(buf,"enable ch[0] lyr[0] z[20]");
    if(!p)return 0;
    const char *end=strchr(p,'\n');
    p=strstr(p,"addr[");
    if(!p || (end && p>=end))return -1;
    p+=5;
    for(int i=0;i<3;i++){
        char *q;
        errno=0;
        out->p[i]=strtoull(p,&q,16);
        if(errno || p==q || (end && q>=end))return -1;
        while(*q==' ' || *q=='\t')++q;
        if(*q!=(i==2?']':','))return -1;
        p=q+1;
    }
    return 1;
}

typedef struct {
    unsigned polls,missing,bad,errors,zero,breaks,changes,skipped,max_poll,hold;
} Stats;
static unsigned *gaps,n_gap;
static int cmp_u(const void *a,const void *b)
{
    unsigned x=*(const unsigned *)a,y=*(const unsigned *)b;
    return (x>y)-(x<y);
}
static void report(const char *kind,const Stats *s,int64_t elapsed,unsigned offset)
{
    unsigned n=n_gap-offset,*a=gaps+offset;
    unsigned bins[5]={0};
    static const unsigned threshold[5]={25000,40000,50000,100000,200000};
    for(unsigned i=0;i<n;i++)
        for(unsigned k=0;k<5;k++)bins[k]+=a[i]>=threshold[k];
    qsort(a,n,sizeof(*a),cmp_u);
    printf("DE %s ms=%.1f polls=%u changes=%u changes_s=%.2f intervals=%u"
           " p95_ms=%.2f max_ms=%.2f hold_ms=%.2f"
           " ge25=%u ge40=%u ge50=%u ge100=%u ge200=%u"
           " missing=%u breaks=%u bad=%u read_errors=%u zero=%u"
           " max_poll_ms=%.2f skipped_polls=%u\n",
           kind,elapsed/1000.,s->polls,s->changes,
           elapsed>0?s->changes*1e6/elapsed:0.,n,
           n?a[(95*n-1)/100]/1000.:0.,n?a[n-1]/1000.:0.,s->hold/1000.,
           bins[0],bins[1],bins[2],bins[3],bins[4],
           s->missing,s->breaks,s->bad,s->errors,s->zero,s->max_poll/1000.,s->skipped);
    fflush(stdout);
}

static void add_sample(Stats *s,int state,unsigned poll_us,unsigned skipped,
                       unsigned held,int lost,int changed,int zero)
{
    ++s->polls;
    s->missing+=state==0;
    s->bad+=state==-1;
    s->errors+=state==-2;
    s->breaks+=lost;
    s->changes+=changed;
    s->zero+=zero;
    s->skipped+=skipped;
    if(poll_us>s->max_poll)s->max_poll=poll_us;
    if(held>s->hold)s->hold=held;
}

int main(int argc,char **argv)
{
    char *p=NULL;
    long sec=argc==2?strtol(argv[1],&p,10):20;
    if(argc>2 || (p && *p) || sec<1 || sec>300){
        fprintf(stderr,"usage: deprobe [seconds 1..300]\n");return 2;
    }
    int fd=open(path,O_RDONLY|O_CLOEXEC);
    if(fd<0){perror(path);return 1;}
    gaps=malloc((sec*1000000/PERIOD+3)*sizeof(*gaps));
    if(!gaps){perror("malloc");close(fd);return 1;}
    struct sigaction sa={0};
    sa.sa_handler=stop;sigemptyset(&sa.sa_mask);
    sigaction(SIGINT,&sa,NULL);sigaction(SIGTERM,&sa,NULL);
    Stats all={0},part={0};
    Buffer prev={{0}};
    int valid=0;
    unsigned offset=0;
    int64_t since=0,last_change=0,previous=0;
    int64_t start=now_us(),end=start+sec*1000000LL,next=start,window=start;
    int64_t boundary=start+WINDOW,now=start;
    while(!stopped){
        char buf[4096];
        ssize_t n=pread(fd,buf,sizeof(buf)-1,0);
        now=now_us();
        if(n<0 && errno==EINTR && stopped)break;
        Buffer cur={{0}};
        int state=-2;
        if(n>0){buf[n]=0;state=parse_layer(buf,&cur);}
        int changed=0,zero=0,lost=valid && state!=1;
        unsigned held=0;
        if(state==1){
            zero=!(cur.p[0]|cur.p[1]|cur.p[2]);
            if(valid){
                held=(unsigned)(now-since);
                changed=memcmp(prev.p,cur.p,sizeof(prev.p))!=0;
                if(changed){
                    if(last_change)gaps[n_gap++]=(unsigned)(now-last_change);
                    last_change=since=now;
                }
            }else since=now;
            prev=cur;
        }else last_change=0;
        valid=state==1;
        unsigned period=previous?(unsigned)(now-previous):0;
        previous=now;
        next+=PERIOD;
        unsigned skip=now>=next?(unsigned)((now-next)/PERIOD+1):0;
        next+=(int64_t)skip*PERIOD;
        add_sample(&part,state,period,skip,held,lost,changed,zero);
        add_sample(&all,state,period,skip,held,lost,changed,zero);
        if(now>=boundary || now>=end){
            report("window",&part,now-window,offset);
            window=now;boundary+=WINDOW;
            offset=n_gap;memset(&part,0,sizeof(part));
        }
        if(now>=end)break;
        int64_t wake=next<end?next:end;
        struct timespec ts={.tv_sec=wake/1000000,.tv_nsec=(wake%1000000)*1000};
        int rc;
        do {rc=clock_nanosleep(CLOCK_MONOTONIC,TIMER_ABSTIME,&ts,NULL);}
        while(rc==EINTR && !stopped);
        if(rc && rc!=EINTR){errno=rc;perror("sleep");break;}
    }
    report("total",&all,now-start,0);
    free(gaps);close(fd);
    return all.polls==all.missing+all.bad+all.errors?1:0;
}
