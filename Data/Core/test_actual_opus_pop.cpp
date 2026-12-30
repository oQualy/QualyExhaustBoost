#include "dsp/vehicle_polish.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iomanip>
#include <array>
#include <cassert>
struct Meter {
 double total=0,bass=0,high=0,z=0,z2=0;int peak=0;size_t n=0;
 void take(int16_t v){
  const double x=v/32768.;z+=.019444*(x-z);z2+=.480297*(x-z2);
  total+=x*x;bass+=z*z;high+=(x-z2)*(x-z2);peak=std::max(peak,std::abs(int(v)));++n;
 }
};
double delta(double a,double b){return 10*std::log10(std::max(a,1e-20)/std::max(b,1e-20));}
int main(int argc,char**argv){
 assert(argc==2);size_t count=0;int peak=0;double gain=0,body=0,hiss=0;std::array<int16_t,4096> in,out;
 for(const auto& p:std::filesystem::directory_iterator(argv[1])){
  if(p.path().extension()!=".pcm")continue;
  std::ifstream f(p.path(),std::ios::binary);EngineBalance dsp;auto curve=VehiclePolish::pop(48000);Meter before,after;
  while(f.read((char*)in.data(),sizeof(in))||f.gcount()){
   size_t n=f.gcount()/2;auto plan=dsp.plan(in.data(),n,curve);dsp.process(in.data(),out.data(),n,curve,plan);
   for(size_t i=0;i<n;i++){before.take(in[i]);after.take(out[i]);}
  }
  assert(before.n&&after.peak<=29164);peak=std::max(peak,after.peak);
  gain+=delta(after.total,before.total);body+=delta(after.bass,before.bass);hiss+=delta(after.high,before.high);++count;
 }
 assert(count);
 std::cout<<"Actual native pop-graph samples: "<<count<<"; peak "<<peak/32768.<<"; mean RMS change "<<gain/count<<" dB; low band "<<body/count<<" dB; high residual "<<hiss/count<<" dB\n";
}
