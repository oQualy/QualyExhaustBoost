#include "dsp/dsp.hpp"
#include <array>
#include <cassert>
#include <cstdio>
double energy(float hz,bool body){
 std::array<int16_t,32000> x{},y{};
 for(size_t i=0;i<x.size();++i)x[i]=int16_t(5000*std::sin(6.283185307179586*hz*i/32000));
 auto c=exhaust_timbre();c.fullBody=body;
 GranularDsp d;d.run(Kind::Accel,x.data(),y.data(),y.size(),c);
 double e=0;for(size_t i=1000;i<y.size();++i)e+=double(y[i])*y[i];
 d.run(Kind::Decel,x.data(),y.data(),y.size(),c);assert(x==y);
 d.run(Kind::Idle,x.data(),y.data(),y.size(),c);assert(x==y);
 return e;
}
int main(){
 auto gain=[](float hz){return 10*std::log10(energy(hz,true)/energy(hz,false));};
 auto low=gain(100),body=gain(350),high=gain(5000);
 printf("Body vs previous EQ: %.2f dB at 100 Hz; %.2f dB at 350 Hz; %.2f dB at 5 kHz\n",low,body,high);
 assert(low>1.5&&body>1.5&&high<0.5&&high>-2);
 // Reference is bit exact with the old settings.
 std::array<int16_t,4096> x{},y{},z{};
 for(size_t i=0;i<x.size();i++)x[i]=int16_t(15000*std::sin(i*.35)+14000*std::sin(i*.015));
 auto old=exhaust_timbre(),ref=old;ref.fullBody=false;
 GranularDsp a,b;a.run(Kind::Accel,x.data(),y.data(),y.size(),old);b.run(Kind::Accel,x.data(),z.data(),z.size(),ref);assert(y==z);
 ref.fullBody=true;GranularDsp c;float cap=c.run(Kind::Accel,x.data(),z.data(),z.size(),ref);
 assert(cap>=0&&cap<=1);
 printf("PASS: reference unchanged, decel/idle bypassed, peak cap %.3f\n",cap);
}
