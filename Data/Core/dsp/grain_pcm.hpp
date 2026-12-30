#pragma once
#include <array>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstddef>
// Private decoder output only. No modification of encoded banks or cached PCM.
namespace GrainPCM {
struct Source {
 uintptr_t component=0,child=0;uint64_t entity=0,token=0;uint16_t full=0xffff;
 uintptr_t physicalVoice=0;uint16_t physical=0xffff;uint8_t role=0;
 bool valid()const noexcept{return component&&child&&entity&&token;}
 bool same(const Source& b)const noexcept{return component==b.component&&child==b.child&&entity==b.entity&&token==b.token&&role==b.role;}
};
// Actual native command sender receives voice+0x200. Its resolved
// pool slot is the low 11 bits, not the independent 64-entry output
// parameter-map index. Keep multiple claims so a stale/recycled slot
// can NEVER silently replace an independently live vehicle.
struct CommandClaim {
 Source source{}; uint64_t sent=0; uint8_t layers=0;
};
struct CommandSlot {
 std::array<CommandClaim,4> claims{};
 uint64_t overflowAt=0;
 void offer(Source s,unsigned layer,uint64_t now) noexcept {
  if(!s.valid()||s.full==0xffff||layer>=8)return;
  CommandClaim* dst=nullptr;
  for(auto& c:claims){
   if(c.source.same(s)&&c.source.full==s.full){
    c.sent=now;c.layers|=uint8_t(1u<<layer);return;
   }
   if(!c.source.valid()&&(!dst||dst->source.valid()))dst=&c;
   
  }
  if(dst)*dst={s,now,uint8_t(1u<<layer)};
  else overflowAt=now;
 }
 void retire(const CommandClaim& old) noexcept {
  for(auto& c:claims)if(c.source.same(old.source)&&c.source.full==old.source.full&&c.sent==old.sent)c={};
 }
 bool sent_for(const Source& s)const noexcept{
  for(const auto& c:claims)if(c.source.same(s)&&c.source.full==s.full&&(c.layers&0x2au))return true;
  return false;
 }
 template<class Validate> Source unique(unsigned index,uint64_t now,Validate valid)const noexcept{
  if(overflowAt&&now>=overflowAt&&now-overflowAt<2000)return {};
  Source result{};
  for(const auto& c:claims){
   const auto& s=c.source;
   if(!s.valid()||s.full==0xffff||(s.full&0x7ffu)!=index||!valid(s))continue;
   if(result.valid()&&(!result.same(s)||result.full!=s.full))return {};
   result=s;
  }
  return result;
 }
};
struct Record {
 uintptr_t ring=0,parent=0,wave=0,subvoice=0;Source source{};uint64_t seen=0;unsigned slot=0,layer=0;bool ambiguous=false,ordinary=false;uint64_t readAt=0;bool armed=false;
 bool identity(const Record& b)const noexcept{return ring==b.ring&&parent==b.parent&&wave==b.wave&&subvoice==b.subvoice&&slot==b.slot&&ordinary==b.ordinary&&source.same(b.source)&&source.full==b.source.full&&(!source.role||(source.physicalVoice==b.source.physicalVoice&&source.physical==b.source.physical));}
 bool valid()const noexcept{return !ambiguous&&ring&&parent&&source.valid()&&(ordinary?(source.role!=0&&source.physicalVoice&&source.physical!=0xffff):(wave&&subvoice&&slot<3&&(layer==1||layer==3||layer==5)));}
};
template<size_t N=4096>struct Table{
 static_assert(N>=8&&!(N&(N-1)));
 std::array<Record,N> cells{};
 static size_t index(uintptr_t k)noexcept{return size_t((uint64_t(k)>>4)*0x9e3779b97f4a7c15ull>>32)&(N-1);}
 void bind(const Record& r)noexcept{
  if(!r.valid())return;
  const auto p=index(r.ring);Record* old=nullptr;
  for(unsigned i=0;i<8;++i){auto& v=cells[(p+i)&(N-1)];if(v.ring==r.ring){
    if(v.ambiguous||!v.identity(r)){v.ambiguous=true;v.seen=r.seen;return;}
    old=&v;break;
   }if(!old&&!v.ring)old=&v;}
  if(old){const auto t=old->ring==r.ring?old->readAt:0;const bool armed=old->ring==r.ring&&old->armed;*old=r;old->readAt=t;old->armed=armed;}
 }
 // Only a full probe cluster may require reclamation. The caller must
 // verify the chosen old native association is actually dead.
 Record full_candidate(uintptr_t ring,uint64_t now)const noexcept{
  const auto p=index(ring);Record old{};
  for(unsigned i=0;i<8;++i){const auto& v=cells[(p+i)&(N-1)];
   if(!v.ring||v.ring==ring)return {};
   if(!old.ring||v.seen<old.seen)old=v;
  }
  return old.ring&&now>=old.seen&&now-old.seen>2000?old:Record{};
 }
 Record get(uintptr_t ring)const noexcept{
  if(!ring)return {};auto p=index(ring);
  for(unsigned i=0;i<8;++i){const auto& v=cells[(p+i)&(N-1)];if(v.ring==ring)return v;}return {};
 }
 void note_read(const Record& r,uint64_t now)noexcept{auto p=index(r.ring);for(unsigned i=0;i<8;++i){auto& v=cells[(p+i)&(N-1)];if(v.valid()&&v.identity(r)){v.readAt=now;return;}}}
 bool erase_if(const Record& expected)noexcept{auto p=index(expected.ring);for(unsigned i=0;i<8;++i){auto& v=cells[(p+i)&(N-1)];if(v.identity(expected)&&v.seen==expected.seen&&v.ambiguous==expected.ambiguous){v={};return true;}}return false;}
 void arm(uintptr_t ring,bool enabled)noexcept{auto p=index(ring);for(unsigned i=0;i<8;++i){auto& v=cells[(p+i)&(N-1)];if(v.ring==ring&&v.valid()&&v.ordinary){v.armed=enabled;return;}}}
 void erase(uintptr_t ring)noexcept{auto p=index(ring);for(unsigned i=0;i<8;++i){auto& v=cells[(p+i)&(N-1)];if(v.ring==ring)v={};}}
};
template<size_t N=2048>struct SourceTable{
 static_assert(N>=8&&!(N&(N-1)));
 struct Entry{Source source{};uint64_t seen=0;};
 std::array<Entry,N> cells{};
 void bind(const Source& src,uint64_t now)noexcept{
  if(!src.valid())return;const auto p=Table<N>::index(src.child);Entry* dst=&cells[p];
  for(unsigned i=0;i<8;++i){auto& e=cells[(p+i)&(N-1)];if(e.source.child==src.child){dst=&e;break;}
   if(!e.source.child||(dst->source.child&&e.seen<dst->seen))dst=&e;}
  *dst={src,now};
 }
 Source get(uintptr_t child)const noexcept{
  const auto p=Table<N>::index(child);
  for(unsigned i=0;i<8;++i){const auto& e=cells[(p+i)&(N-1)];if(e.source.child==child)return e.source;}return {};
 }
};
// Native output ownership is refreshed on the actual physical leaf.
// Dedicated granular roots use the PCM route only after an exact read;
// one root fading out cannot suppress the next vehicle's fader.
struct Flow {
 Source source{}; uintptr_t parent=0; uint64_t readAt=0; bool armed=false;
 bool matches(const Source& s,uintptr_t p)const noexcept{return parent==p&&source.same(s)&&source.physicalVoice==s.physicalVoice&&source.physical==s.physical;}
 bool observed(const Source& s,uintptr_t p,uint64_t now)const noexcept{return matches(s,p)&&readAt&&now>=readAt&&now-readAt<=350;}
 void note(const Source& s,uintptr_t p,uint64_t now)noexcept{if(!matches(s,p))*this={s,p,0,false};readAt=now;}
};
// A constant linear gain per returned grain block, bounded by the actual
// peak. No hard clipping, EQ, nonlinear saturation or spatial alteration.
inline float apply(int16_t* pcm,unsigned count,float db)noexcept{
 if(!pcm||!count||count>8192||!std::isfinite(db)||db<=0.f)return 1.f;
 int peak=0;for(unsigned i=0;i<count;++i)peak=std::max(peak,std::abs(int(pcm[i])));
 if(!peak||peak>=28000)return 1.f;
 const float gain=std::min(std::pow(10.f,std::min(db,4.f)/20.f),28000.f/float(peak));
 if(gain<=1.0001f)return 1.f;
 for(unsigned i=0;i<count;++i)pcm[i]=int16_t(std::lround(float(pcm[i])*gain));
 return gain;
}
}
