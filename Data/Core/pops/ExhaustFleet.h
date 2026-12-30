#pragma once
#include "FlameIdentity.h"
#include <array>
#include <atomic>
#include <cstddef>
namespace QualyFlames {
// Script thread owns records. The decoder only receives a consistent model snapshot.
template<class Handle,std::size_t N=32> struct ExhaustFleet {
 struct Record {Identity id=0;uint64_t model=0,seen=0;Handle handle{};bool active=false;};
 static constexpr uint64_t ttl=300000;
 std::array<Record,N> records{};
 void forget(Identity id) noexcept {for(auto& r:records)if(r.id==id)r={};}
 bool contains(Identity id,uint64_t model) const noexcept {for(auto& r:records)if(r.id==id&&r.model==model)return true;return false;}
 void remember(Identity id,uint64_t model,Handle h,uint64_t now) noexcept {
  if(!id||!model)return;
  auto* cell=&records[0];
  for(auto& r:records){if(r.id==id){cell=&r;break;}if(!r.id||r.seen<cell->seen)cell=&r;}
  *cell={id,model,now,h,true};
 }
 template<class Check> auto refresh(Identity current,Check check,uint64_t now=0) noexcept {
  std::array<uint64_t,N> out{};std::size_t n=0;
  for(auto& r:records)if(r.id){
   const int state=r.id==current?1:check(r);
   if(state<0){r={};continue;} // verified removal
   r.active=state>0;
   if(!state){
    if(now&&now>=r.seen&&now-r.seen>ttl)r={};
    continue; // unresolved or stopped: suspend amplification; expire after TTL
   }
   if(now)r.seen=now; // running vehicles do not expire while verified
   bool duplicate=false;for(std::size_t i=0;i<n;i++)duplicate|=out[i]==r.model;
   if(!duplicate)out[n++]=r.model;
  }
  return out;
 }
 auto active_ids() const noexcept {
  std::array<uint64_t,N> out{};std::size_t n=0;
  for(const auto& r:records)if(r.id&&r.active)out[n++]=r.id;
  return out;
 }
};
template<std::size_t N=32> struct FleetSnapshot {
 std::atomic<uint64_t> revision{0};
 std::array<std::atomic<uint64_t>,N> models{};
 void publish(const std::array<uint64_t,N>& values) noexcept {
  revision.fetch_add(1,std::memory_order_seq_cst);
  for(std::size_t i=0;i<N;i++)models[i].store(values[i],std::memory_order_seq_cst);
  revision.fetch_add(1,std::memory_order_seq_cst);
 }
 unsigned read(uint64_t* out,unsigned capacity) const noexcept {
  if(!out)return 0;
  for(int attempt=0;attempt<2;attempt++){
   auto start=revision.load(std::memory_order_seq_cst);if(start&1)continue;
   unsigned n=0;for(std::size_t i=0;i<N&&n<capacity;i++){auto m=models[i].load(std::memory_order_seq_cst);if(m)out[n++]=m;}
   if(start==revision.load(std::memory_order_seq_cst))return n;
  }
  return 0;
 }
};
}
