/* cc -std=c99 -O2 -Wall -Wextra -Werror test_fragments.c -o test-fragments */
#include "fragments.h"
#include <assert.h>
#include <stdio.h>

static unsigned char video[24 + DSAV_VIDEO_LIMIT], audio[24 + DSAV_AUDIO_LIMIT];
static unsigned char parts[DSAV_PARTS_MAX][DSAV_MTU];
static unsigned sizes[DSAV_PARTS_MAX], stored, delivered;

static void put32(unsigned char *p, uint32_t v)
{
    for (int i = 3; i >= 0; --i) { p[i] = (unsigned char)v; v >>= 8; }
}

static unsigned make(unsigned char *p, unsigned n, uint32_t seq, int key)
{
    memset(p, 0, 24);
    memcpy(p, "DSAV\1", 5);
    p[5] = p == video ? 1 : 2;
    p[6] = (unsigned char)key;
    put32(p+8, seq);
    put32(p+16, seq * 20000u);
    put32(p+20, n);
    for (unsigned i = 0; i < n; ++i) p[i+24] = (unsigned char)((seq ^ i) + (i >> 12));
    return n + 24;
}

static int store(const unsigned char *p, unsigned len)
{
    assert(stored < DSAV_PARTS_MAX && len <= 1370 && len > 26);
    assert((unsigned)p[24] * 256u + p[25] == stored);
    memcpy(parts[stored], p, len);
    sizes[stored++] = len;
    return 0;
}
static int output(const unsigned char *p, unsigned len)
{
    const unsigned char *want = p[5] == 1 ? video : audio;
    assert(len == 24 + dsav_get32(want+20) && !memcmp(p, want, len));
    ++delivered;
    return 0;
}
static int forward(const unsigned char *p, unsigned len)
{
    return dsav_receive(p, len, output);
}
static int fail(const unsigned char *p, unsigned len)
{
    (void)p; (void)len;
    return -17;
}
static void video_parts(unsigned n, uint32_t seq, int key)
{
    stored = 0;
    assert(!dsav_send(video, make(video,n,seq,key), store));
    assert(stored == (n+DSAV_SLICE-1)/DSAV_SLICE);
}
static void take(unsigned i)
{
    assert(i < stored && !forward(parts[i], sizes[i]));
}

int main(void)
{
    dsav_reset();
    unsigned lengths[] = {1,1343,1344,1345,2688,65536,4194304};
    for(unsigned i=0; i<sizeof(lengths)/sizeof(lengths[0]); ++i) {
        video_parts(lengths[i], i, !i);
        if (stored > 1) take(stored-1);
        for (unsigned j=stored; j; --j) take(j-1);
        take(0);
        assert(delivered == i+1);
    }
    assert(dsav_stats.video==7 && dsav_stats.sent_video==7 && !dsav_stats.errors);
    puts("PASS 1 byte to 4 MiB, maximum MTU, reverse order and duplicates");

    dsav_reset();
    video_parts(8000,UINT32_MAX,1);
    take(2);
    assert(!dsav_send(audio, make(audio,4096,0,0),forward));
    for (unsigned i=0;i<stored;++i) take(i);
    video_parts(1344,0,0); take(0);
    assert(dsav_stats.video==2 && dsav_stats.audio==1);
    video_parts(1345,1,0); take(0); /* missing final part */
    video_parts(1345,2,0); take(1); take(0);
    video_parts(1,4,0); take(0); /* whole video 3 absent */
    assert(dsav_stats.dropped_video==4 && dsav_stats.video==2);
    assert(!dsav_send(audio, make(audio,100,2,0),forward));
    video_parts(1345,5,1); take(1); take(0);
    video_parts(1,4,0); take(0);
    video_parts(1,6,0); take(0);
    assert(dsav_stats.video==4 && dsav_stats.audio==2 && dsav_stats.dropped_audio==1);
    assert(dsav_stats.late==1 && dsav_stats.dropped_video==4);
    puts("PASS independent audio, sequence wrap, partial and full loss, IDR recovery");

    dsav_reset();
    video_parts(4000,2,1); take(0);
    parts[0][26] ^= 1; take(0); take(1);
    video_parts(4000,3,1); take(0);
    parts[1][19] ^= 1; take(1);
    assert(dsav_stats.errors==2 && dsav_stats.dropped_video==2 && !dsav_stats.video);
    video_parts(4000,4,1);
    assert(!forward(NULL,0));
    for (unsigned i=0;i<27;++i) assert(!forward(parts[0],i));
    assert(!forward(parts[0],1371));
    assert(!forward(parts[0],1369));
    assert(!forward(parts[2],sizes[2]-1));
    unsigned fields[]={0,4,5,6,7,12,13,20,24,25};
    for(unsigned i=0;i<sizeof(fields)/sizeof(fields[0]);++i) {
        unsigned k=fields[i];
        parts[0][k]^=0xff; take(0); parts[0][k]^=0xff;
    }
    assert(dsav_stats.errors==43);
    take(0); take(1); take(2);
    assert(dsav_stats.video==1);
    video_parts(4000,5,0); take(1);
    dsav_finish(); dsav_finish();
    assert(dsav_stats.dropped_video==3);
    puts("PASS malformed sizes, headers, indices, conflicts, idempotent shutdown");

    dsav_reset();
    assert(!dsav_send(NULL,0,store));
    assert(!dsav_send(audio,make(audio,10,1,1),store)); /* IDR flag on audio */
    assert(!dsav_send(video,make(video,100,0,1)-1,store));
    assert(dsav_stats.send_errors==3);
    assert(dsav_send(video,124,fail)==-17);
    video_parts(320,0,1);
    assert(dsav_receive(parts[0],sizes[0],fail)==-17);
    assert(dsav_stats.dropped_video==1 && !dsav_stats.video);
    puts("PASS malformed records and exact fatal callback propagation");
}
