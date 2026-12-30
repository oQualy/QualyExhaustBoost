#pragma once
#include "drive_presence.hpp"
#include "reflection_presence.hpp"
#include "live_wave_gain.hpp"
namespace ExhaustReadGain {
// The original publication maps remain native. Consume one isolated exhaust
// scalar per ECS at the native vehicle component, regardless of map status.
struct Result {float gain=0,correction=0,reflection=0,blip=0,headroom=0;};
struct State {
 DrivePresence::State drive;
 ReflectionPresence::State reflection;
 Result update(uint64_t entity,uint64_t now,uint32_t key,float native,int profile,
               bool authorized,bool enabled,bool valid,DrivePresence::Load load,bool coquette=false) noexcept {
  Result out{native};
  if(!entity||key!=0xd166e54a||!authorized||!enabled||profile<=0||!std::isfinite(native)||native<=0.f)return out;
  out.correction=drive.update(entity,now,native,profile,valid,load);
  out.reflection=reflection.update(entity,entity,now,native,profile,valid,load);
  out.blip=DrivePresence::overrun_adjust(load,profile,valid);
  out.headroom=DrivePresence::high_rpm_headroom(load,profile,valid);
  float extra=out.correction+(out.correction<0.f?0.f:out.reflection)+out.blip;
  // The problematic band gets no positive presence assist at full severity,
  // plus a modest -1.5 dB from the base. Elsewhere the previous curve remains.
  if(coquette) {
   // Retain the base profile at high loaded RPM; remove only excess
   // presence, not the base exhaust gain. Leave every other model unchanged.
   extra=extra*(1.f-out.headroom);
  }else extra-=out.headroom*(std::max(0.f,extra)+1.5f);
  // Only a detected native downshift transient can exceed the normal cap.
  const float peak=11.25f+std::clamp(out.blip-2.25f,0.f,2.25f);
  out.gain=DrivePresence::apply(native,LiveWave::output_db(profile),extra,peak);
  return out;
 }
};
 // Four bounded probes avoid overwriting a second vehicle's envelope merely
 // because their ECS identifiers hash to the same initial slot.
 template<unsigned N=2048> struct Pool {
  static_assert(N>=4&&!(N&(N-1)));
  struct Entry {uint64_t entity=0,last=0;State state{};};
  std::array<Entry,N> entries{};
  State& get(uint64_t id,uint64_t now) noexcept {
   const unsigned idx=DrivePresence::Telemetry<N>::index(uint32_t(id-1));
   Entry* victim=&entries[idx];
   for(unsigned i=0;i<4;++i){
    auto& e=entries[(idx+i)&(N-1)];
    if(e.entity==id){e.last=now;return e.state;}
    if(!e.entity||(victim->entity&&e.last<victim->last))victim=&e;
   }
   *victim={id,now,{}};
   return victim->state;
  }
 };
}
