#include "dsp/cleanmix.hpp"
#include <array>
#include <cassert>
#include <cstdio>
constexpr double pi=3.14159265358979323846;
double energy(const int16_t* a,size_t n){double e=0;for(size_t i=0;i<n;i++)e+=double(a[i])*a[i];return std::sqrt(e/n);}
double run(float hz,int amp,bool continuous){
 std::array<int16_t,4096>x{},y{};
 for(size_t i=0;i<x.size();++i)x[i]=int16_t(amp*std::sin(2*pi*hz*i/32000));
 CleanMix d;auto c=CleanMix::curve(Kind::Accel,continuous,false,32000,exhaust_timbre(),Settings::db(8,3,-1),1);
 auto p=d.plan(x.data(),x.size(),c,continuous);
 d.process(x.data(),y.data(),y.size(),c,p,32000);
 for(auto v:y)assert(std::abs(int(v))<=std::lround(c.ceiling*32768));
 return energy(y.data()+1024,y.size()-1024);
}
int main(){
 auto quiet=run(200,2500,true),loud=run(200,10000,true);
 double levelDiff=20*std::log10(loud/quiet);
 printf("Clean normalized 200Hz: input difference 12.04 dB -> %.2f dB\n",levelDiff);
 assert(levelDiff<11&&levelDiff>3);
 auto c=CleanMix::curve(Kind::Decel,false,false,32000,exhaust_timbre(),Settings::db(8,3,-1),1);
 std::array<int16_t,4096>x{},y{},z{};
 for(size_t i=0;i<x.size();++i)x[i]=int16_t(15000*std::sin(.02*i)+16000*std::sin(.9*i));
 CleanMix a,b;auto p=a.plan(x.data(),x.size(),c,false);
 a.process(x.data(),y.data(),x.size(),c,p,32000);
 b.process(x.data(),z.data(),713,c,p,32000);
 assert(std::equal(z.begin(),z.begin()+713,y.begin()));
 for(auto v:y)assert(std::abs(int(v))<=std::lround(c.ceiling*32768));
 x.fill(0);CleanMix silence;auto q=silence.plan(x.data(),x.size(),c,false);silence.process(x.data(),z.data(),x.size(),c,q,32000);assert(x==z);
 printf("PASS: peak cap %.2f, accepted prefix exact, silence preserved.\n",c.ceiling);
}
