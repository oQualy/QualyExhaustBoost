#pragma once
#include <cstdint>
#include <cmath>
namespace QualyFlames {
struct StandingFlame {
 uint64_t held=0,last=0;
 bool armed=false;
 // Visual-only throttle-release detector. Uses normalized telemetry, not
 // special gear values; works in neutral if the native telemetry is active.
 bool step(uint64_t now,bool stopped,float rpm,float throttle){
  if(!stopped||!std::isfinite(rpm)||!std::isfinite(throttle)||(last&&now-last>250)){
   *this={}; if(!stopped)return false;
  }
  last=now;
  if(throttle>=.45f&&rpm>=.55f){
   if(!held)held=now;
   if(now-held>=200)armed=true;
   return false;
  }
  held=0;
  if(throttle<=.12f){
   bool fire=armed&&rpm>=.43f;
   armed=false;return fire;
  }
  if(rpm<.43f)armed=false;
  return false;
 }
};
}
