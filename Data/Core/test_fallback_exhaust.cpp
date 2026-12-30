#include "dsp/fallback_exhaust.hpp"
#include "pops/ExhaustScope.h"
#include <cassert>
#include <cstdio>
int main(){
 ExhaustScope::Registry<64> r;
 const uint64_t player=201,second=202,npc=203,stock=204;
 for(auto id:{player,second,npc,stock})r.observe(id,100);
 r.refresh(100,[&](uint32_t raw){return raw!=stock-1;});
 auto a=[&](uint64_t id,bool map=false,bool enabled=true,uint32_t key=0xd166e54au){
  return FallbackExhaust::adjust(1.f,1.f,key,true,map,r.authorized(id,100),enabled,8);
 };
 assert(a(player)>2.8f&&a(second)==a(player)&&a(npc)==a(player));
 assert(a(stock)==1.f&&a(player,true)==1.f&&a(player,false,false)==1.f);
 assert(a(player,false,true,0xbfa241c1u)==1.f);
 assert(FallbackExhaust::adjust(2.f,1.f,0xd166e54a,true,false,true,true,8)==2.f);
 assert(FallbackExhaust::adjust(1.f,1.f,0xd166e54a,false,false,true,true,8)==1.f);
 assert(FallbackExhaust::adjust(1.f,1.f,0xd166e54a,true,false,true,true,8,{.75f,0.f,60},true)>a(player));
 assert(FallbackExhaust::adjust(1.f,1.f,0xd166e54a,true,false,true,true,8,{.75f,0.f,999},true)<a(player));
 puts("PASS: independent tuned player / secondary / traffic, stock bypass, no duplicate mapped gain, coast and rev-match.");
}
