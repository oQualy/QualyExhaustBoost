#pragma once
#include "dsp.hpp"
// A single linear EQ followed by bounded block leveling. No waveshaping,
// no hard per-sample compression. A fixed plan is reused on partial writes.
struct CleanPlan {float target=1.f;};
struct CleanMix {
 float low=0,mid=0,air=0,gain=1.f,weight=0.f;
 bool started=false;
 struct Curve {float lowA,midA,airA,bass,bright,makeup,cut,ceiling; float weightA=0.f,weightBoost=0.f; bool weighted=false;};
 static Curve curve(Kind k,bool continuous,bool bike,unsigned rate,const GranularSettings& g,const Settings& legacy,float bikeGain,bool tunedBody=false,bool weighted=false){
  const auto alpha=[rate](float hz){return 1.f-std::exp(-6.28318530718f*hz/rate);};
  if(k==Kind::Pop){
   // Short transients: body and modest makeup; preserve the leading crack.
   return {alpha(380.f),alpha(2400.f),alpha(4200.f),.55f,.04f,1.22f,.50f,.89f,alpha(115.f),.22f,false};
  }
  bool accel=k==Kind::Accel;
  float body=accel?g.accelBody*.80f:0.f,bright=accel?g.brilliance*.74f:0.f;
  if(g.fullBody&&accel){body=body*1.30f+.20f;bright*=.88f;}
  if(!continuous){body=legacy.shelf;bright=0;}
  if(tunedBody&&accel){body=body*1.45f+.35f;bright*=.78f;}
  float makeup=bike?1.f+.86f*(bikeGain-1.f):continuous?1.f:k==Kind::Idle?legacy.idle:legacy.makeup;
  // The body route adds a broad low-mid shelf, not sub-bass alone.
  // Unlike the old treble-heavy curve, preserve upper harmonics without
  // amplifying the hiss band as much. Keep the reference curve identical.
  if(weighted&&continuous&&accel){
   return {alpha(460.f),alpha(2800.f),alpha(4800.f),4.15f,.14f+std::min(bright*.11f,.25f),makeup,.43f,.86f,alpha(115.f),1.0f,true};
  }
  return {alpha(continuous?(g.fullBody?430.f:280.f):190.f),1.f-std::pow(.5f,32000.f/rate),alpha(5200.f),body,bright,makeup,tunedBody?.44f:continuous?.25f:.45f,continuous?.75f:.71f};
 }
 float shape(float x,const Curve& c){
  low+=c.lowA*(x-low);mid+=c.midA*(x-mid);
  weight+=c.weightA*(x-weight);
  float y=(x+c.bass*low+c.weightBoost*weight+c.bright*(x-mid))*c.makeup;
  air+=c.airA*(y-air);
  return y-c.cut*(y-air);
 }
 CleanPlan plan(const int16_t* in,size_t n,const Curve& c,bool continuous,bool tunedBody=false) const{
  if(!n)return {};
  auto copy=*this;double power=0,bodyPower=0;float peak=0;
  for(size_t i=0;i<n;i++){float y=copy.shape(in[i]/32768.f,c);power+=double(y)*y;bodyPower+=double(copy.low)*copy.low;peak=std::max(peak,std::abs(y));}
  float rms=std::sqrt(float(power/n));
  // A bounded RMS target is NOT LUFS or a guarantee of equal in-game volume.
  // Do not lift silence, quiet tails or braking events. Only acceleration levels upward.
  float desired=1.f;
  if(c.weighted&&rms>.015f){
   const float bodyRatio=std::sqrt(float(bodyPower/n))/std::max(rms,.001f);
   const float presence=std::clamp((bodyRatio-.035f)/.115f,0.f,1.f);
   desired=std::clamp(std::pow(.25f/std::max(rms,.001f),.42f),.74f,1.75f);
   if(desired>1.f)desired=1.f+(desired-1.f)*presence;
  }
  else if(continuous&&rms>.04f)desired=std::clamp(std::pow((tunedBody?.235f:.19f)/std::max(rms,.001f),.38f),.66f,tunedBody?1.42f:1.30f);
  // Whole write peak cap; no waveform clipping, including strong transients.
  return {std::min(desired,c.ceiling/std::max(peak,.000001f))};
 }
 void process(const int16_t* in,int16_t* out,size_t n,const Curve& c,CleanPlan p,unsigned rate){
  // Fast reduction prevents overshoot on the next queued grain. Slow recovery
  // avoids abrupt increases and maintains the level through the accepted prefix.
  float release=1.f-std::exp(-1.f/(.065f*rate));
  if(c.weighted&&!started&&n){gain=p.target;started=true;}
  for(size_t i=0;i<n;i++){
   gain=gain>p.target?p.target:gain+release*(p.target-gain);
   float y=shape(in[i]/32768.f,c)*gain;
   out[i]=static_cast<int16_t>(std::lround(std::clamp(y,-c.ceiling,c.ceiling)*32768.f));
  }
 }
};
