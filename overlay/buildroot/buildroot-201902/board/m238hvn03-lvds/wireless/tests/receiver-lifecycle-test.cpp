// SPDX-License-Identifier: GPL-3.0-only
#include "../receiver-lifecycle.h"
#include <cassert>
#include <cstdio>

int main()
{
    ReceiverSessionIdleExit idle;
    // A trigger still working may need longer than the grace for Wi-Fi handoff.
    assert(!idle.shouldExit(false,false,false,0));
    assert(!idle.shouldExit(false,false,false,120000));
    assert(!idle.shouldExit(true,false,false,120001));
    assert(!idle.shouldExit(true,false,false,125000));
    assert(idle.shouldExit(true,false,false,125001));

    ReceiverSessionIdleExit active;
    assert(!active.shouldExit(true,true,false,0));
    assert(!active.shouldExit(true,true,false,3600000));
    assert(!active.shouldExit(true,false,false,3600010));
    assert(!active.shouldExit(true,true,false,3605009)); // resumes before expiry
    assert(!active.shouldExit(true,false,false,3605010));
    assert(!active.shouldExit(true,false,false,3610009));
    assert(active.shouldExit(true,false,false,3610010));

    ReceiverSessionIdleExit negotiating;
    assert(!negotiating.shouldExit(true,false,false,0));
    assert(!negotiating.shouldExit(true,false,true,4999));
    assert(!negotiating.shouldExit(true,false,true,30000));
    assert(!negotiating.shouldExit(true,false,false,30001));
    assert(!negotiating.shouldExit(true,false,false,35000));
    assert(negotiating.shouldExit(true,false,false,35001));

    ReceiverSessionIdleExit restarted;
    assert(!restarted.shouldExit(true,false,false,0));
    assert(!restarted.shouldExit(false,false,false,4999));
    assert(!restarted.shouldExit(true,false,false,5000));
    assert(!restarted.shouldExit(true,false,false,9999));
    assert(restarted.shouldExit(true,false,false,10000));
    // Regression: RTSP has ended but the successful iAP2 trigger is still
    // keeping RFCOMM alive. Both --paired and --incoming-fd use this policy.
    ReceiverSessionIdleExit persistent;
    assert(!persistent.shouldExit(false,true,false,1000));
    assert(!persistent.shouldExit(false,false,false,2000));
    assert(!persistent.shouldExit(false,false,false,6999));
    assert(persistent.shouldExit(false,false,false,7000));

    // A new handshake during grace wins even though the old trigger is alive.
    ReceiverSessionIdleExit reconnecting;
    assert(!reconnecting.shouldExit(false,true,false,0));
    assert(!reconnecting.shouldExit(false,false,false,100));
    assert(!reconnecting.shouldExit(false,false,true,5099));
    assert(!reconnecting.shouldExit(false,false,true,30000));
    assert(!reconnecting.shouldExit(false,true,false,30001));
    assert(!reconnecting.shouldExit(false,true,false,3600000));
    assert(!reconnecting.shouldExit(false,false,false,3600001));
    assert(!reconnecting.shouldExit(false,false,false,3605000));
    assert(reconnecting.shouldExit(false,false,false,3605001));

    // Incoming trigger EOF must not immediately break an active Wi-Fi session.
    ReceiverSessionIdleExit incoming;
    assert(!incoming.shouldExit(false,true,false,0));
    assert(!incoming.shouldExit(true,true,false,100));
    assert(!incoming.shouldExit(true,true,false,120000));
    assert(!incoming.shouldExit(true,false,true,120001));
    assert(!incoming.shouldExit(true,false,true,150000));
    assert(!incoming.shouldExit(true,false,false,150001));
    assert(!incoming.shouldExit(true,false,false,155000));
    assert(incoming.shouldExit(true,false,false,155001));

    std::puts("PASS: initial handoff protected; paired/incoming persistent triggers cannot block post-session cleanup; active/negotiating sessions reset idle grace; incoming EOF does not kill active video");
}
