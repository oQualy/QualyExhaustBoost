#include "dsp/vehicle_polish.hpp"
#include "dsp/exhaust_calibration.hpp"
#include <fstream>
#include <iostream>
#include <vector>
#include <set>
#include <cassert>
#include <complex>
struct Meter{double power=0;int peak=0;size_t count=0,limited=0;void put(int16_t x,int cap){power+=double(x)*x;peak=std::max(peak,std::abs(int(x)));++count;limited+=std::abs(int(x))>=cap-1;}double db()const{return 10*std::log10(std::max(power/count/1073741824.,1e-20));}};
double response(const EngineBalance::Biquad& c,float hz,unsigned rate){auto z=std::polar(1.,-6.28318530718*hz/rate);return std::abs((double(c.b0)+double(c.b1)*z+double(c.b2)*z*z)/(1.+double(c.a1)*z+double(c.a2)*z*z));}
double response(const EngineBalance::Curve& c,float hz,unsigned rate){return 20*std::log10(response(c.low,hz,rate)*response(c.mid,hz,rate)*response(c.high,hz,rate)*response(c.presence,hz,rate));}
int main(int argc,char**argv){
 assert(argc==2);std::ifstream f(argv[1]);uint64_t model;uint32_t bank;unsigned rate;std::string path;
 std::set<std::pair<std::string,bool>> seen;size_t cases=0,bikeCases=0;int maxPeak=0;
 double newer=0,older=0,delta=0;size_t nclip=0,oldclip=0;
 while(f>>std::hex>>model>>bank>>std::dec>>rate>>path){
  bool bike=model==VehiclePolish::DoubleT||model==VehiclePolish::Fcr;
  if(!seen.emplace(path,bike).second)continue;
  std::ifstream pcm(path,std::ios::binary);std::vector<int16_t> x;int16_t v;while(pcm.read((char*)&v,2))x.push_back(v);assert(!x.empty());
  for(int db:{3,5,8}){
   const auto base=ExhaustCalibration::profiles[ExhaustCalibration::choose(ExhaustCalibration::Unknown,bank)];
   auto old=bike?VehiclePolish::double_t(rate,base,std::pow(10.f,db/20.f)):VehiclePolish::road_quality(rate,.65f,VehiclePolish::family(base,bank,model,.65f,db),db,.65f);
   auto now=VehiclePolish::instance_quality(rate,bank,0,db,.65f,bike);
   EngineBalance a,b;Meter raw,prev,cur;int16_t y[1024],z[1024];
   for(size_t i=0;i<x.size();i+=1024){auto n=std::min<size_t>(1024,x.size()-i);auto pa=a.plan(x.data()+i,n,old);a.process(x.data()+i,y,n,old,pa);auto pb=b.plan(x.data()+i,n,now);b.process(x.data()+i,z,n,now,pb);
    for(size_t j=0;j<n;j++){raw.put(x[i+j],32767);prev.put(y[j],std::lround(old.ceiling*32768));cur.put(z[j],std::lround(now.ceiling*32768));}}
   assert(cur.peak<=std::lround(now.ceiling*32768));assert(std::isfinite(b.makeup)&&std::abs(b.makeup-1)<1e-5);
   maxPeak=std::max(maxPeak,cur.peak);older+=prev.db();newer+=cur.db();delta+=cur.db()-raw.db();nclip+=cur.limited;oldclip+=prev.limited;cases++;bikeCases+=bike;
   std::cout<<std::hex<<bank<<std::dec<<' '<<db<<' '<<raw.db()<<' '<<prev.db()<<' '<<cur.db()<<' '<<cur.peak<<' '<<cur.limited<<' '<<bike<<'\n';
  }
 }
 assert(cases>0&&bikeCases>0);
 for(int db:{3,5,8}){
  auto c=VehiclePolish::instance_quality(32000,0x4d234b95,0,db,.65f,true);
  assert(response(c,80,32000)>2.0&&response(c,1800,32000)>0.8);
  for(auto k:{0x2383a45du,0xd17325bau,0x4d234b95u}){
   auto low=VehiclePolish::instance_quality(32000,k,0,db,0,false),high=VehiclePolish::instance_quality(32000,k,0,db,1,false);
   assert(response(high,1800,32000)>response(low,1800,32000));
   assert(response(high,80,32000)>1.f);
  }
 }
 std::cerr<<"PASS "<<cases<<" wave/profile cases; dedicated bike "<<bikeCases<<"; peak "<<maxPeak/32768.<<"; mean RMS old="<<older/cases<<" new="<<newer/cases<<" raw delta="<<delta/cases<<" dB (before native fader); limit samples "<<oldclip<<" -> "<<nclip<<"\n";
}
