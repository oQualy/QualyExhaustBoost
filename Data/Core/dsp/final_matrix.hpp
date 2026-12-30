#pragma once
#include <cmath>
#include <algorithm>
#include <cstdint>
#include <array>
namespace FinalMatrix {
// Native renderer constructs 15 independent 4x4 float routing matrices,
// followed by 15 four-byte routing records. A 0x7fff ID is unused.
constexpr unsigned groups=15,channels=16;
constexpr float maxBoost=13.5f,peakLimit=8.f;
struct Result {unsigned groups=0;float ratio=1.f,peak=0.f;};
inline Result apply(float* samples,const uint16_t* routes,float db) noexcept {
 Result out{};
 if(!samples||!routes||!std::isfinite(db)||db<=0.f)return out;
 float peak=0.f;
 for(unsigned i=0;i<groups;i++){
  if((routes[i]&0x7fffu)==0x7fffu)continue;
  for(unsigned j=0;j<channels;j++){
   float v=samples[i*channels+j];
   if(!std::isfinite(v))return {};
   peak=std::max(peak,std::abs(v));
  }
 }
 if(peak<=1e-8f)return {};
 const float ratio=std::min(std::pow(10.f,std::min(db,maxBoost)/20.f),std::max(1.f,peakLimit/peak));
 if(ratio<=1.f)return {};
 for(unsigned i=0;i<groups;i++){
  if((routes[i]&0x7fffu)==0x7fffu)continue;
  for(unsigned j=0;j<channels;j++)samples[i*channels+j]*=ratio;
  out.groups++;
 }
 out.ratio=ratio;out.peak=peak*ratio;return out;
}
}
