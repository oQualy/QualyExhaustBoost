#include "dsp/dsp.hpp"
#include <array>
#include <cassert>
#include <cstdio>
double ratio(float hz){
 std::array<int16_t,32000> x{},y{};
 for(size_t i=0;i<x.size();++i)x[i]=int16_t(8000*std::sin(6.283185307179586*hz*i/32000));
 GranularSettings s=exhaust_timbre();
 GranularDsp d; d.run(Kind::Accel,x.data(),y.data(),y.size(),s);
 double a=0,b=0;for(size_t i=1000;i<x.size();++i){a+=double(x[i])*x[i];b+=double(y[i])*y[i];}
 d.run(Kind::Decel,x.data(),y.data(),y.size(),s);assert(x==y);
 d.run(Kind::Idle,x.data(),y.data(),y.size(),s);assert(x==y);
 d.run(Kind::None,x.data(),y.data(),y.size(),s);assert(x==y);
 s.brilliance=0;s.accelBody=0;d.run(Kind::Accel,x.data(),y.data(),y.size(),s);assert(x==y);
 return 10*std::log10(b/a);
}
int main(){
 double low=ratio(100),mid=ratio(1000),high=ratio(5000);
 assert(low>5.0&&low<8.0&&high>3.0&&high<6.0&&mid<low&&mid<high);
 printf("PASS: shelf 100 Hz %.3f dB, 1000 Hz %.3f dB, 5000 Hz %.3f dB, decel/idle/unknown/bypass bit-exact.\n",low,mid,high);
}
