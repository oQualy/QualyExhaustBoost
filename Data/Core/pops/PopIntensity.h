#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
// Intensity is a native event parameter, not decibels. The caller keeps the
// trigger RNG separate and uses this only after it has decided to fire.
inline float pop_intensity(float base,bool vary,int minPct,int maxPct,uint32_t roll) noexcept {
 if(!std::isfinite(base))base=1.f;
 base=std::clamp(base,0.f,5.f);
 if(!vary)return base;
 minPct=std::clamp(minPct,0,200);maxPct=std::clamp(maxPct,0,200);
 if(minPct>maxPct)std::swap(minPct,maxPct);
 const float fraction=float(roll%10001u)/10000.f;
 return std::clamp(base*(minPct+(maxPct-minPct)*fraction)/100.f,0.f,5.f);
}

// Lift quieter variations by up to 10%, never exceed the existing peak.
// Native intensity is not a dB control. The stock Coquette override remains off.
inline float pop_punch(float value,float base,int a,int b) noexcept {
 float cap=std::clamp(base*std::clamp(std::max(a,b),0,200)/100.f,0.f,5.f);
 return std::min(value*1.10f,cap);
}
