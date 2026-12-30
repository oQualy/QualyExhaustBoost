#pragma once
#include <atomic>
#include <array>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <type_traits>
#include "FlameIdentity.h"
#include "TurboRelease.h"
#include "FlameQueue.h"
#include "StandingFlame.h"
#include "OutletGeometry.h"
#include "WorkshopSelection.h"
#include "SuperScope.h"
#include "ExhaustRetention.h"
#include "ExhaustFleet.h"
#include "ExhaustScope.h"

extern "C" void logLine(const char*);
// Original particles only. No audio dispatch or extra hook.
namespace QualyFlames {
struct Handle {uint64_t a,b;bool valid()const{return a||b;}bool operator==(const Handle& x)const{return a==x.a&&b==x.b;}};
struct Vec {float x,y,z,w;};
static_assert(sizeof(Handle)==16&&sizeof(Vec)==16);
inline std::atomic<Identity> player{0};
inline std::atomic<unsigned> identityFailures{0};
inline uint64_t playerModel=0;
inline std::atomic<unsigned> eligibleEvents{0}, refusedEvents{0}, missingBank{0};
inline std::atomic<unsigned> lastIntensity{0};
inline std::atomic<Identity> roadDriver{0};
inline ExhaustScope::SeatEvidence workshopSeat;
inline std::atomic<Identity> tunedDriver{0};
inline std::atomic<uint64_t> roadModel{0},tunedStamp{0};
inline std::atomic<uint64_t> exhaustChecked{0},exhaustPublished{0},exhaustPublishedEntity{0};
inline std::atomic<unsigned> exhaustResumes{0},exhaustSuspends{0},exhaustUnknown{0};
inline ExhaustRetention exhaustRetention{};
inline Handle lastExhaustVehicle{};
inline ExhaustFleet<Handle> exhaustFleet{};
inline FleetSnapshot<> fleetSnapshot{},entitySnapshot{};
inline bool authorized_entity(Identity id) noexcept {
 if(!id)return false;uint64_t ids[32]{};auto n=entitySnapshot.read(ids,32);
 return std::find(ids,ids+n,id)!=ids+n;
}
inline std::atomic<uint64_t> dumpRootSample{0};
inline std::atomic<bool> dumpConfigVerified{false};
inline std::atomic<unsigned> dumpRootReads{0},dumpNonzeroRoots{0};
inline std::atomic<uint32_t> dumpLastRoot{0};
inline void clear_exhaust_scope() noexcept {
 exhaustRetention.clear();lastExhaustVehicle={};exhaustFleet={};fleetSnapshot.publish({});entitySnapshot.publish({});exhaustPublishedEntity=0;
 exhaustChecked.store(0,std::memory_order_release);
 exhaustPublished.store(0,std::memory_order_release);
}
inline uint64_t exhaust_model() noexcept {
 auto id=roadDriver.load(std::memory_order_acquire);
 return id&&id==exhaustPublishedEntity.load(std::memory_order_acquire)?exhaustPublished.load(std::memory_order_acquire):0;
}
inline std::atomic<Identity> superDriver{0},coquetteDriver{0};
inline std::atomic<uint64_t> superSample{0},allRpmSample{0};
inline TurboRelease turboRelease;
inline void clear_audio_scopes(){superDriver=0;coquetteDriver=0;superSample=0;allRpmSample=0;turboRelease.clear();dumpRootSample=0;}
inline bool coquette(void* audio) noexcept;

inline FlameQueue pending;
inline FlameBudget flameBudget;
inline std::atomic<uint64_t> telemetry{0};
inline StandingFlame standing;
inline std::atomic<bool> enabled{false};
inline uint64_t lastFire=0;
inline uint32_t seed=0x4ab27e2d;
inline bool warned=false;
inline std::atomic<unsigned> observed{0},matched{0};
inline unsigned particleCount=0,boneCount=0,assetReady=0,noBoneEvents=0;
inline unsigned rearRequests=0,sideRequests=0,topRequests=0,boneRequests=0,duplicateTips=0;
inline unsigned scaleMin=10000,scaleMax=0;
inline void(*init)(uint64_t)=nullptr;
inline void(*push)(uint64_t)=nullptr;
inline uint64_t*(*call)()=nullptr;
inline BOOL(*exists)(uint64_t)=nullptr;
using Resolve=void*(*)(const void*);
inline Resolve resolve=nullptr;
constexpr uint64_t PLAYER=0x6471F11FF69D8A77ULL,VEHICLE=0xE5D157829F6B52FEULL,DRIVER=0x8F49AC9944BF22DDULL;
constexpr uint64_t BONE=0x3893EDB145357016ULL,POS=0xCB97E35A7D305AF1ULL,LOCAL=0xD3651963B68394E5ULL;
constexpr uint64_t REQUEST=0x43F2B1700D4DCAC4ULL,LOADED=0x6EC70A299A448D0DULL,USE=0x3DCB22ED5EF24F80ULL;
constexpr uint64_t FX=0xECCBF9DEA3198DF7ULL,BONE_FX=0x57CE79C1E5D77DA6ULL,COLOR=0x9A885CA49F47A412ULL,ALPHA=0x58FD9315175CA6C7ULL,ITEM=0x5F92584040AFFA8BULL;
constexpr uint64_t MODEL=0x6DEF2C9A2589560CULL, BOAT=0xA48BC4EA86630383ULL, HELI=0x6241EB3F464A92E9ULL, PLANE=0x535078529427C5E3ULL, TRAIN=0x3E120E8B03F73707ULL;
constexpr uint64_t CAR=0x53852E42645E00E9ULL,BIKE=0xDEDA33888CCE42E0ULL,QUAD=0xEAFCEB0E8164EABFULL;
constexpr uint64_t ROT=0x3CD34B701F635079ULL,BONE_ROT=0x8D09B8C0C54C5889ULL;
constexpr uint64_t DIMENSIONS=0x2FAB58182347222AULL;
constexpr uint64_t ENGINE_RUNNING=0xD33613CFE552CF8AULL;
constexpr uint64_t SPEED=0x5ACC207E04945AEFULL;
constexpr uint64_t LIGHT=0xF206D80B2D261FB3ULL;
template<class T> void arg(T x){
 static_assert(sizeof(T)<=16);uint64_t cells[2]{};std::memcpy(cells,&x,sizeof(x));
 push(cells[0]);if constexpr(sizeof(T)>8)push(cells[1]);
}
template<class R,class... T> R native(uint64_t id,T... values){
 R result{};if(!exists(id))return result;init(id);(arg(values),...);
 if(auto* p=call())std::memcpy(&result,p,sizeof(result));return result;
}
template<class... T> void action(uint64_t id,T... vals){if(!exists(id))return;init(id);(arg(vals),...);call();}
inline uint32_t joaat(const char* s){
 uint32_t h=0;for(;*s;++s){unsigned char c=*s;if(c>='A'&&c<='Z')c+=32;h+=c;h+=h<<10;h^=h>>6;}h+=h<<3;h^=h>>11;return h+(h<<15);
}
inline float rnd(){seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;return (seed&0xffff)/65535.f;}
// Native audio update uses [self+10]->[+40]->[+B0]->entityID(+9C).
// Script seat lookup reads the same ECS ID at +9C from the resolved entity.
inline Identity read_id(uintptr_t obj) noexcept {
 __try{return obj?identity(*reinterpret_cast<const uint32_t*>(obj+0x9c)):0;}__except(EXCEPTION_EXECUTE_HANDLER){return 0;}
}
inline Identity entity(void* audio) noexcept {
 __try{
  auto owner=*reinterpret_cast<uintptr_t*>(reinterpret_cast<uintptr_t>(audio)+0x10);
  auto vehicle=owner?*reinterpret_cast<uintptr_t*>(owner+0x40):0;
  auto ecs=vehicle?*reinterpret_cast<uintptr_t*>(vehicle+0xb0):0;
  return read_id(ecs);
 }__except(EXCEPTION_EXECUTE_HANDLER){return 0;}
}
inline bool is_player(void* audio) noexcept {
 auto p=roadDriver.load(std::memory_order_acquire);
 return p&&follows(p,entity(audio));
}
inline bool coquette(void* audio) noexcept {
 auto id=coquetteDriver.load(std::memory_order_acquire);
 return id&&follows(id,entity(audio));
}
inline void observe_super(void* audio,float rpm,float throttle) noexcept {
 auto road=roadDriver.load(std::memory_order_acquire);
 auto identity=entity(audio);
 if(follows(road,identity)){
  turboRelease.observe(road,rpm,throttle,static_cast<uint32_t>(GetTickCount64()));
  const float t=std::clamp((rpm-.42f)/.53f,0.f,1.f);
  const float blend=t*t*(3.f-2.f*t)*std::clamp(throttle/.45f,0.f,1.f);
  const auto amount=static_cast<uint64_t>(std::lround(blend*255.f));
  allRpmSample.store(((road-1)<<32)|(amount<<24)|(GetTickCount64()&0xffffffu),std::memory_order_release);
 }
 auto id=superDriver.load(std::memory_order_acquire);
 if(!id||!follows(id,identity))return;
 uint64_t amount=static_cast<uint64_t>(std::lround(high_rpm_amount(rpm,throttle)*255.f));
 superSample.store(((id-1)<<32)|(amount<<24)|(GetTickCount64()&0xffffffu),std::memory_order_release);
}
inline float all_rpm_amount() noexcept {
 const auto id=roadDriver.load(std::memory_order_acquire),sample=allRpmSample.load(std::memory_order_acquire);
 if(!id||!sample||(sample>>32)!=id-1||((GetTickCount64()-sample)&0xffffffu)>180)return 0.f;
 return float((sample>>24)&255u)/255.f;
}
inline float super_amount() noexcept {
 auto id=superDriver.load(std::memory_order_acquire);
 auto sample=superSample.load(std::memory_order_acquire);
 if(!id||!sample||(sample>>32)!=id-1||((GetTickCount64()-sample)&0xffffffu)>180)return 0.f;
 return float((sample>>24)&255u)/255.f;
}
// Exhaust authorization is independent of the optional pop effect and
// transient RPM/shift telemetry. Keep positive evidence bound to the ECS ID.
inline void check_exhaust(void* audio,bool allowed,bool definitive) noexcept {
 auto id=entity(audio);
 if(id&&follows(roadDriver.load(std::memory_order_acquire),id)){
  if(definitive){
   exhaustChecked.store((id<<1)|uint64_t(allowed),std::memory_order_release);
   // Script thread merges this evidence with the installed physical part.
  }else exhaustUnknown.fetch_add(1,std::memory_order_relaxed);
 }
}
inline void set_tuned(void* audio,bool allowed) noexcept {
 auto id=entity(audio);
 if(id&&follows(roadDriver.load(std::memory_order_acquire),id)){
  tunedStamp.store(allowed?GetTickCount64():0,std::memory_order_release);
  tunedDriver.store(allowed?id:0,std::memory_order_release);
 }
}
inline uint64_t tuned_model() noexcept {
 auto id=roadDriver.load(std::memory_order_acquire);
 auto stamp=tunedStamp.load(std::memory_order_acquire);
 auto model=roadModel.load(std::memory_order_acquire);
 if(!id||!stamp||GetTickCount64()-stamp>250||!follows(id,tunedDriver.load(std::memory_order_acquire))||id!=roadDriver.load(std::memory_order_acquire))return 0;
 return model;
}
inline uint64_t turbo_scope() noexcept {
 auto id=roadDriver.load(std::memory_order_acquire);
 return turboRelease.active(id,static_cast<uint32_t>(GetTickCount64()))?tuned_model():0;
}
inline void eligibility(bool bank,bool allowed) noexcept {
 if(!bank)missingBank.fetch_add(1,std::memory_order_relaxed);
 else if(allowed)eligibleEvents.fetch_add(1,std::memory_order_relaxed);
 else refusedEvents.fetch_add(1,std::memory_order_relaxed);
}
inline uintptr_t resolve_safe(Handle h) noexcept {
 __try{alignas(16) Handle copy=h;return reinterpret_cast<uintptr_t>(resolve(&copy));}__except(EXCEPTION_EXECUTE_HANDLER){return 0;}
}
// Snapshot consistent with one atomic store: ID, throttle, RPM, low clock bits.
inline void observe(void* audio,float rpm,float throttle) noexcept {
 if(!enabled.load(std::memory_order_relaxed))return;
 auto id=player.load(std::memory_order_acquire);
 if(!id||!follows(id,entity(audio)))return;
 auto r=static_cast<uint32_t>(std::clamp(rpm,0.f,1.f)*255.f);
 auto t=static_cast<uint32_t>(std::clamp(throttle,0.f,1.f)*255.f);
 telemetry.store(((id-1)<<32)|(uint64_t(t)<<24)|(uint64_t(r)<<16)|(GetTickCount64()&0xffff),std::memory_order_release);
}
// Called only after the existing pop routine's own success check.
inline void on_pop(void* audio,float intensity,uint64_t stamp){
 observed.fetch_add(1,std::memory_order_relaxed);
 if(!enabled.load(std::memory_order_relaxed))return;
 auto p=player.load(std::memory_order_acquire);
 const auto id=entity(audio);
 if(!id)identityFailures.fetch_add(1,std::memory_order_relaxed);
 if(follows(p,id)){lastIntensity.store(static_cast<unsigned>(intensity*1000.f),std::memory_order_relaxed);matched.fetch_add(1,std::memory_order_relaxed);if(stamp&&(stamp>>32)==id-1)pending.push(stamp);}
}
inline bool setup(uintptr_t base){
 if(resolve)return true;
 auto vh=GetModuleHandleW(L"ViceHook.dll");if(!vh||!base)return false;
 init=reinterpret_cast<decltype(init)>(GetProcAddress(vh,"nativeInit"));
 push=reinterpret_cast<decltype(push)>(GetProcAddress(vh,"nativePush64"));
 call=reinterpret_cast<decltype(call)>(GetProcAddress(vh,"nativeCall"));
 exists=reinterpret_cast<decltype(exists)>(GetProcAddress(vh,"nativeExists"));
 if(!init||!push||!call||!exists)return false;
 const uint8_t signature[]={0x56,0x48,0x83,0xEC,0x20,0xE8,0x56,0x71,0x0E,0x00,0x48,0x85,0xC0,0x74,0x1E,0x48};
 uint8_t actual[sizeof(signature)];SIZE_T got=0;
 if(!ReadProcessMemory(GetCurrentProcess(),reinterpret_cast<void*>(base+0x00350170),actual,sizeof(actual),&got)||got!=sizeof(actual)||memcmp(actual,signature,sizeof(actual)))return false;
 for(auto n:{PLAYER,VEHICLE,DRIVER,BONE,POS,LOCAL,REQUEST,LOADED,USE,BONE_FX,ITEM})if(!exists(n))return false;
 // Exact instruction bytes from the supplied executable.
 const uint8_t audioId[]={0x48,0x8b,0x41,0x10,0x48,0x89,0xce,0x48,0x8b,0x58,0x40,0x4c,0x8b,0xb3,0xb0,0,0,0,0x41,0x8b,0x8e,0x9c,0,0,0};
 const uint8_t seatId[]={0x8b,0x88,0x9c,0,0,0};
 uint8_t check[sizeof(audioId)];
 if(!ReadProcessMemory(GetCurrentProcess(),reinterpret_cast<void*>(base+0x8375bc),check,sizeof(audioId),&got)||got!=sizeof(audioId)||memcmp(check,audioId,sizeof(audioId)))return false;
 if(!ReadProcessMemory(GetCurrentProcess(),reinterpret_cast<void*>(base+0x4aae946),check,sizeof(seatId),&got)||got!=sizeof(seatId)||memcmp(check,seatId,sizeof(seatId)))return false;
 // Verified handler reads effect, handle, bone index, two vec4s, scale,
 // flags at cells 9/10/11 and final argument at cell 13.
 const uint8_t boneSig[]={0x41,0x56,0x56,0x57,0x55,0x53,0x48,0x81,0xec,0x80,0,0,0,0x83,0x79,0x10,0};
 if(!ReadProcessMemory(GetCurrentProcess(),reinterpret_cast<void*>(base+0x03C17950),check,sizeof(boneSig),&got)||got!=sizeof(boneSig)||memcmp(check,boneSig,sizeof(boneSig)))return false;
 const uint8_t cfgPath[]={0x48,0x8b,0x46,0x48,0x4c,0x8b,0x78,0x10};
 const uint8_t cfgRoot[]={0x41,0x8b,0x4f,0x34,0xe8,0x82,0x6b,0x3c,0x04,0x3d,0x16,0xcf,0x8f,0xe3};
 const uint8_t rootResolver[]={0x48,0x83,0xec,0x38,0x48,0x8d,0x54,0x24,0x2c};
 dumpConfigVerified=ReadProcessMemory(GetCurrentProcess(),reinterpret_cast<void*>(base+0xa9f62e),check,sizeof(cfgPath),&got)&&got==sizeof(cfgPath)&&!memcmp(check,cfgPath,sizeof(cfgPath))&&
 ReadProcessMemory(GetCurrentProcess(),reinterpret_cast<void*>(base+0xa9f6e5),check,sizeof(cfgRoot),&got)&&got==sizeof(cfgRoot)&&!memcmp(check,cfgRoot,sizeof(cfgRoot))&&
 ReadProcessMemory(GetCurrentProcess(),reinterpret_cast<void*>(base+0x4e66270),check,sizeof(rootResolver),&got)&&got==sizeof(rootResolver)&&!memcmp(check,rootResolver,sizeof(rootResolver));
 resolve=reinterpret_cast<Resolve>(base+0x00350170);logLine("[QualyFlames] ON: QualyExhaustBoost 1.0 | native tip offset | full rpm model telemetry | seat retention v4 | exhaust entity export | fleet audio scope | verified packet bridge | entity snapshot v15 verified workshop continuity | reduction FIFO v1");return true;
}
inline bool finite(Vec a){return std::isfinite(a.x)&&std::isfinite(a.y)&&std::isfinite(a.z);}
inline float ini(const wchar_t* p,const wchar_t* k,int d,int lo,int hi){return static_cast<float>(std::clamp(static_cast<int>(GetPrivateProfileIntW(L"QualyFlames",k,d,p)),lo,hi));}
inline bool physical_tuned(Handle veh);
inline void refresh_fleet(Handle ped,Identity current,uint64_t now,bool force=false) noexcept {
 static uint64_t last=0;
 if(!force&&now-last<200)return;
 last=now;
 auto models=exhaustFleet.refresh(current,[&](const auto& r){
  const auto id=read_id(resolve_safe(r.handle));
  if(!id)return 0;
  if(id!=r.id)return -1;
  const auto actualModel=native<uint64_t>(MODEL,r.handle);
  if(!actualModel)return 0;
  if(actualModel!=r.model)return -1;
  const auto driver=native<Handle>(DRIVER,r.handle,-1);
  if(driver.valid()&&!(driver==ped)){
   auto a=resolve_safe(driver),b=ped.valid()?resolve_safe(ped):0;
   if(!a||!b)return 0;
   if(a!=b)return -1;
  }
  if(!exists(ENGINE_RUNNING))return 0;
  return (native<uint32_t>(ENGINE_RUNNING,r.handle)&0xff)?1:0;
 },now);
 fleetSnapshot.publish(models);entitySnapshot.publish(exhaustFleet.active_ids());
 static unsigned previous=0;unsigned count=0;for(auto m:models)if(m)++count;
 if(count!=previous){char msg[128];sprintf_s(msg,"[QualyExhaust] fleet active models=%u",count);logLine(msg);previous=count;}
}
inline bool physical_tuned(Handle veh) {
 const auto item=native<uint32_t>(ITEM,veh,PhysicalSlot);
 return modified_exhaust(item);
}
inline void confirm_pop_event(uint64_t stamp,uint64_t model) noexcept {
 const auto id=player.load(std::memory_order_acquire);
 if(enabled.load(std::memory_order_relaxed)&&stamp&&id&&(stamp>>32)==id-1&&
 model==roadModel.load(std::memory_order_acquire)&&uint32_t(GetTickCount64()-uint32_t(stamp))<=PopConfirmationMs)
  pending.acknowledge(stamp);
}
inline void observe_dump_root(void* audio,uint32_t root) noexcept {
 auto id=entity(audio);
 if(follows(id,roadDriver.load(std::memory_order_acquire))){
  dumpRootSample.store(((id-1)<<32)|root,std::memory_order_release);
  dumpRootReads.fetch_add(1,std::memory_order_relaxed);
  if(root){dumpNonzeroRoots.fetch_add(1,std::memory_order_relaxed);dumpLastRoot.store(root,std::memory_order_relaxed);}
 }
}
inline uint32_t dump_root() noexcept {
 auto id=roadDriver.load(std::memory_order_acquire),sample=dumpRootSample.load(std::memory_order_acquire);
 return dumpConfigVerified&&id&&(sample>>32)==id-1&&exhaust_model()&&turboRelease.active(id,static_cast<uint32_t>(GetTickCount64()))?uint32_t(sample):0;
}
inline void tick(uintptr_t base,const wchar_t* path){
 static uint64_t lastTick=0, lastConfig=0;
 static bool on=false;
 const auto clock=GetTickCount64();
 if(clock-lastTick<25)return;
 lastTick=clock;
 if(!lastConfig||clock-lastConfig>=1000){on=GetPrivateProfileIntW(L"QualyFlames",L"Enabled",0,path)!=0;lastConfig=clock;}
 if(!setup(base)){workshopSeat.publish(0,uint32_t(clock),false);clear_exhaust_scope();if(!warned){warned=true;logLine("[QualyFlames] OFF: native/resolver not available");}enabled=false;player=0;roadDriver=0;tunedDriver=0;clear_audio_scopes();playerModel=0;pending.clear();telemetry=0;standing={};return;}
 enabled=on;
 const auto now=GetTickCount64();
 static uint64_t turboReportAt=0;
 if(now-turboReportAt>=15000){turboReportAt=now;char msg[240];sprintf_s(msg,"[QualyTurbo] config_signature=%d native_reads=%u nonzero_roots=%u last_config_root=%08X releases=%u",int(dumpConfigVerified.load()),dumpRootReads.load(),dumpNonzeroRoots.load(),dumpLastRoot.load(),turboRelease.releases.load());logLine(msg);}
 Handle ped=native<Handle>(PLAYER),veh{};
 if(ped.valid())veh=native<Handle>(VEHICLE,ped,0);
 auto driver=veh.valid()?native<Handle>(DRIVER,veh,-1):Handle{};
 const auto pedAddr=ped.valid()?resolve_safe(ped):0;
 if(!veh.valid()||!driver.valid()||(!(driver==ped)&&(!pedAddr||resolve_safe(driver)!=pedAddr))){
  workshopSeat.publish(0,uint32_t(now),false);
  exhaustPublished=0;exhaustPublishedEntity=0;refresh_fleet(ped,0,now,roadDriver.load()!=0);
  player=0;roadDriver=0;tunedDriver=0;clear_audio_scopes();playerModel=0;pending.clear();telemetry=0;standing={};return;
 }
 auto addr=read_id(resolve_safe(veh));
 // Scope the visual effect to road vehicles; leave the original game particles untouched.
 uint64_t model=0;
 if(exists(MODEL)){
  model=native<uint64_t>(MODEL,veh);
  if(model&&((exists(BOAT)&&(native<uint32_t>(BOAT,model)&0xff))||(exists(HELI)&&(native<uint32_t>(HELI,model)&0xff))||(exists(PLANE)&&(native<uint32_t>(PLANE,model)&0xff))||(exists(TRAIN)&&(native<uint32_t>(TRAIN,model)&0xff))))addr=0;
 }
 static uint64_t reportAt=0;
 if(now-reportAt>=10000){reportAt=now;char msg[640];sprintf_s(msg,"[QualyFlames] observed=%u followed=%u particle_requests=%u vehicle_resolved=%d invalid_audio_id=%u asset_ready=%u valid_bones=%u flame_events=%u audio_confirmed=%u synced_bursts=%u visual_bursts=%u queue_expired=%u queue_overflow=%u no_bone_events=%u rear=%u side=%u top=%u bone=%u duplicates=%u scale_min_pct=%u scale_max_pct=%u",observed.load(),matched.load(),particleCount,addr!=0,identityFailures.load(),assetReady,boneCount,pending.taken.load(),pending.confirmed.load(),flameBudget.synced,flameBudget.visualOnly,pending.expired.load(),pending.overflow.load(),noBoneEvents,rearRequests,sideRequests,topRequests,boneRequests,duplicateTips,scaleMax?scaleMin:0,scaleMax);logLine(msg);scaleMin=10000;scaleMax=0;}
 // Preserve audio eligibility independently of the extra-particle filter.
 const bool knownClass=model&&addr&&exists(CAR)&&exists(BIKE)&&exists(QUAD);
 const bool car=knownClass&&(native<uint32_t>(CAR,model)&0xff);
 const bool bike=knownClass&&(native<uint32_t>(BIKE,model)&0xff);
 const bool quad=knownClass&&(native<uint32_t>(QUAD,model)&0xff);
 const bool bus=model==0x684a6b97b6b0ac27ull||model==0x8fdcf2bd589c7ca0ull||model==0xeebae6ad3830e800ull;
 const bool road=(car||bike||quad)&&!bus;
 const auto oldRoad=roadDriver.exchange(road?addr:0,std::memory_order_acq_rel);
 if(oldRoad!=(road?addr:0)){exhaustPublishedEntity.store(0,std::memory_order_release);tunedDriver.store(0,std::memory_order_release);tunedStamp=0;superSample=0;allRpmSample=0;turboRelease.clear();dumpRootSample=0;
  if(!follows(exhaustRetention.owner,road?addr:0))exhaustChecked.store(0,std::memory_order_release);
 }
 if(road){
  const auto oldPublished=exhaustPublished.load(std::memory_order_acquire);
  auto checked=exhaustChecked.load(std::memory_order_acquire);
  const bool physical=physical_tuned(veh);
  // The same seat resolution used by pops, with a physical part check.
  // No bank-only eligibility or prior vehicle can authorize this path.
  workshopSeat.publish(addr,uint32_t(now),(car||bike)&&physical);
  if(physical)checked=(addr<<1)|1;
  else if(checked&&(checked>>1)==addr&&!(checked&1))exhaustFleet.forget(addr);
  if(!checked&&exhaustFleet.contains(addr,model))checked=(addr<<1)|1;
  const bool remembered=exhaustRetention.remembered(addr,model,now);
  exhaustRetention.driving(addr,model,checked,now);
  lastExhaustVehicle=veh;
  const auto published=exhaustRetention.authorized_model();
  if(published)exhaustFleet.remember(addr,model,veh,now);
  else if(checked&&(checked>>1)==addr&&!(checked&1))exhaustFleet.forget(addr);
  refresh_fleet(ped,addr,now,oldRoad!=addr||oldPublished!=published);
  exhaustPublished.store(published,std::memory_order_release);
  exhaustPublishedEntity.store(published?addr:0,std::memory_order_release);
  if(published&&remembered&&(!oldPublished||oldRoad!=addr)){
   exhaustResumes.fetch_add(1,std::memory_order_relaxed);
   char msg[200];sprintf_s(msg,"[QualyExhaust] remembered seat resumed model=%016llX resumes=%u suspends=%u unknown=%u",static_cast<unsigned long long>(published),exhaustResumes.load(),exhaustSuspends.load(),exhaustUnknown.load());logLine(msg);
  }
 }else {workshopSeat.publish(0,uint32_t(now),false);exhaustRetention.suspend();exhaustPublished.store(0,std::memory_order_release);refresh_fleet(ped,0,now,oldRoad!=0);}
 roadModel.store(road?model:0,std::memory_order_release);
 superDriver.store(car&&performance_engine(model)?addr:0,std::memory_order_release);
 coquetteDriver.store(car&&model==CoquetteD10Model?addr:0,std::memory_order_release);
 const Identity visualAddr=on&&extra_flames_allowed(car,bike,quad)?addr:0;
 const auto old=player.exchange(visualAddr,std::memory_order_acq_rel);
 if(addr&&(oldRoad!=(road?addr:0)||playerModel!=model)){
  char msg[280];sprintf_s(msg,"[QualyVehicle] model=%016llX ecs=%08X previous_model=%016llX eligible=%u refused=%u missing_bank=%u pops_followed=%u particles=%u extra_flames=%d",static_cast<unsigned long long>(model),static_cast<unsigned>(addr-1),static_cast<unsigned long long>(playerModel),eligibleEvents.exchange(0),refusedEvents.exchange(0),missingBank.exchange(0),matched.load(),particleCount,visualAddr!=0);logLine(msg);playerModel=model;
 }
 static uint64_t perModelAt=0;
 if(addr&&now-perModelAt>=10000){perModelAt=now;char msg[200];sprintf_s(msg,"[QualyVehicle] model=%016llX eligible=%u refused=%u missing_bank=%u pops_followed=%u particles=%u last_intensity=%.3f",static_cast<unsigned long long>(model),eligibleEvents.load(),refusedEvents.load(),missingBank.load(),matched.load(),particleCount,lastIntensity.load()/1000.0);logLine(msg);}
 if(!visualAddr||old!=visualAddr){pending.clear();telemetry=0;standing={};if(!visualAddr)return;}
 // Stock vehicles must not get the visual-only stationary release either.
 if(!follows(tunedDriver.load(std::memory_order_acquire),visualAddr)){
  pending.clear();telemetry=0;standing={};return;
 }
 const uint32_t assets[]={0xC27BFEA1u,0x8D7EEA35u};
 uint32_t asset=0;
 for(auto a:assets){if(native<uint32_t>(LOADED,a)&0xff){if(!asset)asset=a;}else action(REQUEST,a);}
 assetReady=asset?1:0;
 if(!asset)return;
 const bool pop=pending.pop_confirmed(addr,static_cast<uint32_t>(now),now-lastFire>=65);
 auto sample=telemetry.exchange(0);
 float speed=exists(SPEED)?native<float>(SPEED,veh):100.f;
 bool stopped=std::isfinite(speed)&&speed>=0.f&&speed<1.f;
 bool valid=sample&&(sample>>32)==addr-1&&uint16_t(now-uint16_t(sample))<=200;
 bool standingRelease=false;
 if(!stopped||!GetPrivateProfileIntW(L"QualyFlames",L"StandingFlames",1,path))standing={};
 else if(valid)standingRelease=standing.step(now,true,float((sample>>16)&255)/255.f,float((sample>>24)&255)/255.f);
 const bool permitVisual=flameBudget.permit_visual();
 const bool visual=!pop&&permitVisual&&stopped&&now-lastFire>=65&&
     pending.pop_unconfirmed(addr,static_cast<uint32_t>(now),true);
 const bool rise=!pop&&!visual&&permitVisual&&stopped&&standingRelease&&now-lastFire>=1300;
 if(!pop&&!visual&&!rise)return;
 lastFire=now;
 float lo=ini(path,L"MinScalePercent",150,20,300),hi=ini(path,L"MaxScalePercent",300,20,300);
 // Upgrade the previous stock range without overwriting the player's INI.
 if(lo==150.f&&hi==260.f&&GetPrivateProfileIntW(L"QualyFlames",L"KeepLegacyScale",0,path)==0)hi=300.f;
 if(lo>hi)std::swap(lo,hi);
 static float priorScale=-1.f;
 const float scaleRandom=varied_flame(rnd(),priorScale);priorScale=scaleRandom;
 const uint32_t item=native<uint32_t>(ITEM,veh,ColorSlot);
 const uint32_t physical=native<uint32_t>(ITEM,veh,PhysicalSlot);
 const auto rgb=workshop_color(item);
 const int r=rgb.r,g=rgb.g,b=rgb.b;
 const bool tint=rgb.tint&&exists(COLOR);
 const float scale=flame_scale(lo,hi,scaleRandom,tint)/100.f;
 const unsigned scalePct=static_cast<unsigned>(std::lround(scale*100.f));scaleMin=std::min(scaleMin,scalePct);scaleMax=std::max(scaleMax,scalePct);
 static uint32_t lastItem=UINT32_MAX,lastPhysical=UINT32_MAX;
 const bool changed=item!=lastItem||physical!=lastPhysical;
 if(changed){
  lastItem=item;lastPhysical=physical;char msg[200];
  auto* part=lookup(physical,PartBoneMasks);
  sprintf_s(msg,"[QualyFlames] workshop item=%08X RGB=%d,%d,%d tint=%d exhaust_item=%08X stock_mask=%03X",item,r,g,b,tint?1:0,physical,part?part->value:0);logLine(msg);
 }
 auto beforeParticles=particleCount;
 std::array<OutletPoint,OutletCount> tips{};unsigned tipCount=0;
 static uint64_t loggedModel=0;static uint32_t loggedPhysical=UINT32_MAX;
 bool reportTips=model!=loggedModel||physical!=loggedPhysical||changed;
 struct Candidate {int32_t idx=-1;Vec world{},local{};};
 std::array<Candidate,OutletCount> found{};
 uint32_t validTips=0;
 // The actual game color records list BOTH families. Look up all verified
 // hashes; do not guess a rear point from the car's dimensions.
 for(unsigned i=0;i<OutletCount;i++){
  int idx=native<int32_t>(BONE,veh,OutletHashes[i]);
  if(idx<0||idx>=0xffff)continue;
  Vec p=native<Vec>(POS,veh,idx);if(!finite(p))continue;
  Vec o=native<Vec>(LOCAL,veh,p);if(!finite(o)||std::abs(o.x)>12||std::abs(o.y)>18||std::abs(o.z)>8)continue;
  if(std::abs(o.x)+std::abs(o.y)+std::abs(o.z)<.05f)continue;
  found[i]={idx,p,o};validTips|=1u<<i;
 }
 const auto active=select_outlets(physical,validTips);
 if(reportTips){
  char msg[180];sprintf_s(msg,"[QualyOutlet] model=%016llX exhaust_item=%08X candidates=%06X selected=%06X",static_cast<unsigned long long>(model),physical,validTips,active);logLine(msg);
 }
 for(unsigned i=0;i<OutletCount;i++){
  if(!(active&(1u<<i)))continue;
  const auto& c=found[i];const auto idx=c.idx;const auto p=c.world,o=c.local;
  OutletPoint point{o.x,o.y,o.z};
  bool duplicate=false;
  for(unsigned j=0;j<tipCount;++j)if(same_position(tips[j],point)){duplicate=true;break;}
  if(duplicate){++duplicateTips;continue;}
  tips[tipCount++]=point;
  ++boneCount;
  constexpr auto route=vehicle_outlet_route(0,{},{},{});
  static_assert(route==OutletRoute::Bone);
  const Vec rot{};
  const auto tip=flame_tip_offset(ini(path,L"TipOffsetCm",18,0,35));
  const Vec offset{tip.x,tip.y,tip.z,0.f};
  uint32_t effect=tint?0x7FD459EAu:0x2EF70754u;
  action(USE,asset);
  if(exists(COLOR))action(COLOR,tint?r/255.f:1.f,tint?g/255.f:1.f,tint?b/255.f:1.f);
  // Native non-looped opacity setter, verified handler 0x03C16870.
  if(exists(ALPHA))action(ALPHA,1.f);
  ++particleCount;
  // Zero relative rotation: let the equipped exhaust bone determine
  // the direction. The randomized scale affects shape/size only.
  ++boneRequests;action(BONE_FX,effect,veh,idx,offset,Vec{},scale,0,0,0,0,0);
  if(reportTips){char msg[256];sprintf_s(msg,"[QualyOutlet] model=%016llX bone=%d hash=%08X pos=%.3f,%.3f,%.3f route=%u rot_native=%.3f,%.3f,%.3f offset_y=%.3f scale=%.2f",static_cast<unsigned long long>(model),idx,OutletHashes[i],o.x,o.y,o.z,static_cast<unsigned>(route),rot.x,rot.y,rot.z,offset.y,scale);logLine(msg);}
  if(GetPrivateProfileIntW(L"QualyFlames",L"Light",0,path))
    action(LIGHT,p,tint?r:255,tint?g:110,tint?b:35,scale*2.f,scale*1.3f);
 }
 if(reportTips){loggedModel=model;loggedPhysical=physical;}
 if(particleCount==beforeParticles)++noBoneEvents;else flameBudget.emitted(pop);
}
}
