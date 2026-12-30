#pragma once
#include "render_exhaust_gain.hpp"
#include <cmath>
#include <cstdint>
#include <algorithm>
namespace IndependentGranular {
constexpr uint16_t noSlot=0xffff;
inline bool slots_distinct(uint16_t a,uint16_t b) noexcept {
 return a==noSlot||b==noSlot||a!=b;
}
inline bool eligible(bool authorized,bool enabled,bool exactChild,bool distinct,
                     unsigned layer,unsigned slot) noexcept {
 return authorized&&enabled&&exactChild&&distinct&&slot==0&&
        (layer==1||layer==3||layer==5);
}
// The three exact exhaust-layer faders are linear. Cap the added dB to
// the RC29 neutral-render gain so a crossfade does not acquire a much
// larger boost when the dedicated and combined paths exchange energy.
inline float apply(float native,float requested) noexcept {
 if(!std::isfinite(native)||native<=0.f||native>=65504.f||
    !std::isfinite(requested)||requested<=0.f)return native;
 const float db=20.f*std::log10(native);
 const float extra=std::min(RenderExhaustGain::apply(0.f,requested,true,true),
                            RenderExhaustGain::apply(db,requested,true,true)-db);
 if(extra<=0.f||!std::isfinite(extra))return native;
 return std::min(65504.f,native*std::pow(10.f,extra/20.f));
}
}
