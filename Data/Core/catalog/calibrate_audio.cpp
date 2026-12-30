#include "../dsp/engine_balance.hpp"
#include <vector>
#include <fstream>
#include <iostream>
#include <string>
#include <cmath>
// Numeric comparisons only; never writes original audio to the mod.
using T=EngineBalance::Tuning;
constexpr T profiles[]={
 {5,6,-10,.52f,2.6f}, // approved reference
 {7,6,-10,.54f,2.8f},
 {9,7,-12,.56f,3.0f},
 {6,8,-10,.55f,2.9f},
 {6,6,-7,.54f,2.8f},
 {4,5,-6,.52f,2.6f},
 {8,5,-7,.55f,2.8f},
 {5,8,-13,.55f,2.9f},
 {7,7,-9,.60f,3.0f},
 {5,6,-10,.60f,3.0f},
 {3,4,-6,.52f,2.6f},
 {6,9,-8,.57f,3.0f},
 {12,8,-12,.58f,3.0f},
 {10,9,-9,.58f,3.0f},
 {10,7,-15,.56f,3.0f},
 {8,10,-10,.58f,3.0f}
};
struct Metrics{
 double power[6]{},total=0,peak=0;float z[5]{};float c[5]{};size_t n=0,clips=0;
 explicit Metrics(unsigned rate){const float hz[]={100,350,1000,3000,6000};for(int i=0;i<5;i++)c[i]=1-std::exp(-6.28318530718f*hz[i]/rate);}
 void add(int16_t v){float x=v/32768.f;total+=double(x)*x;peak=std::max(peak,double(std::abs(x)));clips+=std::abs(int(v))>=32767;++n;for(int i=0;i<5;i++)z[i]+=c[i]*(x-z[i]);float a=z[0];power[0]+=double(a)*a;for(int i=1;i<5;i++){a=z[i]-z[i-1];power[i]+=double(a)*a;}a=x-z[4];power[5]+=double(a)*a;}
 void print()const{auto db=[&](double v){return 10*std::log10(std::max(v,1e-15));};std::cout<<' '<<db(total/n)<<' '<<db(peak*peak)<<' '<<clips;for(auto v:power)std::cout<<' '<<db(v/n);}
};
int main(int argc,char**argv){
 if(argc<2)return 1;
 std::string key;unsigned rate;char kind;size_t block=argc>2?std::stoul(argv[2]):1024;if(!block||block>4096)return 2;
 while(std::cin>>key>>rate>>kind){
  std::ifstream f(std::string(argv[1])+"/"+key+".pcm",std::ios::binary);std::vector<int16_t>x;int16_t s;while(f.read((char*)&s,2))x.push_back(s);if(x.empty())return 3;
  Metrics raw(rate);for(auto v:x)raw.add(v);std::cout<<key<<" -1";raw.print();std::cout<<'\n';
  if(kind!='a')continue;
  for(size_t id=argc>3?std::stoul(argv[3]):0;id<sizeof(profiles)/sizeof(*profiles);++id){
   auto c=EngineBalance::curve(rate,0.f,profiles[id]);EngineBalance bal;Metrics met(rate);int16_t y[4096];
   for(size_t i=0;i<x.size();i+=block){auto n=std::min(block,x.size()-i);auto plan=bal.plan(x.data()+i,n,c);bal.process(x.data()+i,y,n,c,plan);for(size_t j=0;j<n;++j)met.add(y[j]);}
   std::cout<<key<<' '<<id;met.print();std::cout<<'\n';
  }
 }
}
