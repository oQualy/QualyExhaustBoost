#include "dsp/cache_exhaust.hpp"
#include "dsp/cache_families.hpp"
#include <cassert>
#include <iostream>
#include <vector>
#include <fstream>
#include <string>
#include <filesystem>
#include <set>
#include <limits>
uint64_t power(const int16_t* p,size_t n){uint64_t s=0;for(size_t i=0;i<n;++i)s+=int64_t(p[i])*p[i];return s;}
void test(const std::vector<int16_t>& in,unsigned rate,CacheExhaust::F f,size_t block){
 EngineBalance a{},b{};
 auto c=CacheExhaust::curve(rate,f);
 std::vector<int16_t> out(in.size()),second(in.size());
 for(size_t i=0;i<in.size();i+=block){
  const auto n=std::min(block,in.size()-i);
  auto plan=a.plan(in.data()+i,n,c),plan2=b.plan(in.data()+i,n,c);
  CacheExhaust::process(a,in.data()+i,out.data()+i,n,c,plan);
  CacheExhaust::process(b,in.data()+i,second.data()+i,n,c,plan2);
  assert(power(out.data()+i,n)<=power(in.data()+i,n));
  for(size_t j=i;j<i+n;++j)assert(std::abs(int(out[j]))<=32113);
 }
 assert(out==second); // no external state (vehicle/seat/profile/RPM)
}
int main(int argc,char**argv){
 using namespace CacheExhaust;
 assert(eligible(Kind::Accel,true,true,true));
 for(auto k:{Kind::None,Kind::Idle,Kind::Decel,Kind::Pop,Kind::Turbo})assert(!eligible(k,true,true,true));
 assert(!eligible(Kind::Accel,false,true,true)&&!eligible(Kind::Accel,true,false,true));
 RoadOwners o;assert(o.add(std::vector<uint32_t>{0x7aad37c0,0x2383a45d}));
 assert(family(o,false)==F::F6);
 assert(family({},true)==F::I4);
 Consensus consensus;consensus.add(F::V8);consensus.add(F::Unknown);consensus.add(F::I6);
 assert(consensus.get()==F::Unknown);consensus.add(F::F6);assert(consensus.get()==F::F6);
 unsigned boxer=0;
 for(auto entry:CacheFamilies::entries){assert(CacheFamilies::find(entry.key)==entry.family);if(entry.family==F::F6)++boxer;}
 assert(boxer==326);
 std::vector<int16_t> signal(32000);
 for(size_t i=0;i<signal.size();++i){const float t=float(i)/32000.f;signal[i]=int16_t(16000*std::sin(6.2831853f*150*t)+10000*std::sin(6.2831853f*1750*t));}
 for(auto f:{F::Unknown,F::I4,F::I6,F::V6,F::V8,F::V10,F::V12,F::F6})test(signal,32000,f,1024);
 if(argc>1){
  std::ifstream ix(argv[1]);uint64_t model;uint32_t bank;unsigned rate;std::string path;std::set<std::pair<uint32_t,std::string>> seen;
  unsigned count=0;
  while(ix>>std::hex>>model>>bank>>std::dec>>rate>>path){
   if(!seen.emplace(bank,path).second)continue;
   std::ifstream file(path,std::ios::binary);std::vector<int16_t> pcm;int16_t sample;
   while(file.read(reinterpret_cast<char*>(&sample),2))pcm.push_back(sample);
   if(pcm.empty())continue;
   auto f=EngineFamily::find(bank);
   if(f==F::F6)continue; // runtime bypass
   test(pcm,rate,f,1024);++count;
  }
  std::cout<<count<<" real bank/wave cases passed\n";
 }
 std::cout<<"PASS: cache identity independent of driver, scope restricted to verified acceleration, peak/RMS bounds\n";
}
