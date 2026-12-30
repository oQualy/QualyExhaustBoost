#include "pops/FlameIdentity.h"
#include <cassert>
#include <cstdio>
using namespace QualyFlames;
int main(){
 for(uint32_t k=0;k<32;k++){
  uint32_t raw=(k<<17)|0x5ab;
  auto id=identity(raw);
  assert(follows(id,id)&&!follows(id,0)&&!follows(id,identity(raw+1)));
  const auto ev=event_stamp(id,12345);
  assert(fresh_event(ev,id,12345)&&fresh_event(ev,id,12525));
  assert(!fresh_event(ev,id,12526)&&!fresh_event(ev,identity(raw+1),12346));
 }
 assert(identity(0)!=0&&identity(0xffffffff)!=0);
 assert(!fresh_event(0,identity(0),10));
 assert(fresh_event(event_stamp(identity(2),0xfffffff0),identity(2),0x20));
 puts("PASS: 32 ECS archetypes, exact matching, expiry, vehicle switch, clock wrap.");
}
