#include "dsp/engine_balance.hpp"
#include <cassert>
#include <iostream>
#include <vector>
int main(){
 for(unsigned rate:{16000u,24000u,32000u,44100u,48000u})for(float spark:{0.f,1.f}){
  const auto c=EngineBalance::curve(rate,spark);
  for(size_t n:{1u,128u,256u,1024u,4096u}){
   std::vector<int16_t> x(n),y(n),z(n);
   EngineBalance first;
   auto silence=first.plan(x.data(),n,c);
   first.process(x.data(),y.data(),n,c,silence);
   for(auto s:y)assert(s==0);
   for(size_t i=0;i<n;i++){
    double t=double(i)/rate;
    x[i]=int16_t(std::clamp(24000*sin(2*3.1415926535*90*t)+10000*sin(2*3.1415926535*4800*t),-32768.,32767.));
   }
   const auto plan=first.plan(x.data(),n,c);auto partial=first;
   first.process(x.data(),y.data(),n,c,plan);
   partial.process(x.data(),z.data(),n/2,c,plan);
   partial.process(x.data()+n/2,z.data()+n/2,n-n/2,c, [&]{
    auto p=plan;for(size_t i=0;i<n-n/2;i++)p.cap[i]=plan.cap[i+n/2];return p;
   }());
   assert(y==z);
   for(auto s:y)assert(std::abs(int(s))<=std::lround(c.ceiling*32768));
   assert(std::isfinite(first.limit)&&std::isfinite(first.makeup));
  }
 }
 std::cout<<"EngineBalance: PASS (5 rates, peak cap, silence, partial write state)\n";
}
