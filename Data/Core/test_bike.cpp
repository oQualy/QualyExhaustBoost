#include "dsp/dsp.hpp"
#include <array>
#include <cassert>
#include <cstdio>
int main(){
 for(unsigned rate:{16000u,32000u,44100u,48000u}){
  std::array<int16_t,4096>x{},y{};
  for(size_t i=0;i<x.size();++i)x[i]=int16_t(2000*std::sin(6.283185307179586*800*i/rate));
  GranularSettings s;GranularDsp d;d.bike(Kind::Idle,x.data(),y.data(),y.size(),s,std::pow(10.f,8.f/20.f),rate);
  double a=0,b=0;for(size_t i=256;i<x.size();++i){a+=double(x[i])*x[i];b+=double(y[i])*y[i];}
  double db=10*std::log10(b/a);assert(db>6.5&&db<8);
  for(size_t i=0;i<x.size();++i)x[i]=(i%2)?32767:-32768;
  d.bike(Kind::Accel,x.data(),y.data(),y.size(),s,2.5119f,rate);
  assert(y==x);
  printf("PASS: %u Hz, %.2f dB low-level makeup, full-scale input unchanged.\n",rate,db);
 }
}
