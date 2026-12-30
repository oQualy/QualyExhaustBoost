#pragma once
#include "drive_presence.hpp"
namespace ReflectionPresence {
// Approximation of early-reflection *energy*, at the verified exhaust
// group gain (not a PCM delay, convolution, EQ or native room send).
// The control signal is not measured acoustic pressure. The model adds
// up to a quarter of its short-term amplitude while driving, with a cap
// on transient boost. Never feeds other instruments or source groups.
struct State {
 uint64_t entity=0, generation=0,last=0;
 float energy=0.f, blend=0.f;
 bool initialized=false;
 void reset() noexcept {*this={};}
 float update(uint64_t id,uint64_t gen,uint64_t now,float dry,int profile,bool valid,DrivePresence::Load load) noexcept {
  if(!id||!valid||profile<=0||!std::isfinite(dry)||dry<=0.f||
    !std::isfinite(load.rpm)||!std::isfinite(load.throttle)){reset();return 0.f;}
  if(!initialized||entity!=id||generation!=gen||now<last||now-last>300){
   *this={id,gen,now,0.f,0.f,true};
  }
  const float dt=float(std::min<uint64_t>(now-last,100));
  last=now;
  const float demand=DrivePresence::smoothstep((load.rpm-.25f)/.25f)*
                     DrivePresence::smoothstep((load.throttle-.08f)/.30f);
  // No residual layer on lift-off, idle, muted or silent wave groups.
  if(demand<=0.f||dry<.001f){energy=0.f;blend=0.f;return 0.f;}
  const float power=std::min(dry,16.f)*std::min(dry,16.f);
  const float tau=power>energy?40.f:95.f;
  energy+=(power-energy)*(1.f-std::exp(-dt/tau));
  blend+=(demand-blend)*(1.f-std::exp(-dt/70.f));
  // Restrict excess gain when direct level drops, and on new attacks.
  const float ratio=std::clamp(std::sqrt(std::max(energy,0.f))/dry,0.f,1.f);
  const float amount=.25f*std::clamp(profile/8.f,0.f,1.f)*std::min(blend,demand)*ratio;
  return 20.f*std::log10(1.f+amount);
 }
};
}
