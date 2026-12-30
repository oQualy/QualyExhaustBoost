#include "dsp/cache_exhaust.hpp"
#include "dsp/vehicle_polish.hpp"
#include <fstream>
#include <vector>
#include <set>
#include <iostream>
#include <string>
double p(const int16_t*x,size_t n){double s=0;for(size_t i=0;i<n;++i)s+=double(x[i])*x[i];return s;}
int main(int argc,char**argv){
 std::ifstream ix(argv[1]);uint64_t model;uint32_t bank;unsigned rate;std::string path;std::set<std::pair<uint32_t,std::string>> seen;unsigned count=0;double sum=0,oldsum=0,change=0,peak=0,minDb=100,maxDb=-100;
 while(ix>>std::hex>>model>>bank>>std::dec>>rate>>path){if(!seen.emplace(bank,path).second)continue;
 auto f=EngineFamily::find(bank);if(f==CacheExhaust::F::F6)continue;
 std::ifstream file(path,std::ios::binary);std::vector<int16_t>x;int16_t v;while(file.read((char*)&v,2))x.push_back(v);if(x.empty())continue;
 EngineBalance a,b;auto c=CacheExhaust::curve(rate,f),old=VehiclePolish::instance_quality(rate,bank,0,8,.65f,bank==0x4d234b95||bank==0xc4f59bea);double raw=0,newp=0,oldp=0;
 for(size_t i=0;i<x.size();i+=1024){size_t n=std::min<size_t>(1024,x.size()-i);int16_t y[1024],z[1024];auto ap=a.plan(x.data()+i,n,c),bp=b.plan(x.data()+i,n,old);CacheExhaust::process(a,x.data()+i,y,n,c,ap);b.process(x.data()+i,z,n,old,bp);raw+=p(x.data()+i,n);newp+=p(y,n);oldp+=p(z,n);for(size_t j=0;j<n;++j)peak=std::max(peak,std::abs(y[j]/32768.0));}
 if(raw<=0||newp<=0||oldp<=0)continue;
 double diff=10*log10(newp/oldp)+1.5;sum+=10*log10(newp/raw);oldsum+=10*log10(oldp/raw);change+=diff;minDb=std::min(minDb,diff);maxDb=std::max(maxDb,diff);++count;
 if(bank==0x4d234b95||bank==0xc4f59bea||bank==0xd17325ba||bank==0xfec58583)std::cout<<std::hex<<bank<<std::dec<<" delta incl presence "<<diff<<" dB\n";
 }
 std::cout<<count<<" average new/raw "<<sum/count<<" dB, old/raw "<<oldsum/count<<" dB, estimated dry delta incl +1.5 "<<change/count<<" dB (range "<<minDb<<" to "<<maxDb<<"), peak "<<peak<<"\n";
}
