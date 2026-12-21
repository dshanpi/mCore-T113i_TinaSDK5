#ifndef DSKVM_PLAYOUT_H
#define DSKVM_PLAYOUT_H
/* One ordered DSAV session. Include with _POSIX_C_SOURCE >= 200809L.
 * Only this worker calls output_record(). The callback must eventually
 * return on a broken pipe or shutdown. Close before closing its output fd. */
#include <errno.h>
#include <pthread.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static int output_record(const unsigned char *,unsigned);
enum { PLAY_MAX=160,PLAY_LIMIT=12*1024*1024,PLAY_LEAD=220000,PLAY_RESET=500000 };
struct play_record {
    unsigned char *data;
    unsigned len;
    int64_t pts,arrival;
};
static struct {
    pthread_mutex_t lock;
    pthread_cond_t changed;
    pthread_t worker;
    unsigned head,count,bytes;
    int started,closed,failed;
    struct play_record q[PLAY_MAX];
} play_q={.lock=PTHREAD_MUTEX_INITIALIZER,.changed=PTHREAD_COND_INITIALIZER};

static int64_t play_clock(void)
{
    struct timespec t;
    if(clock_gettime(CLOCK_MONOTONIC,&t))return -1;
    return (int64_t)t.tv_sec*1000000+t.tv_nsec/1000;
}

static void play_pop(void)
{
    struct play_record *r=&play_q.q[play_q.head];
    play_q.bytes-=r->len;
    free(r->data);
    r->data=NULL;
    play_q.head=(play_q.head+1)%PLAY_MAX;
    --play_q.count;
}

static void *play_worker(void *arg)
{
    (void)arg;
    int first=1;
    int64_t base=0,last_pts=0;
    pthread_mutex_lock(&play_q.lock);
    for(;;){
        while(!play_q.count && !play_q.failed && !play_q.closed)
            if(pthread_cond_wait(&play_q.changed,&play_q.lock))play_q.failed=1;
        if(play_q.failed || !play_q.count)break;
        /* Leave the in-flight record charged against both limits. */
        struct play_record r=play_q.q[play_q.head];
        pthread_mutex_unlock(&play_q.lock);
        int64_t now=play_clock();
        if(first){
            base=r.arrival-r.pts+PLAY_LEAD;
            first=0;
        }else if(r.pts-last_pts>PLAY_RESET || last_pts-r.pts>PLAY_RESET ||
                 now-(base+r.pts)>PLAY_RESET || base+r.pts-now>PLAY_RESET){
            base=now-r.pts+PLAY_LEAD;
        }else if(r.pts>=last_pts && now-(base+r.pts)>20000){
            /* Never deliver a whole overdue audio backlog in one burst. */
            base=now-r.pts;
        }
        last_pts=r.pts;
        int64_t due=base+r.pts;
        int error=now<0;
        if(!error && due>now){
            struct timespec ts={.tv_sec=due/1000000,.tv_nsec=(due%1000000)*1000};
            int rc;
            do {rc=clock_nanosleep(CLOCK_MONOTONIC,TIMER_ABSTIME,&ts,NULL);}
            while(rc==EINTR);
            error=rc!=0;
        }
        pthread_mutex_lock(&play_q.lock);
        if(play_q.failed)break;
        pthread_mutex_unlock(&play_q.lock);
        if(!error)error=output_record(r.data,r.len)<0;
        pthread_mutex_lock(&play_q.lock);
        if(error)play_q.failed=1;
        play_pop();
    }
    while(play_q.count)play_pop();
    pthread_mutex_unlock(&play_q.lock);
    return NULL;
}

static int playout_put(const unsigned char *p,unsigned len)
{
    pthread_mutex_lock(&play_q.lock);
    if(play_q.closed || play_q.failed){
        pthread_mutex_unlock(&play_q.lock);
        return -1;
    }
    if(!p || len<=24 || len>4194304u+24 || memcmp(p,"DSAV\1",5) ||
       (p[5]!=1 && p[5]!=2) || p[6]>(p[5]==1) || p[7] || p[12] || (p[13]&0xf0) ||
       (p[5]==2 && len>4096+24) ||
       (((uint32_t)p[20]<<24)|((uint32_t)p[21]<<16)|((unsigned)p[22]<<8)|p[23])!=len-24 ||
       play_q.count>=PLAY_MAX || len>PLAY_LIMIT-sizeof(play_q)-play_q.bytes)goto fail;
    struct play_record *r=&play_q.q[(play_q.head+play_q.count)%PLAY_MAX];
    r->arrival=play_clock();
    if(r->arrival<0)goto fail;
    if(!play_q.started){
        if(pthread_create(&play_q.worker,NULL,play_worker,NULL))goto fail;
        play_q.started=1;
    }
    r->data=malloc(len);
    if(!r->data)goto fail;
    memcpy(r->data,p,len);
    r->len=len;
    r->pts=0;
    for(unsigned i=12;i<20;++i)r->pts=(r->pts<<8)|p[i];
    play_q.bytes+=len;
    ++play_q.count;
    pthread_cond_signal(&play_q.changed);
    pthread_mutex_unlock(&play_q.lock);
    return 0;
fail:
    play_q.failed=1;
    pthread_cond_signal(&play_q.changed);
    pthread_mutex_unlock(&play_q.lock);
    return -1;
}

/* A callback failure is reported by the next put, or by this optional
 * check on a receive timeout / after the last record has drained. */
static inline int playout_failed(void)
{
    pthread_mutex_lock(&play_q.lock);
    int failed=play_q.failed;
    pthread_mutex_unlock(&play_q.lock);
    return failed;
}

static void playout_close(void)
{
    pthread_mutex_lock(&play_q.lock);
    int join=play_q.started && !play_q.closed;
    play_q.closed=1;
    pthread_cond_signal(&play_q.changed);
    pthread_mutex_unlock(&play_q.lock);
    if(join)pthread_join(play_q.worker,NULL);
}
#endif
