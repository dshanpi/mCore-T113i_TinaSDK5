// SPDX-License-Identifier: GPL-3.0-only
#include "../receiver-lifecycle.h"
#include <cassert>
#include <cstdio>

int main()
{
    PairedReceiverIdleExit idle;
    // A trigger still working may need longer than the grace for Wi-Fi handoff.
    assert(!idle.shouldExit(false,false,false,0));
    assert(!idle.shouldExit(false,false,false,120000));
    assert(!idle.shouldExit(true,false,false,120001));
    assert(!idle.shouldExit(true,false,false,125000));
    assert(idle.shouldExit(true,false,false,125001));

    PairedReceiverIdleExit active;
    assert(!active.shouldExit(true,true,false,0));
    assert(!active.shouldExit(true,true,false,3600000));
    assert(!active.shouldExit(true,false,false,3600010));
    assert(!active.shouldExit(true,true,false,3605009)); // resumes before expiry
    assert(!active.shouldExit(true,false,false,3605010));
    assert(!active.shouldExit(true,false,false,3610009));
    assert(active.shouldExit(true,false,false,3610010));

    PairedReceiverIdleExit negotiating;
    assert(!negotiating.shouldExit(true,false,false,0));
    assert(!negotiating.shouldExit(true,false,true,4999));
    assert(!negotiating.shouldExit(true,false,true,30000));
    assert(!negotiating.shouldExit(true,false,false,30001));
    assert(!negotiating.shouldExit(true,false,false,35000));
    assert(negotiating.shouldExit(true,false,false,35001));

    PairedReceiverIdleExit restarted;
    assert(!restarted.shouldExit(true,false,false,0));
    assert(!restarted.shouldExit(false,false,false,4999));
    assert(!restarted.shouldExit(true,false,false,5000));
    assert(!restarted.shouldExit(true,false,false,9999));
    assert(restarted.shouldExit(true,false,false,10000));
    std::puts("PASS: finished idle trigger exits; running trigger, active video and negotiation are preserved; renewed activity restarts grace");
}
