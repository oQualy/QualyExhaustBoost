#include "dsp/vehicle_polish.hpp"
#include <cassert>
#include <cstdio>
int main(){
 auto prev=EngineBalance::curve(48000,0.f,{3.f,1.f,-4.5f,.4f,1.19f});
 prev.fixedMakeup=1.26f;prev.ceiling=.83f;
 const auto now=VehiclePolish::car_pop(48000);assert(now.ceiling==prev.ceiling);
 float x[960],a[960],b[960];
 for(float amp:{.10f,.30f,.90f}){
  double pa=0,pb=0;
  for(int i=0;i<960;i++)x[i]=amp*std::exp(-i/340.f)*(.65f*std::sin(i*6.2831853f*100/48000)+.35f*std::sin(i*6.2831853f*2100/48000));
  EngineBalance p,q;auto p1=p.plan(x,960,prev),p2=q.plan(x,960,now);
  p.process(x,a,960,prev,p1);q.process(x,b,960,now,p2);
  for(int i=0;i<960;i++){assert(std::isfinite(b[i])&&std::abs(b[i])<=.830001f);pa+=a[i]*a[i];pb+=b[i]*b[i];}
  assert(pb>=pa);printf("Pop %.2f: RMS %+0.2f dB, bounded 0.83\n",amp,10*std::log10(pb/pa));
 }
}
