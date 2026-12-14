// SPDX-License-Identifier: GPL-3.0-only
// Local isolated AP test. Synthetic bytes only. Exits automatically in 10 min.
#define _GNU_SOURCE
#include <arpa/inet.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>
#define SIZE (8*1024*1024)
static const char page[]=
"<!doctype html><meta charset=utf-8><meta name=viewport content='width=device-width,initial-scale=1'>"
"<title>T113i Wi-Fi</title><style>body{background:#112031;color:#edfffa;font:19px system-ui;margin:9vw}h1{color:#77e1c8}pre{white-space:pre-wrap;line-height:1.7}</style>"
"<h1>T113i / Wi-Fi</h1><p>本地链路测试 · 每个方向 8 MiB<br>仅传输测试数据，请保持页面在前台。</p><pre id=r></pre>"
"<script>const r=document.querySelector('#r');async function test(){let n=8388608,a=new Uint8Array(n);"
"for(let i=0;i<n;++i)a[i]=i*37+17;r.textContent='正在上传…';let t=performance.now();"
"const up=await fetch('/up',{method:'POST',body:a});if(await up.text()!=='ok')throw '上传校验失败';"
"let u=(n*.008/(performance.now()-t)).toFixed(2);r.textContent='上传 '+u+' Mbps\\n正在下载…';"
"t=performance.now();let b=new Uint8Array(await (await fetch('/down')).arrayBuffer());let d=(n*.008/(performance.now()-t)).toFixed(2);"
"if(b.length!=n)throw '长度不符';for(let i=0;i<n;++i)if(b[i]!=a[i])throw '下载校验失败';"
"r.textContent='上传 '+u+' Mbps\\n下载 '+d+' Mbps\\n双向逐字节校验通过';await fetch('/result/'+u+'/'+d)}test().catch(e=>r.textContent='测试未完成，请刷新重试。'+e)</script>";
static int sendall(int c,const void *ptr,size_t n){
 const char *p=ptr;
 while(n){ssize_t k=send(c,p,n,0);if(k<=0)return -1;p+=k;n-=k;}
 return 0;
}
static void reply(int c,const char *p,size_t n,const char *type){
 char h[256];int len=snprintf(h,sizeof h,"HTTP/1.1 200 OK\r\nConnection: close\r\nCache-Control: no-store\r\nContent-Type: %s\r\nContent-Length: %zu\r\n\r\n",type,n);
 if(!sendall(c,h,len))sendall(c,p,n);
}
static char data[SIZE];
static void test(int c){
 struct timeval timeout={8,0};
 setsockopt(c,SOL_SOCKET,SO_RCVTIMEO,&timeout,sizeof timeout);
 setsockopt(c,SOL_SOCKET,SO_SNDTIMEO,&timeout,sizeof timeout);
 char buf[16384];size_t n=0;char *p=NULL;
 while(!p && n<sizeof buf-1){
    ssize_t k=recv(c,buf+n,sizeof buf-1-n,0);if(k<=0)return;
    n+=k;buf[n]=0;p=strstr(buf,"\r\n\r\n");
 }
 if(!p)return;
 puts("HTTP request");p+=4;
 if(!strncmp(buf,"GET / ",6) || !strncmp(buf,"GET /?",6))reply(c,page,sizeof page-1,"text/html;charset=utf-8");
 else if(!strncmp(buf,"GET /down ",10))reply(c,data,SIZE,"application/octet-stream");
 else if(!strncmp(buf,"POST /up ",9)){
    char *cl=strcasestr(buf,"\r\nContent-Length:");
    if(!cl || cl>=p || strtoul(cl+17,NULL,10)!=SIZE)return;
    size_t off=n-(p-buf);
    if(memcmp(data,p,off))return;
    while(off<SIZE){
        size_t m=SIZE-off;
        ssize_t k=recv(c,buf,m>sizeof buf?sizeof buf:m,0);
        if(k<=0 || memcmp(data+off,buf,k))return;
        off+=k;
    }
    puts("upload verified: 8388608 bytes");reply(c,"ok",2,"text/plain");
 }else{
    double up=0,down=0;
    if(sscanf(buf,"GET /result/%12lf/%12lf",&up,&down)==2)
        printf("browser report: upload %.2f Mbps download %.2f Mbps; both verified\n",up,down);
    reply(c,"",0,"text/plain");
 }
}
int main(void){
 signal(SIGPIPE,SIG_IGN);alarm(600);setbuf(stdout,NULL);
 for(unsigned i=0;i<SIZE;++i)data[i]=(char)(37*i+17);
 int s=socket(AF_INET,SOCK_STREAM,0),one=1;
 struct sockaddr_in a={.sin_family=AF_INET,.sin_port=htons(80),.sin_addr.s_addr=inet_addr("192.168.53.1")};
 setsockopt(s,SOL_SOCKET,SO_REUSEADDR,&one,sizeof one);
 if(bind(s,(void*)&a,sizeof a)||listen(s,4)){perror("listen");return 1;}
 puts("ready");
 for(;;){int c=accept(s,NULL,NULL);if(c<0)return 1;test(c);close(c);}
}
