#ifndef DS_PRIVATE_GROUP
#define DS_PRIVATE_GROUP
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#include <openssl/hmac.h>
#include <openssl/crypto.h>
#include <net/if.h>

static uint8_t seed[32], peer_mac[6];
static char peer_name[18];
static int tx;
static void require(int ok, const char *reason)
{
    if (!ok) { fprintf(stderr, "direct: %s\n",reason); exit(2); }
}
static void pair_read(void)
{
    struct stat st;
    char text[135]={0}, role[3]={0}, key[65]={0}, own[18]={0};
    int fd=open("/etc/dskvm-raw-lab/link.json",O_RDONLY|O_NONBLOCK|O_NOFOLLOW|O_CLOEXEC);
    require(fd>=0 && !fstat(fd,&st) && !st.st_uid && S_ISREG(st.st_mode) &&
            st.st_nlink==1 && (st.st_mode&07777)==0600 && st.st_size==134 &&
            read(fd,text,134)==134,"private pair file required");
    close(fd);
    int n=0;
    require(sscanf(text,"{\"interface\":\"wlan0\",\"mode\":\"%2[tr]x\",\"peer\":\"%17[0-9a-f:]\",\"psk\":\"%64[0-9a-f]\"}%n",
        role,peer_name,key,&n)==3 && n==133 && text[n]=='\n',"profile format");
    tx = role[0]=='t';
    FILE *f=fopen("/sys/class/net/wlan0/address","r");
    require(f && fscanf(f,"%17s",own)==1 && strcmp(own,peer_name),"peer address");
    fclose(f);
    for (int i=0;i<6;i++) {
        require((i==5 || peer_name[3*i+2]==':') && sscanf(peer_name+3*i,"%2hhx",peer_mac+i)==1,"peer");
    }
    require(!(peer_mac[0]&1) && memcmp(peer_mac,"\0\0\0\0\0\0",6),"unicast peer");
    for (int i=0;i<32;i++) require(sscanf(key+2*i,"%2hhx",seed+i)==1,"pair material");
    OPENSSL_cleanse(text,sizeof text);
    OPENSSL_cleanse(key,sizeof key);
}
static void derive_label(const char *label, uint8_t out[32])
{
    unsigned n=0;
    require(HMAC(EVP_sha256(),seed,sizeof seed,(const unsigned char*)label,strlen(label),out,&n)!=NULL && n==32,"key derivation");
}
static void pair_conf(void)
{
    char base[96];
    uint8_t id[32], password[32];
    derive_label("DsKVM private group id v1",id);
    derive_label("DsKVM private group WPA2 v1",password);
    struct stat st;
    require(!stat(".",&st) && !st.st_uid && (st.st_mode&07777)==0700 && getcwd(base,sizeof base) &&
            strspn(base,"/ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789._-")==strlen(base),"private directory");
    int fd=open("wpa.conf",O_WRONLY|O_NOFOLLOW|O_CREAT|O_EXCL|O_CLOEXEC,0600);
    FILE *f=fd>=0?fdopen(fd,"w"):NULL;
    require(f!=NULL,"configuration exists");
    fprintf(f,"ctrl_interface=%s/ctrl\nupdate_config=0\ndevice_name=DsKVM-%s\ndevice_type=1-0050F204-1\n"
      "p2p_no_group_iface=1\np2p_oper_reg_class=124\np2p_oper_channel=161\nfreq_list=5805\n"
      "network={\n ssid=\"DIRECT-DK-DsKVM-%02x%02x%02x%02x\"\n"
      " key_mgmt=WPA-PSK\n proto=RSN\n pairwise=CCMP\n group=CCMP\n psk=\"",
      base,tx?"TX":"RX",id[0],id[1],id[2],id[3]);
    for(unsigned i=0;i<24;i++) fprintf(f,"%02x",password[i]);
    fputs("\"\n frequency=5805\n",f);
    if (tx) fprintf(f," mode=0\n disabled=0\n scan_ssid=1\n scan_freq=5805\n bssid=%s\n",peer_name);
    else fputs(" mode=3\n disabled=2\n",f);
    fputs("}\n",f);
    require(!ferror(f) && !fclose(f),"config write");
    OPENSSL_cleanse(password,sizeof password);
    OPENSSL_cleanse(seed,sizeof seed);
}
#endif
