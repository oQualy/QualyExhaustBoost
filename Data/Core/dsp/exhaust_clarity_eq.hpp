#pragma once
#include "engine_balance.hpp"
#include <atomic>
#include <array>
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace ExhaustClarityEQ {
constexpr unsigned frames=256,rate=48000;
constexpr float ceiling=.96f;
// Gentle, measured broad correction: +0.6 dB shelf, +1.5 dB
// body around 220 Hz, -2.8 dB excess in 550-900 Hz. No treble shelf.
inline EngineBalance::Biquad peak(float hz,float db,float q) noexcept {
 const float A=std::pow(10.f,db/40.f), w=6.28318530718f*hz/rate;
 const float cosw=std::cos(w), alpha=std::sin(w)/(2.f*q), a0=1.f+alpha/A;
 return {(1.f+alpha*A)/a0,-2.f*cosw/a0,(1.f-alpha*A)/a0,-2.f*cosw/a0,(1.f-alpha/A)/a0};
}
struct Curve {
 EngineBalance::Biquad low=EngineBalance::shelf(115.f,.6f,rate,false);
 EngineBalance::Biquad body=peak(220.f,1.5f,.9f);
 EngineBalance::Biquad clarity=peak(760.f,-2.8f,1.25f);
};
inline const Curve curve{};
struct Key{
 uintptr_t parent=0,wave=0;
 uint64_t entity=0,token=0,epoch=0;
 uint32_t asset=0;
 uint16_t resource=0,full=0xffff;
 uint8_t layer=0;
 bool valid() const noexcept{return parent&&wave&&entity&&token&&full!=0xffff&&(layer==1||layer==3||layer==5);}
 bool same(const Key& k)const noexcept{
  return parent==k.parent&&wave==k.wave&&entity==k.entity&&token==k.token&&epoch==k.epoch&&asset==k.asset&&resource==k.resource&&full==k.full&&layer==k.layer;
 }
};
struct State{
 EngineBalance::State low{},body{},clarity{};
 unsigned warmup=0;
 float filter(float x) noexcept {
  const float y=clarity.run(body.run(low.run(x,curve.low),curve.body),curve.clarity);
  if(warmup<128)++warmup;
  return x+(y-x)*(float(warmup)/128.f);
 }
};
struct Result {bool valid=false,limited=false;float scale=1.f,peak=0.f;};
inline Result apply(State& state,const float* before,float* after) noexcept {
 if(!before||!after)return {};
 float peak=0.f;
 for(unsigned i=0;i<frames;++i){
  if(!std::isfinite(before[i])||!std::isfinite(after[i])||!std::isfinite(after[i]-before[i]))return {};
  peak=std::max(peak,std::abs(after[i]));
 }
 const float room=std::max(ceiling,peak);
 auto trial=state;
 std::array<float,frames> correction{};
 float scale=1.f;
 for(unsigned i=0;i<frames;++i){
  const float x=after[i]-before[i],d=trial.filter(x)-x;
  if(!std::isfinite(d))return {};
  correction[i]=d;
  if(d>1e-9f)scale=std::min(scale,(room-after[i])/d);
  else if(d< -1e-9f)scale=std::min(scale,(-room-after[i])/d);
 }
 scale=std::clamp(scale,0.f,1.f);
 // Constrain only the extra EQ correction, never clip or scale the
 // previous native waves / unrelated sources.
 for(unsigned i=0;i<frames;++i)after[i]+=correction[i]*scale;
 state=trial;
 return {true,scale<.99999f,scale,peak};
}
template<unsigned N=4096>struct Pool{
 static_assert(N&&!(N&(N-1)));
 struct Cell{std::atomic_flag busy=ATOMIC_FLAG_INIT;Key key{};State state{};uint64_t last=0;};
 std::array<Cell,N> entries{};
 static unsigned index(const Key& k)noexcept{
  uint64_t x=(uint64_t(k.wave)>>4)^k.token^(k.entity*0x9e3779b97f4a7c15ull);
  x^=x>>33;x*=0xff51afd7ed558ccdull;x^=x>>33;return unsigned(x)&(N-1);
 }
 Result process(const Key& key,uint64_t now,const float* before,float* after) noexcept {
  if(!key.valid())return {};
  auto& c=entries[index(key)];
  if(c.busy.test_and_set(std::memory_order_acquire))return {};
  Result r{};
  const bool stale=!c.key.valid()||now<c.last||now-c.last>120;
  const bool same=c.key.same(key);
  // A new generation using the exact same physical wave address cannot
  // inherit its prior filter history. Other live owners are never evicted.
  const bool sameAddress=c.key.wave==key.wave&&c.key.parent==key.parent;
  if(stale||same||sameAddress){
   if(stale||!same){c.key=key;c.state={};}
   r=apply(c.state,before,after);
   if(!r.valid)c.state={};
   c.last=now;
  }
  c.busy.clear(std::memory_order_release);
  return r;
 }
};
}
