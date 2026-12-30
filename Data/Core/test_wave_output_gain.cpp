#include "dsp/wave_output_gain.hpp"
#include "dsp/grain_pcm.hpp"
#include <array>
#include <cassert>
#include <cstdio>
#include <cstring>

int main(){
 using namespace WaveOutputGain;
 using B=std::array<float,samples>;
 auto close=[](float a,float b){return std::abs(a-b)<1e-6f;};
 B engine{},moto{},car{},stock{};
 for(unsigned i=0;i<samples;i++){
  engine[i]=i%2?.1f:-.1f;
  moto[i]=engine[i]+(i%2?.2f:-.2f);
  car[i]=engine[i]+(i%2?.3f:-.3f);
 }
 const auto originalMoto=moto,originalCar=car;
 // Two different native parents/buffers, one compressed and one raw.
 GrainPCM::Source a{0x100,0x200,0x440001,0x2006300004B23,0x73};
 GrainPCM::Source b{0x300,0x400,0x1040013,0x100A700015BB8,0x102};
 GrainPCM::CommandSlot sa{},sb{};
 sa.offer(a,1,100);sb.offer(b,3,100);
 const auto live=[](const GrainPCM::Source&){return true;};
 assert(sa.unique(0x73,101,live).same(a)&&sb.unique(0x102,101,live).same(b));
 auto rm=apply(engine.data(),moto.data(),8.f);
 auto rc=apply(engine.data(),car.data(),8.f);
 assert(rm.gain>1.33f&&rm.gain<1.34f&&close(rm.gain,rc.gain));
 for(unsigned i=0;i<samples;i++){
  assert(close(moto[i],engine[i]+(originalMoto[i]-engine[i])*rm.gain));
  assert(close(car[i],engine[i]+(originalCar[i]-engine[i])*rc.gain));
 }
 // A following exhaust wave adds to the already mixed first wave.
 auto prev=moto;for(unsigned i=0;i<samples;i++)moto[i]+=.05f;
 auto second=apply(prev.data(),moto.data(),8.f);
 for(unsigned i=0;i<samples;i++)assert(close(moto[i],prev[i]+.05f*second.gain));
 // Recreated motorcycle has a new token and command slot. Car is not evicted.
 auto anew=a;anew.token=0x3010E0001F5EF;anew.full=0x82;
 GrainPCM::CommandSlot newSlot{};newSlot.offer(anew,1,102);
 assert(newSlot.unique(0x82,103,live).same(anew));
 assert(sb.unique(0x102,103,live).same(b));
 assert(!sa.unique(0x73,103,[&](const GrainPCM::Source& s){return !s.same(a);}).valid());
 moto=originalMoto;assert(apply(engine.data(),moto.data(),8.f).gain>1.f);
 // Existing audio with no exhaust contribution and Ctrl+B remain bit-exact.
 auto none=engine;assert(apply(engine.data(),none.data(),8.f).gain==1.f&&none==engine);
 car=originalCar;assert(apply(engine.data(),car.data(),8.f,false).gain==1.f&&car==originalCar);
 // Gain is uniform across all 256 samples. No hard clipping or touching
 // earlier waves; the same gain is applied to positive and negative peaks.
 B before{},after{};before[0]=.4f;after[0]=.9f;before[1]=-.4f;after[1]=-.9f;
 auto peak=apply(before.data(),after.data(),8.f);
 assert(peak.limited&&peak.gain>1.f&&after[0]<=ceiling+1e-6f&&close(after[0],-after[1]));
 // Never clip/attenuate a native peak already above our additional-gain ceiling.
 before.fill(0.f);after.fill(1.1f);auto existing=after;
 assert(apply(before.data(),after.data(),8.f).gain==1.f&&after==existing);
 after.fill(.1f);after[3]=NAN;existing=after;
 assert(!apply(before.data(),after.data(),8.f).valid&&!std::memcmp(existing.data(),after.data(),sizeof(after)));
 puts("PASS: two active parent buffers; new generation after fall; per-wave delta only, unchanged engine, no duplicate gain, A/B bypass and peak headroom.");
}
