#pragma once
#include <array>
#include <cstdint>
namespace GraphScope {
struct Binding {
 uintptr_t entries=0,child=0;
 uint64_t entity=0,token=0,seen=0;
 uint32_t count=0;
 uint16_t full=0xffff;
 bool direct=false,ambiguous=false;
 bool valid(uint64_t now) const noexcept {
  return entries&&child&&entity&&token&&count&&full!=0xffff&&now>=seen&&now-seen<=250;
 }
};
struct Table {
 std::array<Binding,64> slots{};
 void observe(unsigned slot,Binding b) noexcept {
  if(slot>=slots.size()||!b.valid(b.seen))return;
  auto& old=slots[slot];
  if(old.valid(b.seen)&&old.full==b.full&&old.token==b.token&&old.child==b.child){
   b.ambiguous=old.ambiguous||old.entity!=b.entity;
  }
  old=b;
 }
 Binding find(unsigned slot,uint16_t full,uintptr_t entries,uint32_t count,uint64_t now) const noexcept {
  if(slot>=slots.size())return {};
  const auto& b=slots[slot];
  if(!b.valid(now)||b.ambiguous||b.direct||b.full!=full||b.entries!=entries||b.count!=count)return {};
  return b;
 }
};
}
