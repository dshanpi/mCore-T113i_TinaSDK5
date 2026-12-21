// D320 idle screen, directly on the 32-bit framebuffer. Video occupies a separate layer.
#include <ft2build.h>
#include FT_FREETYPE_H
#include <linux/fb.h>
#include <sys/ioctl.h>
#include <unistd.h>
#include <fcntl.h>
#include <cstdio>
#include <cstring>
#include <cstdint>
#include <cmath>
#include <algorithm>
static uint32_t rgb[768][1024];
static FT_Library lib;
static FT_Face face;
static const int paper=0xf1f6f9, mint=0x59e4be, grey=0x95aabb;
static void box(int x,int y,int w,int h,int color){
    for(int i=y;i<y+h;i++)std::fill_n(&rgb[i][x],w,0xff000000u|color);
}
static void text(int x,int y,int px,int color,const char *s,int track=0){
    FT_Set_Pixel_Sizes(face,0,px);
    for(;*s;++s){
        if(FT_Load_Char(face,*s,FT_LOAD_RENDER))continue;
        auto g=face->glyph;
        auto &b=g->bitmap;
        for(unsigned j=0;j<b.rows;j++)for(unsigned i=0;i<b.width;i++){
            int xx=x+g->bitmap_left+i,yy=y-g->bitmap_top+j;
            if(unsigned(xx)>=1024 || unsigned(yy)>=768)continue;
            auto &p=rgb[yy][xx];
            unsigned a=b.buffer[j*b.pitch+i];
            uint32_t v=0xff000000;
            for(int k=0;k<=16;k+=8)v|=((((p>>k)&255)*(255-a)+((color>>k)&255)*a)/255)<<k;
            p=v;
        }
        x+=(g->advance.x>>6)+track;
    }
}
int main(int argc,char **argv){
    const char *state=argc>1?argv[1]:"idle";
    bool idle=!strcmp(state,"idle"),error=!strcmp(state,"error"),test=!strcmp(state,"verify");
    bool confirm=!strcmp(state,"pair-code");
    char code[10]={};
    if(confirm){
        if(!fgets(code,sizeof(code),stdin) || strspn(code,"0123456789")!=7 ||
           code[7]!='\n' || code[8]!=0)return 2;
        code[7]=0;
    }
    if(strcmp(state,"black")){
        if(FT_Init_FreeType(&lib)||FT_New_Face(lib,"/usr/share/fonts/dejavu/DejaVuSans-Bold.ttf",0,&face))return 1;
        box(0,0,1024,768,0x0c1722);
        box(56,113,912,2,0x263a4a);box(56,649,912,2,0x263a4a);
        for(int i=0;i<4;i++)box(57+i*11,80-7*i,7,9+7*i,mint);
        text(116,89,30,paper,"DsKVM");
        text(827,84,16,grey,"RX   /   D320",2);
        int accent=(error||confirm)?0xffb255:mint;
        if(confirm){
            text(56,226,18,mint,"FIRST PAIRING   /   5 GHz",3);
            text(53,348,96,paper,code,6);
            text(57,423,25,accent,"Confirm on the provisioning host");
            text(57,469,20,grey,"Use a fresh code and keep both profiles private.");
        }else{
        text(56,238,18,accent,"WIRELESS RECEIVER",3);
        text(53,336,57,paper,error?"Link unavailable":idle?"Ready to pair":test?"Verifying stream":"Waiting for A133",-1);
        text(57,398,21,grey,error?"Check the serial console and radio diagnostics.":idle?"Run kvm-display pair on the receiver.":test?"Video and audio counters are available on UART0.":"Run kvm-display run to start the private group.");
        }
        for(int y=180;y<543;y++)for(int x=700;x<968;x++){
            double radius=hypot(x-822,y-408);
            if(radius<12 || (y<408-abs(x-822) && radius<162 && fmod(radius,46)<9))
                rgb[y][x]=0xff000000u|(radius<60?accent:0x345364);
        }
        text(57,698,16,grey,"T113i    /    AIC8800D80    /    NO IP",1);
        text(842,698,16,grey,"RX   R2",2);
    }
    if(argc>2 && !strcmp(argv[2],"--ppm")){
        printf("P6\n1024 768\n255\n");
        for(auto &row:rgb)for(auto p:row){putchar(p>>16);putchar(p>>8);putchar(p);}
        return 0;
    }
    int fd=open("/dev/fb0",O_RDWR);
    fb_var_screeninfo v{};fb_fix_screeninfo f{};
    if(fd<0 || ioctl(fd,FBIOGET_VSCREENINFO,&v)||ioctl(fd,FBIOGET_FSCREENINFO,&f)
       ||v.xres!=1024||v.yres!=768||v.bits_per_pixel!=32||f.line_length<4096)return 1;
    for(int y=0;y<768;y++){
        for(auto &p:rgb[y]){
            p|=0xff000000u;
            if(v.red.offset==0)p=(p&0xff00ff00)|((p&255)<<16)|((p>>16)&255);
        }
        if(pwrite(fd,rgb[y],4096,(v.yoffset+y)*f.line_length+4*v.xoffset)!=4096)return 1;
    }
    close(fd);
    return 0;
}
