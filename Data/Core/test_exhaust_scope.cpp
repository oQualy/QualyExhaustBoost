#include "pops/ExhaustScope.h"
#include "pops/RoadWorkshopModels.h"
#include "pops/WorkshopSelection.h"
#include <cassert>
#include <iostream>
int main(){
 ExhaustScope::Registry<> r;
 // Prioritize a second vehicle even while the first is still observed;
 // no round-robin tick or old-vehicle invalidation is required.
 ExhaustScope::Registry<> priority;
 auto permitted=[](uint32_t raw){return raw==11||raw==22;};
 assert(priority.prioritize(12,100,permitted));
 assert(priority.prioritize(23,101,permitted));
 assert(priority.authorized(12,101)&&priority.authorized(23,101));
 assert(!priority.prioritize(45,102,permitted)&&!priority.authorized(45,102));
 assert(priority.prioritize(12,300,permitted)&&priority.authorized(23,300));
 assert(!priority.prioritize(23,301,[](uint32_t){return false;}));
 assert(priority.authorized(12,301)&&!priority.authorized(23,301));
 auto check=[](uint32_t raw){return raw==11||raw==22||raw==33;};
 for(auto id:{12ull,23ull,34ull,45ull})r.observe(id,100);
 assert(!r.authorized(12,100));
 r.refresh(100,check);
 assert(r.authorized(12,100)&&r.authorized(23,100)&&r.authorized(34,100)&&!r.authorized(45,100));
 // Reentry and near-by car don't enter the decision.
 r.observe(23,200);r.observe(34,200);r.refresh(250,check);
 assert(r.authorized(12,250)&&r.authorized(23,250)&&r.authorized(34,250));
 r.refresh(400,[](uint32_t raw){return raw==22||raw==33;});
 assert(!r.authorized(12,400)&&r.authorized(23,400));
 assert(!r.authorized(23,2000));
 // Recycled slot, different entity/generation cannot get old authorization.
 unsigned raw=22;unsigned other=raw+1;
 while(r.index(raw)!=r.index(other))++other;
 r.observe(uint64_t(other)+1,450);
 assert(r.authorized(23,450)&&!r.authorized(uint64_t(other)+1,450));
 r.refresh(450,check);assert(!r.authorized(uint64_t(other)+1,450)&&r.authorized(23,450));
 assert(ExhaustScope::road_model(0xc5dfeb180225a12aull));
 assert(!ExhaustScope::road_model(0x684a6b97b6b0ac27ull));
 assert(QualyFlames::lookup(0xdef7ba65u,QualyFlames::PartBoneMasks)->value==5);
 std::cout<<"PASS: independent concurrent entities, NPC eligible, stock denied, recycle, expiration, verified road model table\n";
}
