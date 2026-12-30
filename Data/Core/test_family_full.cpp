#include "dsp/vehicle_polish.hpp"
#include "dsp/exhaust_calibration.hpp"
#include <fstream>
#include <iostream>
#include <vector>
#include <set>
#include <limits>
#include <cassert>
int main(int argc,char** argv){
 if(argc!=2)return 1;
 std::ifstream f(argv[1]);uint64_t id;uint32_t bank;unsigned rate;std::string path;
 std::set<std::pair<std::string,bool>> seen;int16_t in[4096],a[4096],b[4096];size_t waves=0;
 double lo=100,hi=-100;
 while(f>>std::hex>>id>>bank>>std::dec>>rate>>path){
  // Preserved model routes may share banks; test separately.
  bool preserved=id==VehiclePolish::Elegy||id==0x321b763d05866badull||id==0x074c429dde950bc5ull||id==0x10d323d555ac74dbull;
  if(!seen.emplace(path,preserved).second)continue;
  auto base=ExhaustCalibration::profiles[ExhaustCalibration::choose(ExhaustCalibration::Unknown,bank)];
  for(int db:{3,5,8})for(float rpm:{0.f,1.f}){
   std::ifstream pcm(path,std::ios::binary);assert(pcm);
   auto old=EngineBalance::curve(rate,0,VehiclePolish::model(base,id,rpm,db));
   auto x=VehiclePolish::family(base,bank,id,rpm,db);assert(x.maxMakeup>=x.minMakeup);
   auto now=EngineBalance::curve(rate,0,x);
   EngineBalance oa,ob;
   double pa=0,pb=0,raw=0;size_t total=0;int peak=0;
   while(pcm.read(reinterpret_cast<char*>(in),sizeof in)||pcm.gcount()){
    size_t n=pcm.gcount()/2;
    auto p=oa.plan(in,n,old);oa.process(in,a,n,old,p);
    auto q=ob.plan(in,n,now);ob.process(in,b,n,now,q);
    for(size_t j=0;j<n;++j){peak=std::max(peak,std::abs(int(b[j])));pa+=double(a[j])*a[j];pb+=double(b[j])*b[j];raw+=double(in[j])*in[j];}total+=n;
   }
   assert(total>0&&peak<=29164);
   if(raw>0&&pa>0&&pb>0){
    const double delta=10*std::log10(pb/pa);lo=std::min(lo,delta);hi=std::max(hi,delta);
    if(preserved)assert(std::abs(delta)<.001);
    std::cout<<std::hex<<bank<<' '<<id<<std::dec<<' '<<db<<' '<<rpm<<' '<<10*std::log10(raw/total/(32768.0*32768))<<' '<<10*std::log10(pa/total/(32768.0*32768))<<' '<<10*std::log10(pb/total/(32768.0*32768))<<' '<<peak<<'\n';
   }
   ++waves;
  }
 }
 assert(waves>0);std::cerr<<"PASS "<<waves<<" full waveform/profile/RPM cases, delta RMS "<<lo<<" to "<<hi<<" dB, no digital clipping\n";
}
