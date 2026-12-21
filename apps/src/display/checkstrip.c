// T113i only. Leave no picture in the lab directory. Print measurements only.
#define _GNU_SOURCE
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <linux/fb.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
static unsigned char buf[3145782],frame[96][4096],prior[96][1024];
static const char dump[]="/tmp/hdmi58/d320-osd-check.bmp";
static unsigned val(const unsigned char *p) {
    return (p[0]+p[1]*2u+p[2])>>2;
}
static void clean(void) {unlink(dump);}
int main(void){
    struct stat st;
    if(stat("/tmp/hdmi58",&st)||st.st_uid||!S_ISDIR(st.st_mode)||(st.st_mode&077)||!lstat(dump,&st))return 2;
    int fb=open("/dev/fb0",O_RDONLY);
    struct fb_fix_screeninfo fix;
    if(fb<0||ioctl(fb,FBIOGET_FSCREENINFO,&fix))return 3;
    atexit(clean);
    for(int n=0;n<4;n++) {
        int c=open("/sys/class/disp/disp/attr/capture_dump",O_WRONLY);
        struct fb_var_screeninfo v;
        if(ioctl(fb,FBIOGET_VSCREENINFO,&v)||v.xres!=1024||v.yres!=768||v.bits_per_pixel!=32)return 7;
        for(int y=0;y<96;++y)
            if(pread(fb,frame[y],4096,(v.yoffset+y)*fix.line_length+4*v.xoffset)!=4096)return 8;
        /* The Tina sysfs attribute strips the last byte of the path. */
        if(c<0 || write(c,dump,sizeof(dump))!=(ssize_t)sizeof(dump)) return 4;
        close(c);
        for(int k=0;k<40;k++) {
            if(!stat(dump,&st)&&st.st_size==(long)sizeof(buf))break;
            usleep(20000);
        }
        FILE *f=fopen(dump,"rb");
        if(!f)return 5;
        clean();
        if(fread(buf,1,sizeof(buf),f)!=sizeof(buf)||buf[0]!='B'||buf[1]!='M'||buf[10]!=54||buf[28]!=32)return 6;
        fclose(f);
        unsigned sections[3]={0};
        unsigned pixels=0,match=0,changed=0,bright=0,gray[16]={0};
        for(int y=0;y<96;++y) {
            const unsigned char *row=frame[y];
            const unsigned char *rgb=buf+54+4096*(buf[25]&128?y:767-y);
            for(int x=0;x<1024;x++) {
                unsigned a=val(rgb+4*x),b=val(row+4*x);
                ++pixels;
                if(abs((int)a-(int)b)<=4) ++match;
                if(a>100){++bright; ++sections[x<348?0:x<686?1:2];}
                gray[a>>4]++;
                if(n&&abs((int)a-prior[y][x])>=8) ++changed;
                prior[y][x]=(uint8_t)a;
            }
        }
        int bins=0;
        for(int i=0;i<16;i++)if(gray[i]>30)bins++;
        printf("sample=%d strip_pixels=%u match=%u above_black=%u luma_bins=%d changed=%u left=%u middle=%u right=%u\n",n,pixels,match,bright,bins,changed,sections[0],sections[1],sections[2]);
        fflush(stdout);
        if(n!=3)usleep(1900000);
    }
    close(fb);
    return 0;
}
