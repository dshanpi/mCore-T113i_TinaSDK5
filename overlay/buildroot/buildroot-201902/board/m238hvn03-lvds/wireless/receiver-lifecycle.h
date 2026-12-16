// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <cstdint>

// Paired and incoming triggers keep RFCOMM alive throughout a Wi-Fi session.
// After an established session ends, do not wait for that persistent trigger
// to finish before starting idle grace. Before the first session, preserve the
// in-flight handoff until its trigger finishes. Activity/negotiation resets grace.
class ReceiverSessionIdleExit {
    bool waiting=false;
    bool established=false;
    uint64_t idleSince=0;
public:
    static constexpr uint64_t graceMs=5000;
    bool shouldExit(bool triggerDone,bool active,bool connecting,uint64_t nowMs) {
        established=established || active;
        if(active || connecting || (!established && !triggerDone)) {waiting=false;return false;}
        if(!waiting) {waiting=true;idleSince=nowMs;return false;}
        return nowMs>=idleSince && nowMs-idleSince>=graceMs;
    }
};
