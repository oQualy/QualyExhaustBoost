#include "dsp/cleanmix.hpp"
#include <array>
#include <cassert>
#include <cstdio>
constexpr size_t N=1024;
double run(float hz,float amp,bool newCurve){
 std::array<int16_t,N>x{},y{};
 for(size_t i=0;i<N;i++)x[i]=int16_t(amp*std::sin(6.28318530718*hz*i/32000));
 CleanMix d;auto g=exhaust_timbre();g.fullBody=true;
 auto c=CleanMix::curve(Kind::Accel,true,false,32000,g,Settings{},1,true,newCurve);
 auto p=d.plan(x.data(),N,c,true,true);d.process(x.data(),y.data(),N,c,p,32000);
 double e=0;for(size_t i=0;i<N;i++){assert(std::abs(int(y[i]))<=std::lround(c.ceiling*32768));e+=double(y[i])*y[i];}
 return e;
}
int main(){
 for(float amp:{1800.f,4000.f,11000.f}){
  auto delta=[amp](float hz){return 10*std::log10(run(hz,amp,true)/run(hz,amp,false));};
  printf("input %.0f: 100 Hz %+.2f dB, 350 Hz %+.2f dB, 5 kHz %+.2f dB\n",amp,delta(100),delta(350),delta(5000));
  assert(delta(100)>0&&delta(350)>0&&delta(100)>delta(5000)&&delta(350)>delta(5000));
 }
 auto g=exhaust_timbre();CleanMix a,b;
 auto c=CleanMix::curve(Kind::Accel,true,false,32000,g,Settings{},1,true,true);
 std::array<int16_t,N>x{},y{},z{};
 for(size_t i=0;i<N;i++)x[i]=int16_t(16000*std::sin(i*.023)+15000*std::sin(i*.9));
 auto p=a.plan(x.data(),N,c,true,true);
 a.process(x.data(),y.data(),N,c,p,32000);b.process(x.data(),z.data(),317,c,p,32000);
 assert(std::equal(y.begin(),y.begin()+317,z.begin()));
 for(auto v:y)assert(std::abs(int(v))<=std::lround(c.ceiling*32768));
 x.fill(0);CleanMix d;auto q=d.plan(x.data(),N,c,true,true);d.process(x.data(),z.data(),N,c,q,32000);assert(x==z);
 puts("PASS: weight, headroom, partial write, silence.");
}
