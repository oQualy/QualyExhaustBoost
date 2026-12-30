#include "pops/ExhaustFleet.h"
#include "dsp/road_owners.hpp"
#include <cassert>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include <cstdio>
using namespace QualyFlames;
int main(){
 ExhaustFleet<int> fleet;
 fleet.remember(1,100,1,100);fleet.remember(2,200,2,100);fleet.remember(3,300,3,100);
 auto check=[](const auto& r){return r.handle<3?1:0;};
 fleet.refresh(0,check,200000);
 auto models=fleet.refresh(0,check,400000);
 assert(((models[0]==100&&models[1]==200)||(models[0]==200&&models[1]==100))&&!models[2]);assert(!fleet.contains(3,300));
 assert(fleet.contains(1,100)&&fleet.contains(2,200));
 const std::unordered_map<uint64_t,std::unordered_set<uint32_t>> ownership{{100,{10,11}},{200,{10,12}}};
 RoadOwners shared;shared.add(std::vector<uint32_t>{10});
 auto first=retain_road(shared,ownership,{},100,models.data(),2);
 assert(first.model==100&&first.bank==10);
 auto switched=retain_road(shared,ownership,first,200,models.data(),2);
 assert(switched.model==100&&switched.bank==10);
 fleet.forget(1);models=fleet.refresh(0,check,400001);
 auto revoked=retain_road(shared,ownership,first,200,models.data(),1);
 assert(revoked.model==200);
 RoadOwners unrelated;unrelated.add(std::vector<uint32_t>{99});
 assert(!retain_road(unrelated,ownership,first,200,models.data(),1).model);
 puts("PASS: live parked vehicles stay authorized, dormant expires, shared-bank voice does not switch model, revocation and unrelated-bank refusal.");
}
