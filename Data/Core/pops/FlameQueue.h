#pragma once
#include <array>
#include <cstddef>
#include <atomic>
#include "FlameIdentity.h"
namespace QualyFlames {
// At most one extra visual-only burst per three confirmed bursts.
// Count groups with particle requests, not individual exhaust outlets.
struct FlameBudget {
 unsigned credit=0,synced=0,visualOnly=0;
 bool permit_visual() const noexcept {return credit>=3;}
 void emitted(bool withAudio) noexcept {
  if(withAudio){++synced;if(credit<3)++credit;}
  else if(permit_visual()){credit-=3;++visualOnly;}
 }
};
// One audio-thread producer or multiple producers; one script consumer.
// No allocations, mutex or waits on the audio thread.
struct FlameQueue {
 std::array<std::atomic<uint64_t>,8> slots{},acks{};
 std::atomic<unsigned> overflow{0},expired{0},taken{0},confirmed{0};
 bool push(uint64_t stamp) noexcept {
  if(!stamp)return false;
  for(auto& slot:slots){uint64_t empty=0;if(slot.compare_exchange_strong(empty,stamp,std::memory_order_release,std::memory_order_relaxed))return true;}
  overflow.fetch_add(1,std::memory_order_relaxed);return false;
 }
 void clear() noexcept {
  for(auto& slot:slots)slot.exchange(0,std::memory_order_acq_rel);
  for(auto& ack:acks)ack.exchange(0,std::memory_order_acq_rel);
 }
 bool acknowledge(uint64_t stamp) noexcept {
  if(!stamp)return false;
  for(auto& ack:acks)if(ack.load(std::memory_order_acquire)==stamp)return true;
  for(auto& ack:acks){uint64_t empty=0;if(ack.compare_exchange_strong(empty,stamp,std::memory_order_release,std::memory_order_relaxed)){confirmed.fetch_add(1,std::memory_order_relaxed);return true;}}
  return false;
 }
 // Allow a limited number of unconfirmed native dispatches to produce
 // a visual-only extra flame. Wait for the normal decoder first.
 bool pop_unconfirmed(Identity id,uint32_t now,bool ready) noexcept {
  if(!id||!ready)return false;
  for(auto& slot:slots){
   auto v=slot.load(std::memory_order_acquire);
   if(!v||(v>>32)!=id-1)continue;
   const uint32_t age=now-uint32_t(v);if(age<PopConfirmationMs-25||age>PopConfirmationMs)continue;
   bool acked=false;for(auto& ack:acks)if(ack.load(std::memory_order_acquire)==v){acked=true;break;}
   if(!acked&&slot.compare_exchange_strong(v,0,std::memory_order_acq_rel))return true;
  }
  return false;
 }
 // A new decoded packet may not authorize a different pending pop.
 // Exact dispatch token, bounded lifetime; neither an ack nor request
 // on its own may create an extra particle.
 bool pop_confirmed(Identity id,uint32_t now,bool ready) noexcept {
  for(auto& ack:acks){
   auto v=ack.load(std::memory_order_acquire);if(!v)continue;
   uint32_t age=now-uint32_t(v);
   if(!id||(v>>32)!=id-1||(age>PopConfirmationMs&&age<=0xfffffff0u))ack.compare_exchange_strong(v,0,std::memory_order_acq_rel);
  }
  std::size_t chosen=slots.size(),match=acks.size();uint32_t oldest=0;uint64_t stamp=0;
  for(std::size_t i=0;i<slots.size();++i){
   auto v=slots[i].load(std::memory_order_acquire);if(!v)continue;
   uint32_t age=now-uint32_t(v);if(age>0xfffffff0u)age=0;
   if(!id||(v>>32)!=id-1||age>PopConfirmationMs){
    if(slots[i].compare_exchange_strong(v,0,std::memory_order_acq_rel))expired.fetch_add(1,std::memory_order_relaxed);
    continue;
   }
   if(!ready)continue;
   for(std::size_t j=0;j<acks.size();++j)if(acks[j].load(std::memory_order_acquire)==v){
    if(chosen==slots.size()||age>oldest){chosen=i;match=j;oldest=age;stamp=v;}
    break;
   }
  }
  if(chosen==slots.size())return false;
  if(acks[match].load(std::memory_order_acquire)!=stamp)return false;
  // Retain the acknowledgement until its bounded expiry for deduplication.
  if(!slots[chosen].compare_exchange_strong(stamp,0,std::memory_order_acq_rel))return false;
  taken.fetch_add(1,std::memory_order_relaxed);return true;
 }
 bool pop(Identity id,uint32_t now,bool ready) noexcept {
  std::size_t oldest=slots.size();uint32_t age=0;uint64_t chosen=0;
  for(std::size_t i=0;i<slots.size();++i){
   auto value=slots[i].load(std::memory_order_acquire);
   if(!value)continue;
   uint32_t dt=now-uint32_t(value);
   // A concurrent producer can stamp just after the consumer samples the clock.
   if(dt>0xfffffff0u)dt=0;
   if(!id||(value>>32)!=id-1||dt>350){
    if(slots[i].compare_exchange_strong(value,0,std::memory_order_acq_rel))expired.fetch_add(1,std::memory_order_relaxed);
    continue;
   }
   if(oldest==slots.size()||dt>age){oldest=i;age=dt;chosen=value;}
  }
  if(!ready||oldest==slots.size())return false;
  if(!slots[oldest].compare_exchange_strong(chosen,0,std::memory_order_acq_rel))return false;
  taken.fetch_add(1,std::memory_order_relaxed);return true;
 }
};
}
