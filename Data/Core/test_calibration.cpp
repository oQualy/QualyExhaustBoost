#include "dsp/exhaust_calibration.hpp"
#include <cassert>
#include <vector>
#include <iostream>
#include <cmath>
int main(){
 using namespace ExhaustCalibration;
 assert(sizeof(banks)/sizeof(*banks)==128);
 assert(sizeof(packets)/sizeof(*packets)>9000);
 for(size_t i=1;i<sizeof(packets)/sizeof(*packets);i++)assert(packets[i-1].key<packets[i].key);
 for(const auto& p:packets){assert(packet(p.key)==p.profile);assert(p.profile<sizeof(profiles)/sizeof(*profiles));}
 assert(choose(12,0xd17325ba)==0&&choose(12,0xfec58583)==0&&choose(12,0x2383a45d)==0);
 assert(choose(Unknown,0xe41199d1)==bank(0xe41199d1)&&bank(0xe41199d1)>0);
 assert(choose(12,0)==12);
 Consensus c;c.add(packets[0].key);assert(c.get()==packets[0].profile);
 for(const auto& p:packets)if(p.profile!=packets[0].profile){c.add(p.key);break;}assert(c.get()==Unknown);
 for(unsigned rate:{16000u,32000u,48000u})for(auto t:profiles)for(float spark:{0.f,1.f}){
  auto curve=EngineBalance::curve(rate,spark,t);
  EngineBalance state;std::vector<int16_t> x(4096),y(4096),z(4096);
  for(size_t i=0;i<x.size();i++)x[i]=static_cast<int16_t>(std::clamp(24000*sin(i*.021)+13000*cos(i*.5),-32768.,32767.));
  auto plan=state.plan(x.data(),x.size(),curve);
  auto prior=state;state.process(x.data(),y.data(),x.size(),curve,plan);prior.process(x.data(),z.data(),1234,curve,plan);
  for(size_t i=0;i<1234;i++)assert(y[i]==z[i]);
  for(auto v:y)assert(std::abs(int(v))<=std::lround(.89f*32768.f));
  auto original=EngineBalance::curve(rate,spark);
  auto reference=EngineBalance::curve(rate,spark,profiles[0]);
  assert(original.low.b0==reference.low.b0&&original.mid.b1==reference.mid.b1&&original.high.b2==reference.high.b2&&original.target==reference.target);
 }
 std::cout<<"PASS: 128 banks, packet scope, reference preservation, all profiles/rates, prefix and limiter\n";
}
