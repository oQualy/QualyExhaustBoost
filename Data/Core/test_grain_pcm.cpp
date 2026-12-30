#include "dsp/grain_pcm.hpp"
#include <cassert>
#include <cstdio>
#include <cstring>
int main(){
 using namespace GrainPCM;
 Table<64> map;
 Source moto{1,2,3,4,5},car{6,7,8,9,10};
 Record a{0x1000,11,12,13,moto,1,0,1},b{0x2000,21,22,23,car,1,1,3};
 map.bind(a);map.bind(b);
 assert(map.get(a.ring).source.same(moto)&&map.get(b.ring).source.same(car));
 // Shared decoder discovered without native release: fail closed.
 auto shared=b;shared.ring=a.ring;map.bind(shared);assert(!map.get(a.ring).valid());
 map.erase(a.ring);assert(!map.get(a.ring).valid());
 auto recreated=a;recreated.source.token=40;recreated.source.full=42;recreated.parent=60;recreated.subvoice=61;
 map.bind(recreated);assert(map.get(a.ring).source.same(recreated.source));
 assert(map.get(b.ring).source.same(car));
 int16_t x[]={1000,-1000,3000,-3000};auto g=apply(x,4,6.f);assert(g>1.58f&&g<1.59f);assert(x[0]==-x[1]&&x[2]==-x[3]);
 int16_t y[]={16000,-18000,22000,-22000};assert(apply(y,4,6.f)>1.f);assert(y[2]==28000&&y[3]==-28000);
 int16_t z[]={32767,-32768,16000,-1},orig[4];std::memcpy(orig,z,sizeof(z));assert(apply(z,4,6.f)==1.f&&!std::memcmp(orig,z,sizeof(z)));
 assert(apply(z,4,0.f)==1.f&&!std::memcmp(orig,z,sizeof(z)));
 // Physical source identification still distinguishes two entities if
 // the old logical map is unavailable or reuses an identifier.
 SourceTable<64> owners;
 moto.full=0xffff;moto.physical=31;moto.physicalVoice=100;
 car.full=0xffff;car.physical=32;car.physicalVoice=200;
 owners.bind(moto,1);owners.bind(car,1);
 assert(owners.get(moto.child).same(moto)&&owners.get(car.child).same(car));
 auto remap=moto;remap.physical=50;remap.physicalVoice=300;
 owners.bind(remap,2);assert(owners.get(moto.child).physical==50);
 assert(owners.get(car.child).physical==32);
 // Regular decoder starts unarmed, must prove real PCM read, then hands
 // off from native gain. Release clears both the read proof and arm bit.
 Source root{20,21,22,23,0xffff,24,25,1};
 Record c{0x3000,30,0,0,root,5,0,0,false,true};
 map.bind(c);assert(map.get(c.ring).valid()&&!map.get(c.ring).armed);
 map.note_read(c,6);map.arm(c.ring,true);
 map.bind(c);assert(map.get(c.ring).armed&&map.get(c.ring).readAt==6);
 map.erase(c.ring);map.bind(c);assert(!map.get(c.ring).armed&&!map.get(c.ring).readAt);
 // Roots can alternate physical slots without affecting each other.
 Flow f1{},f2{};
 f1.note(moto,11,100);f2.note(car,21,110);
 assert(f1.observed(moto,11,150)&&f2.observed(car,21,150));
 f1.armed=true;assert(!f1.observed(remap,11,150));
 f1.note(remap,50,160);assert(!f1.armed&&!f1.observed(moto,11,160)&&f2.observed(car,21,160));
 assert(!f1.observed(remap,50,511));
 // A recycled ring must not accept an earlier owner's read.
 auto previous=c;auto newC=c;newC.source.token=123;newC.seen=20;
 assert(map.erase_if(map.get(c.ring)));map.bind(newC);
 map.note_read(previous,21);assert(!map.get(newC.ring).readAt);
 map.note_read(newC,22);assert(map.get(newC.ring).readAt==22);
 Table<8> full;
 for(unsigned i=1;i<=8;++i){auto v=a;v.ring=i*0x100;v.seen=i;full.bind(v);}
 auto candidate=full.full_candidate(0x900,3000);assert(candidate.ring&&candidate.seen==1);
 assert(!full.full_candidate(0x900,1000).ring);
 auto changed=candidate;changed.seen=2000;full.bind(changed);
 assert(!full.erase_if(candidate)); // stale snapshot cannot delete refreshed record
 // The RC32 log exposes different real command handles for the two
 // concurrently observed ECS: 0x00C5 and 0x0106, neither had physical
 // association. Neither a map nor a driver's seat participates here.
 Source a33{0x100,0x200,0x440012,0x4007600001ced,0x00c5};
 Source b33{0x300,0x400,0x1040004,0x301200000ad5b,0x0106};
 CommandSlot aSlot{},bSlot{};
 aSlot.offer(a33,0,1000);bSlot.offer(b33,0,1000);
 auto live=[](const Source&){return true;};
 assert(aSlot.unique(0xc5,1001,live).same(a33));
 assert(bSlot.unique(0x106,1001,live).same(b33));
 assert(!aSlot.sent_for(a33));
 aSlot.offer(a33,1,1002);bSlot.offer(b33,3,1002);
 assert(aSlot.sent_for(a33)&&bSlot.sent_for(b33));
 assert(aSlot.unique(0xc5,1003,live).same(a33)&&bSlot.unique(0x106,1003,live).same(b33));
 // A slot recycled with a new generation must never authorize two
 // live ECS claims; once the old generation dies, new owner is usable.
 Source recycled33=b33;recycled33.full=0x08c5;recycled33.token++;
 aSlot.offer(recycled33,1,1010);
 assert(!aSlot.unique(0xc5,1011,live).valid());
 assert(aSlot.unique(0xc5,1011,[&](const Source& v){return !v.same(a33);}).same(recycled33));
 assert(bSlot.unique(0x106,1011,live).same(b33));
 // Falling/recreating the first vehicle can allocate a different
 // handle, as the RC32 log actually shows (0x009D).
 auto remade=a33;remade.full=0x009d;remade.token=0x3002700014e00;
 CommandSlot reentry{};reentry.offer(remade,0,1020);
 assert(reentry.unique(0x9d,1021,live).same(remade));
 assert(!reentry.unique(0xc5,1021,live).valid());
 // A command route cannot suppress an independent second vehicle.
 assert(bSlot.unique(0x106,1021,live).same(b33));
 puts("PASS: two simultaneous private decoders, shared rejection, release/reuse, linear headroom and A/B bypass.");
}
