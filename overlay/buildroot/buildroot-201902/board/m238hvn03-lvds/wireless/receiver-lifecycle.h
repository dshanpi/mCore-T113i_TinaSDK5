// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <cstdint>

// BtTask completion alone does not imply that its Wi-Fi session has ended.
// Allow the handoff a short idle grace; active/negotiating sessions cancel it.
class PairedReceiverIdleExit {
    bool waiting=false;
    uint64_t idleSince=0;
public:
    static constexpr uint64_t graceMs=5000;
    bool shouldExit(bool triggerDone,bool active,bool connecting,uint64_t nowMs) {
        if(!triggerDone || active || connecting) {waiting=false;return false;}
        if(!waiting) {waiting=true;idleSince=nowMs;return false;}
        return nowMs>=idleSince && nowMs-idleSince>=graceMs;
    }
};
