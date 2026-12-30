#pragma once
#include "FlameIdentity.h"
#include <array>
namespace QualyFlames {
// Script-thread state. Remember only previously verified full ECS IDs.
// An uncertain seat/handle read suspends playback, not the permission.
// Returning to the same actual driver seat restores it without restarting.
struct ExhaustRetention {
 struct Record{Identity id=0;uint64_t model=0,seen=0;};
 std::array<Record,4> saved{};
 Identity owner=0;
 uint64_t model=0;
 static constexpr uint64_t ttl=300000;
 void clear() noexcept {saved={};owner=0;model=0;allowed=false;suspended=false;}
 void forget(Identity id) noexcept {
  for(auto& r:saved)if(r.id==id)r={};
  if(owner==id)allowed=false;
 }
 void driving(Identity current,uint64_t currentModel,uint64_t checked,uint64_t now=0) noexcept {
  if(!current||!currentModel){suspend();return;}
  owner=current;model=currentModel;suspended=false;allowed=false;
  for(auto& r:saved){
   if(r.id&&(now-r.seen>ttl))r={};
   if(r.id==current&&r.model!=currentModel)r={};
   if(r.id==current&&r.model==currentModel){allowed=true;r.seen=now;}
  }
  if(checked&&(checked>>1)==current){
   if(!(checked&1)){forget(current);return;}
   allowed=true;
   Record* cell=&saved[0];
   for(auto& r:saved){if(r.id==current){cell=&r;break;}if(!r.id||r.seen<cell->seen)cell=&r;}
   *cell={current,currentModel,now};
  }
 }
 void suspend() noexcept {suspended=true;}
 void parked(bool valid) noexcept {
  if(!valid){forget(owner);suspend();}else suspended=false;
 }
 uint64_t authorized_model() const noexcept{return owner&&allowed&&!suspended?model:0;}
 bool remembered(Identity id,uint64_t m,uint64_t now) const noexcept {
  for(const auto& r:saved)if(r.id==id&&r.model==m&&now-r.seen<=ttl)return true;
  return false;
 }
private:
 bool allowed=false,suspended=false;
};
}
