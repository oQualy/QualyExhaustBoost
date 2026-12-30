#pragma once
#include <array>
#include <cstdint>
#include <algorithm>
#include <cmath>
#include "grain_pcm.hpp"
#include "wave_output_gain.hpp"

// Physical mixer channels are allocated independently of command handles.
// Store concurrent native logical-voice claims, including unclassified
// voices, so an ambiguous or recycled physical slot is never a gain target.
namespace PhysicalOutput {
constexpr uint64_t ttl=500;
struct Claim {
 uintptr_t leaf=0, parent=0;
 uint64_t generation=0, seen=0;
 GrainPCM::Source source{};
 uint16_t slot=0xffff;
 uint8_t type=255;
 bool present() const noexcept {return leaf&&parent&&generation&&slot<2048;}
 bool fresh(uint64_t now)const noexcept{return present()&&now>=seen&&now-seen<=ttl;}
 bool same_leaf(const Claim& c)const noexcept{return leaf==c.leaf&&generation==c.generation&&parent==c.parent&&slot==c.slot&&type==c.type;}
};
struct Slot {
 std::array<Claim,4> claims{};
 uint64_t overflow=0;
 void offer(const Claim& c) noexcept {
  if(!c.present())return;
  Claim* free=nullptr;
  for(auto& o:claims){
   if(o.same_leaf(c)){o=c;return;}
   if(!free&&(!o.present()||!o.fresh(c.seen)))free=&o;
  }
  if(free)*free=c;else overflow=c.seen;
 }
 template<class Valid> Claim unique(uint64_t now,Valid valid)const noexcept {
  if(overflow&&now>=overflow&&now-overflow<=ttl)return {};
  bool positive=false;for(const auto& c:claims)positive|=c.fresh(now)&&c.source.valid();
  if(!positive)return {};
  Claim result{};
  for(const auto& c:claims)if(c.fresh(now)&&valid(c)){
   if(!c.source.valid())return {};
   if(result.present()&&(!result.source.same(c.source)||result.source.full!=c.source.full))return {};
   result=c;
  }
  return result;
 }
};
// Dedicated mono/stereo/etc. native buffers, one gain across every
// channel. Never add new clipping or alter existing over-unity peaks.
struct Result {float peak=0.f,gain=1.f;bool valid=false;};
inline Result apply(float* const* buffers,unsigned n,float db,bool enabled) noexcept {
 Result r{};
 if(!buffers||!n||n>4||!std::isfinite(db))return r;
 for(unsigned c=0;c<n;++c){
  if(!buffers[c])return r;
  for(unsigned j=0;j<c;++j)if(buffers[j]==buffers[c])return r;
  for(unsigned i=0;i<WaveOutputGain::samples;++i){
   const auto x=buffers[c][i];if(!std::isfinite(x))return r;
   r.peak=std::max(r.peak,std::abs(x));
  }
 }
 r.valid=true;
 if(!enabled||db<=0.f||r.peak<=1e-9f)return r;
 const float room=std::max(WaveOutputGain::ceiling,r.peak);
 r.gain=std::max(1.f,std::min(std::pow(10.f,std::min(db,WaveOutputGain::maxDb)/20.f),room/r.peak));
 if(r.gain>1.f)for(unsigned c=0;c<n;++c)for(unsigned i=0;i<WaveOutputGain::samples;++i)buffers[c][i]*=r.gain;
 return r;
}
struct CommandTrace {
 GrainPCM::Source source{};
 uint64_t calls=0,nonzero=0,when=0;
 float peak=0.f;
 unsigned state=0;
 void note(GrainPCM::Source s,uint64_t now,float p,unsigned startState) noexcept {
  if(!source.same(s)||source.full!=s.full)*this={};
  source=s;when=now;peak=p;state=startState;++calls;
  if(p>1e-9f)++nonzero;
 }
};
struct Stats {
 Claim claim{};
 uint64_t rendered=0, nonzero=0, boosted=0, at=0;
 float peak=0.f, gain=1.f;
 void bind(const Claim& c) noexcept {
  if(claim.parent!=c.parent||claim.slot!=c.slot||claim.type!=c.type||!claim.source.same(c.source)||claim.source.full!=c.source.full)*this={};
  claim=c;
 }
 void note(uint64_t now,float p,float g) noexcept {
  ++rendered;at=now;peak=p;gain=g;
  if(p>1e-9f)++nonzero;
  if(g>1.f)++boosted;
 }
};
}
