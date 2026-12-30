#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
// Exact RC31 private-decoder PCM transfer function.
namespace QualityPCM {
inline float apply(int16_t* pcm,unsigned count,float db)noexcept{
 if(!pcm||!count||count>8192||!std::isfinite(db)||db<=0.f)return 1.f;
 int peak=0;for(unsigned i=0;i<count;++i)peak=std::max(peak,std::abs(int(pcm[i])));
 if(!peak||peak>=30000)return 1.f;
 const float gain=std::min(std::pow(10.f,std::min(db,8.f)/20.f),30000.f/float(peak));
 if(gain<=1.0001f)return 1.f;
 for(unsigned i=0;i<count;++i)pcm[i]=int16_t(std::lround(float(pcm[i])*gain));
 return gain;
}
}
