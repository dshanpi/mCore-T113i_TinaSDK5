// SPDX-License-Identifier: GPL-3.0-only
// Stop at the first certificate request. No identity is used or sent.
#include "bt/bt_trigger.h"
#include "posix/posix.h"
#include <cstdio>
#include <csignal>
#include <unistd.h>
int main(){
    signal(SIGPIPE,SIG_IGN);
    alarm(35);
    auto host=allplay::posix::makeBluetooth();
    std::string err;
    auto paired=host->pairedDevices(&err);
    if(paired.size()!=1){fprintf(stderr,"Requires exactly one paired test device\n");return 2;}
    core::bt::BtTriggerParams p;
    p.serverMode=false;p.deviceAddress=paired[0].address;
    p.iap2.name="T113i-Drive";p.iap2.manufacturer="Dshan";
    p.iap2.model="T113i";p.iap2.serial="T113i-TEST-PLUS";
    p.iap2.btMac=allplay::posix::controllerAddress();p.iap2.timeoutMs=15000;
    auto r=core::bt::runBtTrigger(host.get(),p,[](const std::string& info){
        if(info.find("Target device:")==0)return;
        fprintf(stderr,"%s\n",info.c_str());
    });
    return r.error=="MFi identity required"?3:1;
}
