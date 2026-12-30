#pragma once
#include <array>
#include <cstdint>
#include <cmath>
#include <algorithm>
namespace VoiceRebind {
// An exact ECS (including generation) owns its own short-lived gain.
// The native callback supplies a fresh fader, never a previous output.
constexpr uint64_t ttl=2000;
constexpr float maxRatio=4.7315126f; // +13.5 dB
enum class Direct {unknown, inactive, active};
inline bool eligible(Direct direct,bool child,bool authorized,bool enabled,unsigned layer,unsigned slot) noexcept {
 return direct==Direct::inactive&&child&&authorized&&enabled&&slot==0&&(layer==1||layer==3||layer==5);
}
inline float apply(float native,float ratio) noexcept {
 if(!std::isfinite(native)||native<=0.f||native>=65504.f||!std::isfinite(ratio)||ratio<=1.f)return native;
 return std::min(65504.f,native*std::min(ratio,maxRatio));
}
template<unsigned N=2048> struct Table {
 static_assert(N>=8&&!(N&(N-1)));
 struct Entry {uint64_t entity=0,when=0;float ratio=1.f;};
 std::array<Entry,N> entries{};
 static unsigned index(uint64_t id) noexcept {
  id^=id>>33;id*=0xff51afd7ed558ccdULL;id^=id>>33;return unsigned(id)&(N-1);
 }
 void put(uint64_t entity,uint64_t now,float ratio) noexcept {
  if(!entity||!std::isfinite(ratio)||ratio<0.f)return;
  Entry* victim=&entries[index(entity)];
  for(unsigned i=0;i<8;++i){
   auto& e=entries[(index(entity)+i)&(N-1)];
   if(e.entity==entity){victim=&e;break;}
   if(!e.entity||(victim->entity&&e.when<victim->when))victim=&e;
  }
  *victim={entity,now,std::min(ratio,maxRatio)};
 }
 bool get(uint64_t entity,uint64_t now,float& ratio,uint64_t maxAge=ttl) const noexcept {
  if(!entity)return false;
  for(unsigned i=0;i<8;++i){
   const auto& e=entries[(index(entity)+i)&(N-1)];
   if(e.entity==entity&&now>=e.when&&now-e.when<=maxAge){ratio=e.ratio;return true;}
  }
  return false;
 }
};
}
