#pragma once
#include <array>
#include <cmath>
#include <cstdint>
#include <algorithm>

// A dedicated direct exhaust emitter and the two native crossfade exhaust roots
// are distinct voices. Keep ownership by full native generation, never a model
// or the currently occupied seat. Only fresh observations can affect mixing.
namespace ExhaustEmitters {
constexpr uint64_t ttl=500;
enum class Route : uint8_t {direct=0, graph0=1, graph1=2};
struct Record {
 uintptr_t voice=0,component=0;
 uint64_t token=0,entity=0,seen=0;
 Route route=Route::direct;
 bool ambiguous=false;
 bool live(uint64_t now) const noexcept {
  return voice&&component&&token&&entity&&now>=seen&&now-seen<=ttl&&!ambiguous;
 }
};
template<unsigned N=1024> struct Table {
 static_assert(N>=4&&!(N&(N-1)));
 std::array<Record,N> entries{};
 static unsigned index(uintptr_t voice) noexcept {return unsigned((voice>>4)^(voice>>15)^(voice>>24))&(N-1);}
 void observe(Record v) noexcept {
  if(!v.live(v.seen))return;
  auto i=index(v.voice);Record* available=nullptr;
  for(unsigned j=0;j<4;++j){
   auto& e=entries[(i+j)&(N-1)];
   if(e.voice==v.voice){
    // A new token is a new allocation. A duplicate live token between
    // different entities or roles is ambiguous: never amplify it.
    if(e.token==v.token&&e.live(v.seen)&&(e.entity!=v.entity||e.route!=v.route)){
     e.ambiguous=true;e.seen=v.seen;return;
    }
    if(e.token==v.token&&e.ambiguous&&v.seen>=e.seen&&v.seen-e.seen<=ttl){e.seen=v.seen;return;}
    e=v;return;
   }
   if(!available&&(!e.voice||v.seen<e.seen||v.seen-e.seen>ttl))available=&e;
  }
  if(available)*available=v; // never expel another living emitter
 }
 Record get(uintptr_t voice,uint64_t now) const noexcept {
  auto i=index(voice);for(unsigned j=0;j<4;++j){
   const auto& e=entries[(i+j)&(N-1)];if(e.voice==voice&&e.live(now))return e;
  }
  return {};
 }
};
// Primary accumulated volume: the native caller copies this lane into
// voice+98 and the native child traversal inherits it. The secondary
// lane (+4) is left entirely native. This is the same pair of main/alternate
// level accumulators used by the native fade at 4ddb64c/4ddb65e.
inline float primary(float before,float nativeAfter,float extra,bool authorized,bool enabled) noexcept {
 if(!authorized||!enabled||!std::isfinite(before)||!std::isfinite(nativeAfter)||
    !std::isfinite(extra)||extra<=0.f||nativeAfter<=-99.f||nativeAfter-before<=-99.f||
    std::abs(before)>1000.f||std::abs(nativeAfter)>1000.f)return nativeAfter;
 return nativeAfter+std::min(extra,13.5f);
}
struct Lanes {float main=0,secondary=0,parallel=0;};
inline Lanes apply(Lanes before,Lanes native,float extra,bool authorized,bool enabled,bool parallel) noexcept {
 const float next=primary(before.main,native.main,extra,authorized,enabled);
 if(next==native.main||!std::isfinite(next))return native;
 const float delta=next-native.main;
 native.main=next;
 if(parallel)native.parallel=primary(before.parallel,native.parallel,delta,authorized,enabled);
 return native; // secondary never changed
}
template<unsigned N=64> struct Stats {
 struct Entry {Record r{};uint64_t when=0,reads=0,boosted=0;float native=0,applied=0,secondary=0,parallel=0;};
 std::array<Entry,N> entries{};
 void note(const Record& r,uint64_t now,float native,float applied,float secondary=0,float parallel=0) noexcept {
  Entry* dst=&entries[0];
  for(auto& e:entries){
   if(e.r.voice==r.voice&&e.r.token==r.token&&e.r.entity==r.entity&&e.r.route==r.route){dst=&e;break;}
   if(!e.r.voice||(dst->r.voice&&e.when<dst->when))dst=&e;
  }
  if(dst->r.voice!=r.voice||dst->r.token!=r.token||dst->r.entity!=r.entity||dst->r.route!=r.route)*dst={};
  dst->r=r;dst->when=now;++dst->reads;
  if(std::isfinite(native)&&std::isfinite(applied)){dst->native=native;dst->applied=applied;dst->secondary=std::isfinite(secondary)&&std::abs(secondary)<=1100.f?secondary:0.f;dst->parallel=std::isfinite(parallel)&&std::abs(parallel)<=1100.f?parallel:0.f;if(applied>native)++dst->boosted;}
 }
};
}
