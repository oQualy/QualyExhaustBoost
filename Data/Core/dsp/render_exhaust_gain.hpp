#pragma once
#include <cmath>
#include <algorithm>

// Post-normalization voice gain. This is gain staging, not a PCM limiter:
// keep quiet voices' original gain request and smoothly reduce boost as
// the native rendered signal approaches its high-level knee.
namespace RenderExhaustGain {
inline float apply(float native,float requested,bool authorized,bool enabled) noexcept {
 if(!authorized||!enabled||!std::isfinite(native)||!std::isfinite(requested)||
    native<=-99.f||std::abs(native)>1000.f||requested<=0.f)return native;
 constexpr float knee=3.f, ceiling=8.f;
 const float target=native+std::min(requested,13.5f);
 if(target<=knee)return target;
 if(native>=ceiling)return native;
 const float above=target-knee;
 const float shaped=knee+(ceiling-knee)*above/(above+ceiling-knee);
 return std::max(native,std::min(target,shaped));
}
}
