#pragma once
#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
// Caller serializes key changes and value access. Read hits refresh LRU
// atomically even while the road DSP is temporarily bypassed. A living
// loop must not be treated as abandoned just because it was enqueued once.
template<class Voice,size_t Buckets=2048,size_t Ways=4>
struct VoiceCache {
 struct Node {Voice value{};std::atomic<uint64_t> stamp{0};};
 std::array<std::array<Node,Ways>,Buckets> buckets{};
 std::atomic<uint64_t> clock{0};
 auto& bucket(void* obj) noexcept {
  const auto key=reinterpret_cast<uintptr_t>(obj)>>4;
  return buckets[(key^(key>>11)^(key>>23))%Buckets];
 }
 void touch(Node& n) noexcept {n.stamp.store(clock.fetch_add(1,std::memory_order_relaxed)+1,std::memory_order_relaxed);}
 Voice* find(void* obj) noexcept {
  for(auto& n:bucket(obj))if(n.value.key==obj){touch(n);return &n.value;}
  return nullptr;
 }
 Voice* record(void* obj,bool identified) noexcept {
  auto& b=bucket(obj);Node* chosen=nullptr;
  for(auto& n:b)if(n.value.key==obj){touch(n);return &n.value;}
  if(!identified)return nullptr;
  for(auto& n:b)if(!chosen||n.stamp.load(std::memory_order_relaxed)<chosen->stamp.load(std::memory_order_relaxed))chosen=&n;
  chosen->value=Voice{};chosen->value.key=obj;touch(*chosen);return &chosen->value;
 }
};


// Native decoder slots reuse the same voice number. State from an earlier
// ring write must never overwrite the state of a newly queued generation.
struct VoiceGeneration {
 std::atomic<uint64_t> next{0};
 uint64_t issue() noexcept {return next.fetch_add(1,std::memory_order_relaxed)+1;}
 static constexpr bool same(uint64_t observed,uint64_t current) noexcept {
  return observed!=0&&observed==current;
 }
};

// Live native decoder records are retired by their slot lifecycle, not LRU.
#include <unordered_map>
template<class Voice,size_t Limit=8192>
struct LiveVoiceCache {
 std::unordered_map<void*,Voice> values;
 Voice* find(void* key) noexcept {
  auto it=values.find(key);return it==values.end()?nullptr:&it->second;
 }
 Voice* record(void* key,bool identified) noexcept {
  if(auto* old=find(key))return old;
  if(!identified||values.size()>=Limit)return nullptr;
  try {auto& v=values.try_emplace(key).first->second;v.key=key;return &v;}catch(...){return nullptr;}
 }
 void erase(void* key) noexcept {values.erase(key);}
};
