#include "dsp/instance_mix.hpp"
#include "pops/ExhaustFleet.h"
#include <cassert>
#include <thread>
#include <iostream>
int main(){
 using namespace QualyFlames;
 ExhaustFleet<int> f;FleetSnapshot<> snap;
 f.remember(1,11,101,100);f.remember(2,11,102,100);f.remember(3,22,103,100);
 f.refresh(3,[](auto){return 1;},101);snap.publish(f.active_ids());
 auto authorized=[&](uint64_t id){uint64_t ids[32]{};auto n=snap.read(ids,32);return std::find(ids,ids+n,id)!=ids+n;};
 for(int db:{3,5,8}){
  float factor=std::pow(10.f,db/20.f);
  for(auto id:{1,2,3,4})for(unsigned l=0;l<6;l++)for(unsigned slot=0;slot<3;slot++){
   float v=InstanceMix::gain(.2f,l,slot,authorized(id),factor);
   float expectedExtra=std::pow(10.f, (l==5?2.f:4.f)*(db/8.f)/20.f);
   assert(std::abs(v-((id!=4&&InstanceMix::exhaust_layer(l,slot))?.2f*factor*expectedExtra:.2f))<1e-6f);
  }
 }
 // Return to vehicle #1 while #2 has another driver; third remains alive.
 f.refresh(1,[](auto r){return r.id==2?-1:1;},301);snap.publish(f.active_ids());
 assert(authorized(1)&&!authorized(2)&&authorized(3));
 f.refresh(0,[](auto r){return r.id==1?0:1;},500);snap.publish(f.active_ids());assert(!authorized(1)&&authorized(3));
 f.refresh(0,[](auto r){return r.id==1?0:1;},300502);snap.publish(f.active_ids());assert(!f.contains(1,11)&&authorized(3));
 f.remember(1,11,201,300600);f.refresh(1,[](auto){return 1;},300600);snap.publish(f.active_ids());assert(authorized(1));
 assert(InstanceMix::gain(0,1,0,true,2.f)==0);
 assert(InstanceMix::gain(.2f,1,0,true,1.f)==.2f);
 assert(InstanceMix::gain(.2f,1,0,true,2.5118864f)>.79f); // +12 dB
 assert(InstanceMix::gain(.2f,5,0,true,2.5118864f)>.63f); // +10 dB
 assert(InstanceMix::gain(.2f,2,0,true,2.5118864f)==.2f);
 assert(InstanceMix::gain(.2f,3,1,true,2.5118864f)==.2f);
 assert(InstanceMix::gain(3,1,0,true,2.f)==4);
 assert(InstanceMix::gain(5,1,0,true,2.f)==5);
 assert(InstanceMix::gain(1.4f,1,0,true,2.5118864f)==4.f);
 assert(InstanceMix::turbo(-12,.5f,0,true,true,2)==-10);
 assert(InstanceMix::turbo(-12,.5f,.15f,true,true,2)==-10);
 assert(InstanceMix::turbo(-12,.5f,5.f,true,true,4)==-8);
 assert(InstanceMix::turbo(-12,.5f,.025f,true,true,2)>-12);
 assert(InstanceMix::turbo(-12,0,0,true,true,2)==-12);
 assert(InstanceMix::turbo(-12,.5f,0,true,false,2)==-12);
 assert(InstanceMix::turbo(-12,.5f,0,false,true,2)==-12);
 assert(InstanceMix::turbo(23,.5f,0,true,true,6)==24);
 std::atomic<bool> done{false};std::thread writer([&]{for(int i=0;i<10000;i++){std::array<uint64_t,32> a{};a[0]=i%2?1:3;a[1]=i%2?2:4;snap.publish(a);}done=true;});
 while(!done){uint64_t ids[32]{};auto n=snap.read(ids,32);if(n==2)assert((ids[0]==1&&ids[1]==2)||(ids[0]==3&&ids[1]==4)||(ids[0]==3&&ids[1]==1)||(ids[0]==1&&ids[1]==3));}
 writer.join();std::cout<<"PASS: scoped native layer gain for three vehicles, same-model vehicles, stock/unknown, removal, concurrent snapshot; turbo release predicates/range\n";
}
