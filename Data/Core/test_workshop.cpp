#include "pops/WorkshopSelection.h"
#include <initializer_list>
#include <cassert>
#include <cstdio>
using namespace QualyFlames;
int main(){
 static_assert(sizeof(LinkedExhaustItems)/sizeof(*LinkedExhaustItems)==545);
 static_assert(modified_exhaust(0xB47B81B0u));
 static_assert(modified_exhaust(0x357E30D2u));
 static_assert(!modified_exhaust(0u)&&!modified_exhaust(UINT32_MAX));
 static_assert(!modified_exhaust(0xCE75D63Bu)&&!modified_exhaust(0xE9071E94u));
 static_assert(!modified_exhaust(0x12345678u));
 unsigned zeroMasks=0;
 for(size_t i=0;i<545;++i){
   if(i)assert(LinkedExhaustItems[i-1]<LinkedExhaustItems[i]);
   assert(modified_exhaust(LinkedExhaustItems[i]));
   auto* p=lookup(LinkedExhaustItems[i],PartBoneMasks);
   assert(p);if(!p->value)++zeroMasks;
 }
 assert(zeroMasks>100);
 std::printf("Linked aftermarket items: 545; without excluded bones: %u\n",zeroMasks);
 static_assert(sizeof(OutletHashes)/sizeof(*OutletHashes)==22);
 constexpr uint32_t stock=5, mod=(1u<<11)|(1u<<12);
 assert(OutletHashes[11]==0xaec4534a);
 assert(OutletHashes[12]==0x4e0d7eac);
 assert(select_outlets(0,stock|mod)==stock);
 // All seven Caracara exhaust items explicitly list the two original tips.
 for(auto item:{0x8452851cu,0x92b421dfu,0xdef7ba65u,0xb51766a5u,0x24e74617u,0x466887fdu,0x875109d1u}){
  assert(lookup(item,PartBoneMasks)->value==5);
  assert(select_outlets(item,stock|mod)==mod);
  assert(select_outlets(item,stock)==0);
 }
 assert(select_outlets(0x12345678,stock|mod)==mod);
 assert(select_outlets(0x12345678,stock)==0);
 assert(!workshop_color(0x754630e6).tint);
 assert(!workshop_color(0x23546542).tint);
 assert(!workshop_color(0x12345678).tint);
 constexpr auto c=workshop_color(0x4b04cc43);
 static_assert(c.tint&&c.r==142&&c.g==0&&c.b==255);
 static_assert(workshop_color(0x8c94ad51).r==255);
 static_assert(workshop_color(0x5760579b).b==255);
 puts("PASS: both outlet families, Caracara factory exclusions, safe fallback, original workshop color lookup.");
}
