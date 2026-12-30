#include "dsp/dumpvalve_state.hpp"
#include "dsp/opus_pop_state.hpp"
#include <cassert>
#include <iostream>
#include <unordered_map>
int main(){
 using namespace Dumpvalve;
 std::unordered_map<uint32_t,uint32_t> root_for;
 for(const auto& r:DumpvalveCatalog::roots)root_for.emplace(r.second,r.first);
 assert(root_for.size()==169);
 for(const auto& p:DumpvalveCatalog::pairs){
  assert(root_for.count(p.wave));
  assert(!OpusPop::pair(p.a,p.b));
  assert(pair(root_for[p.wave],p.a,p.b));
  assert(!pair(0,p.a,p.b));
 }
 auto p=DumpvalveCatalog::pairs.front();uint32_t root=root_for[p.wave];
 Event e{root,5,7,100};Stream s;
 s.submit(p.a,100,0,e,7,6,100);assert(!s.pending);
 s.submit(p.a,100,0,e,7,5,100);assert(s.pending);assert(!s.complete(p.a,0,7,5,101));
 s.submit(p.b,100,1,e,7,5,102);assert(s.pending&&s.eligible);assert(s.complete(p.b,1,7,5,103));
 float pcm[960];for(auto& x:pcm)x=.3f;
 assert(s.filter(pcm,960));assert(pcm[959]>.59f&&pcm[959]<=.3f*1.995263f);
 for(auto& x:pcm)x=.999f;assert(s.filter(pcm,960));for(auto x:pcm)assert(x==.999f);
 s.reset();s.submit(p.a,100,0,e,7,5,701);assert(!s.pending);
 s.submit(p.a,100,0,e,7,5,104);assert(!s.complete(p.a,0,7,6,105));
 std::cout<<"PASS: "<<root_for.size()<<" native waves; "<<DumpvalveCatalog::pairs.size()<<" exclusive pairs, root/vehicle/expiry checks, +6 dB cap, no added clipping.\n";
}
