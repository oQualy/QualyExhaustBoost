#include "dsp/exhaust_clarity_eq.hpp"
#include "dsp/wave_output_gain.hpp"
#include "dsp/grain_pcm.hpp"
#include <cassert>
#include <cstdio>
#include <array>
using B=std::array<float,256>;
using K=ExhaustClarityEQ::Key;
using P=ExhaustClarityEQ::Pool<>;
int main(){
 P p{},p2{},p3{};
 K moto{0x1000,0x2000,0x440022,0x12345,1,123,4,0x37,1};
 K car{0x3000,0x4000,0xc4008d,0x98765,1,456,7,0x50,3};
 auto i1=P::index(moto),i2=P::index(car);
 assert(i1!=i2);
 B before{},bm{},bc{};
 auto run=[](P& pool,K k,uint64_t t,const B& b,B& x,float db){
  auto g=WaveOutputGain::apply(b.data(),x.data(),db);
  assert(g.valid&&g.gain>1);
  auto e=pool.process(k,t,b.data(),x.data());
  assert(e.valid);return g.gain;
 };
 for(unsigned n=0;n<80;n++){
  for(unsigned i=0;i<256;i++){
   float t=(n*256+i)/48000.f;
   before[i]=.025f*std::sin(6.2831853f*1900*t);
   bm[i]=before[i]+.15f*std::sin(6.2831853f*220*t);
   bc[i]=before[i]+.15f*std::sin(6.2831853f*160*t);
  }
  auto mref=bm,cref=bc;
  run(p,moto,1000+5*n,before,bm,5);
  run(p,car,1000+5*n,before,bc,5);
  run(p2,moto,1000+5*n,before,mref,5);
  run(p3,car,1000+5*n,before,cref,5);
  // Exact output matches two entirely independent DSP instances.
  assert(bm==mref&&bc==cref);
  // Native headroom protection.
  for(unsigned i=0;i<256;i++)assert(std::abs(bm[i])<.96f&&std::abs(bc[i])<.96f);
 }
 // Return after a fall with new generation and same address; old EQ history cannot leak.
 auto newer=moto; newer.token++;newer.full=0x38;
 P fresh{};
 B m{},mr{};for(unsigned i=0;i<256;i++)m[i]=mr[i]=before[i]+.1f*std::sin(i*.2f);
 run(p,newer,1401,before,m,5);run(fresh,newer,1401,before,mr,5);assert(m==mr);
 // Non-exhaust earlier signal untouched if native wave contributes nothing.
 auto unchanged=before;auto q=WaveOutputGain::apply(before.data(),unchanged.data(),5);assert(q.contributionPeak==0.f&&unchanged==before);
 puts("PASS: alternating two vehicles match independent states, fall generation reset, native headroom and untouched zero contribution.");
}
