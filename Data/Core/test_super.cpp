#include "pops/SuperScope.h"
#include "dsp/dsp.hpp"
#include <cassert>
#include <array>
#include <cstdio>
double measure(float rpm,float throttle,float freq){
 auto c=exhaust_timbre();c.brilliance+=1.65f*high_rpm_amount(rpm,throttle);
 std::array<int16_t,32000>x{},y{};
 for(size_t i=0;i<x.size();++i)x[i]=int16_t(6000*std::sin(6.28318530718*freq*i/32000));
 GranularDsp g;g.run(Kind::Accel,x.data(),y.data(),x.size(),c);
 double v=0;for(size_t i=1000;i<y.size();++i)v+=double(y[i])*y[i];
 return v;
}
int main(){
 assert(performance_engine(ThraxModel)&&performance_engine(VitelloModel)&&performance_engine(CoquetteD10Model));
 assert(performance_engine(0xA01897A6CC17886Aull)); // shared Toros
 assert(performance_engine(Cheetah2Model)&&performance_engine(0xD3A19CECE719C563ull));
 assert(!performance_engine(0x321B763D05866BADull));
 assert(!performance_engine(0)&&!performance_engine(0x1234));
 assert(high_rpm_amount(.7f,1.f)==0.f&&high_rpm_amount(1.f,.2f)==0.f);
 assert(high_rpm_amount(1.f,1.f)==1.f);
 float prior=-1;for(int i=0;i<1000;++i){
  float size=varied_flame(float(i%37)/36.f,prior);
  assert(size>=0&&size<=1);
  if(prior>=0)assert(std::abs(size-prior)>=.259f);
  prior=size;
 }
 const auto high=10*std::log10(measure(.99f,1,5000)/measure(.7f,1,5000));
 const auto low=10*std::log10(measure(.99f,1,100)/measure(.7f,1,100));
 assert(high>2&&high<4&&std::abs(low)<.8);
 printf("PASS: high RPM +%.2f dB at 5 kHz, +%.2f dB at 100 Hz; throttle gate, model scope, alternating flame sizes.\n",high,low);
}
