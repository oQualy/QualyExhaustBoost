#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>

namespace WaveOutputGain {
constexpr unsigned samples=256;
constexpr float maxDb=2.5f;
constexpr float ceiling=0.96f;
struct Result {
 float gain=1.f, nativePeak=0.f, contributionPeak=0.f;
 bool valid=false, limited=false;
};
// The native group buffer already holds earlier waves. "before" is the
// buffer immediately before one native wave is rendered into it. Never
// amplify the previously rendered engine/other waves or the entire bus.
inline Result apply(const float* before,float* after,float requestedDb,bool enabled=true) noexcept {
 Result r{};
 if(!before||!after||!std::isfinite(requestedDb))return r;
 for(unsigned i=0;i<samples;++i){
  if(!std::isfinite(before[i])||!std::isfinite(after[i]))return r;
  const float delta=after[i]-before[i];
  if(!std::isfinite(delta))return r;
  r.nativePeak=std::max(r.nativePeak,std::abs(after[i]));
  r.contributionPeak=std::max(r.contributionPeak,std::abs(delta));
 }
 r.valid=true;
 if(!enabled||requestedDb<=0.f||r.contributionPeak<=1e-9f)return r;
 const float desired=std::pow(10.f,std::min(requestedDb,maxDb)/20.f)-1.f;
 float extra=desired;
 // Float native mix may already exceed unity. Preserve that original
 // signal intact, but never make its existing peak worse.
 const float room=std::max(ceiling,r.nativePeak);
 for(unsigned i=0;i<samples;++i){
  const float delta=after[i]-before[i];
  if(delta>1e-9f)extra=std::min(extra,(room-after[i])/delta);
  else if(delta< -1e-9f)extra=std::min(extra,(-room-after[i])/delta);
 }
 extra=std::clamp(extra,0.f,desired);
 r.limited=extra<desired-1e-5f;
 if(extra<=1e-5f)return r;
 for(unsigned i=0;i<samples;++i)after[i]+=(after[i]-before[i])*extra;
 r.gain=1.f+extra;
 return r;
}
}
