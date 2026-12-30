#include "pops/ExhaustFleet.h"
#include "pops/LiftOff.h"
#include "dsp/road_owners.hpp"
#include <cassert>
#include <unordered_set>
#include <unordered_map>
#include <vector>
#include <cstdio>
using namespace QualyFlames;
int main(){
 ExhaustFleet<int> f;FleetSnapshot<> snapshot;uint64_t out[32]{};
 auto check=[](const auto& r){return r.handle==4?-1:r.handle==5?0:1;};
 f.remember(101,1001,1,1);f.remember(102,1002,2,2);f.remember(103,1003,3,3);
 snapshot.publish(f.refresh(103,check));assert(snapshot.read(out,32)==3);
 snapshot.publish(f.refresh(0,check));assert(snapshot.read(out,32)==3);
 assert(f.contains(101,1001)&&f.contains(102,1002)&&f.contains(103,1003));
 RoadOwners q;assert(q.add(std::vector<uint32_t>{77}));
 assert(q.select(std::unordered_set<uint32_t>{77})==77);
 assert(!q.select(std::unordered_set<uint32_t>{78}));
 const std::unordered_map<uint64_t,std::unordered_set<uint32_t>> models{{1001,{77}},{1002,{78}},{1003,{79}}};
 for(unsigned i=0;i<3;i++){
  q.add(std::vector<uint32_t>{77+i});
  assert(select_road(q,models,1003,out,3).model==1001+i);
  assert(select_road(q,models,0,out,3).model==1001+i);
 }
 q.add(std::vector<uint32_t>{99});assert(!select_road(q,models,1003,out,3).model);
 f.remember(104,1004,4,4);f.remember(105,1005,5,5);
 snapshot.publish(f.refresh(0,check));assert(snapshot.read(out,32)==3);
 assert(!f.contains(104,1004)&&f.contains(105,1005));
 f.forget(101);snapshot.publish(f.refresh(102,check));assert(snapshot.read(out,32)==2);
 f.remember(102,1002,2,500000);assert(f.contains(102,1002));
 f.remember(106,1002,6,6);snapshot.publish(f.refresh(106,check));assert(snapshot.read(out,32)==2);
 LiftState lift;unsigned fires=0;
 for(uint64_t t=100;t<=1400;t+=50)fires+=lift.step(t,2,.75f,t<450?.8f:0.f,true);
 assert(fires==1);
 puts("PASS: three running cars, leaving all seats, revocation, dormant car, shared model, late return, moderate lift.");
}
