#include "dsp/direct_write.hpp"
#include "dsp/exhaust_read_gain.hpp"
#include "pops/ExhaustScope.h"
#include <cassert>
#include <iostream>
#include <limits>
using namespace DirectWrite;
bool near(float a,float b){return std::abs(a-b)<0.001f;}
int main(){
 // ECS identities observed in the RC25 log, and synthetic independent voice
 // tokens/physical slots. Game ABI is NOT simulated by these unit tests.
 const Target doubleT{1,101,1001,0x440060,0x100001};
 const Target coquette{2,102,1002,0x104011d,0x100002};
 const Target sameModel{3,103,1003,0xc4004e,0x100003};
 const Target bike{4,104,1004,0xc4002c,0x100004};
 const Target stock{5,105,1005,0x440034,0x100005};
 Tickets<> t; Stats<> stats;
 ExhaustScope::Registry<> registry;
 for(auto x:{doubleT,coquette,sameModel,bike,stock})registry.observe(x.entity,100);
 registry.refresh(100,[&](uint32_t raw){return uint64_t(raw)+1!=stock.entity;});
 ExhaustReadGain::Pool<> states;
 const Target fleet[]={doubleT,coquette,sameModel,bike,stock};
 float expected[5]{};
 // Interleave all individual gain reads before any write; the current driver
 // is intentionally absent. Then run writes in a different order.
 for(int pass=0;pass<80;pass++){
  const uint64_t now=100+uint64_t(pass)*10;
  for(auto x:fleet)registry.observe(x.entity,uint32_t(now));
  registry.refresh(uint32_t(now),[&](uint32_t raw){return uint64_t(raw)+1!=stock.entity;});
  for(unsigned i=0;i<5;i++){
   const bool auth=registry.authorized(fleet[i].entity,uint32_t(now));
   const float native=.30f+.1f*i;
   const auto gain=states.get(fleet[i].entity,now).update(fleet[i].entity,now,0xd166e54a,native,8,auth,true,true,{.6f,.9f},i==1);
   expected[i]=delta(native,gain.gain);
   assert(t.offer(fleet[i],now,1,expected[i])==(i<4));
  }
  for(unsigned i:{2u,0u,4u,3u,1u}){
   const auto extra=t.consume(fleet[i],now+1,1);
   assert(near(extra,expected[i]));
   const float native=2.f+float(i);
   const auto out=apply(native,extra,registry.authorized(fleet[i].entity,uint32_t(now+1)),true);
   assert(near(out,native+expected[i]));
   stats.note(fleet[i],now+1,native,out);
   assert(t.consume(fleet[i],now+1,1)==0.f); // cannot double-apply
  }
 }
 unsigned boosted=0,unchanged=0;
 for(auto& r:stats.entries)if(r.target.valid()){
  if(r.target.entity==stock.entity){assert(r.boosted==0&&r.writes==80);unchanged++;}
  else{assert(r.boosted==80&&r.writes==80);boosted++;}
 }
 assert(boosted==4&&unchanged==1);
 // Generation, target, component and ECS mismatch must fail closed.
 assert(t.offer(bike,1000,1,9));
 auto replaced=bike;replaced.token++;replaced.voice++;replaced.address++;
 assert(t.consume(replaced,1001,1)==0);
 assert(t.offer(replaced,1001,1,9));
 assert(t.consume(replaced,1002,1)==9);
 assert(t.offer(doubleT,1000,1,9));
 auto wrong=doubleT;wrong.entity=coquette.entity;
 assert(t.consume(wrong,1001,1)==0);
 assert(t.offer(doubleT,1000,1,9));assert(t.consume(doubleT,1201,1)==0);
 assert(t.offer(doubleT,1300,1,9));assert(t.consume(doubleT,1301,2)==0);
 assert(apply(5.f,9.f,true,false)==5.f);
 assert(apply(5.f,9.f,false,true)==5.f);
 assert(apply(-99.f,9.f,true,true)==-99.f);
 assert(near(apply(3.f,20.f,true,true),16.5f));
 assert(apply(3.f,std::numeric_limits<float>::quiet_NaN(),true,true)==3.f);
 // Capacity exhaustion preserves an existing ticket and signals scalar fallback.
 Tickets<2> small;assert(small.offer(doubleT,1,1,9));assert(small.offer(coquette,1,1,5));
 assert(!small.offer(bike,2,1,9));assert(small.consume(doubleT,3,1)==9);
 assert(small.consume(coquette,3,1)==5);
 // The exact nominal profile ratio is preserved under the dB transformation.
 assert(near(delta(.4f,.4f*std::pow(10.f,9.f/20.f)),9.f));
 std::cout<<"PASS: 4 independently boosted vehicles + stock in 80 interleaved frames; per-target one-shot, reentry, epoch, capacity, mute and profile parity\n";
}
