#include "dsp/vehicle_polish.hpp"
#include "dsp/exhaust_calibration.hpp"
#include "dsp/opus_pop_state.hpp"
#include <fstream>
#include <iostream>
#include <vector>
#include <map>
#include <cassert>
struct Meter{double energy=0;int peak=0;size_t n=0,cap=0;void put(int16_t x,int max){energy+=double(x)*x;peak=std::max(peak,std::abs(int(x)));++n;cap+=std::abs(int(x))>=max-1;}double db(){return 10*std::log10(std::max(energy/n/1073741824.,1e-20));}};
int main(int argc,char**argv){
 assert(argc==2);std::ifstream f(argv[1]);uint64_t id;uint32_t bank;unsigned rate;std::string path;
 size_t cases=0;int highest=0;size_t oldcap=0,newcap=0;double olddb=0,newdb=0;
 while(f>>std::hex>>id>>bank>>std::dec>>rate>>path){
  std::ifstream pcm(path,std::ios::binary);std::vector<int16_t> x;int16_t v;while(pcm.read((char*)&v,2))x.push_back(v);assert(!x.empty());
  auto base=ExhaustCalibration::profiles[ExhaustCalibration::choose(ExhaustCalibration::Unknown,bank)];
  for(int db:{3,5,8})for(float rpm:{0.f,1.f}){
   auto a=base;if(id==VehiclePolish::Elegy)a=VehiclePolish::elegy(a,rpm);if(id==VehiclePolish::Cheetah2)a=VehiclePolish::cheetah(a,rpm);
   a=VehiclePolish::family(a,bank,id,rpm,db);
   auto old=VehiclePolish::road_quality(rate,rpm,a,db,rpm),now=id==VehiclePolish::Elegy?VehiclePolish::elegy_quality(rate,db,rpm):VehiclePolish::road_quality(rate,rpm,a,db,rpm);EngineBalance oa,ob;Meter ma,mb,mr;
   int16_t y[1024],z[1024];
   for(size_t i=0;i<x.size();i+=1024){size_t n=std::min<size_t>(1024,x.size()-i);auto pa=oa.plan(x.data()+i,n,old),pb=ob.plan(x.data()+i,n,now);oa.process(x.data()+i,y,n,old,pa);if(VehiclePolish::native_tone(id))std::copy_n(x.data()+i,n,z);else ob.process(x.data()+i,z,n,now,pb);
    for(size_t j=0;j<n;j++){mr.put(x[i+j],32767);ma.put(y[j],std::lround(old.ceiling*32768));mb.put(z[j],std::lround(now.ceiling*32768));}}
   assert(mb.n&&(VehiclePolish::native_tone(id)?mb.peak==mr.peak:mb.peak<=std::lround(now.ceiling*32768)));if(VehiclePolish::native_tone(id))assert(mb.energy==mr.energy);assert(std::isfinite(ob.makeup)&&std::isfinite(ob.levelPower));
   ++cases;highest=std::max(highest,mb.peak);oldcap+=ma.cap;newcap+=mb.cap;olddb+=ma.db();newdb+=mb.db();
   std::cout<<std::hex<<id<<' '<<bank<<std::dec<<' '<<db<<' '<<rpm<<' '<<mr.db()<<' '<<ma.db()<<' '<<mb.db()<<' '<<ma.cap<<' '<<mb.cap<<'\n';
  }
 }
 assert(cases);std::cerr<<"PASS "<<cases<<" combinations, peak "<<highest/32768.<<" old/new mean "<<olddb/cases<<" "<<newdb/cases<<" dBFS; samples at respective limiter ceiling "<<oldcap<<" -> "<<newcap<<"\n";
 // Test special motorcycle pop remains original; known car filter bounded.
 assert(!RoadPopModels::contains(VehiclePolish::DoubleT)&&!RoadPopModels::contains(VehiclePolish::Fcr));
 assert(RoadPopModels::contains(VehiclePolish::Elegy));
 OpusPop::Stream p;p.model=VehiclePolish::Elegy;float a[960];for(auto& x:a)x=.4f;
 assert(p.filter(a,960));assert(p.processed);for(auto x:a)assert(std::isfinite(x)&&std::abs(x)<=.83f);
}
