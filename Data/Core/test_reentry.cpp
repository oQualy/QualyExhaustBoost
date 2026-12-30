#include "pops/ExhaustRetention.h"
#include "dsp/voice_cache.hpp"
#include <cassert>
#include <cstdio>
using namespace QualyFlames;
struct Voice {void* key=nullptr;int slot=0;};
int main(){
 const auto comet=identity(0x01C4007E),other=identity(0x02440008),reused=identity(0x0204007E);
 const uint64_t m=0xF061C09618DF81F2ull, n=0x321B763D05866BADull;
 ExhaustRetention r;
 r.driving(comet,m,0);assert(!r.authorized_model());
 r.driving(comet,m,(comet<<1)|1);assert(r.authorized_model()==m);
 r.parked(true);assert(r.authorized_model()==m); // opening NPC door but not driving
 r.driving(comet,m,0);assert(r.authorized_model()==m); // same ECS, no engine restart
 r.driving(comet,m,comet<<1);assert(!r.authorized_model()); // standard exhaust
 r.driving(comet,m,(comet<<1)|1);r.parked(false);assert(!r.authorized_model()); // stolen/despawned
 r.driving(comet,m,(comet<<1)|1);
 r.driving(other,n,(comet<<1)|1);assert(!r.authorized_model()); // no copied permission
 r.driving(other,n,(other<<1)|1);assert(r.authorized_model()==n);
 r.driving(reused,n,(other<<1)|1);assert(!r.authorized_model());
 r.clear();assert(!r.authorized_model());
 // Repro: unlock/enter animation for another car, transient resolver
 // failures, then return to the original running Comet with no new check.
 r.driving(comet,m,(comet<<1)|1,1000);
 r.suspend();assert(!r.authorized_model());
 r.driving(other,n,0,2000);assert(!r.authorized_model());
 r.suspend();r.driving(comet,m,0,3500);assert(r.authorized_model()==m);
 r.driving(comet,m,comet<<1,3600);assert(!r.authorized_model());
 r.suspend();r.driving(comet,m,0,4000);assert(!r.authorized_model());
 r.driving(comet,m,(comet<<1)|1,5000);
 r.suspend();r.driving(reused,m,0,6000);assert(!r.authorized_model());
 r.driving(comet,m,0,305001);assert(!r.authorized_model());
 // Positive theft/occupancy revokes the remembered identity immediately.
 r.driving(comet,m,(comet<<1)|1,400000);r.parked(false);
 r.driving(comet,m,0,400100);assert(!r.authorized_model());
 VoiceCache<Voice,1,4> c;
 auto a=reinterpret_cast<void*>(0x10),b=reinterpret_cast<void*>(0x20),d=reinterpret_cast<void*>(0x30);
 c.record(a,true)->slot=42;c.record(b,true)->slot=17;
 for(uintptr_t v=0x100;v<0x10000;v+=16)assert(!c.record(reinterpret_cast<void*>(v),false));
 assert(c.find(a)->slot==42&&c.find(b)->slot==17);
 c.record(d,true)->slot=3;assert(c.find(a)->slot==42);
 // A new unknown request on an existing voice must allow its slot to be cleared.
 c.record(a,false)->slot=0;assert(c.find(a)->slot==0);
 // Active loop (no new queue) must survive churn in the same bucket.
 c.record(a,true)->slot=42;
 for(uintptr_t v=0x100;v<0x10000;v+=16){
  assert(c.find(a)&&c.find(a)->slot==42);
  c.record(reinterpret_cast<void*>(v),true)->slot=1;
 }
 assert(c.find(a)&&c.find(a)->slot==42);
 LiveVoiceCache<Voice,1024> live;
 live.record(a,true)->slot=77;
 for(uintptr_t v=0x100;v<0x2100;v+=16)live.record(reinterpret_cast<void*>(v),true)->slot=3;
 assert(live.find(a)&&live.find(a)->slot==77);
 live.erase(a);assert(!live.find(a));
 assert(!live.record(a,false));assert(live.record(a,true)->slot==0);
 VoiceGeneration ids;
 const auto before=ids.issue(),after=ids.issue();
 assert(VoiceGeneration::same(before,before)&&!VoiceGeneration::same(before,after));
 assert(!VoiceGeneration::same(0,0));
 puts("PASS: parked Comet, same ECS reentry, revocation, NPC/other model, reused generation, cache collision and unknown PCM.");
}
