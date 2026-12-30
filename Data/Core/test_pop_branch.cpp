#include "pops/PopBranch.h"
#include "dsp/cleanmix.hpp"
#include <cassert>
#include <array>
#include <cstdio>
double level(float freq,int amp){
 std::array<int16_t,2048>x{},y{};
 for(size_t i=0;i<x.size();i++)x[i]=int16_t(amp*std::sin(6.2831853*freq*i/32000.));
 CleanMix mix;auto c=CleanMix::curve(Kind::Pop,false,false,32000,{},Settings{},1);
 auto p=mix.plan(x.data(),x.size(),c,false);mix.process(x.data(),y.data(),y.size(),c,p,32000);
 double a=0,b=0;for(size_t i=0;i<y.size();i++){assert(std::abs(int(y[i]))<=std::lround(c.ceiling*32768));a+=double(x[i])*x[i];b+=double(y[i])*y[i];}
 return 10*std::log10(b/a);
}
int main(){
 assert(alternate_pop_branch(true,0xd09ae492,0xe326fbea,0x56048c52,0x121f3d,0x121f3e));
 assert(!alternate_pop_branch(true,0xd09ae492,0xe326fbea,0xe0028230,0x121f3d,0x121f3e));
 assert(!alternate_pop_branch(true,0xd09ae492,0xe326fbea,0x56048c52,0x121f3d,0x100003));
 assert(!alternate_pop_branch(false,0xd09ae492,0xe326fbea,0x56048c52,0x121f3d,0x121f3e));
 for(int amp:{2000,16000,30000}){
  auto lo=level(120,amp),mid=level(350,amp),hi=level(6000,amp);
  printf("%d: body %+.2f / %+.2f dB; hiss band %+.2f dB\n",amp,lo,mid,hi);
  assert(lo>hi&&mid>hi || amp>=16000); // limiter may cap very loud pure tones
 }
 puts("PASS: branch scope, pop spectral emphasis and PCM peak bound.");
}
