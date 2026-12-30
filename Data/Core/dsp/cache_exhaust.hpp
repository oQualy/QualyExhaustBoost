#pragma once
#include "engine_balance.hpp"
#include "engine_family_table.hpp"
#include "road_owners.hpp"
#include "dsp.hpp"
// The XMA decoder prepares asset PCM, not a unique spatial emitter.
// Preparation must be independent of driver, seat, nearby vehicles and RPM.
// Only use the fully validated, collision-excluded continuous catalogs.
namespace CacheExhaust {
using F=EngineFamily::Family;
inline bool eligible(Kind kind,bool continuous,bool instanceActive,bool eq) noexcept {
 return instanceActive&&eq&&continuous&&kind==Kind::Accel;
}
inline F family(const RoadOwners& owners,bool bike) noexcept {
 if(!owners.count)return bike?F::I4:F::Unknown;
 F result=EngineFamily::find(owners.banks[0]);
 for(size_t i=0;i<owners.count;++i){
  const auto f=EngineFamily::find(owners.banks[i]);
  if(f==F::F6)return F::F6; // never recolor a known shared Boxer source
  if(f!=result)result=F::Unknown;
 }
 return result;
}
// All packets in a generic request must agree. A known Boxer packet
// always protects original timbre even if other packets are unclassified.
struct Consensus {
 F value=F::Unknown;bool first=true,boxer=false;
 void add(F f) noexcept{boxer=boxer||f==F::F6;if(first){value=f;first=false;}else if(f!=value)value=F::Unknown;}
 F get() const noexcept{return boxer?F::F6:value;}
};
inline EngineBalance::Curve curve(unsigned rate,F f) noexcept {
 // Moderate subtractive/positive bands, no artificial pitch or reverb.
 // Fixed curves on asset identity: not profile or current-car dependent.
 float low=2.5f,mid=1.f,high=-.5f,p=1.6f,hz=1550.f;
 switch(f){
  case F::I4: low=3.9f;mid=1.3f;high=0.f;p=2.8f;hz=1850.f;break;
  case F::I6: low=3.5f;mid=1.4f;high=-.25f;p=1.9f;hz=1600.f;break;
  case F::V6: low=3.0f;mid=1.1f;p=2.4f;hz=1700.f;break;
  case F::V10:case F::V12:low=3.0f;mid=1.0f;high=0.f;p=2.8f;hz=2000.f;break;
  case F::V8:low=2.8f;mid=1.0f;high=-.6f;p=1.3f;hz=1300.f;break;
  case F::V2:low=2.8f;mid=1.0f;p=1.3f;hz=1350.f;break;
  case F::F6:low=mid=high=p=0.f;break;
  default:break;
 }
 // Add body mainly above the sub-bass region to avoid a boomy, muffled
 // sound in acceleration. Preserve Boxer wave identity and upper presence.
 if(f!=F::F6){low+=.5f;mid+=1.5f;}
 auto c=EngineBalance::curve(rate,0.f,{low,mid,high,.4f,1.f,p,hz,.5f});
 auto a=[rate](float sec){return 1.f-std::exp(-1.f/(sec*std::clamp(rate,16000u,48000u)));};
 c.fixedMakeup=1.f;c.ceiling=.98f;
 c.makeupA=a(.060f);c.attack=a(.002f);c.release=a(.045f);
 return c;
}
// The shared cache does not receive a second boost. Exact per-write power
// guard prevents raising RMS of stock/NPC users of the same recording.
// All gain that depends on workshop eligibility is in the native fader.
inline void neutralize(const int16_t* in,int16_t* out,size_t n) noexcept {
 uint64_t src=0,dst=0;
 for(size_t i=0;i<n;++i){src+=int64_t(in[i])*in[i];dst+=int64_t(out[i])*out[i];}
 if(!src){std::fill(out,out+n,int16_t(0));return;}
 if(dst<=src)return;
 const double g=std::sqrt(double(src)/double(dst));
 // Truncation toward zero guarantees that rounding cannot raise power.
 for(size_t i=0;i<n;++i)out[i]=static_cast<int16_t>(out[i]*g);
}
inline void process(EngineBalance& state,const int16_t* in,int16_t* out,size_t n,const EngineBalance::Curve& c,const EngineBalance::Plan& p) noexcept {
 state.process(in,out,n,c,p);neutralize(in,out,n);
}
}
