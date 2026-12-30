#include "dsp/exhaust_emitters.hpp"
#include <cassert>
int main(){
 using namespace ExhaustEmitters;
 Table<> t;
 // Five independently active tuned entities and their two crossfade voices,
 // plus the direct exhaust root. Only the primary lane is amplified.
 for(unsigned e=1;e<=5;++e){
  t.observe({0x10000+e*0x100,0x30000+e*0x100,e*10,e,100,Route::direct});
  t.observe({0x20000+e*0x100,0x30000+e*0x100,e*10+1,e,100,Route::graph0});
  t.observe({0x21000+e*0x100,0x30000+e*0x100,e*10+2,e,100,Route::graph1});
 }
 for(unsigned e=1;e<=5;++e){
  auto a=t.get(0x20000+e*0x100,200),b=t.get(0x21000+e*0x100,200);
  assert(a.entity==e&&b.entity==e&&a.token!=b.token);
  // Actual main lane gains for five tuned vehicles, both alternate roots
  // and their direct root. Native secondary dB never gets another boost.
  for(auto r:{a,b,t.get(0x10000+e*0x100,200)}){
   assert(r.entity==e);
   Lanes before{-6,2,-9},native{-10,8,-12};
   auto out=apply(before,native,9,true,true,true);
   assert(out.main==-1&&out.secondary==8&&out.parallel==-3);
  }
 }
 Lanes before{0,3,0},native{4,8,1};
 assert(apply(before,native,9,false,true,true).main==4);
 assert(apply(before,native,9,true,false,true).main==4);
 assert(apply(before,{-100,8,-100},9,true,true,true).main==-100);
 auto bounded=apply(before,native,40,true,true,false);
 assert(bounded.main==17.5f&&bounded.secondary==8&&bounded.parallel==1);
 assert(!t.get(0x20100,601).entity);
 t.observe({0x20100,0x41000,101,9,602,Route::graph0});
 assert(t.get(0x20100,602).entity==9);
 t.observe({0x20100,0x42000,101,10,603,Route::graph1});
 assert(!t.get(0x20100,603).entity);
 t.observe({0x20100,0x43000,102,11,604,Route::graph1});
 assert(t.get(0x20100,604).entity==11);
}
