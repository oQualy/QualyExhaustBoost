#include "dsp/vehicle_polish.hpp"
#include <cassert>
#include <cstdio>
#include <complex>
double amplitude(const EngineBalance::Biquad& c,float hz,unsigned rate){
 auto z=std::exp(std::complex<double>(0,-6.28318530718*hz/rate));
 return std::abs((double(c.b0)+double(c.b1)*z+double(c.b2)*z*z)/(1.+double(c.a1)*z+double(c.a2)*z*z));
}
double resp(const EngineBalance::Curve& c,float hz,unsigned rate){
 return 20*std::log10(amplitude(c.low,hz,rate)*amplitude(c.mid,hz,rate)*amplitude(c.high,hz,rate)*amplitude(c.presence,hz,rate));
}
int main(){
 for(auto model:{VehiclePolish::Comet,VehiclePolish::CometRetro})for(int db:{3,5,8}){
  EngineBalance::Tuning t{9,7,-12,.56f,3.f};
  auto old=EngineBalance::curve(32000,0,t);
  auto low=EngineBalance::curve(32000,0,VehiclePolish::model(t,model,0,db));
  auto high=EngineBalance::curve(32000,0,VehiclePolish::model(t,model,1,db));
  double delta=resp(high,1500,32000)-resp(old,1500,32000);
  double bass=resp(high,80,32000)-resp(old,80,32000);
  assert(bass<0&&bass>-3&&delta>0&&resp(high,1500,32000)>resp(low,1500,32000));
  printf("%llx +%d profile: 80 Hz %+.2f dB; 1500 Hz high RPM %+.2f dB\n",(unsigned long long)model,db,bass,delta);
 }
}
