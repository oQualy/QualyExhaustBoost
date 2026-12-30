#pragma once
#include <array>
#include <cmath>
#include <cstdint>
#include <algorithm>

// One-shot handoff between the native exhaust parameter read and its verified
// dedicated dB setter. No gain lives in shared maps or in a current-seat slot.
namespace DirectWrite {
constexpr uint64_t ttl=200;
constexpr float maxDb=13.5f;
struct Target {
 uintptr_t component=0,voice=0,address=0;
 uint64_t entity=0,token=0;
 bool valid() const noexcept {return component&&voice&&address&&entity&&token;}
 bool same(const Target& b) const noexcept {
  return component==b.component&&voice==b.voice&&address==b.address&&entity==b.entity&&token==b.token;
 }
};
struct Ticket {Target target{};uint64_t when=0,epoch=0;float db=0;};
inline float delta(float before,float after) noexcept {
 if(!std::isfinite(before)||!std::isfinite(after)||before<=0||after<=before)return 0.f;
 return std::clamp(20.f*std::log10(after/before),0.f,maxDb);
}
inline float apply(float native,float extra,bool authorized,bool enabled) noexcept {
 // Preserve the native -99 dB silence gate and unusual/invalid native levels.
 if(!authorized||!enabled||!std::isfinite(native)||!std::isfinite(extra)||
    native<=-99.f||native>1000.f||extra<=0.f)return native;
 return native+std::min(extra,maxDb);
}
template<unsigned N=32> struct Tickets {
 std::array<Ticket,N> entries{};
 void cancel(uintptr_t component) noexcept {
  if(component)for(auto& t:entries)if(t.target.component==component)t={};
 }
 bool offer(const Target& target,uint64_t now,uint64_t epoch,float db) noexcept {
  if(!target.valid()||!std::isfinite(db)||db<=0.f||db>maxDb)return false;
  cancel(target.component);
  for(auto& t:entries)if(!t.target.valid()||now<t.when||now-t.when>ttl||t.epoch!=epoch){
   t={target,now,epoch,db};return true;
  }
  // Never evict another vehicle's pending write; caller keeps native scalar route.
  return false;
 }
 float consume(const Target& actual,uint64_t now,uint64_t epoch) noexcept {
  if(!actual.valid())return 0.f;
  for(auto& t:entries)if(t.target.component==actual.component){
   Ticket old=t;t={}; // one shot, even if validation failed
   if(old.target.same(actual)&&old.epoch==epoch&&now>=old.when&&now-old.when<=ttl)return old.db;
   return 0.f;
  }
  return 0.f;
 }
};
// Diagnostics for *actual setter calls*, not mere parameter calculations.
template<unsigned N=128> struct Stats {
 struct Entry {
  Target target{};uint64_t when=0,writes=0,boosted=0;float native=0,applied=0;
 };
 std::array<Entry,N> entries{};
 void note(const Target& target,uint64_t now,float native,float applied) noexcept {
  if(!target.valid())return;
  Entry* victim=&entries[0];
  for(auto& e:entries){
   if(e.target.same(target)){victim=&e;break;}
   if(!e.target.valid()||(victim->target.valid()&&e.when<victim->when))victim=&e;
  }
  if(!victim->target.same(target))*victim={};
  victim->target=target;victim->when=now;victim->writes++;
  if(std::isfinite(native)&&std::isfinite(applied)&&std::abs(native)<=1100.f&&std::abs(applied)<=1100.f){
   victim->native=native;victim->applied=applied;
   if(applied>native)victim->boosted++;
  }
 }
};
}
