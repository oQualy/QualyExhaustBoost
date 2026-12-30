#include "dsp/dsp.hpp"
#include <array>
#include <cassert>
#include <cstdio>
double run(unsigned rate,double hz,const GranularSettings& s,float gain,int amp,Kind k) {
 std::array<int16_t,8192> x{},y{};
 for(size_t i=0;i<x.size();++i)x[i]=static_cast<int16_t>(amp*std::sin(6.283185307179586*hz*i/rate));
 GranularDsp d;d.bike(k,x.data(),y.data(),x.size(),s,gain,rate);
 double a=0,b=0;for(size_t i=1000;i<x.size();++i){a+=double(x[i])*x[i];b+=double(y[i])*y[i];}
 return 10*std::log10(b/a);
}
int main(){
 auto old=exhaust_timbre();old.accelBody=std::pow(10.f,5.f/20.f)-1.f;
 auto s=exhaust_timbre();
 for(unsigned rate:{16000u,32000u,44100u,48000u}){
  for(float db:{3.f,5.f,8.f}){
   float gain=std::pow(10.f,db/20.f);
   auto low=run(rate,100,s,gain,2000,Kind::Accel);
   auto before=run(rate,100,old,gain,2000,Kind::Accel);
   assert(low>before+1.5);
   assert(std::abs(run(rate,100,s,gain,2000,Kind::Idle)-run(rate,100,old,gain,2000,Kind::Idle))<1e-8);
   printf("PASS: bike %uHz profile %.0fdB, added low-end %.2fdB compared to prior body (same cutoff in comparison).\n",rate,db,low-before);
  }
 }
}
