#pragma once
#include "opus_pop_pairs.hpp"
#include "vehicle_polish.hpp"
#include "road_pop_models.hpp"
#include "pop_level_trim.hpp"
#include "pop_tuning.hpp"
#include <algorithm>
namespace OpusPop {
inline uint64_t fingerprint(const uint8_t* p,size_t n) noexcept {
 uint64_t h=0xcbf29ce484222325ull;
 for(size_t i=0;i<n;i++)h=(h^p[i])*0x100000001b3ull;
 return h;
}
inline bool pair(uint64_t a,uint64_t b) noexcept {
 return std::binary_search(OpusPopPairs::pairs.begin(),OpusPopPairs::pairs.end(),std::make_pair(a,b));
}
inline bool start(uint64_t a) noexcept {
 auto i=std::lower_bound(OpusPopPairs::pairs.begin(),OpusPopPairs::pairs.end(),std::make_pair(a,uint64_t(0)));
 return i!=OpusPopPairs::pairs.end()&&i->first==a;
}
struct Stream {
 uint64_t last=0,packet=0,model=0,stamp=0,event=0;
 int slot=-1;
 unsigned bytes=0;
 bool pending=false,eligible=false,processed=false,acknowledged=false;
 EngineBalance dsp{};
 float trim=0.f;
 bool downshift=false;
 int popExtraCenti=PopTuning::defaultCenti;
 void reset() noexcept {*this=Stream{};}
 // Only a paired packet from a genuine, recent plugin-triggered pop is
 // eligible. Model changes, gaps, double submissions, and unmatched
 // packets invalidate the history; no filtering of unrelated playback.
 void submit(uint64_t hash,unsigned n,int sl,uint64_t scope,uint64_t tuned,uint64_t now,uint64_t eventToken=0,bool downshiftEvent=false) noexcept {
  if(!hash||n<2||n>640||sl<0||sl>=128||!tuned){reset();return;}
  if(pending){reset();return;}
  const bool continuation=model==tuned&&last&&now>=stamp&&now-stamp<=250&&pair(last,hash);
  if(!continuation){
   reset();
   if(scope!=tuned||!start(hash))return;
   model=tuned;event=eventToken;downshift=eventToken&&downshiftEvent;
   popExtraCenti=PopTuning::extraCenti.load(std::memory_order_acquire);
  }
  if(!processed)dsp={};
  pending=true;eligible=continuation;packet=hash;bytes=n;slot=sl;stamp=now;
 }
 // Call only after the native mixer publishes READY -> DECODED and the
 // actual saved compressed packet in the slot has also been verified.
 bool complete(uint64_t hash,int sl,uint64_t tuned,uint64_t now) noexcept {
  if(!pending||packet!=hash||slot!=sl||!tuned||model!=tuned||now<stamp||now-stamp>1000){reset();return false;}
  if(eligible&&!processed)trim=PopLevelTrim::get(last,packet);
  pending=false;last=packet;stamp=now;
  bool use=eligible;eligible=false;
  if(!use)processed=false;
  return use;
 }
 bool filter(float* pcm,size_t n) noexcept {
  if(!n||n>960)return false;
  for(size_t i=0;i<n;i++)if(!std::isfinite(pcm[i])||std::abs(pcm[i])>4.f){reset();return false;}
  const bool car=RoadPopModels::contains(model);
  auto trial=dsp;auto c=PopTuning::curve(48000,car,trim,popExtraCenti);
  if(downshift)c.fixedMakeup*=1.2589254f; // +2 dB, original ceiling retained
  auto plan=trial.plan(pcm,n,c);
  std::array<float,960> out{};
  trial.process(pcm,out.data(),n,c,plan);
  // Do not jump from an unprocessed first packet to filtered PCM.
  if(car&&!processed){
   float peak=0.f;for(size_t i=0;i<n;i++)peak=std::max(peak,std::abs(pcm[i]));
   const float cap=std::min(1.f,c.ceiling/std::max(peak,1e-8f));
   for(size_t i=0;i<n;i++){float mix=std::min(1.f,float(i+1)/288.f);out[i]=std::clamp(pcm[i]*cap*(1.f-mix)+out[i]*mix,-c.ceiling,c.ceiling);}
  }
  for(size_t i=0;i<n;i++)if(!std::isfinite(out[i])||std::abs(out[i])>c.ceiling){reset();return false;}
  std::copy_n(out.data(),n,pcm);dsp=trial;processed=true;return true;
 }
};
}
