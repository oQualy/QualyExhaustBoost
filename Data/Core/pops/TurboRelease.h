#pragma once
#include <atomic>
#include <cmath>
#include "FlameIdentity.h"
namespace QualyFlames {
// Keep a verified loaded-throttle sample across intermediate trigger values.
// A release must be continuously observed, on the same ECS and within 600 ms.
struct TurboRelease {
 std::atomic<uint64_t> previous{0},armed{0},release{0};
 std::atomic<unsigned> releases{0};
 void clear() noexcept {previous=0;armed=0;release=0;}
 void observe(Identity id,float rpm,float throttle,uint32_t now) noexcept {
  if(!id||!std::isfinite(rpm)||!std::isfinite(throttle)){clear();return;}
  const auto sample=event_stamp(id,now);
  auto old=previous.exchange(sample,std::memory_order_acq_rel);
  if(!old||(old>>32)!=id-1||uint32_t(now-uint32_t(old))>200){armed=0;release=0;}
  if(throttle>.20f)release=0;
  if(throttle>=.55f&&rpm>=.40f){armed.store(sample,std::memory_order_release);return;}
  auto a=armed.load(std::memory_order_acquire);
  if(!a||(a>>32)!=id-1||uint32_t(now-uint32_t(a))>600){armed=0;return;}
  if(throttle<=.12f&&rpm>=.30f){
   if(armed.compare_exchange_strong(a,0,std::memory_order_acq_rel)){
    release.store(sample,std::memory_order_release);releases.fetch_add(1,std::memory_order_relaxed);
   }
  }
 }
 bool active(Identity id,uint32_t now) const noexcept {
  auto v=release.load(std::memory_order_acquire);
  return v&&id&&(v>>32)==id-1&&uint32_t(now-uint32_t(v))<=550;
 }
};
}
