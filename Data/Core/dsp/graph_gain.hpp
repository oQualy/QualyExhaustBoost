#pragma once
#include <cstdint>
#include <cmath>
#include <algorithm>
namespace GraphGainControl {
struct Entry {uint64_t entity=0,generation=0,updated=0;float value=0.f;};
inline float combined(float a,float b) noexcept {
 return std::isfinite(a)&&std::isfinite(b)?std::max(a,b):0.f;
}
inline float repair(float native,const Entry& e,uint64_t entity,uint64_t generation,uint64_t now,bool authorized) noexcept {
 if(!authorized||!entity||!generation||e.entity!=entity||e.generation!=generation||
    now<e.updated||now-e.updated>2000||!std::isfinite(native)||native<=0.f||
    !std::isfinite(e.value)||e.value<=native)return native;
 return e.value;
}
}
