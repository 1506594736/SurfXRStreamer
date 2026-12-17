#pragma once
#include "surfxr/surfxr_unified.hpp"
#include <algorithm>
#include <chrono>

namespace surfxr::transport::unified {
// Only generation zero on the video lane, before the first Begin. The normal
// media cipher owns the sequence, including for lost or late probe packets.
struct StartupProbe {
    static constexpr unsigned packets=256, payload=1152;
    unsigned count=0;
    using Time=std::chrono::steady_clock::time_point;
    Time start{},last{};
    void observe(Time now){
        if(count>=packets)return;
        if(!count)start=now;
        last=now;++count;
    }
    unsigned mbps()const{
        const auto us=std::chrono::duration_cast<std::chrono::microseconds>(last-start).count();
        if(count<16||us<1000)return 0;
        return std::clamp<unsigned>(static_cast<unsigned>((count-1)*payload*8/us),1,250);
    }
    static unsigned budget(unsigned rate){return rate?std::max(5u,rate*3/4):0;}
};
}
