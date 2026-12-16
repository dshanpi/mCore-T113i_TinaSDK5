// SPDX-License-Identifier: GPL-3.0-only
// g++ -std=c++11 -Wall -Wextra -Werror h264-config-test.cpp -o h264-config-test
#include "../h264-config.h"
#include <cassert>
#include <cstdio>
#include <string>

static std::vector<uint8_t> fromHex(const std::string& hex)
{
    assert(hex.size()%2==0);
    std::vector<uint8_t> out;
    for(size_t i=0;i<hex.size();i+=2)
        out.push_back(static_cast<uint8_t>(std::stoul(hex.substr(i,2),nullptr,16)));
    return out;
}
static bool keep(const std::vector<uint8_t>& a,const std::vector<uint8_t>& b)
{
    return h264CanKeepDecoderForLevelUpdate(a,b,1024,768,1024,768);
}
int main()
{
    // The two actual, alternating configurations from the R2 iPhone session.
    const auto a=fromHex("0164001fffe100142764001fac1314501001869b808683036822119601000428ee3cb002000000");
    const auto b=fromHex("01640020ffe1001427640020ac1314501001869b808683036822119601000428ee3cb002000000");
    assert(keep(a,b) && keep(b,a));
    assert(!keep(a,a));
    assert(!h264CanKeepDecoderForLevelUpdate(a,b,1024,768,1920,1080));
    assert(!h264CanKeepDecoderForLevelUpdate(a,b,1024,768,1024,720));
    assert(!keep({},b));
    // Profile, constraints, NAL identity, SPS body, PPS, length size and
    // extension changes must all take the normal decoder-reset path.
    for(size_t index: {size_t(1),size_t(2),size_t(4),size_t(8),size_t(9),size_t(10),
                      size_t(12),size_t(32),b.size()-1}) {
        auto changed=b; changed[index]^=1;
        assert(!keep(a,changed));
    }
    auto invalid=b;invalid[5]=0xe0;assert(!keep(a,invalid));
    invalid=b;invalid[6]=0xff;assert(!keep(a,invalid));
    invalid=b;invalid[8]=0x28;assert(!keep(a,invalid));
    invalid=b;invalid[28]=0;assert(!keep(a,invalid));
    invalid=b;invalid.resize(10);assert(!keep(a,invalid));
    // If both malformed inputs differ only at the nominal level offsets,
    // comparison must still refuse to preserve an existing decoder.
    auto badA=a,badB=b;badA[7]=4;badB[7]=4;assert(!keep(badA,badB));
    std::puts("PASS: real bidirectional level updates; dimensions, parameter changes and malformed records reset");
}
