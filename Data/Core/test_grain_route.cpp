#include "dsp/grain_route.hpp"
#include <cassert>
#include <iostream>
int main(){
 GrainRoute::Routes<> r;
 uint64_t ids[5]={1,2,3,4,5};
 for(unsigned i=0;i<5;i++){
  BaseMix::Command c{};c.header=0x06000032u|(123u<<11);c.hash=0x28f9f9ec;c.selector=1;c.value=.25f;c.flag=1;
  assert(GrainRoute::adjust(c,3.f,true)==.75f);
  assert(GrainRoute::adjust(c,3.f,false)==.25f);
  assert(GrainRoute::adjust(c,3.f,true)==.75f);
  c.selector=2;assert(GrainRoute::adjust(c,3.f,true)==.25f);
  c.selector=3;c.value=0;assert(GrainRoute::adjust(c,3.f,true)==0);
  r.note(ids[i],100+i,200+i,10);
 }
 for(unsigned i=0;i<5;i++)assert(r.get(ids[i],310).token==100+i);
 assert(!r.get(6,310).entity&&!r.get(1,311).entity);
 r.note(1,200,300,320);assert(r.get(1,320).token==200&&r.get(1,320).count==1);
 r.note(2,101,201,320);assert(r.get(2,320).count==2);
 BaseMix::Command c{};c.header=0x06000032u|(123u<<11);c.hash=0x28f9f9ec;c.selector=5;c.value=.5f;
 assert(GrainRoute::adjust(c,2,true)==1.f);
 c.selector=0x85;assert(GrainRoute::adjust(c,2,true)==.5f);
 std::cout<<"PASS five independent native generations, exact exhaust layer command, stock rejection, expiry, regeneration, no accumulation\n";
}
