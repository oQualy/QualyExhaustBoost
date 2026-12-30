#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
namespace DrivePresence {
// Telemetry from the existing native shift update; no PCM cache or shared asset.
// Each bounded try-lock snapshot contains complete ECS identity, RPM/throttle and 64-bit clock.
struct Load {float rpm=0.f,throttle=0.f; uint32_t downshiftAge=0xffffffffu;};
template<unsigned N=2048> struct Telemetry {
 static_assert(N && !(N&(N-1)));
 struct Cell {
  mutable std::atomic_flag busy=ATOMIC_FLAG_INIT;
  uint64_t id=0,seen=0,downshift=0,gearSeen=0,coastSeen=0;
  int gear=0;
  Load load{};
  bool lock() const noexcept {return !busy.test_and_set(std::memory_order_acquire);}
  void unlock() const noexcept {busy.clear(std::memory_order_release);}
 };
 std::array<Cell,N> cells{};
 static unsigned index(uint32_t raw) noexcept {return ((raw*2654435761u)>>16)&(N-1);}
 static bool fresh(const Cell& c,uint64_t now) noexcept {return c.id&&now>=c.seen&&now-c.seen<=300;}
 void publish(uint64_t id,float rpm,float throttle,uint64_t now,int gear=0) noexcept {
  if(!id||id>0x100000000ull||!std::isfinite(rpm)||!std::isfinite(throttle)||rpm<0||rpm>1.1f||throttle<0||throttle>1.1f)return;
  auto idx=index(uint32_t(id-1));
  for(unsigned pass=0;pass<2;++pass)for(unsigned i=0;i<4;i++){
   auto& c=cells[(idx+i)&(N-1)];if(!c.lock())continue;
   const bool use=c.id==id||(pass==1&&!fresh(c,now));
   if(use){
    if(c.id!=id||!fresh(c,now)){c.gear=0;c.gearSeen=0;c.downshift=0;c.coastSeen=0;}
    // The native automatic throttle blip may be present at the gear-change
    // frame. Preserve the preceding released-throttle evidence.
    if(throttle<.12f)c.coastSeen=now;
    const bool recentlyCoasting=c.coastSeen&&now>=c.coastSeen&&now-c.coastSeen<=200;
    if(gear>0){
     if(c.gear>gear&&now>=c.gearSeen&&now-c.gearSeen<=150&&recentlyCoasting&&rpm>=.30f)c.downshift=now;
     else if(c.gear>0&&gear>c.gear)c.downshift=0;
     c.gear=gear;c.gearSeen=now;
    }else if(gear<0||!c.gearSeen||now-c.gearSeen>150){c.gear=0;c.downshift=0;}
    c.id=id;c.seen=now;c.load={std::min(rpm,1.f),std::min(throttle,1.f)};
   }
   c.unlock();if(use)return;
  }
 }
 bool read(uint64_t id,uint64_t now,Load& out) const noexcept {
  if(!id||id>0x100000000ull)return false;
  auto idx=index(uint32_t(id-1));
  for(unsigned i=0;i<4;i++){
   const auto& c=cells[(idx+i)&(N-1)];
   if(!c.lock())continue;
   const bool ok=c.id==id&&fresh(c,now);
   if(ok){out=c.load;if(c.downshift&&now>=c.downshift&&now-c.downshift<=320)out.downshiftAge=uint32_t(now-c.downshift);}
   c.unlock();if(ok)return true;
  }
  return false;
 }
};
inline float smoothstep(float x) noexcept {x=std::clamp(x,0.f,1.f);return x*x*(3.f-2.f*x);}
// Continuous exhaust only. Preserve the approved acceleration path;
// soften unloaded high-RPM peaks, allow a short native rev-match boost.
inline float overrun_adjust(Load l,int profile,bool valid) noexcept {
 if(!valid||profile<=0||!std::isfinite(l.rpm)||!std::isfinite(l.throttle))return 0.f;
 const float coast=smoothstep((.12f-l.throttle)/.10f)*smoothstep((l.rpm-.30f)/.20f);
 const float age=float(l.downshiftAge);
 const float blip=smoothstep((age+25.f)/50.f)*smoothstep((320.f-age)/140.f);
 const float rev=blip*smoothstep((l.rpm-.25f)/.15f);
 return std::clamp(profile/8.f,0.f,1.f)*(-2.f*coast*(1.f-rev)+4.5f*rev);
}
inline float high_rpm_headroom(Load l,int profile,bool valid) noexcept {
 if(!valid||profile<=0||!std::isfinite(l.rpm)||!std::isfinite(l.throttle)||l.downshiftAge<=320)return 0.f;
 const float window=smoothstep((l.rpm-.74f)/.08f)*smoothstep((.99f-l.rpm)/.08f);
 return window*smoothstep((l.throttle-.18f)/.35f)*std::clamp(profile/8.f,0.f,1.f);
}
struct State {
 uint64_t entity=0,last=0;
 float idleDb=0.f,correction=0.f;
 bool reference=false;
 void reset(uint64_t id,uint64_t now) noexcept {*this={id,now,0.f,0.f,false};}
 // Load assist operates on the same isolated direct exhaust control.
 // A small baseline compensates masking even when the native control does
 // not fall relative to idle; no artificial room or tonal changes.
 float update(uint64_t id,uint64_t now,float native,int profile,bool valid,Load load) noexcept {
  if(!id||!std::isfinite(native)||native<=0.f||profile<=0){reset(id,now);return 0.f;}
  if(entity!=id||now<last||now-last>1500)reset(id,now);
  const auto dt=std::min<uint64_t>(now-last,100);
  last=now;
  const float level=20.f*std::log10(native);
  const float strength=std::clamp(profile/8.f,0.f,1.f);
  const bool idle=valid&&load.rpm<.28f&&load.throttle<.08f&&level>-60.f;
  if(idle){
   if(!reference){idleDb=level;reference=true;}
   else idleDb+=(level-idleDb)*(1.f-std::exp(-float(dt)/450.f));
  }
  const float amount=valid&&level>-60.f?
   smoothstep((load.rpm-.24f)/.25f)*smoothstep((load.throttle-.08f)/.35f):0.f;
  const float delta=reference?idleDb-level:0.f;
  const float base=1.15f*strength;
  const float quiet=std::min(1.10f*strength,.42f*std::max(delta,0.f));
  const float peak=std::min(2.15f*strength,.40f*std::max(-delta-4.f,0.f));
  const float desired=(base+quiet-peak)*amount;
  const float time=std::abs(desired)>std::abs(correction)?130.f:240.f;
  correction+=(desired-correction)*(1.f-std::exp(-float(dt)/time));
  if(!valid||idle||amount<=0.f)return 0.f;
  // No residual positive assist when arriving at a loud transient.
  return std::clamp(correction,-1.f*strength*amount,std::max(0.f,desired));

 }
};
inline float apply(float native,int baseDb,float adjust,float ceiling=11.25f) noexcept {
 if(!std::isfinite(native)||native<=0.f||baseDb<=0||!std::isfinite(adjust))return native;
 // Ordinary acceleration adds up to 1.15 dB; quieter load up to 2.25.
 // Absolute control limit remains the last proven +18 dB, not a PCM guarantee.
 const float db=std::clamp(float(baseDb)+adjust,0.f,ceiling);
 return std::min(native*std::pow(10.f,db/20.f),std::max(native,7.9432823f));
}
}
