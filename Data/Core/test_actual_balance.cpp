#include "dsp/cleanmix.hpp"
#include "dsp/engine_balance.hpp"
#include <fstream>
#include <vector>
#include <filesystem>
#include <iostream>
double energy(const std::vector<int16_t>& x){double p=0;for(auto v:x)p+=double(v)*v;return 10*log10(p/x.size()/32768./32768.);}
int main(int argc,char**argv){for(auto &ent:std::filesystem::directory_iterator(argv[1])){
 auto f=ent.path();auto n=f.filename().string();if(n.find("_a_")==std::string::npos)continue;
 std::ifstream in(f,std::ios::binary);std::vector<int16_t>x;int16_t v;while(in.read((char*)&v,2))x.push_back(v);
 std::vector<int16_t>y(x.size()),z(x.size());auto g=exhaust_timbre();g.fullBody=true;CleanMix d;EngineBalance bal;auto c=CleanMix::curve(Kind::Accel,true,false,32000,g,Settings{},1,true,true);auto bc=EngineBalance::curve(32000);
 const size_t block=argc>3?std::stoul(argv[3]):1024;for(size_t i=0;i<x.size();i+=block){auto count=std::min<size_t>(block,x.size()-i);auto p=d.plan(x.data()+i,count,c,true,true);d.process(x.data()+i,y.data()+i,count,c,p,32000);auto p2=bal.plan(x.data()+i,count,bc);bal.process(x.data()+i,z.data()+i,count,bc,p2);}
 std::cout<<n<<" raw "<<energy(x)<<" old "<<energy(y)<<" new "<<energy(z)<<"\n";
 std::ofstream old(std::string(argv[2])+"/old_"+n,std::ios::binary);old.write((char*)y.data(),y.size()*2);std::ofstream out(std::string(argv[2])+"/new_"+n,std::ios::binary);out.write((char*)z.data(),z.size()*2);
 }}
