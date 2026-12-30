#pragma once
#include "ExhaustScope.h"
#include "RoadWorkshopModels.h"
// Script-thread-only item and model lookup, originally used by ITEM and GET_ENTITY_MODEL.
namespace ExhaustScope {
inline Registry<> registry;
inline uintptr_t image=0;
inline std::atomic<bool> verified{false};
inline uint64_t lastCheck=0,lastReport=0;
inline std::atomic<uint64_t> cabinEntity{0};
inline SRWLOCK cameraLock=SRWLOCK_INIT;
struct CameraState {uint64_t entity=0,seen=0;float x=0,y=0,z=0,yaw=0;};
inline CameraState camera{};
inline bool camera_state(uint64_t entity,float* out) noexcept {
 if(!entity||!out||!TryAcquireSRWLockShared(&cameraLock))return false;
 const auto c=camera;
 ReleaseSRWLockShared(&cameraLock);
 if(c.entity!=entity||GetTickCount64()-c.seen>150)return false;
 out[0]=c.x;out[1]=c.y;out[2]=c.z;out[3]=c.yaw;return true;
}
inline void update_camera(uint64_t entity,uint64_t now) noexcept {
 CameraState c{};
 constexpr uint64_t Coord=0x13D4BE90ACAD1FDAull,Rot=0x7A22D9359FD97A42ull;
 if(entity&&QualyFlames::exists&&QualyFlames::exists(Coord)&&QualyFlames::exists(Rot)){
  const auto pos=QualyFlames::native<QualyFlames::Vec>(Coord);
  const auto rot=QualyFlames::native<QualyFlames::Vec>(Rot,2);
  if(std::isfinite(pos.x)&&std::isfinite(pos.y)&&std::isfinite(pos.z)&&std::isfinite(rot.z)&&std::abs(rot.z)<=360.f)
   c={entity,now,pos.x,pos.y,pos.z,rot.z};
 }
 AcquireSRWLockExclusive(&cameraLock);camera=c;ReleaseSRWLockExclusive(&cameraLock);
}
inline bool sig(uintptr_t rva,const uint8_t* bytes,size_t len) noexcept {
 uint8_t actual[32]{};SIZE_T n=0;
 return len<=sizeof(actual)&&ReadProcessMemory(GetCurrentProcess(),(void*)(image+rva),actual,len,&n)&&n==len&&!memcmp(actual,bytes,len);
}
inline bool setup(uintptr_t base) noexcept {
 if(verified)return true;
 if(!base)return false;
 image=base;
 const uint8_t pool[]={0x4c,0x8d,0x2d,0x76,0x3c,0xfd,0x05};
 const uint8_t generation[]={0xc4,0xc2,0x38,0xf7,0xfb,0x39,0xcf,0x75,0x14,0x41,0x8b,0x4a,0x30};
 const uint8_t addr[]={0x45,0x0f,0xaf,0x4a,0x08,0x4c,0x01,0xc9};
 const uint8_t item[]={0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x56,0x57,0x53,0x48,0x83,0xec,0x30};
 const uint8_t itemCall[]={0xe8,0x9d,0x17,0x79,0xfc};
 const uint8_t model[]={0x8b,0x48,0x5c,0xe8,0x66,0x13,0x24,0x04};
 const uint8_t def[]={0x81,0xe1,0xff,0xff,0x3f,0,0x81,0xf9,0xff,0xff,0x3f,0};
 const uint8_t guardRef[]={0x48,0x8d,0x3d,0x4a,0x1d,0x05,0x06};
 const uint8_t guardEnter[]={0x41,0x57,0x41,0x56,0x56,0x57,0x55,0x53,0x48,0x83,0xec,0x28};
 const uint8_t guardExit[]={0x48,0x8b,0x01,0xff,0x49,0x10,0x75,0x2a};
 verified=sig(0x4a8278f,guardRef,sizeof(guardRef))&&sig(0x4b40,guardEnter,sizeof(guardEnter))&&sig(0x4d9dab0,guardExit,sizeof(guardExit))&&sig(0x4beab43,pool,sizeof(pool))&&sig(0x4beab78,generation,sizeof(generation))&&sig(0x4beabd2,addr,sizeof(addr))&&sig(0x1244dc0,item,sizeof(item))&&sig(0x4ab361e,itemCall,sizeof(itemCall))&&sig(0xc51662,model,sizeof(model))&&sig(0x4e929d0,def,sizeof(def));
 logLine(verified?"[QualyScope] workshop per ECS entity enabled (player and traffic)":"[QualyScope] OFF: native item/model/pool signature mismatch");
 return verified;
}
inline uintptr_t live(uint32_t raw) noexcept {
 __try{
  const uint32_t index=raw&0x1ffffu;
  if(index==0x1ffffu)return 0;
  const auto pool=*reinterpret_cast<const uintptr_t*>(image+0xabbe7c0+8*((raw>>17)&31));
  if(!pool)return 0;
  const auto entries=*reinterpret_cast<const uintptr_t*>(pool+0x28);
  if(!entries)return 0;
  const auto word=*reinterpret_cast<const uint32_t*>(entries+4*index);
  if(((word>>17)&0x7ffu)!=(raw>>22))return 0;
  const auto flags=*reinterpret_cast<const uint32_t*>(pool+0x30);
  if((word&flags)!=flags)return 0;
  const auto data=*reinterpret_cast<const uintptr_t*>(pool);
  const auto stride=*reinterpret_cast<const uint32_t*>(pool+8);
  if(!data||stride<0xa0)return 0;
  const auto obj=data+uint64_t(index)*stride;
  return *reinterpret_cast<const uint32_t*>(obj+0x9c)==raw?obj:0;
 }__except(EXCEPTION_EXECUTE_HANDLER){return 0;}
}
inline uint64_t model_of(uintptr_t obj) noexcept {
 __try{
  auto meta=*reinterpret_cast<const uintptr_t*>(obj+0x20);
  if(!meta)return 0;
  using Fn=uintptr_t(*)(uint32_t);
  auto m=reinterpret_cast<Fn>(image+0x4e929d0)(*reinterpret_cast<const uint32_t*>(meta+0x5c));
  return m?*reinterpret_cast<const uint64_t*>(m+0x60):0;
 }__except(EXCEPTION_EXECUTE_HANDLER){return 0;}
}
inline uint32_t item_of(uint32_t raw) noexcept {
 __try{
  uint32_t item=0;
  using Fn=void(*)(uint32_t*,uint32_t,uint32_t);
  reinterpret_cast<Fn>(image+0x1244dc0)(&item,raw,QualyFlames::PhysicalSlot);
  return item;
 }__except(EXCEPTION_EXECUTE_HANDLER){return 0;}
}
// The original ITEM handler takes this exact recursive native guard.
// Hold it for pool/model/item resolution, and release even if an AV occurs.
inline uint64_t query(uint32_t raw,uint32_t& item) noexcept {
 using Guard=void(*)(void*);
 auto guard=reinterpret_cast<void*>(image+0xaad44e0);
 uint64_t m=0;
 __try{
  reinterpret_cast<Guard>(image+0x4b40)(guard);
  __try{
   const auto obj=live(raw);
   if(obj){
    m=model_of(obj);
    if(m&&live(raw)==obj)item=item_of(raw);
    if(live(raw)!=obj){m=0;item=0;}
   }
  }__finally{reinterpret_cast<Guard>(image+0x4d9dab0)(guard);}
 }__except(EXCEPTION_EXECUTE_HANDLER){return 0;}
 return m;
}
// The seat native and the direct item inspection use the same physical
// slot. A negative seat read is NOT evidence of removal: ITEM returns
// zero when its underlying customization component cannot be resolved.
struct QueryTrace {uint32_t raw=0,item=0;uint64_t model=0;Inspection verdict=Inspection::unknown;bool used=false;};
inline std::array<QueryTrace,2048> queryTrace{};
inline Inspection compatible(uint32_t raw) noexcept {
 uint32_t item=0;
 const auto m=query(raw,item);
 const auto now=uint32_t(GetTickCount64());
 const auto id=uint64_t(raw)+1;
 using namespace QualyFlames;
 Inspection result=Inspection::unknown;
 if(m){
  const bool excluded=m==0x684a6b97b6b0ac27ull||m==0x8fdcf2bd589c7ca0ull||m==0xeebae6ad3830e800ull;
  // Known road models are positively classified from the supplied data;
  // a changing script classification cannot revoke their physical proof.
  if(excluded)result=Inspection::rejected;
  else if(!installed(item))result=Inspection::absent;
  else if(!modified_exhaust(item))result=Inspection::rejected;
  else if(road_model(m)||(native<uint32_t>(CAR,m)&0xff)||(native<uint32_t>(BIKE,m)&0xff))result=Inspection::tuned;
 }
 // Bootstraps a newly seated tuned vehicle if only the verified script
 // handle could resolve the installed part on this frame.
 if((result==Inspection::unknown||result==Inspection::absent)&&workshopSeat.read(id,now)==1)
   result=Inspection::tuned;
 auto& trace=queryTrace[Registry<>::index(raw)];
 if(result==Inspection::tuned||registry.previously_confirmed(id,now)||id==roadDriver.load(std::memory_order_acquire)){
  if(!trace.used||trace.raw!=raw||trace.item!=item||trace.model!=m||trace.verdict!=result){
   char msg[240];sprintf_s(msg,"[QualyScope] workshop_query ecs=%08X model=%016llX item=%08X verdict=%u seat=%d",raw,m,item,unsigned(result),workshopSeat.read(id,now));logLine(msg);
   trace={raw,item,m,result,true};
  }
 }
 return result;
}
inline void tick(uintptr_t base,uint64_t now) noexcept {
 if(!QualyFlames::resolve||now-lastCheck<25)return;
 lastCheck=now;
 if(!verified){
  static bool attempted=false;
  if(attempted)return;
  attempted=true;if(!setup(base))return;
 }
 cabinEntity.store(0,std::memory_order_release);
 registry.prioritize(QualyFlames::roadDriver.load(std::memory_order_acquire),uint32_t(now),compatible);
 registry.refresh(uint32_t(now),compatible);
 if(now-lastReport>=15000){
  lastReport=now;char msg[320];
  sprintf_s(msg,"[QualyScope] workshop_checked=%llu accepted=%llu denied=%llu missing=%llu hard_denied=%llu native_bridge=%llu cabin_entity=%016llX",registry.checked.load(),registry.accepted.load(),registry.denied.load(),registry.missing.load(),registry.hardDenied.load(),registry.bridged.load(),cabinEntity.load());logLine(msg);
  const auto t=uint32_t(GetTickCount64());
  unsigned n=0;
  for(const auto& c:registry.cells){
   const auto seen=c.seen.load(std::memory_order_acquire);
   const auto raw=uint32_t(seen>>32);
   if(!Registry<>::fresh(seen,raw,t,1500))continue;
   const auto proof=c.confirmed.load(std::memory_order_acquire);
   const bool confirmed=Registry<>::fresh(proof,raw,t,Registry<>::proofAge);
   const auto id=uint64_t(raw)+1;
   if(!confirmed&&id!=QualyFlames::roadDriver.load(std::memory_order_acquire))continue;
   const auto d=c.decision.load(std::memory_order_acquire);
   const auto ev=c.native.load(std::memory_order_acquire);
   const int attr=Registry<>::fresh(ev,raw,t,Registry<>::nativeAge)?int(ev&1u):-1;
   sprintf_s(msg,"[QualyScope] scope_ecs=%08X physical_now=%d physical_proof=%d native_attr=%d seat=%d allowed=%d",
      raw,int(Registry<>::fresh(d,raw,t,750)&&(d&1u)),int(confirmed),attr,QualyFlames::workshopSeat.read(id,t),int(registry.authorized(id,t)));logLine(msg);
   if(++n==32)break;
  }
 }
}
}
