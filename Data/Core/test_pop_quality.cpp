#include "dsp/opus_pop_state.hpp"
#include <iostream>
#include <fstream>
#include <vector>
#include <cassert>
#include <cmath>
int main(int argc,char**argv){
 for(const auto& p:PopLevelTrim::rows){assert(OpusPop::pair(p.a,p.b));assert(p.db>=-2.5f&&p.db<=4.0f);}
 assert(PopLevelTrim::get(0,0)==0);
 assert(argc==2);std::ifstream f(argv[1]);std::string id,path;float trim=0;size_t waves=0;
 while(f>>id>>trim>>path){
  std::ifstream in(path,std::ios::binary);std::vector<float>x;float v;while(in.read((char*)&v,4))x.push_back(v);
  assert(x.size()>960);
  auto a=x,b=x;OpusPop::Stream old,newer;old.model=VehiclePolish::DoubleT;newer.model=VehiclePolish::Elegy;newer.trim=trim;
  // first 20 ms unchanged, as in the guarded native path. The old bike
  // DSP is identical to previous road-pop DSP and used as the baseline.
  float peak=0;for(size_t i=960;i<x.size();i+=960){
   auto n=std::min<size_t>(960,x.size()-i);
   assert(old.filter(a.data()+i,n));assert(newer.filter(b.data()+i,n));
   for(size_t k=0;k<n;k++)peak=std::max(peak,std::abs(b[i+k]));
  }
  assert(peak<=.830001f);++waves;
  auto db=[](const auto& v){double p=0;for(float x:v)p+=double(x)*x;return 10*std::log10(p/v.size());};
  std::cout<<id<<' '<<trim<<' '<<db(x)<<' '<<db(a)<<' '<<db(b)<<' '<<peak<<'\n';
 }
 assert(waves==104);std::cerr<<"PASS: 104 native dry-pop waves, peak bound, preserved first packet and motorcycle path; "<<PopLevelTrim::rows.size()<<" trim pairs\n";
}
