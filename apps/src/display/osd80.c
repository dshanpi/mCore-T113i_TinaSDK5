/* D320 top letterbox. Read osd.stats once a second:
 * monotonic_seconds kbps A133_dBm T113i_dBm
 * No font assets included. Uses the same installed DejaVu face as dspanel.
 * --ppm [kbps A133_dBm T113i_dBm] previews a sample without opening fb0.
 * --ppm live previews the current stats, including missing and stale values.
 */
#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <fcntl.h>
#include <linux/fb.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
#include <ft2build.h>
#include FT_FREETYPE_H

enum { W=1024,H=96,PAGE=768,INK=0xf6faff,MUTED=0xb4c6d7,
       RATE=0x53e5bd,TX=0x66bdff,RX=0x53e5bd,DIM=0x324356 };
typedef uint32_t Strip[H][W];
typedef struct { int kbps,a,b; } Sample;
static Strip pixels,saved[2];
static int dirty[2];
static volatile sig_atomic_t stopped;
static FT_Library library;
static FT_Face face;
static void stop(int sig){(void)sig;stopped=1;}

static void box(int x,int y,int w,int h,unsigned color)
{
    for(int j=y;j<y+h;++j)
        for(int i=x;i<x+w;++i)pixels[j][i]=0xff000000u|color;
}

static int text(int x,int base,int size,unsigned color,const char *s)
{
    if(FT_Set_Pixel_Sizes(face,0,size))return x;
    for(;*s;++s){
        if(FT_Load_Char(face,(unsigned char)*s,FT_LOAD_RENDER))continue;
        FT_GlyphSlot g=face->glyph;
        FT_Bitmap *m=&g->bitmap;
        for(unsigned j=0;j<m->rows;++j){
            int y=base-g->bitmap_top+(int)j;
            if((unsigned)y>=H)continue;
            const unsigned char *p=m->buffer+(int)j*m->pitch;
            for(unsigned i=0;i<m->width;++i){
                int u=x+g->bitmap_left+(int)i;
                if((unsigned)u>=W || !p[i])continue;
                unsigned bg=pixels[y][u],v=0xff000000u,a=p[i];
                for(unsigned k=0;k<24;k+=8)
                    v|=((((bg>>k)&255)*(255-a)+((color>>k)&255)*a+127)/255)<<k;
                pixels[y][u]=v;
            }
        }
        x+=(int)(g->advance.x>>6);
    }
    return x;
}

static void signal_field(int x,const char *label,int dbm,unsigned color)
{
    int known=dbm<0 && dbm>=-127;
    int level=!known?0:dbm>=-55?5:dbm>=-65?4:dbm>=-75?3:dbm>=-85?2:1;
    for(int i=0;i<5;++i){
        int h=10+i*9;
        box(x+12*i,71-h,8,h,i<level?color:DIM);
    }
    x+=78;
    text(x,34,23,known?color:MUTED,label);
    char value[16]="--";
    if(known)snprintf(value,sizeof(value),"%d",dbm);
    int end=text(x,76,37,INK,value);
    text(end+10,76,23,MUTED,"dBm");
}

static void draw(Sample s)
{
    box(0,0,W,H,0x0c1623);
    box(348,19,2,58,0x283b4d);
    box(686,19,2,58,0x283b4d);
    box(0,H-2,W,2,0x233749);
    unsigned accent=s.kbps<0?DIM:RATE;
    box(50,24,6,29,accent);
    for(int i=0;i<15;++i){
        box(35+i,42+i,6,5,accent);
        box(65-i,42+i,6,5,accent);
    }
    box(32,67,42,5,accent);
    text(98,34,22,MUTED,"RX STREAM");
    char value[20]="--";
    if(s.kbps>=1000)
        snprintf(value,sizeof(value),"%d.%d",(s.kbps+50)/1000,(s.kbps+50)/100%10);
    else if(s.kbps>=0)snprintf(value,sizeof(value),"%d",s.kbps);
    int end=text(98,76,37,INK,value);
    text(end+10,76,23,MUTED,s.kbps>=0 && s.kbps<1000?"kbps":"Mbps");
    signal_field(381,"A133",s.a,TX);
    signal_field(719,"T113i",s.b,RX);
}

static Sample current(void)
{
    Sample none={-1,0,0},s;
    struct stat st;
    struct timespec ts;
    char line[128],extra;
    double when;
    int fd=open("osd.stats",O_RDONLY|O_CLOEXEC|O_NONBLOCK|O_NOFOLLOW);
    if(fd<0)return none;
    ssize_t n=-1;
    if(!fstat(fd,&st) && S_ISREG(st.st_mode) && st.st_size>0 && st.st_size<(off_t)sizeof(line))
        n=read(fd,line,sizeof(line)-1);
    close(fd);
    if(n<=0 || n!=st.st_size || clock_gettime(CLOCK_MONOTONIC,&ts))return none;
    line[n]=0;
    if(sscanf(line,"%lf %9d %5d %5d %c",&when,&s.kbps,&s.a,&s.b,&extra)!=4 ||
       s.kbps<0 || s.kbps>999999)return none;
    double age=ts.tv_sec+ts.tv_nsec*1e-9-when;
    return age>=-1 && age<=4?s:none;
}

static int preview(int argc,char **argv)
{
    Sample s={3600,-71,-66};
    if(argc==3 && !strcmp(argv[2],"live"))s=current();
    else if(argc==5){
        if(sscanf(argv[2],"%9d",&s.kbps)!=1 || s.kbps>999999 ||
           sscanf(argv[3],"%5d",&s.a)!=1 || sscanf(argv[4],"%5d",&s.b)!=1)return 2;
    }else if(argc!=2)return 2;
    draw(s);
    printf("P6\n%d %d\n255\n",W,H);
    for(int y=0;y<H;++y)for(int x=0;x<W;++x){
        uint32_t p=pixels[y][x];
        putchar((p>>16)&255);putchar((p>>8)&255);putchar(p&255);
    }
    return fflush(stdout)==0?0:1;
}

static int transfer(int fd,unsigned page,Strip data,int writing)
{
    unsigned char *p=(unsigned char *)data;
    off_t start=(off_t)page*PAGE*W*4;
    for(size_t i=0;i<sizeof(Strip);){
        ssize_t n=writing?pwrite(fd,p+i,sizeof(Strip)-i,start+i):
                          pread(fd,p+i,sizeof(Strip)-i,start+i);
        if(n<0 && errno==EINTR)continue;
        if(n<=0)return -1;
        i+=(size_t)n;
    }
    return 0;
}

static int run(void)
{
    struct sigaction sa={0};
    sigemptyset(&sa.sa_mask);sa.sa_handler=stop;
    sigaction(SIGINT,&sa,NULL);sigaction(SIGTERM,&sa,NULL);sigaction(SIGHUP,&sa,NULL);
    int fd=open("/dev/fb0",O_RDWR|O_CLOEXEC);
    if(fd<0){perror("fb0");return 1;}
    int status=0;
    while(!stopped){
        struct fb_var_screeninfo v;
        struct fb_fix_screeninfo f;
        if(ioctl(fd,FBIOGET_VSCREENINFO,&v)<0 || ioctl(fd,FBIOGET_FSCREENINFO,&f)<0 ||
           v.xres!=W || v.yres!=PAGE || v.xoffset || (v.yoffset && v.yoffset!=PAGE) ||
           v.yoffset+PAGE>v.yres_virtual || v.bits_per_pixel!=32 || f.line_length!=W*4 ||
           v.green.offset!=8 || !((v.red.offset==16 && !v.blue.offset) ||
           (!v.red.offset && v.blue.offset==16))){
            fprintf(stderr,"osd80: unexpected framebuffer layout\n");status=1;break;
        }
        unsigned page=v.yoffset/PAGE;
        if(!dirty[page] && transfer(fd,page,saved[page],0)){
            perror("backup fb0");status=1;break;
        }
        draw(current());
        if(!v.red.offset)for(int y=0;y<H;y++)for(int x=0;x<W;x++){
            uint32_t p=pixels[y][x];
            pixels[y][x]=(p&0xff00ff00u)|((p&255)<<16)|((p>>16)&255);
        }
        if(stopped)break;
        dirty[page]=1;
        if(transfer(fd,page,pixels,1)){perror("write fb0");status=1;break;}
        struct timespec interval={1,0};
        if(!stopped)nanosleep(&interval,NULL);
    }
    for(unsigned i=0;i<2;i++)if(dirty[i] && transfer(fd,i,saved[i],1)){
        perror("restore fb0");status=1;
    }
    close(fd);
    return status;
}

int main(int argc,char **argv)
{
    if(argc>1 && strcmp(argv[1],"--ppm"))return 2;
    if(FT_Init_FreeType(&library) ||
       (FT_New_Face(library,"/usr/share/fonts/dejavu/DejaVuSans-Bold.ttf",0,&face) &&
        FT_New_Face(library,"/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf",0,&face))){
        fprintf(stderr,"osd80: DejaVu Sans Bold unavailable\n");return 1;
    }
    int rc=argc==1?run():preview(argc,argv);
    FT_Done_Face(face);FT_Done_FreeType(library);
    return rc;
}
