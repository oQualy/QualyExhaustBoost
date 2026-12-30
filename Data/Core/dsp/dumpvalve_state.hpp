#pragma once
#include "dumpvalve_catalog.hpp"
#include <algorithm>
#include <cmath>
namespace Dumpvalve {
inline bool root_known(uint32_t root) noexcept {
 auto i=std::lower_bound(DumpvalveCatalog::roots.begin(),DumpvalveCatalog::roots.end(),std::make_pair(root,uint32_t(0)));
 return i!=DumpvalveCatalog::roots.end()&&i->first==root;
}
inline bool belongs(uint32_t root,uint32_t wave) noexcept {
 return std::binary_search(DumpvalveCatalog::roots.begin(),DumpvalveCatalog::roots.end(),std::make_pair(root,wave));
}
inline bool first(uint32_t root,uint64_t a) noexcept {
 auto i=std::lower_bound(DumpvalveCatalog::pairs.begin(),DumpvalveCatalog::pairs.end(),a,[](const auto& p,uint64_t h){return p.a<h;});
 for(;i!=DumpvalveCatalog::pairs.end()&&i->a==a;++i)if(belongs(root,i->wave))return true;
 return false;
}
inline bool pair(uint32_t root,uint64_t a,uint64_t b) noexcept {
 auto i=std::lower_bound(DumpvalveCatalog::pairs.begin(),DumpvalveCatalog::pairs.end(),std::make_pair(a,b),
 [](const auto& p,const auto& key){return std::make_pair(p.a,p.b)<key;});
 return i!=DumpvalveCatalog::pairs.end()&&i->a==a&&i->b==b&&belongs(root,i->wave);
}
struct Event {uint32_t root=0;uint64_t entity=0,model=0,stamp=0;};
struct Stream {
 uint64_t last=0,packet=0,model=0,entity=0,stamp=0;uint32_t root=0;
 unsigned bytes=0;int slot=-1;bool pending=false,eligible=false;
 float previousGain=1.f;
 void reset() noexcept {*this=Stream{};}
 void submit(uint64_t hash,unsigned n,int sl,const Event& e,uint64_t current,uint64_t driver,uint64_t now) noexcept {
  if(!hash||n<2||n>640||sl<0||sl>=128||!current||!driver||pending){reset();return;}
  bool continues=model==current&&entity==driver&&last&&now>=stamp&&now-stamp<=250&&pair(root,last,hash);
  if(!continues){
   reset();
   if(e.model!=current||e.entity!=driver||now<e.stamp||now-e.stamp>600||!first(e.root,hash))return;
   root=e.root;model=current;entity=driver;
  }
  pending=true;eligible=continues;packet=hash;bytes=n;slot=sl;stamp=now;
 }
 bool complete(uint64_t hash,int sl,uint64_t current,uint64_t driver,uint64_t now) noexcept {
  if(!pending||packet!=hash||slot!=sl||model!=current||entity!=driver||now<stamp||now-stamp>1000){reset();return false;}
  pending=false;last=packet;stamp=now;bool yes=eligible;eligible=false;return yes;
 }
 bool filter(float* pcm,size_t n) noexcept {
  if(!n||n>960)return false;
  float peak=0.f;
  for(size_t i=0;i<n;i++){if(!std::isfinite(pcm[i])||std::abs(pcm[i])>4.f){reset();return false;}peak=std::max(peak,std::abs(pcm[i]));}
  // +6 dB maximum (audibility test). Never attenuate a hot original or create new clipping.
  const float target=std::max(1.f,std::min(1.995262315f,.995f/std::max(peak,1e-8f)));
  previousGain=std::min(previousGain,target);
  for(size_t i=0;i<n;i++){previousGain+=(target-previousGain)*.035f;pcm[i]*=previousGain;}
  return true;
 }
};
}
