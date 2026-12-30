#pragma once
#include <algorithm>
#include <cstdint>
#include <array>
namespace QualyShift {
// Retain a real queued downshift when the gearbox briefly reports an
// ineligible upshift; measure the actual post-shift RPM, not an estimate.
inline bool accept_replacement(bool pending,bool pendingUp,bool up,
 bool eligibleUp,bool reschedule) noexcept {
 if(up&&!eligibleUp)return false;
 if(!pending)return true;
 if(!pendingUp&&up)return false;
 return reschedule;
}
inline float downshift_rpm(float peak,float measured,int gear,int target) noexcept {
 return gear==target?std::max(peak,measured):peak;
}
// Each genuine reduction retains its own event. The previous one-slot
// pending state overwrote earlier reductions during rapid braking.
struct Reduction {
 int8_t prev=0,cur=0;float rpm=0.f,thr=0.f;uint64_t at=0,created=0;
 uint32_t delay=0;bool rapid=false;
};
struct ReductionQueue {
 static constexpr unsigned capacity=16;
 static constexpr uint64_t maxAge=1000;
 std::array<Reduction,capacity> q{};unsigned count=0;
 void clear() noexcept{count=0;}
 bool push(Reduction r)noexcept{
  if(r.prev<=r.cur||r.cur<1||count>=capacity)return false;
  q[count++]=r;return true;
 }
 void observe(int gear,float rpm)noexcept{
  for(unsigned i=0;i<count;++i)q[i].rpm=downshift_rpm(q[i].rpm,rpm,gear,q[i].cur);
 }
 void drop_front()noexcept{if(count){for(unsigned i=1;i<count;++i)q[i-1]=q[i];--count;}}
 bool due(uint64_t now,Reduction& out)noexcept{
  while(count&&now>=q[0].created&&now-q[0].created>maxAge)drop_front();
  if(!count||now<q[0].at)return false;
  out=q[0];return true;
 }
};
struct Cooldowns {
 uint64_t global=0,dir[3]{};
 bool blocked(uint64_t now,unsigned kind,unsigned ms,unsigned minimum) const noexcept {
  return (global&&now-global<std::max(minimum,85u))||
         (kind<3&&dir[kind]&&now-dir[kind]<ms);
 }
 uint64_t remaining(uint64_t now,unsigned kind,unsigned ms,unsigned minimum) const noexcept {
  const uint64_t g=global?global+std::max(minimum,85u):0;
  const uint64_t d=kind<3&&dir[kind]?dir[kind]+ms:0;
  const auto until=std::max(g,d);return until>now?until-now:0;
 }
 void commit(uint64_t now,unsigned kind) noexcept {global=now;if(kind<3)dir[kind]=now;}
};
}
