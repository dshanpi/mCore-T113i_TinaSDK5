// SPDX-License-Identifier: GPL-3.0-only
// BlueZ 5 discovery and SSP numeric comparison. No MFi credentials or auto-accept.
#include <dbus/dbus.h>
#include <stdio.h>
#include <signal.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <sys/stat.h>
#include <stdlib.h>
#include <fcntl.h>
#include <sys/wait.h>
#define AGENT "org.bluez.AgentManager1"
#define PROF "org.bluez.ProfileManager1"
#define CP "ec884348-cd41-40a2-9727-575d50bf1fd3"
#define IAP "00000000-deca-fade-deca-deafdecacaff"
#define RUN "/run/t113-pair/"
static DBusConnection *bus;
static volatile sig_atomic_t stop;
static void quit(int sig){(void)sig;stop=1;}
static int invoke(DBusMessage *msg){
 DBusError e=DBUS_ERROR_INIT;
 DBusMessage *r=dbus_connection_send_with_reply_and_block(bus,msg,4000,&e);
 dbus_message_unref(msg);
 if(!r){fprintf(stderr,"%s\n",e.message);dbus_error_free(&e);return 0;}
 dbus_message_unref(r);return 1;
}
static void prop(DBusMessageIter *a,const char *key,const char *type,const void *v){
 DBusMessageIter entry,var;
 dbus_message_iter_open_container(a,'e',NULL,&entry);
 dbus_message_iter_append_basic(&entry,'s',&key);
 dbus_message_iter_open_container(&entry,'v',type,&var);
 dbus_message_iter_append_basic(&var,*type,v);
 dbus_message_iter_close_container(&entry,&var);
 dbus_message_iter_close_container(a,&entry);
}
static int profile(const char *path,const char *uuid,const char *title,unsigned short ch){
 DBusMessage *m=dbus_message_new_method_call("org.bluez","/org/bluez",PROF,"RegisterProfile");
 DBusMessageIter i,a;
 dbus_message_iter_init_append(m,&i);
 dbus_message_iter_append_basic(&i,'o',&path);
 dbus_message_iter_append_basic(&i,'s',&uuid);
 dbus_message_iter_open_container(&i,'a',"{sv}",&a);
 const char *role="server";
 dbus_bool_t yes=1;
 prop(&a,"Name","s",&title);prop(&a,"Role","s",&role);
 prop(&a,"RequireAuthentication","b",&yes);
 prop(&a,"Channel","q",&ch);
 dbus_message_iter_close_container(&i,&a);
 return invoke(m);
}
static int agent(int reg){
 const char *path="/org/t113/agent",*cap="DisplayYesNo";
 DBusMessage *m=dbus_message_new_method_call("org.bluez","/org/bluez",AGENT,reg?"RegisterAgent":"RequestDefaultAgent");
 dbus_message_append_args(m,'o',&path,0);
 if(reg)dbus_message_append_args(m,'s',&cap,0);
 return invoke(m);
}
static void answer(DBusMessage *m,int ok){
 DBusMessage *r=ok?dbus_message_new_method_return(m):dbus_message_new_error(m,"org.bluez.Error.Rejected","No user confirmation or receiver unavailable");
 if(r){dbus_connection_send(bus,r,NULL);dbus_message_unref(r);}
 dbus_message_unref(m);
}
static void state(const char *s){
 FILE *f=fopen(RUN "next","w");
 if(f){fprintf(f,"%s\n",s);fclose(f);rename(RUN "next",RUN "state");}
}
static time_t elapsed_seconds(void){
 struct timespec now;
 return clock_gettime(CLOCK_MONOTONIC,&now)==0?now.tv_sec:time(NULL);
}
static int open_discovery(void){
 /* Toggle visibility only: profiles, paired connections and media stay alive.
  * Switching off/on also resets BlueZ's own discoverable timeout. */
 if(system("bluetoothctl discoverable off && bluetoothctl pairable on && bluetoothctl discoverable-timeout 300 && bluetoothctl discoverable on")){
    system("bluetoothctl discoverable off; bluetoothctl pairable off");
    state("discovery-failed");return 0;
 }
 puts("DISCOVERY_READY");fflush(stdout);state("ready");return 1;
}
static int take_reopen(void){
 struct stat s;
 if(lstat(RUN "reopen",&s))return 0;
 /* The private directory and an owner-only regular file form a local request,
  * never a substitute for the numeric-comparison confirmation marker. */
 int valid=S_ISREG(s.st_mode) && s.st_uid==geteuid() && (s.st_mode&0777)==0600;
 unlink(RUN "reopen");
 return valid;
}
static void trust_confirmed_device(DBusMessage *request){
 const char *device;dbus_uint32_t pin;
 if(!dbus_message_get_args(request,NULL,'o',&device,'u',&pin,0))return;
 DBusMessage *m=dbus_message_new_method_call("org.bluez",device,"org.freedesktop.DBus.Properties","Set");
 const char *iface="org.bluez.Device1",*property="Trusted";
 DBusMessageIter i,v;dbus_bool_t yes=1;
 dbus_message_iter_init_append(m,&i);
 dbus_message_iter_append_basic(&i,'s',&iface);
 dbus_message_iter_append_basic(&i,'s',&property);
 dbus_message_iter_open_container(&i,'v',"b",&v);
 dbus_message_iter_append_basic(&v,'b',&yes);
 dbus_message_iter_close_container(&i,&v);
 invoke(m);
}
static int accept_connection(DBusMessage *m){
 DBusMessageIter i;
 int fd=-1;
 if(!dbus_message_iter_init(m,&i) || dbus_message_iter_get_arg_type(&i)!=DBUS_TYPE_OBJECT_PATH ||
    !dbus_message_iter_next(&i) || dbus_message_iter_get_arg_type(&i)!=DBUS_TYPE_UNIX_FD)return 0;
 dbus_message_iter_get_basic(&i,&fd);
 if(fd<0)return 0;
 if(access("/usr/bin/t113-wireless",X_OK) || access("/run/t113-wireless/ap.conf",R_OK)){
    close(fd);puts("INCOMING_RECEIVER_UNAVAILABLE");fflush(stdout);return 0;
 }
 FILE *pf=fopen("/run/t113-wireless/receiver.pid","r");
 int old=0;
 if(pf){fscanf(pf,"%d",&old);fclose(pf);}
 if(old>1 && !kill(old,0)){
    char path[80],comm[40]={0};snprintf(path,sizeof path,"/proc/%d/comm",old);
    pf=fopen(path,"r");if(pf){fgets(comm,sizeof comm,pf);fclose(pf);}
    if(!strcmp(comm,"t113-wireless\n")){close(fd);puts("INCOMING_RECEIVER_BUSY");fflush(stdout);return 0;}
 }
 pid_t child=fork();
 if(child==0){
    if(dup2(fd,3)<0)_exit(126);
    if(fd!=3)close(fd);
    fcntl(3,F_SETFD,0);
    int log=open("/run/t113-wireless/receiver.log",O_WRONLY|O_CREAT|O_TRUNC,0600);
    int input=open("/dev/null",O_RDONLY);
    if(log<0 || input<0)_exit(126);
    dup2(input,0);dup2(log,1);dup2(log,2);
    if(input>3)close(input);
    if(log>3)close(log);
    execl("/usr/bin/t113-wireless","t113-wireless","--incoming-fd","3",NULL);
    _exit(127);
 }
 close(fd);
 if(child<0)return 0;
 pf=fopen("/run/t113-wireless/receiver.pid","w");
 if(pf){fprintf(pf,"%ld\n",(long)child);fclose(pf);}
 puts("INCOMING_RECEIVER_STARTED");fflush(stdout);return 1;
}
int main(void){
 signal(SIGTERM,quit);signal(SIGINT,quit);umask(0077);
 mkdir(RUN,0700);unlink(RUN "ok");unlink(RUN "state");unlink(RUN "reopen");
 bus=dbus_bus_get(DBUS_BUS_SYSTEM,NULL);
 if(!bus || !agent(1) || !agent(0) ||
    !profile("/org/t113/iap",IAP,"Wireless iAP",11) ||
    !profile("/org/t113/carplay",CP,"Wireless CarPlay",12))return 1;
 if(system("bluetoothctl system-alias T113i-Drive && hciconfig hci0 sspmode 1 && hciconfig hci0 class 0x200420") || !open_discovery()){
    system("bluetoothctl discoverable off; bluetoothctl pairable off");return 1;
 }
 DBusMessage *pending=NULL;
 time_t end=elapsed_seconds()+300,deadline=0;
 int discoverable=1;
 while(!stop && dbus_connection_read_write(bus,100)){
    while(waitpid(-1,NULL,WNOHANG)>0){}
    DBusMessage *m;
    while((m=dbus_connection_pop_message(bus))){
        if(dbus_message_get_type(m)!=DBUS_MESSAGE_TYPE_METHOD_CALL){dbus_message_unref(m);continue;}
        if(dbus_message_is_method_call(m,"org.bluez.Agent1","RequestConfirmation") && !pending){
            const char *device;dbus_uint32_t pin;
            if(dbus_message_get_args(m,NULL,'o',&device,'u',&pin,0)){
                char code[16];snprintf(code,sizeof code,"%06u",pin);
                pending=m;deadline=elapsed_seconds()+120;unlink(RUN "ok");state(code);continue;
            }
        }
        if(dbus_message_is_method_call(m,"org.bluez.Agent1","Cancel")){
            if(pending){dbus_message_unref(pending);pending=NULL;}
            state(discoverable?"ready":"paired-only");answer(m,1);continue;
        }
        if(dbus_message_is_method_call(m,"org.bluez.Profile1","NewConnection")){
            int ok=accept_connection(m);
            if(ok)state("connected");
            answer(m,ok);continue;
        }
        answer(m,dbus_message_has_member(m,"Release")||dbus_message_has_member(m,"RequestDisconnection"));
    }
    if(pending && (elapsed_seconds()>=deadline || !access(RUN "ok",F_OK))){
        int ok=elapsed_seconds()<deadline;unlink(RUN "ok");
        if(ok)trust_confirmed_device(pending);
        answer(pending,ok);pending=NULL;
        state(ok?"confirmed":discoverable?"ready":"paired-only");
    }
    /* Process queued numeric-comparison requests first. A pending request's
     * timeout/answer completes before the explicit reopen marker is consumed. */
    if(!pending && take_reopen()){
        discoverable=open_discovery();
        if(discoverable)end=elapsed_seconds()+300;
    }
    if(discoverable && elapsed_seconds()>=end && !pending){
        system("bluetoothctl discoverable off; bluetoothctl pairable off");
        discoverable=0;
        if(!access(RUN "state",F_OK))state("paired-only");
    }
 }
 if(pending)answer(pending,0);
 system("bluetoothctl discoverable off; bluetoothctl pairable off");
 unlink(RUN "state");unlink(RUN "ok");unlink(RUN "reopen");
 return 0;
}
