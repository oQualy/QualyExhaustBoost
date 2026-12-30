#include "dsp/independent_granular.hpp"
#include "dsp/exhaust_emitters.hpp"
#include <cassert>
#include <cstdio>
#include <limits>
int main(){
 using namespace IndependentGranular;
 assert(slots_distinct(7,8)&&slots_distinct(7,noSlot)&&slots_distinct(noSlot,noSlot));
 assert(!slots_distinct(7,7));
 assert(eligible(true,true,true,true,1,0));
 assert(eligible(true,true,true,true,3,0));
 assert(eligible(true,true,true,true,5,0));
 for(unsigned i:{0,2,4,6})assert(!eligible(true,true,true,true,i,0));
 assert(!eligible(true,true,true,false,1,0));
 assert(!eligible(true,false,true,true,1,0));
 assert(!eligible(false,true,true,true,1,0));
 assert(!eligible(true,true,false,true,1,0));
 assert(!eligible(true,true,true,true,1,1));
 const float requested=9.f;
 const float bike=apply(.55f,requested),car=apply(.25f,11.25f);
 assert(bike>.55f&&car>.25f);
 assert(bike!=car);
 assert(apply(0,requested)==0&&apply(-1,requested)==-1);
 assert(apply(1,0)==1&&apply(2.6f,13.5f)==2.6f);
 for(float db=-40.f;db<7.9f;db+=.1f){
  const float v=std::pow(10.f,db/20.f);
  float out=apply(v,13.5f);
  assert(out>=v-.00001f&&20.f*std::log10(out)<=8.0001f);
  assert(20.f*std::log10(out/v)<=RenderExhaustGain::apply(0,13.5f,true,true)+.0001f);
 }
 // Fresh generations are independent (including same ECS after a fall).
 ExhaustEmitters::Table<> t;
 t.observe({0x1000,0x3000,1,100,1,ExhaustEmitters::Route::direct});
 t.observe({0x2000,0x4000,2,200,1,ExhaustEmitters::Route::graph1});
 assert(t.get(0x1000,2).entity==100&&t.get(0x2000,2).entity==200);
 t.observe({0x1000,0x3000,3,100,3,ExhaustEmitters::Route::direct});
 assert(t.get(0x1000,4).token==3&&t.get(0x2000,4).token==2);
 puts("PASS: independent exhaust layers, two vehicles, A/B, stock, slot overlap, headroom and generation replacement.");
}
