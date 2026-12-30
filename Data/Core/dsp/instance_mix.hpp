#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
namespace InstanceMix {
// Slot 0 is the linear gain parameter. Slots 1 and 2 are independent
// native parameters (crossfade/other control); leave them untouched.
inline bool exhaust_layer(unsigned layer,unsigned slot) noexcept {
 return slot==0&&(layer==1||layer==3||layer==5);
}
// Direct-sound presence compensation (not a room/reverb effect).
// Scale with the selected profile, retaining the native outlet and mix.
inline float presence_factor(float factor,unsigned layer) noexcept {
 const float strength=std::clamp(std::log10(factor)*2.5f,0.f,1.f);
 return std::pow(10.f,(layer==5?2.f:4.f)*strength/20.f);
}
inline float gain(float original,unsigned layer,unsigned slot,bool allowed,float factor) noexcept {
 if(!allowed||!exhaust_layer(layer,slot)||!std::isfinite(original)||original<=0.f||
    !std::isfinite(factor)||factor<=1.f)return original;
 // Native input is converted to binary16; do not create infinity or
 // reduce an already unusually loud native value.
 // Raise authorized exhaust layers only. The limit is a native-control
 // safety bound, not proof of final mixer peak headroom.
 const float activeFactor=factor*presence_factor(factor,layer);
 return std::min(original*activeFactor,std::max(original,4.0f));
}
inline float turbo(float original,float release,float pressure,bool authorized,bool released,float db) noexcept {
 if(!authorized||!released||!std::isfinite(original)||!std::isfinite(release)||
 !std::isfinite(pressure)||release<=0.f||pressure<0.f||original < -300.f||original>24.f||db<=0.f)return original;
 // Throttle release is already verified by the script for this exact
 // entity, and the native positive release signal gates the gain.
 // Residual continuous pressure can coexist with a genuine release;
 // do not reject nearly every valid release based on its ratio.
 return std::min(original+std::clamp(db,0.f,6.f),24.f);
}
}
