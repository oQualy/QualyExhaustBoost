#pragma once
#include <array>
#include <atomic>
#include <cstdint>
namespace ExhaustScope {
// Verified script-seat observation, with full ECS generation and short lifetime.
// Only a positive read supplies physical proof; a false read may be unresolved.
struct SeatEvidence {
 std::atomic<uint64_t> value{0};
 void publish(uint64_t id,uint32_t now,bool allowed) noexcept {
  value.store(id&&id<=0x100000000ull?
   ((id-1)<<32)|uint64_t((now&~3u)|2u|unsigned(allowed)):0,
   std::memory_order_release);
 }
 // -1: not this seat/stale; 0: no positive physical proof; 1: confirmed.
 int read(uint64_t id,uint32_t now) const noexcept {
  const auto v=value.load(std::memory_order_acquire);
  if(!v||!id||id>0x100000000ull||(v>>32)!=id-1||
     uint32_t((now&~3u)-(uint32_t(v)&~3u))>150)return -1;
  return int(v&1u);
 }
};

// A zero returned by the original ITEM routine is ambiguous: the
// customization component may be absent, empty, or missing this slot.
// A different nonzero item or a verified non-road class is a hard denial.
enum class Inspection : uint8_t { unknown, absent, rejected, tuned };
constexpr Inspection inspection(bool b) noexcept {return b?Inspection::tuned:Inspection::rejected;}
constexpr Inspection inspection(Inspection b) noexcept {return b;}

// Observations originate from a verified per-vehicle audio component.
// Decisions originate only on the script thread. No current-seat dependency.
template<unsigned N=2048> struct Registry {
 static_assert(N && !(N&(N-1)));
 struct Cell {std::atomic<uint64_t> seen{0},decision{0},confirmed{0},native{0};};
 std::array<Cell,N> cells{};
 unsigned cursor=0;
 std::atomic<uint64_t> checked{0},accepted{0},denied{0},bridged{0},missing{0},hardDenied{0};
 static constexpr uint32_t proofAge=300000,nativeAge=500;
 static unsigned index(uint32_t raw) noexcept {return ((raw*2654435761u)>>16)&(N-1);}
 static uint64_t stamp(uint32_t raw,uint32_t now) noexcept{return (uint64_t(raw)<<32)|(now|2u);}
 static bool fresh(uint64_t v,uint32_t raw,uint32_t now,uint32_t age) noexcept {
  const auto delta=int32_t((now&~3u)-(uint32_t(v)&~3u));
  return v&&uint32_t(v>>32)==raw&&delta>=-32&&delta<=int32_t(age);
 }
 void observe(uint64_t id,uint32_t now) noexcept {
  if(!id||id>0x100000000ull)return;
  const auto raw=uint32_t(id-1);
  const auto wanted=stamp(raw,now);
  // Search existing identities before claiming a vacant/expired probe.
  for(unsigned probe=0;probe<4;++probe){
   auto& c=cells[(index(raw)+probe)&(N-1)];
   auto prev=c.seen.load(std::memory_order_acquire);
   if(prev&&uint32_t(prev>>32)==raw){if(c.seen.compare_exchange_strong(prev,wanted,std::memory_order_acq_rel))return;}
  }
  for(unsigned probe=0;probe<4;++probe){
   auto& c=cells[(index(raw)+probe)&(N-1)];auto prev=c.seen.load(std::memory_order_acquire);
   if(!fresh(prev,uint32_t(prev>>32),now,1500)&&c.seen.compare_exchange_strong(prev,wanted,std::memory_order_acq_rel))return;
  }
 }
 // The positive native flag is exactly the same per-entity evidence
 // used by the shift/pop detour. It is not enough on its own to authorize
 // a previously unknown vehicle (e.g. OEM backfires).
 bool previously_confirmed(uint64_t id,uint32_t now) const noexcept {
  if(!id||id>0x100000000ull)return false;
  const auto raw=uint32_t(id-1);
  for(unsigned probe=0;probe<4;++probe){
   const auto& c=cells[(index(raw)+probe)&(N-1)];
   if(fresh(c.seen.load(std::memory_order_acquire),raw,now,1500)&&
      fresh(c.confirmed.load(std::memory_order_acquire),raw,now,proofAge))return true;
  }
  return false;
 }
 void observe_native(uint64_t id,uint32_t now,bool tuned) noexcept {
  if(!id||id>0x100000000ull)return;
  const auto raw=uint32_t(id-1);
  for(unsigned probe=0;probe<4;++probe){
   auto& c=cells[(index(raw)+probe)&(N-1)];
   if(fresh(c.seen.load(std::memory_order_acquire),raw,now,1500)){
    c.native.store((stamp(raw,now)&~1ull)|uint64_t(tuned),std::memory_order_release);
    return;
   }
  }
 }
 static bool native_positive(const Cell& c,uint32_t raw,uint32_t now) noexcept {
  const auto n=c.native.load(std::memory_order_acquire);
  return fresh(n,raw,now,nativeAge)&&(n&1u);
 }
 static bool permitted(const Cell& c,uint32_t raw,uint32_t now) noexcept {
  if(!fresh(c.seen.load(std::memory_order_acquire),raw,now,1500))return false;
  const auto d=c.decision.load(std::memory_order_acquire);
  if(fresh(d,raw,now,750)&&(d&1u))return true;
  // Native corroboration must be fresh AND already physically confirmed
  // for this full ECS generation. A hard denial erases this proof.
  return fresh(c.confirmed.load(std::memory_order_acquire),raw,now,proofAge)&&native_positive(c,raw,now);
 }
 bool authorized(uint64_t id,uint32_t now) const noexcept {
  if(!id||id>0x100000000ull)return false;
  const auto raw=uint32_t(id-1);
  for(unsigned probe=0;probe<4;++probe)
   if(permitted(cells[(index(raw)+probe)&(N-1)],raw,now))return true;
  return false;
 }
 // Only the physical inspection thread commits workshop evidence.
 // Keep known installed parts through missing reads, but immediately
 // discard the proof for a verified non-linked replacement/non-road class.
 bool publish(Cell& c,uint32_t raw,uint32_t now,Inspection result) noexcept {
  checked++;
  if(uint32_t(c.seen.load(std::memory_order_acquire)>>32)!=raw)return false;
  bool yes=result==Inspection::tuned;
  if(result==Inspection::tuned)c.confirmed.store(stamp(raw,now),std::memory_order_release);
  else if(result==Inspection::rejected){
   c.confirmed.store(0,std::memory_order_release);
   hardDenied++;
  }else{
   missing++;
   if(fresh(c.confirmed.load(std::memory_order_acquire),raw,now,proofAge)&&native_positive(c,raw,now)){
    c.confirmed.store(stamp(raw,now),std::memory_order_release);
    bridged++;
   }
  }
  // Store only the physical result, NEVER a cached native-derived true.
  // Native false/stale thus stops the bridge immediately.
  c.decision.store((stamp(raw,now)&~1ull)|uint64_t(yes),std::memory_order_release);
  if(permitted(c,raw,now)){accepted++;return true;}
  denied++;return false;
 }
 // The newly occupied vehicle must not wait behind the round-robin
 // scan of traffic. Refresh its own cell immediately (still script thread,
 // same full generation and physical workshop item verification).
 template<class Check> bool prioritize(uint64_t id,uint32_t now,Check check) noexcept {
  if(!id||id>0x100000000ull)return false;
  observe(id,now);
  const auto raw=uint32_t(id-1);
  for(unsigned probe=0;probe<4;++probe){
   auto& c=cells[(index(raw)+probe)&(N-1)];
   const auto s=c.seen.load(std::memory_order_acquire);
   if(!fresh(s,raw,now,1500))continue;
   const auto d=c.decision.load(std::memory_order_acquire);
   if(fresh(d,raw,now,125))return permitted(c,raw,now);
   return publish(c,raw,now,inspection(check(raw)));
  }
  return false;
 }
 template<class Check> void refresh(uint32_t now,Check check,unsigned budget=96) noexcept {
  for(unsigned i=0;i<N&&budget;++i){
   auto& c=cells[cursor++&(N-1)];
   auto s=c.seen.load(std::memory_order_acquire);
   auto raw=uint32_t(s>>32);
   if(!fresh(s,raw,now,1500))continue;
   auto d=c.decision.load(std::memory_order_acquire);
   if(fresh(d,raw,now,125))continue;
   --budget;publish(c,raw,now,inspection(check(raw)));
  }
 }
};
}
