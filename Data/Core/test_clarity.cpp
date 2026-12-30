#include "dsp/dsp.hpp"
#include <array>
#include <cassert>
#include <cstdio>
#include <random>
#include <vector>
constexpr double pi=3.14159265358979323846;
double tone_amp(const std::vector<int16_t>& y, double hz, size_t start=3200){
 double c=0,s=0; for(size_t i=start;i<y.size();++i){double w=2*pi*hz*i/32000;c+=y[i]*std::cos(w);s+=y[i]*std::sin(w);}
 return 2*std::hypot(c,s)/(y.size()-start);
}
double thd(const std::vector<int16_t>& y,double hz){
 double h=0;for(int k=2;k<=10;++k){double a=tone_amp(y,hz*k);h+=a*a;}
 return std::sqrt(h)/tone_amp(y,hz);
}
// Previous released sample-by-sample soft knee (car acceleration at 32 kHz).
void old_curve(const std::vector<int16_t>& x,std::vector<int16_t>& y){
 auto cfg=exhaust_timbre();float low=0,mid=0;
 const float a=1.f-std::exp(-6.28318530718f*190.f/32000);
 for(size_t i=0;i<x.size();++i){
  float v=x[i]/32768.f;mid+=.5f*(v-mid);low+=a*(v-low);
  float d=cfg.brilliance*(v-mid)+cfg.accelBody*low;
  float room=d>0?32767.f/32768.f-v:v+1.f;
  d=room>0?std::copysign(room*std::abs(d)/(room+std::abs(d)),d):0;
  y[i]=int16_t(std::lround(std::clamp(v+d,-1.f,32767.f/32768.f)*32768.f));
 }
}
struct LegacyReference {
    float low=0, env=0, limit=1, ramp=0;
    void run(Kind kind, const int16_t* in, int16_t* out, size_t n, const Settings& cfg=Settings{}) {
        if (kind==Kind::None) { std::copy_n(in,n,out); return; }
        const float make=kind==Kind::Idle?cfg.idle:cfg.makeup, ceiling=cfg.ceiling;
        for (size_t i=0; i<n; ++i) {
            float x=in[i]/32768.f; low+=.027115f*(x-low);
            float y=x+cfg.shelf*low, a=std::abs(y);
            env+=(a>env?.0026008f:.00034716f)*(a-env);
            float comp=env>.25f?std::sqrt(.25f/env):1.f;
            ramp=std::min(1.f,ramp+.003125f);
            float z=y*(1.f+(make*comp-1)*ramp);
            float needed=std::min(1.f,ceiling/std::max(std::abs(z),.000001f));
            limit=needed<limit?needed:std::min(limit+.0005207f*(1-limit),needed);
            out[i]=static_cast<int16_t>(std::lround(std::clamp(z*limit,-ceiling,ceiling)*32768.f));
        }
    }
};
int main(){
 auto cfg=exhaust_timbre();
 for(double hz:{100.,1000.}){
  std::vector<int16_t>x(35200),old(x.size()),y(x.size());
  for(size_t i=0;i<x.size();++i)x[i]=int16_t(8000*std::sin(2*pi*hz*i/32000));
  old_curve(x,old);GranularDsp d;
  for(size_t i=0;i<x.size();i+=640)d.run(Kind::Accel,x.data()+i,y.data()+i,std::min(size_t(640),x.size()-i),cfg);
  double before=thd(old,hz),after=thd(y,hz),gain=20*std::log10(tone_amp(y,hz)/tone_amp(old,hz));
  assert(after<before*.1&&std::abs(gain)<1.5);
  printf("PASS: %.0f Hz THD %.4f%% -> %.4f%%, level delta %+.2f dB.\n",hz,before*100,after*100,gain);
 }
 // A full-scale transient in every block must no longer erase the
 // low-frequency EQ. Compare the 200 Hz / 2000 Hz ratio to unmodified PCM.
 std::vector<int16_t> z(35200),eq(z.size());
 for(size_t i=0;i<z.size();++i){
  z[i]=int16_t(11000*std::sin(2*pi*200*i/32000)+11000*std::sin(2*pi*2000*i/32000));
  if(i%640==0)z[i]=32767;
 }
 GranularDsp loud;
 for(size_t i=0;i<z.size();i+=640)loud.run(Kind::Accel,z.data()+i,eq.data()+i,std::min(size_t(640),z.size()-i),cfg);
 double retained=20*std::log10((tone_amp(eq,200)/tone_amp(eq,2000))/(tone_amp(z,200)/tone_amp(z,2000)));
 assert(retained>2.f);
 printf("PASS: 200Hz/2kHz balance %+.2f dB with full-scale peaks.\n",retained);
 // Partial ring writes must reproduce exactly the accepted prefix and state.
 std::array<int16_t,4096>x{},whole{},prefix{};std::mt19937 rng(123);
 for(auto& z:x)z=int16_t(rng()%65536-32768);
 constexpr size_t n=713;
 GranularDsp a,b;float cap=a.run(Kind::Accel,x.data(),whole.data(),x.size(),cfg);
 b.run(Kind::Accel,x.data(),prefix.data(),n,cfg,cap);assert(std::equal(prefix.begin(),prefix.begin()+n,whole.begin()));
 Dsp c,d;auto set=Settings::db(8,3,-1);cap=c.run(Kind::Accel,x.data(),whole.data(),x.size(),set);
 d.run(Kind::Accel,x.data(),prefix.data(),n,set,cap);assert(std::equal(prefix.begin(),prefix.begin()+n,whole.begin()));
 for(auto z:whole)assert(std::abs(int(z))<=int(std::lround(set.ceiling*32768)));
 for(auto k:{Kind::Accel,Kind::Decel,Kind::Idle}){
  LegacyReference original;Dsp restored;
  original.run(k,x.data(),whole.data(),x.size(),set);
  restored.run(k,x.data(),prefix.data(),x.size(),set);
  assert(whole==prefix);
 }
 puts("PASS: restored pair DSP bit-identical to the prior approved implementation.");
 // Silence remains silence with fresh filter states; unknown samples remain exact.
 x.fill(0);GranularDsp e;e.run(Kind::Accel,x.data(),whole.data(),x.size(),cfg);assert(x==whole);
 Dsp f;f.run(Kind::Accel,x.data(),whole.data(),x.size(),set);assert(x==whole);
 for(auto& z:x)z=int16_t(rng()%65536-32768);
 e.run(Kind::None,x.data(),whole.data(),x.size(),cfg);assert(x==whole);
 puts("PASS: peak ceiling, partial ring writes, silence and exact bypass.");
}
