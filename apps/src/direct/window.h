#ifndef DSAV_WINDOW_H
#define DSAV_WINDOW_H
#include "erasure.h"
/* After enrollment and AEAD verification only. Send data immediately,
 * then repair shards. The receiver needs no feedback or media retransmit.
 * Data is variable-length on air and zero extended for parity. */
enum { DATA=24, PARITY=8, SYMBOL=1372, WINDOW=DATA+PARITY };
static struct {
    uint8_t block[44][SYMBOL], present[44];
    unsigned fill, next;
    uint64_t group, restored, lost, media;
} win;

static int encode_part(const uint8_t *p, unsigned len)
{
    if (!len || len>SYMBOL-2 || win.fill>=DATA) return -1;
    uint8_t *b=win.block[win.fill++];
    b[0]=len>>8; b[1]=len;
    memcpy(b+2,p,len);
    memset(b+2+len,0,SYMBOL-2-len);
    if (send_one(b,len+2)<0)return -1;
    win.media+=len;
    if (win.fill==DATA){
        ec_encode(DATA,PARITY,win.block);
        for(unsigned i=DATA;i<WINDOW;i++)
            if (send_one(win.block[i],SYMBOL)<0) return -1;
        win.fill=0;
    }
    return 0;
}
static int window_flush(int final)
{
    if(win.next==DATA)return 0;
    if(win.fill>=DATA){
        unsigned count=0;
        for(unsigned i=0;i<DATA;i++)count+=!win.present[i];
        if(count && !ec_recover(DATA,PARITY,win.block,win.present)){
            win.restored+=count;
            memset(win.present,1,DATA);
        }
    }
    while(win.next<DATA){
        unsigned i=win.next;
        if(!win.present[i]){
            if(!final)break;
            ++win.lost;
        }else{
            uint8_t *b=win.block[i];
            unsigned n=(unsigned)b[0]*256+b[1];
            if(!n || n>SYMBOL-2)return -1;
            if(dsav_receive(b+2,n,emit)<0)return -1;
            win.media+=n;
        }
        ++win.next;
    }
    return 0;
}
static int receive_part(uint64_t seq,const uint8_t *p,unsigned len)
{
    if(!seq || len<3 || len>SYMBOL)return -1;
    uint64_t group=(seq-1)/WINDOW;
    unsigned pos=(seq-1)%WINDOW;
    if(group<win.group)return 0;
    if(group!=win.group){
        if(window_flush(1)<0)return -1;
        win.lost+=(group-win.group-1)*DATA;
        win.fill=win.next=0;
        win.group=group;
        memset(win.present,0,sizeof win.present);
    }
    if(win.next==DATA || win.present[pos])return 0;
    if(pos>=DATA ? len!=SYMBOL : ((unsigned)p[0]*256+p[1]+2)!=len)return -1;
    memcpy(win.block[pos],p,len);
    memset(win.block[pos]+len,0,SYMBOL-len);
    win.present[pos]=1;
    win.fill++;
    return window_flush(0);
}
#endif
