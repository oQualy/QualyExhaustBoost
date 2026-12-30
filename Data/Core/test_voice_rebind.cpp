#include "dsp/voice_rebind.hpp"
#include <cassert>
#include <cmath>
#include <iostream>
int main(){
 using namespace VoiceRebind;
 Table<> t;
 // Five simultaneous ECS owners, deliberately sharing the first table slot.
 uint64_t ids[5]={1};unsigned n=1;
 for(uint64_t x=2;n<5;x++)if(t.index(x)==t.index(ids[0]))ids[n++]=x;
 for(unsigned i=0;i<5;i++)t.put(ids[i],100,1.5f+i*.25f);
 for(unsigned i=0;i<5;i++){
  float ratio=0;
  assert(t.get(ids[i],2100,ratio)&&ratio==1.5f+i*.25f);
  assert(eligible(Direct::inactive,true,true,true,1,0));
  assert(eligible(Direct::inactive,true,true,true,3,0));
  assert(eligible(Direct::inactive,true,true,true,5,0));
  assert(apply(.25f,ratio)==.25f*ratio);
  assert(apply(.25f,ratio)==.25f*ratio); // native fresh sample, no accumulation
  assert(!t.get(ids[i],2101,ratio));
 }
 float ratio=0;
 assert(!t.get(ids[0]+(1ull<<32),101,ratio));
 assert(!eligible(Direct::active,true,true,true,1,0));
 assert(!eligible(Direct::unknown,true,true,true,1,0));
 assert(!eligible(Direct::inactive,false,true,true,1,0));
 assert(!eligible(Direct::inactive,true,false,true,1,0));
 assert(!eligible(Direct::inactive,true,true,false,1,0));
 assert(!eligible(Direct::inactive,true,true,true,2,0));
 assert(!eligible(Direct::inactive,true,true,true,1,1));
 assert(apply(0,3)==0&&apply(-1,3)==-1&&apply(1,100)==maxRatio);
 assert(apply(1,0)==1&&apply(1,NAN)==1);
 t.put(ids[0],4000,2.5f);assert(t.get(ids[0],4000,ratio)&&ratio==2.5f);
 // Other vehicles remain independent when the motorcycle is recreated.
 for(unsigned i=1;i<5;i++){t.put(ids[i],4000,1.25f);assert(t.get(ids[i],4000,ratio)&&ratio==1.25f);}
 assert(t.get(ids[0],4000,ratio)&&ratio==2.5f);
 std::cout<<"PASS: five colliding ECS owners, independent refresh, generation isolation, native route gates, expiry and no accumulation.\n";
}
