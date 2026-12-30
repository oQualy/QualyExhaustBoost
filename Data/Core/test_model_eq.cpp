#include "dsp/vehicle_polish.hpp"
#include "dsp/exhaust_calibration.hpp"
#include "pops/TurboRelease.h"
#include <cassert>
#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <limits>
double rms(const int16_t* p,size_t n){double s=0;for(size_t i=0;i<n;++i)s+=double(p[i])*p[i];return std::sqrt(s/n);}
int main(int argc,char** argv){
 using namespace QualyFlames;
 TurboRelease gate;auto id=identity(42);
 gate.observe(id,.7f,.8f,100);assert(!gate.active(id,100));
 gate.observe(id,.65f,.05f,130);assert(gate.active(id,130));assert(!gate.active(identity(43),130));assert(!gate.active(id,681));
 gate.observe(id,.7f,.8f,700);gate.observe(id,.4f,.0f,901);assert(!gate.active(id,901));
 gate.observe(id,.7f,.8f,1000);gate.observe(id,.7f,.0f,1020);assert(gate.active(id,1030));gate.observe(id,.6f,.3f,1040);assert(!gate.active(id,1040));
 int16_t in[4096],out[4096];for(int i=0;i<4096;++i)in[i]=int16_t(5000*std::sin(i*.14)+5000*std::sin(i*.37));
 EngineBalance eb;auto c=VehiclePolish::turbo(32000);auto p=eb.plan(in,4096,c);eb.process(in,out,4096,c,p);
 double gain=20*std::log10(rms(out,4096)/rms(in,4096));assert(std::abs(gain-1)<.01);
 for(auto& v:in)v=32767;eb={};p=eb.plan(in,4096,c);eb.process(in,out,4096,c,p);for(auto v:out)assert(std::abs(int(v))<=32441);
 size_t count=0;
 for(const auto& e:ModelEQ::entries)for(int db:{3,5,8})for(float rpm:{0.f,.5f,1.f}){
  auto t=VehiclePolish::model(ExhaustCalibration::profiles[0],e.id,rpm,db);
  if(!e.active)assert(t.low==5.f&&t.mid==6.f&&t.presence==0.f);
  auto curve=EngineBalance::curve(32000,0,t);
  eb={};p=eb.plan(in,4096,curve);eb.process(in,out,4096,curve,p);
  for(auto v:out)assert(std::abs(int(v))<=29164);++count;
 }
 std::cout<<"PASS: "<<count<<" model/profile/RPM cases; turbo lift gate and +1 dB exact, bounded.\n";
 if(argc<2)return 0;
 std::ifstream f(argv[1]);uint64_t id64;unsigned bank,rate;std::string file;size_t runs=0;double lo=100,hi=-100;
 while(f>>std::hex>>id64>>bank>>std::dec>>rate>>file){
  std::ifstream pcm(file,std::ios::binary);std::vector<int16_t> data(8192);pcm.read(reinterpret_cast<char*>(data.data()),data.size()*2);size_t n=pcm.gcount()/2;if(n<256)continue;
  auto t=ExhaustCalibration::profiles[ExhaustCalibration::choose(ExhaustCalibration::Unknown,bank)];
  for(int db:{3,5,8})for(float rpm:{0.f,1.f}){
   auto a=EngineBalance::curve(rate,0,t),b=EngineBalance::curve(rate,0,VehiclePolish::model(t,id64,rpm,db));
   EngineBalance old,newer;double po=0,pn=0;
   for(size_t i=0;i<n;i+=4096){size_t k=std::min<size_t>(4096,n-i);auto x=old.plan(data.data()+i,k,a);old.process(data.data()+i,in,k,a,x);auto y=newer.plan(data.data()+i,k,b);newer.process(data.data()+i,out,k,b,y);
    for(size_t j=0;j<k;++j){assert(std::abs(int(out[j]))<=29164);po+=double(in[j])*in[j];pn+=double(out[j])*out[j];}}
   if(po>0&&pn>0){double d=10*std::log10(pn/po);lo=std::min(lo,d);hi=std::max(hi,d);}++runs;
  }
 }
 std::cout<<"PASS: real PCM "<<runs<<" cases, delta RMS "<<lo<<" to "<<hi<<" dB; no PCM clipping.\n";
}
