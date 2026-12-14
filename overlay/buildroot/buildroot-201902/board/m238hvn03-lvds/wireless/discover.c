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
int main(void){
 signal(SIGTERM,quit);signal(SIGINT,quit);umask(0077);
 mkdir(RUN,0700);unlink(RUN "ok");unlink(RUN "state");
 bus=dbus_bus_get(DBUS_BUS_SYSTEM,NULL);
 if(!bus || !agent(1) || !agent(0) ||
    !profile("/org/t113/iap",IAP,"Wireless iAP",11) ||
    !profile("/org/t113/carplay",CP,"Wireless CarPlay",12))return 1;
 if(system("bluetoothctl system-alias T113i-Drive && hciconfig hci0 sspmode 1 && bluetoothctl pairable on && bluetoothctl discoverable-timeout 300 && bluetoothctl discoverable on && hciconfig hci0 class 0x200420")){
    system("bluetoothctl discoverable off; bluetoothctl pairable off");return 1;
 }
 puts("DISCOVERY_READY");fflush(stdout);state("ready");
 DBusMessage *pending=NULL;
 time_t end=time(NULL)+300,deadline=0;
 while(!stop && time(NULL)<end && dbus_connection_read_write(bus,100)){
    DBusMessage *m;
    while((m=dbus_connection_pop_message(bus))){
        if(dbus_message_get_type(m)!=DBUS_MESSAGE_TYPE_METHOD_CALL){dbus_message_unref(m);continue;}
        if(dbus_message_is_method_call(m,"org.bluez.Agent1","RequestConfirmation") && !pending){
            const char *device;dbus_uint32_t pin;
            if(dbus_message_get_args(m,NULL,'o',&device,'u',&pin,0)){
                char code[16];snprintf(code,sizeof code,"%06u",pin);
                pending=m;deadline=time(NULL)+24;unlink(RUN "ok");state(code);continue;
            }
        }
        if(dbus_message_is_method_call(m,"org.bluez.Agent1","Cancel")){
            if(pending){dbus_message_unref(pending);pending=NULL;}
            state("ready");answer(m,1);continue;
        }
        if(dbus_message_is_method_call(m,"org.bluez.Profile1","NewConnection")){
            state("auth-needed");puts("RFCOMM requested, authentication backend required");fflush(stdout);
        }
        answer(m,dbus_message_has_member(m,"Release")||dbus_message_has_member(m,"RequestDisconnection"));
    }
    if(pending && (time(NULL)>=deadline || !access(RUN "ok",F_OK))){
        int ok=time(NULL)<deadline;unlink(RUN "ok");answer(pending,ok);pending=NULL;
        state(ok?"confirmed":"ready");
    }
 }
 if(pending)answer(pending,0);
 system("bluetoothctl discoverable off; bluetoothctl pairable off");
 unlink(RUN "state");unlink(RUN "ok");
 return 0;
}
