#include "dsp/reflection_presence.hpp"
#include "dsp/live_wave_gain.hpp"
#include <cassert>
#include <cstdio>
int main(){
 for(int profile:{3,5,8}){
  ReflectionPresence::State room;
  DrivePresence::State drive;
  float idle=.25f, raw=.25f, adjustment=0.f, reflected=0.f;
  auto base=LiveWave::output_db(profile);
  assert(room.update(1,10,100,idle,profile,true,{.15f,0})==0.f);
  drive.update(1,100,idle,profile,true,{.15f,0});
  for(uint64_t ms=110;ms<=1000;ms+=10){
   reflected=room.update(1,10,ms,raw,profile,true,{.65f,.8f});
   adjustment=drive.update(1,ms,raw,profile,true,{.65f,.8f});
  }
  assert(reflected>.20f&&reflected<2.f);
  auto original=DrivePresence::apply(raw,base,adjustment);
  auto enhanced=DrivePresence::apply(raw,base,adjustment+reflected);
  assert(enhanced>original);
  assert(20.f*std::log10(enhanced/raw)<=11.251f);
  printf("Profile %d: effective extra %.2f dB, total %.2f dB\n",profile,20.f*std::log10(enhanced/original),20.f*std::log10(enhanced/raw));
  // Independent emitter or recycled native generation: no retained energy.
  assert(room.update(2,10,1010,raw,profile,true,{.65f,.8f})==0.f);
  assert(room.update(2,11,1020,raw,profile,true,{.65f,.8f})==0.f);
  assert(room.update(2,11,1330,raw,profile,true,{.65f,.8f})==0.f);
  assert(room.update(2,11,1340,raw,profile,false,{.65f,.8f})==0.f);
  assert(room.update(2,11,1350,raw,profile,true,{.15f,0})==0.f);
  assert(room.update(2,11,1360,0.f,profile,true,{.65f,.8f})==0.f);
  assert(room.update(2,11,1370,NAN,profile,true,{.65f,.8f})==0.f);
 }
 puts("PASS reflection-energy envelope, no EQ, no carryover, capped gain");
}
