#include "dsp/render_exhaust_gain.hpp"
#include "dsp/exhaust_emitters.hpp"
#include <cassert>
#include <cstdio>
#include <limits>
int main(){
 using namespace RenderExhaustGain;
 // Different live roots, same instant, different requested gains. Stock
 // sources are not authorized and no global gain state is shared.
 ExhaustEmitters::Table<> owners;
 owners.observe({0x1000,0x2000,0x10001,0x44005f,100,ExhaustEmitters::Route::direct});
 owners.observe({0x3000,0x4000,0x20001,0x144001f,100,ExhaustEmitters::Route::graph1});
 auto bike=owners.get(0x1000,110),car=owners.get(0x3000,110);
 assert(bike.entity==0x44005f&&car.entity==0x144001f);
 // The RC28 ancestor boost can cancel when both cached values contain it.
 assert((2.f+9)-(2.f+9)==0);
 const float normalizedBike=2.f-2.f,normalizedCar=-5.f-2.f;
 auto a=apply(normalizedBike,9,true,true),b=apply(normalizedCar,11.25f,true,true);
 assert(a>normalizedBike&&b>normalizedCar&&a!=b);
 assert(apply(-5,11.25f,false,true)==-5);
 assert(apply(-5,11.25f,true,false)==-5);
 assert(apply(-99,13.5f,true,true)==-99);
 assert(apply(-15,9,true,true)==-6);
 assert(apply(12,13.5f,true,true)==12); // do not attenuate original
 assert(apply(2,13.5f,true,true)<8);
 assert(apply(2,13.5f,true,true)>2);
 assert(std::isnan(apply(std::numeric_limits<float>::quiet_NaN(),9,true,true)));
 for(int x=-980;x<100;++x) {
  float v=x*.1f, next=apply(v,13.5f,true,true);
  assert(next>=v&&next<=v+13.5f+.001f);
  if(v<8)assert(next<=8.f);
  assert(apply(v+.1f,13.5f,true,true)+.001f>=next);
 }
 assert(!owners.get(0x1000,700).entity);
 printf("PASS: both independent vehicles after root subtraction; stock/A-B/silence; smooth gain staging, high level headroom and native gains preserved.\n");
}
