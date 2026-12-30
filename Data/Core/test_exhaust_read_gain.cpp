#include "dsp/exhaust_read_gain.hpp"
#include "pops/ExhaustScope.h"
#include <cassert>
#include <cstdio>
using namespace DrivePresence;
int main(){
 ExhaustScope::Registry<64> r;
 for(auto id:{1ull,2ull,3ull,4ull})r.observe(id,100);
 r.refresh(100,[](uint32_t raw){return raw!=3;});
 ExhaustReadGain::State a,b,c,d;
 constexpr auto key=0xd166e54au;
 auto get=[&](ExhaustReadGain::State& s,uint64_t id,float original,Load l={.2f,0.f},bool enabled=true,uint32_t k=0xd166e54au){
  return s.update(id,100,k,original,8,r.authorized(id,100),enabled,true,l);
 };
 const float original=.5f;
 const float ratio=std::pow(10.f,9.f/20.f);
 // All maps keep original values; each individual component gets its own gain.
 assert(std::abs(get(a,1,original).gain-original*ratio)<.001f);
 assert(std::abs(get(b,2,.8f).gain-.8f*ratio)<.001f);
 assert(std::abs(get(c,3,1.f).gain-ratio)<.001f);
 assert(get(d,4,original).gain==original);
 assert(get(a,1,original,{},false).gain==original);
 assert(get(a,1,original,{},true,0xbfa241c1).gain==original);
 assert(get(a,1,0).gain==0);
 // Repeated native reads cannot compound: they consume the same original.
 assert(std::abs(get(a,1,original).gain-original*ratio)<.001f);
 // Narrow high-RPM headroom, while medium RPM, idle, and open throttle elsewhere retain original curve.
 auto mid=get(a,1,original,{.60f,.9f});
 auto high=get(a,1,original,{.85f,.9f});
 assert(high.headroom>.95f&&mid.headroom==0.f&&high.gain<mid.gain);
 auto blip=get(a,1,original,{.85f,.6f,50});
 auto coast=get(a,1,original,{.85f,0.f});
 assert(blip.headroom==0&&blip.blip>4.f&&blip.gain>coast.gain);
 assert(20.f*std::log10(blip.gain/original)>12.f);
 assert(20.f*std::log10(blip.gain/original)<=13.501f);
 assert(20.f*std::log10(mid.gain/original)<=11.251f);
 assert(high_rpm_headroom({.6f,1.f},8,true)==0.f);
 assert(high_rpm_headroom({.999f,1.f},8,true)==0.f);
 assert(high_rpm_headroom({.85f,0.f},8,true)==0.f);
 puts("PASS: read-side per-entity native gain; stock/engine/bypass untouched; no accumulation; high RPM trim and released-throttle rev-match.");
}
