#pragma once
#include "base_mix.hpp"
#include "voice_rebind.hpp"
#include <array>
#include <cstdint>
#include <cmath>
namespace GrainRoute {
constexpr uint64_t ttl=300;
constexpr uint32_t gainKey=0x70f1f422u;
inline bool command(const BaseMix::Command& c) noexcept {
 return c.hash==0x28f9f9ecu&&(c.header&0xffc007ffu)==0x06000032u&&
  (c.selector==1||c.selector==3||c.selector==5)&&std::isfinite(c.value)&&c.value>0.f;
}
inline float adjust(const BaseMix::Command& c,float ratio,bool scoped) noexcept {
 return scoped&&command(c)?VoiceRebind::apply(c.value,ratio):c.value;
}
template<unsigned N=2048> struct Routes {
 static_assert(N>=8&&!(N&(N-1)));
 struct Entry {uint64_t entity=0,token=0,when=0,count=0;uint16_t full=0xffff;};
 std::array<Entry,N> entries{};
 void note(uint64_t entity,uint64_t token,uint16_t full,uint64_t now) noexcept {
  if(!entity||!token||full==0xffff)return;
  const auto idx=VoiceRebind::Table<N>::index(entity);
  Entry* victim=&entries[idx];
  for(unsigned i=0;i<8;i++){
   auto& e=entries[(idx+i)&(N-1)];
   if(e.entity==entity){victim=&e;break;}
   if(!e.entity||(victim->entity&&e.when<victim->when))victim=&e;
  }
  if(victim->entity!=entity||victim->token!=token||victim->full!=full)*victim={};
  *victim={entity,token,now,victim->count+1,full};
 }
 Entry get(uint64_t entity,uint64_t now) const noexcept {
  if(!entity)return {};
  const auto idx=VoiceRebind::Table<N>::index(entity);
  for(unsigned i=0;i<8;i++){
   const auto& e=entries[(idx+i)&(N-1)];
   if(e.entity==entity&&now>=e.when&&now-e.when<=ttl)return e;
  }
  return {};
 }
};
}
