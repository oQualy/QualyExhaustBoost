#include "dsp/vehicle_polish.hpp"
#include "dsp/cleanmix.hpp"
#include <cassert>
#include <vector>
#include <fstream>
#include <iostream>
#include <cmath>
#include <string>
#include "dsp/exhaust_calibration.hpp"
double level(const std::vector<int16_t>& x){double p=0;for(auto v:x)p+=double(v)*v;return 10*log10(p/x.size()/32768./32768.);}
std::vector<int16_t> render(const std::vector<int16_t>& x,EngineBalance::Curve c){
 EngineBalance b;std::vector<int16_t> y(x.size());
 for(size_t i=0;i<x.size();i+=1024){auto n=std::min<size_t>(1024,x.size()-i);auto p=b.plan(x.data()+i,n,c);b.process(x.data()+i,y.data()+i,n,c,p);}
 for(auto v:y)assert(std::abs(int(v))<=29165);return y;
}
int main(int argc,char**argv){
 auto tone=[](double f){std::vector<int16_t>x(32000);for(size_t i=0;i<x.size();++i)x[i]=int16_t(1000*sin(6.28318530718*f*i/32000));return x;};
 // Compare EQ directly at a fixed gain to isolate the spectral effect.
 auto orig=EngineBalance::curve(32000,0,ExhaustCalibration::profiles[0]);
 auto rb=EngineBalance::curve(32000,1,VehiclePolish::elegy(ExhaustCalibration::profiles[0],1));
 orig.fixedMakeup=rb.fixedMakeup=1;
 auto delta=[&](double freq){auto x=tone(freq);return level(render(x,rb))-level(render(x,orig));};
 assert(delta(1350)>2.5&&std::abs(delta(80))<.3&&delta(8000)<2);
 auto pop=VehiclePolish::pop(32000);assert(pop.fixedMakeup>1);
 std::vector<int16_t> silent(1024);assert(render(silent,pop)==silent);
 std::cout<<"PASS: Elegy 80/1350/8000 Hz delta "<<delta(80)<<" "<<delta(1350)<<" "<<delta(8000)<<" dB; pop silence and ceiling.\n";
 if(argc<3)return 0;
 std::ifstream in(argv[1],std::ios::binary);std::vector<int16_t>x;int16_t v;while(in.read((char*)&v,2))x.push_back(v);
 assert(!x.empty());auto t=ExhaustCalibration::profiles[std::stoi(argv[2])];std::string f=argv[1];
 bool bike=f.find("4d234b95")!=std::string::npos||f.find("c4f59bea")!=std::string::npos;
 bool elegy=f.find("d17325ba")!=std::string::npos||f.find("fec58583")!=std::string::npos;
 std::vector<int16_t> old(x.size()),out;
 if(bike){CleanMix b;auto timbre=exhaust_timbre();auto c=CleanMix::curve(Kind::Accel,true,true,32000,timbre,Settings{},2.5118864f,false,false);
 for(size_t i=0;i<x.size();i+=1024){auto n=std::min<size_t>(1024,x.size()-i);auto p=b.plan(x.data()+i,n,c,true,false);b.process(x.data()+i,old.data()+i,n,c,p,32000);}
 out=render(x,VehiclePolish::double_t(32000,t,2.5118864f));}
 else{old=render(x,EngineBalance::curve(32000,0,t));out=render(x,EngineBalance::curve(32000,1,elegy?VehiclePolish::elegy(t,1):VehiclePolish::cheetah(t,1)));}
 std::cout<<f<<" RMS old "<<level(old)<<" new "<<level(out)<<" delta "<<level(out)-level(old)<<" dB\n";
}
