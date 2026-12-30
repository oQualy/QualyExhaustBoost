#include "dsp/source_registry.hpp"
#include <cassert>
#include <cstdio>
using namespace SourceRegistry;
int main(){
 Table<64> t;
 // Two cars, same bank, both started: one parent is allocated late.
 t.observe(0x1000,0x1000000001,101,true,10);
 t.observe(0x2000,0x2000000002,202,true,11);
 t.observe(0x3000,0x3000000003,202,false,12); // root only
 unsigned parentA=4,parentB=0xffff;
 uint64_t tokenA=0x1000000001,tokenB=0x2000000002;
 auto resolve=[&](unsigned parent) {
  return t.resolve_parent([&](const Source& s){
   return (s.voice==0x1000&&s.token==tokenA&&parentA==parent)||
          (s.voice==0x2000&&s.token==tokenB&&parentB==parent);
  });
 };
 assert(resolve(4).entity==101&&!resolve(9).voice);
 parentB=9;
 assert(resolve(9).entity==202&&resolve(4).entity==101);
 assert(t.find(0x3000)->entity==202&&!t.find(0x3000)->granular);
 // Reentry can happen long after the last observation; token still determines lifetime.
 assert(resolve(9).entity==202);
 // Old parent reused: generation check rejects old owner, no transfer.
 tokenA=99;
 assert(!resolve(4).voice);
 parentB=4;
 assert(resolve(4).entity==202);
 // Ambiguous live parents must be refused.
 tokenA=0x1000000001;
 assert(!resolve(4).voice);
 // Pointer recycling changes classification and owner.
 t.observe(0x2000,0x2000000004,303,false,99);
 assert(t.find(0x2000)->entity==303&&!t.find(0x2000)->granular);
 assert(resolve(4).entity==101);
 t.observe(0x2000,0x2000000004,303,true,100);
 t.observe(0x2000,0x2000000004,303,false,101);
 assert(t.find(0x2000)->granular);
 // Two live granular tokens may genuinely belong to the same entity.
 t.observe(0x4000,0x4000000000,101,true,102);
 auto sameOwner=t.resolve_parent([](const Source& s){return s.voice==0x1000||s.voice==0x4000;});
 assert(sameOwner.entity==101&&sameOwner.token==0x1000000001);
 assert(!t.resolve_parent([](const Source& s){return s.voice==0x1000||s.voice==0x2000;}).voice);
 puts("Source registry: PASS (simultaneous vehicles, late parent, generation reuse, ambiguity, roots)");
}
