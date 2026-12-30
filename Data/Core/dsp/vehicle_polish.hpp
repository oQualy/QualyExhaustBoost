#pragma once
#include "engine_balance.hpp"
#include "model_eq_table.hpp"
#include "engine_family_table.hpp"
#include <cstdint>
namespace VehiclePolish {
constexpr uint64_t Comet=0xF061C09618DF81F2ull;
constexpr uint64_t CometRetro=0xD13C87879EDBAE35ull;
constexpr uint64_t Fcr=0xC7F646CD87F9A2F4ull;
constexpr uint64_t DoubleT=0xBBE573F0B7DA49A8ull;
constexpr uint64_t Elegy=0xD3A19CECE719C563ull;
constexpr uint64_t Cheetah2=0xA7F6AF9F0637077Cull;
// Only the dedicated Double T route transfers native gain into PCM.
// Avoid the old per-block .19 RMS target that pushed the gain back down.
inline EngineBalance::Curve double_t(unsigned rate,const EngineBalance::Tuning& t,float bikeGain) noexcept {
 auto tuned=t;const float amount=std::clamp((bikeGain-1.f)/1.5118864f,0.f,1.f);
 tuned.low*=amount;tuned.mid*=amount;tuned.high*=amount;
 tuned.target=.32f+.24f*amount;tuned.maxMakeup=std::clamp(bikeGain,1.f,2.52f);
 return EngineBalance::curve(rate,0.f,tuned);
}
// Cheetah only: release the excessive bass/treble shaping near redline,
// preserving the native harmonics rather than pitch-shifting.
inline EngineBalance::Tuning cheetah(EngineBalance::Tuning t,float rpm) noexcept {
 const float a=std::clamp(rpm,0.f,1.f);auto lerp=[a](float x,float y){return x+a*(y-x);};
 return {lerp(t.low,3.f),lerp(t.mid,4.f),lerp(t.high,-4.f),lerp(t.target,.47f),lerp(t.maxMakeup,2.2f)};
}
// Elegy only: retain the calibrated weight, gradually expose the original
// inline-six-like harmonics. No pitch change and no change to Cypher.
inline EngineBalance::Tuning elegy(EngineBalance::Tuning t,float rpm) noexcept{
 const float a=std::clamp(rpm,0.f,1.f);
 t.presence=1.25f+2.0f*a;t.high+=.5f*a;return t;
}
// The three native gain levels are not stacked a second time. Scale only
// the added model-specific EQ; the calibrated baseline retains its headroom.
inline float profile_strength(int db) noexcept {return db<=3?.55f:db<=5?.78f:1.f;}
inline EngineBalance::Tuning model(EngineBalance::Tuning t,uint64_t id,float rpm,int db) noexcept {
 const auto* e=ModelEQ::find(id);if(!e||!e->active||db<=0)return t;
 const float k=profile_strength(db),r=std::clamp(rpm,0.f,1.f);
 // The previous calibration stacks two bass shelves (up to +17 dB).
 // On the Comet, keep the native six-cylinder character: less low-mid
 // bloom, more native upper harmonics. No artificial pitch or engine swap.
 if(id==Comet||id==CometRetro){
  const bool classic=id==CometRetro;
  t.low=std::max(0.f,t.low-k*(classic?.65f:1.0f));
  t.mid=std::max(0.f,t.mid-k*(classic?.75f:1.1f));
  t.high=std::min(-3.f,t.high+k*(classic?3.f:4.f));
  t.maxMakeup*=1.f+k*.20f;
  t.presence=k*((classic?1.3f:2.0f)+(classic?2.2f:3.0f)*r);
  t.presenceHz=classic?1250.f:1500.f;
  return t;
 }
 t.low=std::clamp(t.low+k*e->low,0.f,12.f);
 t.mid=std::clamp(t.mid+k*(e->mid-.35f*r),0.f,10.f);
 t.high=std::clamp(t.high+k*(e->high+.4f*r),-15.f,-3.f);
 t.presence=k*(e->p0+(e->p1-e->p0)*r);t.presenceHz=e->hz;
 t.target=std::clamp(t.target*std::pow(10.f,k*e->trim/20.f),.42f,.60f);
 return t;
}
// Real recorded engine family, not the visual vehicle's presumed engine.
 // Keep the user-approved Elegy/Cypher and special reference/bike routes.
inline EngineBalance::Tuning family(EngineBalance::Tuning t,uint32_t bank,uint64_t id,float rpm,int db) noexcept {
 if(db<=0)return t;
 if(id==Elegy||id==0x321b763d05866badull||id==0x074c429dde950bc5ull||id==0x10d323d555ac74dbull)
   return model(t,id,rpm,db);
 using F=EngineFamily::Family;
 const float r=std::clamp(rpm,0.f,1.f),k=profile_strength(db);
 // Absolute EQ avoids stacking +17 dB of overlapping bass shelves.
 // Target compressor works after EQ and may attenuate hot source waves.
 float l=3.5f,m=2.f,h=-4.f,p=1.5f+1.3f*r,hz=1400.f;
 switch(EngineFamily::find(bank)){
  case F::F6: l=2.f;m=1.f;h=-2.5f;p=2.f+2.f*r;hz=1550.f;break;
  case F::F4: l=2.5f;m=1.5f;h=-3.5f;p=1.5f+1.4f*r;break;
  case F::I4: l=3.5f;m=2.f;h=-3.f;p=1.f+2.f*r;hz=1650.f;break;
  case F::I6: l=3.5f;m=2.5f;h=-3.5f;p=1.5f+2.f*r;hz=1450.f;break;
  case F::I5: l=3.5f;m=2.f;h=-4.f;p=1.5f+1.5f*r;break;
  case F::V6: l=3.f;m=2.f;h=-3.f;p=1.5f+2.f*r;break;
  case F::V8: l=4.f;m=3.f;h=-4.f;p=1.f+1.5f*r;hz=1200.f;break;
  case F::V10: case F::V12: l=2.5f;m=2.f;h=-2.5f;p=1.5f+2.5f*r;hz=1800.f;break;
  case F::V2: l=4.f;m=2.f;h=-4.f;p=1.f+r;break;
  case F::S1: case F::I2: case F::I3: l=3.f;m=2.5f;h=-4.f;break;
  default: break; // unknown architecture: neutral, no guessed identity
 }
 return {l*k,m*k,h*k,.36f+.16f*k,5.f,p*k,hz,.35f};
}

inline bool native_tone(uint64_t model) noexcept{return model==Comet||model==CometRetro;}
// Elegy: replace overlapping shelves and deep treble cut, not the
// recorded engine harmonics. No second full +8 dB or pitch adjustment.
inline EngineBalance::Curve elegy_quality(unsigned rate,int db,float rpm) noexcept {
 const float k=profile_strength(db),r=std::clamp(rpm,0.f,1.f);
 EngineBalance::Tuning t{4.5f*k,2.5f*k,-1.5f*k,.44f+.07f*k,3.2f,(1.1f+1.6f*r)*k,1600.f,.48f};
 auto c=EngineBalance::curve(rate,0.f,t);
 auto a=[rate](float sec){return 1.f-std::exp(-1.f/(sec*rate));};
 c.ceiling=.82f;c.levelA=a(.10f);c.makeupA=a(.09f);c.release=a(.040f);c.exponent=.8f;
 return c;
}
// Final common headroom/clarity stage for verified road acceleration.
// Retain the bank-specific shape; avoid reinforcing the same low-mid band
// twice and fast AGC that flattens the native RPM envelope.
inline EngineBalance::Curve road_quality(unsigned rate,float spark,EngineBalance::Tuning t,int db,float rpm) noexcept {
 const float r=std::clamp(rpm,0.f,1.f);
 t.low=std::clamp(t.low,0.f,5.5f);t.mid=std::clamp(t.mid,0.f,4.0f);
 const float total=t.low+t.mid;
 if(total>8.f){const float f=8.f/total;t.low*=f;t.mid*=f;}
 t.mid*=1.f-.16f*r;
 t.high=std::clamp(t.high,-7.f,-2.f);t.presence=std::clamp(t.presence,0.f,3.5f);
 t.target=db>=8?.40f:db>=5?.42f:.44f;
 t.maxMakeup=3.2f;t.minMakeup=.44f;
 auto c=EngineBalance::curve(rate,spark,t);
 auto a=[rate](float sec){return 1.f-std::exp(-1.f/(sec*rate));};
 c.ceiling=db>=8?.76f:.80f;c.levelA=a(.085f);c.makeupA=a(.075f);c.release=a(.035f);c.exponent=.86f;
 return c;
}
// The native instance fader applies the selected dB level. This shaping
// stage never applies another normalization gain. A soft lookahead ceiling
// budgets headroom for the fader, instead of clipping after the gain.
inline EngineBalance::Curve instance_quality(unsigned rate,uint32_t bank,uint64_t model,int db,float rpm,bool fourCylinderBike) noexcept {
 using F=EngineFamily::Family;
 const float k=profile_strength(db),r=std::clamp(rpm,0.f,1.f);
 float l=2.5f,m=1.25f,h=-1.5f+.8f*r,p=1.1f+1.2f*r,hz=1450.f;
 const auto family=fourCylinderBike?F::I4:EngineFamily::find(bank);
 switch(family){
  case F::I4:
   l=fourCylinderBike?3.8f:3.0f;m=fourCylinderBike?1.5f:1.3f;
   h=(fourCylinderBike?-.5f:-1.3f)+1.5f*r;p=1.6f+1.8f*r;hz=1850.f;break;
  case F::I6: l=3.5f;m=1.6f;h=-1.1f+r;p=1.4f+1.8f*r;hz=1600.f;break;
  case F::V6: l=3.2f;m=1.4f;h=-1.2f+1.3f*r;p=1.3f+1.8f*r;hz=1700.f;break;
  case F::V10: case F::V12: l=3.1f;m=1.3f;h=-1.0f+1.5f*r;p=1.5f+2.f*r;hz=2000.f;break;
  case F::F6: l=1.0f;m=.6f;h=-.5f+.5f*r;p=.8f+1.2f*r;hz=1650.f;break;
  case F::V8: l=3.6f;m=1.6f;h=-1.8f+.8f*r;p=.9f+1.1f*r;hz=1200.f;break;
  case F::V2: l=3.2f;m=1.3f;h=-1.7f+.7f*r;p=1.f+r;hz=1350.f;break;
  default: break;
 }
 if(model==Elegy){l=4.0f;m=1.8f;h=-.8f+r;p=1.5f+1.6f*r;hz=1600.f;}
 // Preserve body through acceleration, trim only overlapping low-mids.
 m*=1.f-.15f*r;
 EngineBalance::Tuning t{l*k,m*k,h*k,.4f,1.f,p*k,hz,1.f};
 auto c=EngineBalance::curve(rate,0.f,t);
 auto a=[rate](float sec){return 1.f-std::exp(-1.f/(sec*rate));};
 c.fixedMakeup=1.f;
 // Nominal stage gain (before native spatial/mix attenuation) is 3/5/8 dB.
 // Use a moderate ceiling; the native mixer headroom cannot be inferred
 // from decoded samples alone. Never force the final whole-game mix.
 c.ceiling=std::clamp(.96f/std::sqrt(std::pow(10.f,db/20.f)),.60f,.87f);
 c.attack=a(.002f);c.release=a(.045f);c.levelA=a(.10f);c.makeupA=a(.10f);
 return c;
}
inline EngineBalance::Curve car_pop(unsigned rate,float trim=0.f) noexcept {
 auto c=EngineBalance::curve(rate,0.f,{4.5f,1.6f,-4.5f,.4f,1.19f});
 c.fixedMakeup=1.6786f*std::pow(10.f,std::clamp(trim+.9f,-2.5f,4.0f)/20.f);c.ceiling=.83f;
 return c;
}
inline EngineBalance::Curve turbo(unsigned rate) noexcept {
 auto c=EngineBalance::curve(rate,0.f,{0.f,0.f,0.f,.5f,1.12201845f});
 c.fixedMakeup=1.12201845f;c.ceiling=.99f;return c;
}
inline EngineBalance::Curve pop(unsigned rate) noexcept{
 auto c=EngineBalance::curve(rate,0.f,{4.5f,2.f,-7.f,.4f,1.26f});
 c.fixedMakeup=1.26f;return c;
}
}
