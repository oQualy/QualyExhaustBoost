#include "dsp/graph_gain.hpp"
#include "dsp/live_wave_gain.hpp"
#include <cassert>
#include <cstdio>
int main(){
 using namespace GraphGainControl;
 Entry elegy{1,100,1000,2.5f},coquette{2,200,1000,1.8f};
 // Different vehicles remain independently audible, no gain on reuse.
 assert(repair(1.f,elegy,1,100,1001,true)==2.5f);
 assert(repair(.5f,coquette,2,200,1001,true)==1.8f);
 assert(repair(1.f,elegy,2,200,1001,true)==1.f);
 assert(repair(1.f,elegy,1,101,1001,true)==1.f);
 assert(repair(1.f,elegy,1,100,3001,true)==1.f);
 assert(repair(1.f,elegy,1,100,1001,false)==1.f);
 assert(repair(0.f,elegy,1,100,1001,true)==0.f);
 assert(repair(2.5f,elegy,1,100,1001,true)==2.5f);
 assert(repair(3.f,elegy,1,100,1001,true)==3.f);
 for(float a:{.2f,.8f})for(float b:{.3f,.7f}){
  float old=combined(a,b),boost=LiveWave::gain(old,9);
  assert(combined(a,boost)==boost);
 }
 puts("PASS: two independent live generations, alternate max, no double gain, expiry, stock and mute bypass");
}
