#include "dsp/cleanmix.hpp"
#include "pops/PopIntensity.h"
#include <array>
#include <cassert>
#include <cstdio>
double level(float hz,bool tuned){
 std::array<int16_t,4096>x{},y{};
 for(size_t i=0;i<x.size();++i)x[i]=int16_t(3000*std::sin(6.28318530718*hz*i/32000));
 auto c=exhaust_timbre();c.fullBody=true;CleanMix g;
 auto curve=CleanMix::curve(Kind::Accel,true,false,32000,c,Settings{},1,tuned);
 auto plan=g.plan(x.data(),x.size(),curve,true,tuned);g.process(x.data(),y.data(),y.size(),curve,plan,32000);
 double power=0;for(size_t i=1024;i<y.size();++i){power+=double(y[i])*y[i];assert(std::abs(int(y[i]))<=std::lround(curve.ceiling*32768));}
 return power;
}
int main(){
 auto boost=[](float freq){return 10*std::log10(level(freq,true)/level(freq,false));};
 printf("Tuned acceleration vs previous: 100Hz %.2f dB, 350Hz %.2f dB, 5kHz %.2f dB\n",boost(100),boost(350),boost(5000));
 assert(boost(100)>1.5&&boost(350)>1.5&&boost(5000)<1.5);
 assert(std::abs(pop_punch(1.f,1.f,65,135)-1.1f)<.0001f);
 assert(pop_punch(1.35f,1.f,65,135)==1.35f);
 puts("PASS: extra body with peak cap, bounded pop intensity.");
}
