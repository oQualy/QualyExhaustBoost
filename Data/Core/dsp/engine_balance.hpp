#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstddef>
#include <type_traits>
// Continuous exhaust only. Linear shelves, RMS leveling, bounded dynamic
// gain with within-write lookahead. Never delay PCM or change pitch.
struct EngineBalance {
 static constexpr size_t MaxSamples=4096;
 struct Biquad {
  float b0=1,b1=0,b2=0,a1=0,a2=0;
 };
 struct State {
  float z1=0,z2=0;
  float run(float x,const Biquad& c) noexcept {
   float y=c.b0*x+z1;
   z1=c.b1*x-c.a1*y+z2;z2=c.b2*x-c.a2*y;
   return y;
  }
 };
 struct Tuning {float low=5.f,mid=6.f,high=-10.f,target=.52f,maxMakeup=2.6f,presence=0.f,presenceHz=1350.f,minMakeup=.85f;};
 struct Curve{
  Biquad low{},mid{},high{};
  float target=.38f,maxMakeup=2.2f,ceiling=.79f,makeupA=0,attack=0,release=0,fixedMakeup=0;
  Biquad presence{};
  float minMakeup=.85f,levelA=0.f,exponent=.8f;
 };
 struct Plan {float makeup=1.f,initialPower=0.f;std::array<float,MaxSamples> cap{};};
 State low{},mid{},high{},presence{};
 float makeup=1.f,limit=1.f;
 bool initialized=false,levelInitialized=false;
 float levelPower=0.f;
 static Biquad shelf(float hz,float db,unsigned rate,bool high) noexcept{
  const float A=std::pow(10.f,db/40.f),w=6.28318530718f*hz/rate;
  const float c=std::cos(w),s=std::sin(w),beta=std::sqrt(2.f*A)*s;
  float b0,b1,b2,a0,a1,a2;
  if(!high){
   b0=A*((A+1)-(A-1)*c+beta);b1=2*A*((A-1)-(A+1)*c);b2=A*((A+1)-(A-1)*c-beta);
   a0=(A+1)+(A-1)*c+beta;a1=-2*((A-1)+(A+1)*c);a2=(A+1)+(A-1)*c-beta;
  }else{
   b0=A*((A+1)+(A-1)*c+beta);b1=-2*A*((A-1)+(A+1)*c);b2=A*((A+1)+(A-1)*c-beta);
   a0=(A+1)-(A-1)*c+beta;a1=2*((A-1)-(A+1)*c);a2=(A+1)-(A-1)*c-beta;
  }
  return {b0/a0,b1/a0,b2/a0,a1/a0,a2/a0};
 }
 static Biquad peak(float hz,float db,unsigned rate) noexcept{
  if(db==0.f)return {};
  const float A=std::pow(10.f,db/40.f),w=6.28318530718f*hz/rate;
  const float c=std::cos(w),alpha=std::sin(w)/(2.f*.9f),a0=1.f+alpha/A;
  return {(1.f+alpha*A)/a0,-2.f*c/a0,(1.f-alpha*A)/a0,-2.f*c/a0,(1.f-alpha/A)/a0};
 }
 static Curve curve(unsigned rate,float spark,const Tuning& t) noexcept {
  rate=std::clamp(rate,16000u,48000u);
  // The additional upper harmonics are moderated instead of boosted across
  // the whole treble band. Only a mild high-RPM presence is retained.
  auto a=[rate](float sec){return 1.f-std::exp(-1.f/(sec*rate));};
  Curve result{shelf(115.f,t.low,rate,false),shelf(420.f,t.mid,rate,false),
          shelf(2000.f,t.high+1.0f*std::clamp(spark,0.f,1.f),rate,true),
          t.target,t.maxMakeup,.89f,a(.018f),a(.001f),a(.011f)};
  result.minMakeup=t.minMakeup;result.presence=peak(std::clamp(t.presenceHz,300.f,3000.f),t.presence,rate);return result;
 }
 static Curve curve(unsigned rate,float spark=0.f) noexcept{return curve(rate,spark,Tuning{});}
 float shape(float x,const Curve& c) noexcept{return presence.run(high.run(mid.run(low.run(x,c.low),c.mid),c.high),c.presence);}
 float next_makeup(float target,const Curve& c) noexcept{
  if(!initialized){makeup=target;initialized=true;}
  else makeup+=c.makeupA*(target-makeup);
  return makeup;
 }
 static float normalize(int16_t x) noexcept{return x/32768.f;}
 static float normalize(float x) noexcept{return x;}
 template<class Sample> Plan plan(const Sample* in,size_t n,const Curve& c) const noexcept{
  Plan p{};if(!n||n>MaxSamples)return p;
  auto scan=*this;double power=0;
  // Reuse the plan's array as temporary EQ output, then replace it by caps.
  for(size_t i=0;i<n;++i){const float y=scan.shape(normalize(in[i]),c);p.cap[i]=y;power+=double(y)*y;}
  p.initialPower=float(power/n);
  float estimate=p.initialPower;
  if(c.levelA>0.f&&levelInitialized){
   const float w=1.f-std::pow(1.f-c.levelA,float(n));
   estimate=levelPower+(estimate-levelPower)*w;
  }
  const float rms=std::sqrt(std::max(estimate,0.f));
  // Ignore low-level noise/silence; target is an RMS design value, not LUFS.
  if(c.fixedMakeup>0.f)p.makeup=c.fixedMakeup;
  else if(rms>.018f&&p.initialPower>.000324f)p.makeup=std::clamp(std::pow(c.target/rms,c.exponent),c.minMakeup,c.maxMakeup);
  auto dynamics=*this;
  for(size_t i=0;i<n;++i){
   float g=dynamics.next_makeup(p.makeup,c);
   p.cap[i]=std::min(1.f,c.ceiling/std::max(std::abs(p.cap[i])*g,1e-8f));
  }
  // Backward pass gives a short, smooth attack ahead of peaks, entirely
  // within the samples already present in this ring write. No added latency.
  float next=1.f;
  for(size_t i=n;i-->0;){next=std::min(p.cap[i],next+c.attack*(1.f-next));p.cap[i]=next;}
  return p;
 }
 template<class Sample> void process(const Sample* in,Sample* out,size_t n,const Curve& c,const Plan& p) noexcept{
  for(size_t i=0;i<n;++i){
   const float g=next_makeup(p.makeup,c);
   limit=std::min(p.cap[i],limit+c.release*(1.f-limit));
   float shaped=shape(normalize(in[i]),c);
   if(c.levelA>0.f){if(!levelInitialized){levelPower=p.initialPower;levelInitialized=true;}
    levelPower+=c.levelA*(shaped*shaped-levelPower);}
   float y=shaped*g*limit;
   if constexpr(std::is_same_v<Sample,float>)out[i]=std::clamp(y,-c.ceiling,c.ceiling);
   else out[i]=static_cast<int16_t>(std::lround(std::clamp(y,-c.ceiling,c.ceiling)*32768.f));
  }
 }
};
