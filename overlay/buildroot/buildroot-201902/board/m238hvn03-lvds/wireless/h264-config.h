// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <cstddef>
#include <cstdint>
#include <vector>

// Locate only AVCDecoderConfigurationRecord.level and SPS.level_idc.
// Keep all other bytes (including PPS and optional avcC extensions) significant.
inline bool h264LevelOffsets(const std::vector<uint8_t>& data,
                             std::vector<size_t>& offsets)
{
    offsets.clear();
    if(data.size()<7 || data[0]!=1) return false;
    offsets.push_back(3);
    size_t i=6;
    for(unsigned part=0;part<2;++part){
        if(i>=data.size()) return false;
        unsigned count=part?data[i++]:data[5]&31;
        if(!count) return false;
        while(count--){
            if(i+2>data.size()) return false;
            size_t n=(size_t(data[i])<<8)|data[i+1];i+=2;
            if(n<(part?2u:5u) || n>data.size()-i) return false;
            if((data[i]&31)!=(part?8u:7u) || (data[i]&0x80)) return false;
            if(!part) offsets.push_back(i+3); // NAL, profile, constraints, level
            i+=n;
        }
    }
    return true;
}

inline bool h264CanKeepDecoderForLevelUpdate(const std::vector<uint8_t>& before,
                                            const std::vector<uint8_t>& after,
                                            int oldWidth,int oldHeight,
                                            int width,int height)
{
    if(oldWidth!=width || oldHeight!=height || before.size()!=after.size() || before==after)
        return false;
    std::vector<size_t> oldOffsets,newOffsets;
    if(!h264LevelOffsets(before,oldOffsets) || !h264LevelOffsets(after,newOffsets) || oldOffsets!=newOffsets)
        return false;
    size_t field=0;
    for(size_t i=0;i<before.size();++i){
        if(field<oldOffsets.size() && i==oldOffsets[field]) {++field;continue;}
        if(before[i]!=after[i]) return false;
    }
    return true;
}
