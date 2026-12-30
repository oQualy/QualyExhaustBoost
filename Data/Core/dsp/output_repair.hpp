#pragma once
#include <array>
#include <cstdint>
#include <cmath>
#include <algorithm>
namespace OutputRepair {
// Output values are native decibels, not PCM. One complete sound token and
// exact owner per entry. Never carry the gain across a reused sound pointer.
constexpr uint64_t ttl=250,historyTtl=60;
struct Record {
 uintptr_t voice=0,target=0;
 uint64_t token=0,entity=0,when=0;
 float db=0,boost=0;
 bool ambiguous=false,matrixRoute=false;
 std::array<float,4> history{};
 std::array<uint64_t,4> times{};
 unsigned head=0;
 uint64_t reads=0,repairs=0;
 float lastRead=0;
};
template<unsigned N=2048> struct Table {
 static_assert(N>=8&&!(N&(N-1)));
 std::array<Record,N> records{};
 static unsigned index(uintptr_t voice) noexcept {
  uint64_t v=voice;v^=v>>33;v*=0xff51afd7ed558ccdULL;v^=v>>33;return unsigned(v)&(N-1);
 }
 Record* find(uintptr_t voice) noexcept {
  if(!voice)return nullptr;
  for(unsigned i=0;i<8;++i){auto& r=records[(index(voice)+i)&(N-1)];if(r.voice==voice)return &r;}
  return nullptr;
 }
 void put(uintptr_t voice,uintptr_t target,uint64_t token,uint64_t entity,uint64_t now,float db,float boost,bool matrixRoute=false) noexcept {
  if(!voice||!target||!token||!entity||!std::isfinite(db)||std::abs(db)>1000.f||!std::isfinite(boost))return;
  auto* r=find(voice);
  if(!r){
   r=&records[index(voice)];
   for(unsigned i=0;i<8;++i){auto& s=records[(index(voice)+i)&(N-1)];if(!s.voice||(r->voice&&s.when<r->when))r=&s;}
  }
  if(r->voice==voice&&r->token==token&&r->entity!=entity){
   // Same live generation claimed by two vehicles: fail closed.
   r->ambiguous=true;r->when=now;return;
  }
  if(r->voice!=voice||r->token!=token||r->target!=target||r->entity!=entity)*r={};
  r->voice=voice;r->target=target;r->token=token;r->entity=entity;r->when=now;r->db=db;
  r->boost=std::clamp(boost,0.f,13.5f);r->matrixRoute=matrixRoute;
  r->head=(r->head+1)%4;r->history[r->head]=db;r->times[r->head]=now;
 }
 bool get(uintptr_t voice,uint64_t now,Record& out) noexcept {
  auto* r=find(voice);
  if(!r||r->ambiguous||now<r->when||now-r->when>ttl||r->boost<=0.f)return false;
  out=*r;return true;
 }
};
// Repair only missing gain in this exact native contribution. Preserve normal
// reader/writer latency, silence, attenuation and any already applied boost.
// Never add a full boost onto a value that already contains it.
inline float correction(const Record& r,uint64_t now,float before,float after) noexcept {
 if(r.ambiguous||now<r.when||now-r.when>ttl||!std::isfinite(before)||!std::isfinite(after)||
    !std::isfinite(r.db)||!std::isfinite(r.boost)||r.boost<=0.f)return 0;
 const float read=after-before;
 if(!std::isfinite(read)||read<=-99.f||after<=-99.f||r.db<=-99.f)return 0;
 const float missing=r.db-read;
 if(missing<=0.55f||missing>r.boost+0.75f)return 0;
 // Half-float quantization and ordinary lag between native buffers.
 for(unsigned i=0;i<4;++i)if(r.times[i]&&now>=r.times[i]&&now-r.times[i]<=historyTtl&&std::abs(read-r.history[i])<=0.55f)return 0;
 return std::min(missing,r.boost);
}
}
