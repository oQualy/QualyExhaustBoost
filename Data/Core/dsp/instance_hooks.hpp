#pragma once
#include "instance_mix.hpp"
#include "base_mix.hpp"
#include "live_wave_gain.hpp"
#include "graph_gain.hpp"
#include "graph_scope.hpp"
#include "write_gate.hpp"
#include "drive_presence.hpp"
#include "fallback_exhaust.hpp"
#include "exhaust_read_gain.hpp"
#include "reflection_presence.hpp"
#include "cabin_spatial.hpp"
#include "cabin_direction.hpp"
#include "live_voice_pool.hpp"
#include "source_registry.hpp"
#include "hooks.hpp"
#include "voice_rebind.hpp"
#include "output_repair.hpp"
#include "final_matrix.hpp"
#include "grain_route.hpp"
#include "direct_write.hpp"
#include "exhaust_emitters.hpp"
#include "render_exhaust_gain.hpp"
#include "independent_granular.hpp"
#include "grain_pcm.hpp"
#include "wave_output_gain.hpp"
#include "physical_output.hpp"
#include "wave_recovery.hpp"
#include "hq_lifetime.hpp"
#include "quality_pcm.hpp"
#include "exhaust_clarity_eq.hpp"
#include <atomic>
namespace NativeInstance {
// The original PE proves these exact six calls carry layer 1/3/5,
// parameter 0; all share the same non-RIP-relative target.
struct CallSite {uintptr_t rva;uint8_t bytes[5];};
inline constexpr CallSite LayerCalls[]={
 {0x8439ec,{0xe8,0x9f,0x27,0xbb,0x04}},
 {0x843ab9,{0xe8,0xd2,0x26,0xbb,0x04}},
 {0x843b6b,{0xe8,0x20,0x26,0xbb,0x04}},
 {0x83b07c,{0xe8,0x0f,0xb1,0xbb,0x04}},
 {0x83b0f0,{0xe8,0x9b,0xb0,0xbb,0x04}},
 {0x83b161,{0xe8,0x2a,0xb0,0xbb,0x04}}
};
inline constexpr uintptr_t LayerRva=0x53f6190,TurboRva=0x4e63040;
inline constexpr CallSite TurboCall{0xa9f5a1,{0xe8,0x9a,0x3a,0x3c,0x04}};
inline constexpr uint8_t LayerEntry[]={0xc4,0xe3,0x79,0x1d,0xd8,0x03,0x89,0xd0,0x44,0x8a,0x4c,0x24,0x38};
inline constexpr uint8_t TurboEntry[]={0xc5,0xf9,0x7e,0xc8,0x25,0xff,0xff,0xff,0x7f};
inline constexpr uint8_t AccessorThunk[]={0xe9,0x0b,0,0,0,0xcc,0xcc,0xcc};
inline constexpr uint8_t Accessor[]={0x48,0x8b,0x81,0xb0,0,0,0,0xc3};
using LayerFn=void(*)(void*,uint32_t,uint8_t,float,float,float,uint8_t);
using TurboFn=void(*)(void*,float);
using AllowedFn=bool(*)(uint64_t);
inline LayerFn layer=nullptr;inline TurboFn turbo=nullptr;
inline AllowedFn allowed=nullptr,released=nullptr,voiceAllowed=nullptr,cabinVoice=nullptr;
using ObserveFn=void(*)(uint64_t);
inline ObserveFn observeVoice=nullptr;
using DriveLoadFn=bool(*)(uint64_t,float*,float*);
inline DriveLoadFn driveLoad=nullptr;
using DrivePhaseFn=bool(*)(uint64_t,float*,float*,uint32_t*);
inline DrivePhaseFn drivePhase=nullptr;
inline SRWLOCK presenceLock=SRWLOCK_INIT;
inline std::array<DrivePresence::State,2048> presenceStates{};
inline std::array<ReflectionPresence::State,2048> reflectionStates{};
inline std::atomic<uint64_t> reflectionRaised{0};
inline std::atomic<int> reflectionLastCenti{0},reflectionPeakCenti{0};
inline std::atomic<uint64_t> presenceReads{0},presenceReferences{0},presenceRaised{0},presenceClamped{0};
inline std::atomic<int> presenceLastCenti{0},presencePeakCenti{0};
inline std::atomic<bool> boostEnabled{true};
inline std::atomic<uint64_t> cabinWrites{0},cabinCentered{0},cabinRejected{0};
using CameraFn=bool(*)(uint64_t,float*);
inline CameraFn camera=nullptr;
using PositionFn=void(*)(void*,const float*,uint8_t);
inline PositionFn position=nullptr;
inline Hook cabinHooks[4]{};
using PublishFn=void(*)(void*,uint32_t,float,const int32_t*);
inline PublishFn publish=nullptr;
inline std::atomic<uint64_t> sourceObserved{0},sourceDeferred{0},sourceRecovered{0},sourceMissing{0},sourceUnauthorized{0},publishMatched{0},publishCentered{0},publishBypassed{0},cabinCameraAxes{0},cabinMixerListener{0};
inline std::atomic<uint64_t> lastObservedEntity{0},lastMissingAuthorization{0};
inline std::atomic<uint64_t> cabinSelectorCalls{0},cabinCombinedCalls{0},cabinGranularCalls{0},cabinMatched{0},cabinAlreadyCentered{0},cabinBasisRejected{0},cabinBeforeMilli{0},cabinAfterMilli{0};
inline std::atomic<bool> cabinActive{false};
inline uintptr_t image=0;
inline std::atomic<float> factor{1.f};
inline float turboDb=0.f;
inline Hook lh[3]{},rebindHooks[6]{},directTraceHook{},th{};
inline std::atomic<bool> layerRebind{false};
inline SRWLOCK rebindLock=SRWLOCK_INIT;
inline VoiceRebind::Table<> rebindGains{};
inline std::atomic<uint64_t> directInactive{0},layerRouted{0},layerNoRatio{0},lastRebindToken{0};
inline std::atomic<uint64_t> directWrites{0},directLiveWrites{0},directTargetMismatch{0},lastDirectToken{0};
inline std::atomic<int> lastDirectDb{0};
using DirectVolumeFn=void(*)(void*,float);
inline DirectVolumeFn directVolume=nullptr;
inline std::atomic<bool> directTrace{false};
inline std::atomic<uint64_t> directEpoch{1},directOffered{0},directApplied{0},directTicketMiss{0},directNativeFallback{0};
inline thread_local DirectWrite::Tickets<> directTickets{};
inline SRWLOCK directStatsLock=SRWLOCK_INIT;
inline DirectWrite::Stats<> directStats{};
inline Hook emitterHooks[2]{},renderVolumeHook{};
inline std::atomic<bool> renderVolumeActive{false};
inline ExhaustEmitters::Stats<> combinedLayerStats{},publishedMatrixStats{};
inline std::atomic<uint64_t> combinedCandidates{0},combinedAccepted{0},combinedChanged{0},combinedOverlap{0};
inline std::atomic<bool> publishObserverActive{false};
inline std::atomic<uint64_t> publishedCalls{0},publishedMatched{0},publishedNonzero{0};
inline bool independent_combined_layer(void* component,void* child) noexcept;
inline std::atomic<bool> grainOutputActive{false};
inline std::atomic<uint64_t> pcmSources{0},waveOutputCalls{0},waveOutputMatched{0},waveOutputBlocks{0},waveOutputSamples{0},waveOutputLimited{0},waveOutputNoOwner{0},waveOutputRejected{0},waveOutputRaw{0},waveOutputDecoded{0};
inline SRWLOCK pcmLock=SRWLOCK_INIT;
inline std::array<GrainPCM::Source,2048> pcmSourceTable{};
inline std::array<GrainPCM::CommandSlot,2048> pcmCommandOwners{};
inline std::atomic<uint64_t> pcmCommandObserved{0},pcmCommandClaimed{0},pcmCommandMatched{0},pcmHandleMatched{0},pcmCommandNoMap{0},pcmCommandMismatch{0},pcmCommandAmbiguous{0};
inline GrainPCM::SourceTable<> pcmChildTable{};


inline std::atomic<uint64_t> pcmLogicalMatches{0};

inline void* render_volume_parent(void* voice) noexcept;
inline ExhaustEmitters::Stats<> pcmStats{};
inline Hook pcmHooks[3]{};
inline bool pcm_source(void* component,void* child,uint64_t entity,uint64_t token) noexcept;
inline bool install_grain_output(uintptr_t base);
inline bool install_quality_pcm(uintptr_t base);
inline std::atomic<bool> qualityPCMActive{false};
inline ExhaustClarityEQ::Pool<> clarityEQ{};
inline std::atomic<uint64_t> clarityBlocks{0},clarityLimited{0},claritySkipped{0};
inline std::atomic<uint64_t> qualityWaveUpdates{0},qualityBound{0},qualityReads{0},qualityMatched{0},qualitySamples{0},qualityLimited{0},qualityRejected{0},qualityReleased{0},qualityBypassed{0};
inline bool install_physical_output(uintptr_t base);
inline bool install_wave_recovery(uintptr_t base);
inline GrainPCM::Source physical_wave_owner(void* parent) noexcept;
inline void observe_physical(void* voice,const ExhaustEmitters::Record& root,uint64_t now) noexcept;
inline std::atomic<bool> physicalOutputActive{false};
inline SRWLOCK physicalLock=SRWLOCK_INIT;
inline std::array<PhysicalOutput::Slot,2048> physicalClaims{};
inline std::array<std::atomic<bool>,2048> physicalTracked{},physicalCommandTracked{};
inline std::array<PhysicalOutput::Stats,2048> physicalStats{};
inline std::array<PhysicalOutput::CommandTrace,2048> physicalCommandTrace{};
inline std::atomic<uint64_t> physicalCalls{0},physicalBound{0},physicalMatched{0},physicalPCMBlocks{0},physicalWaveRecovered{0},physicalDedicatedGrain{0};
inline Hook physicalHooks[2]{};


inline float emitter_gain(uint64_t entity,uint64_t now) noexcept;
inline bool install_publish_observer(uintptr_t base);
inline ExhaustEmitters::Stats<> renderVolumeStats{};
inline std::atomic<uint64_t> renderVolumeCalls{0},renderVolumeMatched{0},renderVolumeBoosted{0},renderVolumeHeadroom{0},renderVolumeRelative{0};
inline std::atomic<bool> emitterActive{false};
inline SRWLOCK emitterLock=SRWLOCK_INIT;
inline ExhaustEmitters::Table<> emitterTable{};
inline ExhaustEmitters::Stats<> emitterStats{};
inline std::atomic<uint64_t> emitterUpdates{0},emitterAuthorized{0},emitterRoots{0},emitterReads{0},emitterBoosted{0},emitterRejected{0};
using ComponentUpdateFn=void(*)(void*);
using AccumulatorFn=void(*)(void*,void*);
inline ComponentUpdateFn componentUpdate=nullptr;
inline AccumulatorFn accumulateNative=nullptr;
inline bool install_emitters(uintptr_t base);
inline bool install_hq_lifetime(uintptr_t base);
inline bool primary_component_route(void* component) noexcept;
inline std::atomic<uint64_t> primaryRouted{0};

inline SRWLOCK outputLock=SRWLOCK_INIT;
inline OutputRepair::Table<> outputRecords{};
inline std::atomic<bool> outputActive{false};
inline std::atomic<bool> matrixMode{true};
inline std::atomic<uint64_t> matrixSwitch{0},matrixCallsFinal{0},matrixMatchedFinal{0},matrixAppliedFinal{0},matrixGroupsFinal{0},matrixRejectedFinal{0};
inline Hook matrixFinalHook{},grainDispatchHook{};
inline std::atomic<bool> grainActive{false};
inline SRWLOCK grainLock=SRWLOCK_INIT;
inline GrainRoute::Routes<> grainRoutes{};
inline std::atomic<uint64_t> grainCalls{0},grainCandidates{0},grainMatched{0},grainApplied{0},grainRejected{0};
using GrainDispatchFn=void(*)(void*,const void*);
inline GrainDispatchFn grainDispatch=nullptr;
inline bool install_grain_dispatch(uintptr_t base);
inline bool grain_routed(uint64_t entity,uint64_t now) noexcept;
using FinalMatrixFn=void(*)(void*,void*,void*,void*);
inline FinalMatrixFn finalMatrixNative=nullptr;
struct MatrixTicket {void* component=nullptr;uint64_t entity=0,when=0;float ratio=1.f;bool routed=false;};
inline thread_local MatrixTicket matrixTicket{};
inline bool install_final_matrix(uintptr_t base);
inline std::atomic<uint64_t> outputBound{0};
using SoundResolveFn=void*(*)(const void*);
inline SoundResolveFn soundResolve=nullptr;
using MixFn=void(*)(uint32_t,void* const*,float*,uint8_t);
inline MixFn mix=nullptr;
inline std::atomic<uint64_t> waveReceives{0},waveMixCalls{0},waveMixedGroups{0},waveMixedRefused{0},waveGainMilli{0};
inline std::atomic<int> waveLastGainCenti{0};
inline std::atomic<uint64_t> alternateMixCalls{0},alternateMixBoosted{0},graphReads{0},graphRepaired{0},graphMapMissing{0},renderScoped{0},listenerCentered{0},pannerCentered{0};
inline std::atomic<int> profileDb{0};
inline std::atomic<int> qualityPCMCAP{8};
// 0 means effect temporarily OFF. The next press always selects Suave.
inline constexpr int next_profile(int profile,bool enabled) noexcept {
 return !enabled||profile<3?3:profile<5?5:profile<8?8:0;
}
inline void change_profile(int db) noexcept {
 if(db!=3&&db!=5&&db!=8)return;
 AcquireSRWLockExclusive(&rebindLock);
 profileDb.store(db,std::memory_order_release);
 factor.store(std::pow(10.f,db/20.f),std::memory_order_release);
 rebindGains.entries.fill({});
 directEpoch.fetch_add(1,std::memory_order_acq_rel);
 ReleaseSRWLockExclusive(&rebindLock);
}
inline void change_pcm_cap(int db) noexcept {
 qualityPCMCAP.store(std::clamp(db,0,8),std::memory_order_release);
 directEpoch.fetch_add(1,std::memory_order_acq_rel);
}
inline std::atomic<int> turboOriginal{0},turboTarget{0};
struct VoiceScope {
 uintptr_t voice=0,config=0;
 uint16_t index=0,handle=0;
 uint64_t entity=0,seen=0,nativeHandle=0;

};
inline SRWLOCK voiceLock=SRWLOCK_INIT;
inline std::array<VoiceScope,2048> baseScopes{};
inline SourceRegistry::Table<> sourceVoices{};
struct PendingWrite {void* parent=nullptr;uint64_t entity=0,generation=0;unsigned handle=0;uint16_t fullHandle=0xffffu;float original=0.f,adjusted=0.f;bool alternate=false;};
inline thread_local PendingWrite pendingWrite{};
using WriteFn=void(*)(uint32_t,uint32_t,float);
inline WriteFn writeNative=nullptr;
using MapFn=void*(*)(void*);
inline MapFn mapNative=nullptr;
using ExhaustReadFn=float(*)(void*,uint32_t,float);
inline ExhaustReadFn exhaustRead=nullptr;
struct FallbackLookup {void* component=nullptr;bool seen=false,present=false;void* map=nullptr;};
inline thread_local FallbackLookup* fallbackLookup=nullptr;
inline std::atomic<uint64_t> fallbackCalls{0},fallbackNoMap{0},fallbackBoosted{0},fallbackDenied{0};
inline std::atomic<uint64_t> mappedReadBoosted{0},readBlips{0},readHeadroom{0},readStateBusy{0};
inline ExhaustReadGain::Pool<> readGainStates{};
inline AllowedFn coquetteExhaust=nullptr;
inline ExhaustReadGain::Pool<> graphReadStates{};
inline SRWLOCK graphScopeLock=SRWLOCK_INIT;
inline GraphScope::Table graphScopes{};
using GraphReadFn=bool(*)(uint32_t,const void*,uint32_t,float*);
inline GraphReadFn graphRead=nullptr;
inline std::atomic<uint64_t> graphBound{0},graphDirect{0},graphRejected{0};
struct VoiceKey {uintptr_t voice=0,config=0;uint16_t index=0,handle=0;};
inline bool key_of(void* voice,VoiceKey& k) noexcept {
 __try {
  if(!voice)return false;
  auto v=reinterpret_cast<uintptr_t>(voice);
  k={v,*reinterpret_cast<uintptr_t*>(v+0x18),uint16_t(*reinterpret_cast<uint16_t*>(v+0xfc)&0x1ffu),*reinterpret_cast<uint16_t*>(v+0x200)};
  return k.config&&k.handle!=0xffffu;
 }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
inline uint64_t handle_value(const void* p) noexcept {
 __try {uint64_t value=0;if(p)std::memcpy(&value,p,sizeof(value));return value;}
 __except(EXCEPTION_EXECUTE_HANDLER){return 0;}
}
inline bool still_native(const VoiceScope& s) noexcept {
 if(!s.nativeHandle)return false; // never authorize an unverified native generation
 __try {return soundResolve&&soundResolve(&s.nativeHandle)==reinterpret_cast<void*>(s.voice);}
 __except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
inline bool same(const VoiceScope& s,const VoiceKey& k) noexcept {
 return s.voice==k.voice&&s.config==k.config&&s.index==k.index&&s.handle==k.handle;
}
inline bool live_source(const SourceRegistry::Source& s) noexcept {
 if(!s.voice||!s.token||!s.entity)return false;
 __try{return soundResolve&&soundResolve(&s.token)==reinterpret_cast<void*>(s.voice);}
 __except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
inline void remember(void* voice,uint64_t entity,uint64_t nativeHandle=0,bool granular=true) noexcept {
 if(!voice||!entity)return;
 const auto v=reinterpret_cast<uintptr_t>(voice);
 const auto now=GetTickCount64();
 VoiceKey k{};const bool hasParent=granular&&key_of(voice,k);
 AcquireSRWLockExclusive(&voiceLock);
 if(nativeHandle){
  sourceVoices.observe(v,nativeHandle,entity,granular,now);
  sourceObserved++;lastObservedEntity=entity;
  if(granular&&!hasParent)sourceDeferred++;
 }else{
  const auto* known=sourceVoices.find(v);
  if(known&&known->entity==entity&&known->granular&&live_source(*known))nativeHandle=known->token;
 }
 if(hasParent&&nativeHandle){
  auto& s=baseScopes[k.handle&0x7ffu];
  s={k.voice,k.config,k.index,k.handle,entity,now,nativeHandle};
 }
 ReleaseSRWLockExclusive(&voiceLock);
}
inline uint64_t source_entity(void* voice) noexcept {
 if(!voice||!TryAcquireSRWLockShared(&voiceLock))return 0;
 SourceRegistry::Source found{};
 const auto* p=sourceVoices.find(reinterpret_cast<uintptr_t>(voice));
 if(p)found=*p;
 ReleaseSRWLockShared(&voiceLock);
 return live_source(found)?found.entity:0;
}

inline std::atomic<bool> active{false},turboActive{false};
inline std::atomic<uint64_t> layerCalls{0},layerChanged{0},turboCalls{0},turboCandidates{0},turboChanged{0},lastEntity{0},lastVoice{0},gainRatioMilliSum{0},gainLimited{0};
inline std::array<std::atomic<uint64_t>,32> recentEntities{};
inline void seen(uint64_t entity) noexcept {
 for(auto& cell:recentEntities){uint64_t old=cell.load(std::memory_order_relaxed);if(old==entity)return;if(!old&&cell.compare_exchange_strong(old,entity,std::memory_order_relaxed))return;}
}
inline bool verify(uintptr_t b,uintptr_t rva,const uint8_t* sig,size_t n){
 uint8_t got[32]{};return n<=sizeof(got)&&readmem(b+rva,got,n)&&!memcmp(got,sig,n);
}
// Invoke the exact native ECS getter used by the granular creation path.
// Its own virtual dispatch handles subclasses; an invalid pointer fails closed.
inline uint64_t id(void* component,bool turboComponent) noexcept {
 __try{
  if(!component)return 0;
  uintptr_t c=reinterpret_cast<uintptr_t>(component);
  const auto owner=turboComponent?c:*reinterpret_cast<const uintptr_t*>(c+0x10);
  if(!owner)return 0;
  const auto vehicle=*reinterpret_cast<const uintptr_t*>(owner+0x40);
  if(!vehicle)return 0;
  using Getter=uintptr_t(*)(uintptr_t);
  const auto ecs=reinterpret_cast<Getter>(image+0x4da3240)(vehicle);
  return ecs?uint64_t(*reinterpret_cast<const uint32_t*>(ecs+0x9c))+1:0;
 }__except(EXCEPTION_EXECUTE_HANDLER){return 0;}
}
inline float native_float(void* p,uintptr_t offset) noexcept {
 __try{return p?*reinterpret_cast<const float*>(reinterpret_cast<uintptr_t>(p)+offset):0.f;}
 __except(EXCEPTION_EXECUTE_HANDLER){return -1.f;}
}
}
extern "C" void QualyLayerBridge();
extern "C" void QualyResolveBridge();
extern "C" void QualyOuterResolveBridge();
extern "C" void QualyRootResolveBridge();
// 83AD89 resolves the component's own sound handle before either
// even/odd update path. Observe it even when the odd fader branch is skipped.
extern "C" void* QualyResolveCall(const void* handle,void* component) noexcept {
 using namespace NativeInstance;
 auto* voice=soundResolve(handle);
 if(voice){
  const auto entity=id(component,false);
  if(entity){if(observeVoice)observeVoice(entity);remember(voice,entity,handle_value(handle));}
 }
 return voice;
}
extern "C" void* QualyRootResolveCall(const void* handle,void* component) noexcept {
 using namespace NativeInstance;
 auto* voice=soundResolve(handle);
 if(voice){
  const auto entity=id(component,false);
  if(entity){if(observeVoice)observeVoice(entity);remember(voice,entity,handle_value(handle),false);}
 }
 return voice;
}
// Before the original outer-state gate. Resolve the associated granular
// token independently; native resolver itself rejects dead generations.
extern "C" void* QualyOuterResolveCall(const void* handle,void* component,uint64_t index) noexcept {
 using namespace NativeInstance;
 auto* voice=soundResolve(handle);
 if(component&&index<2){
  const auto entity=id(component,false);
  if(entity){
   if(observeVoice)observeVoice(entity);
   if(voice)remember(voice,entity,handle_value(handle),false);
   const auto token=handle_value(reinterpret_cast<const void*>(reinterpret_cast<uintptr_t>(component)+0x520+index*8));
   if(token){
    void* child=nullptr;
    __try{child=soundResolve(&token);}__except(EXCEPTION_EXECUTE_HANDLER){child=nullptr;}
    if(child)remember(child,entity,token);
   }
  }
 }
 return voice;
}
namespace NativeInstance {
inline bool map_owner(void* map,uint16_t& owner) noexcept {
 __try {
  const auto p=reinterpret_cast<uintptr_t>(map),start=image+0xa9240e8;
  if(p<start||p-start>=64*24||(p-start)%24)return false;
  owner=*reinterpret_cast<const uint16_t*>(p+0x10);
  return owner!=0xffffu;
 }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
struct ComponentVoice {void* root=nullptr;void* child=nullptr;uint64_t rootToken=0,childToken=0;};
inline VoiceRebind::Direct direct_state(void* component) noexcept {
 __try {
  if(!component||!soundResolve)return VoiceRebind::Direct::unknown;
  const auto p=reinterpret_cast<const uint8_t*>(component)+0x1e0;
  const auto token=*reinterpret_cast<const uint64_t*>(p);
  auto* v=soundResolve(&token);
  if(*reinterpret_cast<const uint64_t*>(p)!=token)return VoiceRebind::Direct::unknown;
  if(!v)return VoiceRebind::Direct::inactive;
  return (static_cast<const uint8_t*>(v)[0xfe]&3)==2?
    VoiceRebind::Direct::active:VoiceRebind::Direct::inactive;
 }__except(EXCEPTION_EXECUTE_HANDLER){return VoiceRebind::Direct::unknown;}
}
inline uint64_t live_layer(void* component,void* child=nullptr) noexcept {
 __try {
  if(!component||!soundResolve)return 0;
  const auto c=reinterpret_cast<uintptr_t>(component);
  for(unsigned i=0;i<2;i++){
   const auto rp=reinterpret_cast<const void*>(c+0x500+i*16);
   const auto cp=reinterpret_cast<const void*>(c+0x520+i*8);
   const auto rt=handle_value(rp),ct=handle_value(cp);
   if(!rt||!ct)continue;
   auto* r=static_cast<const uint8_t*>(soundResolve(&rt));
   auto* v=static_cast<const uint8_t*>(soundResolve(&ct));
   if(!r||!v||(child&&v!=child)||(r[0xfe]&3)!=2||(v[0xfe]&3)!=2||!(v[0x214]&1))continue;
   if(handle_value(rp)==rt&&handle_value(cp)==ct)return ct;
  }
 }__except(EXCEPTION_EXECUTE_HANDLER){}
 return 0;
}
// Reuse the exact native bank/index addressing already checked by the RC25
// direct setter trace. Never guess an audio target or share a gain by model.
inline DirectWrite::Target direct_target(void* component,uint64_t entity) noexcept {
 DirectWrite::Target out{};
 __try {
  if(!component||!entity||!soundResolve)return out;
  const auto* c=static_cast<const uint8_t*>(component);
  const auto token=*reinterpret_cast<const uint64_t*>(c+0x1e0);
  if(!token)return out;
  auto* v=static_cast<const uint8_t*>(soundResolve(&token));
  if(!v||(v[0xfe]&3)!=2)return out;
  const auto bank=v[0x7e];
  const auto index=*reinterpret_cast<const uint16_t*>(v+0xd4);
  const auto stride=*reinterpret_cast<const uint32_t*>(image+0xab73a8c);
  const auto pool=*reinterpret_cast<const uintptr_t*>(image+0xab73aa0);
  if(!pool||bank>=15||!stride||index==0xffffu)return out;
  const auto start=*reinterpret_cast<const uintptr_t*>(pool+uintptr_t(bank)*0x8ad0+0x8ac0);
  if(!start||*reinterpret_cast<const uint64_t*>(c+0x1e0)!=token||
     soundResolve(&token)!=v||id(component,false)!=entity)return out;
  out={reinterpret_cast<uintptr_t>(component),reinterpret_cast<uintptr_t>(v),
       start+uintptr_t(index)*stride,entity,token};
 }__except(EXCEPTION_EXECUTE_HANDLER){return {};}
 return out;
}
inline bool component_voice(void* component,uint16_t full,ComponentVoice& out) noexcept {
 __try{
  const auto c=reinterpret_cast<uintptr_t>(component);
  const auto index=*reinterpret_cast<const int32_t*>(c+0x538);
  if(index<0||index>=2)return false;
  out.rootToken=*reinterpret_cast<const uint64_t*>(c+0x500+index*16);
  out.childToken=*reinterpret_cast<const uint64_t*>(c+0x520+index*8);
  out.root=soundResolve(&out.rootToken);out.child=soundResolve(&out.childToken);
  VoiceKey k{};
  return out.root&&key_of(out.child,k)&&k.handle==full&&
         *reinterpret_cast<const int32_t*>(c+0x538)==index&&
         *reinterpret_cast<const uint64_t*>(c+0x520+index*8)==out.childToken;
 }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
}
extern "C" void* QualyMapLookup(void* component) noexcept {
 using namespace NativeInstance;
 auto* map=mapNative(component);
 if(fallbackLookup&&fallbackLookup->component==component){fallbackLookup->seen=true;fallbackLookup->present=map!=nullptr;fallbackLookup->map=map;}
 return map;
}
// The separate graph consumer uses the very same parameter map, but
// combined exhaust voices have their own direct setter. Never boost both.
namespace NativeInstance {
inline void bind_graph(void* component,void* map,uint64_t entity) noexcept {
 if(!map||!entity)return;
 __try {
  uint16_t full=0xffff;ComponentVoice v{};
  if(!map_owner(map,full)||!component_voice(component,full,v))return;
  if(grainActive.load(std::memory_order_relaxed)&&voiceAllowed&&voiceAllowed(entity))
   remember(v.child,entity,v.childToken);
  if(grainOutputActive.load(std::memory_order_relaxed))pcm_source(component,v.child,entity,v.childToken);
  const auto m=reinterpret_cast<uintptr_t>(map);
  const auto c=reinterpret_cast<uintptr_t>(component);
  const unsigned slot=unsigned((m-(image+0xa9240e8))/24);
  // 83B98A resolves this exact dedicated exhaust handle; a null
  // result skips the entire combined exhaust-volume write.
  const bool direct=soundResolve(reinterpret_cast<const void*>(c+0x1e0))!=nullptr;
  GraphScope::Binding b{*reinterpret_cast<const uintptr_t*>(m+8),reinterpret_cast<uintptr_t>(v.child),
    entity,v.childToken,GetTickCount64(),*reinterpret_cast<const uint32_t*>(m+4),full,
    direct||primary_component_route(component)||(layerRebind.load(std::memory_order_relaxed)&&live_layer(component)!=0),false};
  if(!b.valid(b.seen)||b.count>4096)return;
  if(TryAcquireSRWLockExclusive(&graphScopeLock)){
   graphScopes.observe(slot,b);
   ReleaseSRWLockExclusive(&graphScopeLock);
   graphBound++;if(direct)graphDirect++;
  }
 }__except(EXCEPTION_EXECUTE_HANDLER){}
}
inline GraphScope::Binding graph_owner(void* source,const void* entries,uint32_t count,uint32_t key) noexcept {
 __try {
  if(!source||!entries||!count||count>4096)return {};
  const auto full=*reinterpret_cast<const uint16_t*>(static_cast<const uint8_t*>(source)+0x118);
  // A native lookup can return its end pointer on a missing key. Require
  // the exact key to exist and the actual map slot to match the caller.
  bool keyFound=false;
  for(unsigned i=0;i<count;i++)if(reinterpret_cast<const uint32_t*>(entries)[i*2]==key){keyFound=true;break;}
  if(!keyFound)return {};
  unsigned slot=64;
  for(unsigned i=0;i<64;i++){
   const auto m=image+0xa9240e8+uintptr_t(i)*24;
   if(*reinterpret_cast<const uint16_t*>(m+0x10)!=full)continue;
   if(slot!=64)return {};
   if(*reinterpret_cast<const uintptr_t*>(m+8)!=reinterpret_cast<uintptr_t>(entries)||
      *reinterpret_cast<const uint32_t*>(m+4)!=count)return {};
   slot=i;
  }
  if(slot==64||!TryAcquireSRWLockShared(&graphScopeLock))return {};
  const auto b=graphScopes.find(slot,full,reinterpret_cast<uintptr_t>(entries),count,GetTickCount64());
  ReleaseSRWLockShared(&graphScopeLock);
  if(!b.entity)return {};
  VoiceKey k{};
  auto* child=soundResolve(&b.token);
  if(reinterpret_cast<uintptr_t>(child)!=b.child||!key_of(child,k)||k.handle!=full)return {};
  return b;
 }__except(EXCEPTION_EXECUTE_HANDLER){return {};}
}
}
extern "C" void QualyGraphReadBridge();
extern "C" bool QualyGraphReadCall(uint32_t count,const void* entries,uint32_t key,float* result,void* source) noexcept {
 using namespace NativeInstance;
 const bool ok=graphRead(count,entries,key,result);
 if(!ok||key!=0xd166e54au||!result||!boostEnabled.load(std::memory_order_relaxed))return ok;
 graphReads++;
 const auto b=graph_owner(source,entries,count,key);
 if(!b.entity||!voiceAllowed||!voiceAllowed(b.entity)){graphRejected++;return ok;}

 if(!std::isfinite(*result)||*result<=0.f||profileDb<=0)return ok;
 DrivePresence::Load load{};
 const bool valid=drivePhase&&drivePhase(b.entity,&load.rpm,&load.throttle,&load.downshiftAge);
 const auto now=GetTickCount64();
 const bool coquette=coquetteExhaust&&coquetteExhaust(b.entity);
 ExhaustReadGain::Result gain{*result};
 if(TryAcquireSRWLockExclusive(&presenceLock)){
  gain=graphReadStates.get(b.entity,now).update(b.entity,now,key,*result,profileDb,true,true,valid,load,coquette);
  ReleaseSRWLockExclusive(&presenceLock);
 }else{
  ExhaustReadGain::State standalone{};
  gain=standalone.update(b.entity,now,key,*result,profileDb,true,true,valid,load,coquette);
 }
 if(gain.gain!=*result){*result=gain.gain;graphRepaired++;lastEntity=b.entity;seen(b.entity);}
 return ok;
}
// Single gain stage at the individual component's actual exhaust read.
 // Native publication is intentionally unmodified, so no cached doubled gain.
extern "C" float QualyExhaustFallback(void* component,uint32_t key,float defaultValue) noexcept {
 using namespace NativeInstance;
 directTickets.cancel(reinterpret_cast<uintptr_t>(component));
 FallbackLookup lookup{component};
 auto* previous=fallbackLookup;fallbackLookup=&lookup;
 const float original=exhaustRead(component,key,defaultValue);
 fallbackLookup=previous;
 fallbackCalls++;
 if(!lookup.seen)return original;
 if(!lookup.present)fallbackNoMap++;
 const auto entity=id(component,false);
 if(entity&&observeVoice)observeVoice(entity);
 if(lookup.present)bind_graph(component,lookup.map,entity);
 const bool authorized=entity&&voiceAllowed&&voiceAllowed(entity);
 if(!authorized){fallbackDenied++;return original;}
 const int profile=profileDb.load(std::memory_order_acquire);
 if(!boostEnabled.load(std::memory_order_relaxed)||key!=0xd166e54au||!std::isfinite(original)||original<=0.f||profile<=0)return original;
 DrivePresence::Load load{};
 const bool valid=drivePhase?drivePhase(entity,&load.rpm,&load.throttle,&load.downshiftAge):(driveLoad&&driveLoad(entity,&load.rpm,&load.throttle));
 if(valid)presenceReads++;
 ExhaustReadGain::Result result{original};
 const auto now=GetTickCount64();
 const bool coquette=coquetteExhaust&&coquetteExhaust(entity);
 if(TryAcquireSRWLockExclusive(&presenceLock)){
  auto& state=readGainStates.get(entity,now);
  result=state.update(entity,now,key,original,profile,true,true,valid,load,coquette);
  if(state.drive.reference)presenceReferences++;
  ReleaseSRWLockExclusive(&presenceLock);
 }else{
  // Do not lose the base gain when another component is updating its envelope.
  ExhaustReadGain::State standalone{};
  result=standalone.update(entity,now,key,original,profile,true,true,valid,load,coquette);
  readStateBusy++;
 }
 // A current per-entity curve is shared only with the existing verified
 // no-direct-voice layer fallback. No granular or matrix takeover is used.
 bool reroute=false;
 if(layerRebind.load(std::memory_order_relaxed)||emitterActive.load(std::memory_order_relaxed)){
  if(TryAcquireSRWLockExclusive(&rebindLock)){
   if(profileDb.load(std::memory_order_acquire)==profile)rebindGains.put(entity,now,result.gain/original);
   ReleaseSRWLockExclusive(&rebindLock);
  }
  if(layerRebind.load(std::memory_order_relaxed)&&direct_state(component)==VoiceRebind::Direct::inactive&&!primary_component_route(component)){
   directInactive++;
   reroute=live_layer(component)!=0;
   if(reroute)layerRouted++;
  }
 }
 if(result.blip>0.f)readBlips++;
 if(result.headroom>0.f)readHeadroom++;
 if(result.reflection>0.f)reflectionRaised++;
 const float baseline=LiveWave::gain(original,LiveWave::output_db(profile));
 if(result.gain>baseline)presenceRaised++;
 if(result.gain<baseline)presenceClamped++;
 if(result.gain!=original){
  if(lookup.present)mappedReadBoosted++;else fallbackBoosted++;
  const float ratio=result.gain/original;
  waveLastGainCenti=int(std::lround(2000.f*std::log10(ratio)));
  waveMixedGroups++;waveGainMilli+=uint64_t(ratio*1000.f);
  // Primary accumulator owns the complete curve for its exact live root.
  // Leave the old scalar and secondary setter at native levels.
  if(primary_component_route(component)){primaryRouted++;return original;}
  // If the new hook was refused, retain the old direct and scalar paths.
  if(directTrace.load(std::memory_order_relaxed)){
   const auto target=direct_target(component,entity);
   const auto epoch=directEpoch.load(std::memory_order_acquire);
   if(directTickets.offer(target,now,epoch,DirectWrite::delta(original,result.gain))){
    directOffered++;return original;
   }
  }
  if(!reroute){directNativeFallback++;lastEntity=entity;seen(entity);}
 }
 return reroute?original:result.gain;
}
extern "C" void QualyTurboBridge();

extern "C" void QualyLayerCall(void* voice,uint32_t layer,uint8_t slot,float original,float a,float b,uint8_t flags,void* component) noexcept {
 using namespace NativeInstance;
 layerCalls.fetch_add(1,std::memory_order_relaxed);
 float next=original;
 if(grainOutputActive.load(std::memory_order_acquire)&&(layer==1||layer==3||layer==5)&&slot==0){
  const auto token=live_layer(component,voice),entity=token?id(component,false):0;
  if(entity&&observeVoice)observeVoice(entity);
  if(entity&&pcm_source(component,voice,entity,token)){
   NativeInstance::layer(voice,layer,slot,original,a,b,flags);return;
  }
 }
 if(!grainActive.load(std::memory_order_relaxed)&&layerRebind.load(std::memory_order_relaxed)&&boostEnabled.load(std::memory_order_acquire)&&
    (layer==1||layer==3||layer==5)&&slot==0&&std::isfinite(original)&&original>0.f){
  // Preserve only the RC29 fallback when neither dedicated exhaust
  // route exists. Do not stack the extra RC30 layer fader.
  if(direct_state(component)==VoiceRebind::Direct::inactive&&!primary_component_route(component)){
   const auto token=live_layer(component,voice);
   const auto entity=token?id(component,false):0;
   if(entity){
    if(observeVoice)observeVoice(entity);
    const auto epoch=directEpoch.load(std::memory_order_acquire),now=GetTickCount64();
    if(voiceAllowed&&voiceAllowed(entity)){
     float ratio=1.f;bool fresh=false;
     if(TryAcquireSRWLockShared(&rebindLock)){
      fresh=rebindGains.get(entity,now,ratio);ReleaseSRWLockShared(&rebindLock);
     }
     if(!fresh){layerNoRatio++;ratio=LiveWave::gain(1.f,LiveWave::output_db(profileDb));}
     if(VoiceRebind::eligible(direct_state(component),live_layer(component,voice)==token,true,
       boostEnabled.load(std::memory_order_relaxed),layer,slot)&&id(component,false)==entity)
      next=VoiceRebind::apply(original,ratio);
     if(epoch!=directEpoch.load(std::memory_order_acquire)||!boostEnabled.load(std::memory_order_acquire))next=original;
     if(next!=original){layerChanged++;lastRebindToken=token;lastEntity=entity;seen(entity);}
    }
   }
  }
 }
 NativeInstance::layer(voice,layer,slot,next,a,b,flags);
}
namespace NativeInstance {
// Invert the actual native command-dispatch pool (4eedaf7 -> 4da9610).
// There is no pending command cache, seat dependency, or arbitrary
// five-second parent association. This runs on the native mixer thread.
inline bool parent_handle(void* parent,unsigned& handle) noexcept {
 __try {
  const auto pool=*reinterpret_cast<const uintptr_t*>(image+0x9af29f8);
  const auto count=*reinterpret_cast<const uint32_t*>(image+0x9af2a00);
  const auto stride=*reinterpret_cast<const uint32_t*>(image+0x9af2a04);
  const auto p=reinterpret_cast<uintptr_t>(parent);
  if(!LiveVoicePool::handle_from_parent(pool,count,stride,p,handle))return false;
  using Occupied=bool(*)(uint16_t);
  using Resolve=void*(*)(uint32_t);
  return reinterpret_cast<Occupied>(image+0x4da9630)(uint16_t(handle))&&
         reinterpret_cast<Resolve>(image+0x4da9610)(handle)==parent;
 }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
inline bool parent_map(void* parent,uint16_t& full) noexcept {
 __try{
  if(!parent)return false;
  const auto index=*reinterpret_cast<const uint16_t*>(static_cast<const uint8_t*>(parent)+0x28);
  return index<64&&map_owner(reinterpret_cast<void*>(image+0xa9240e8+uintptr_t(index)*24),full);
 }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
inline uint64_t mix_entity(void* parent,unsigned& handle,uint64_t& generation,uint16_t& full) noexcept {
 generation=0;
 if(!parent_handle(parent,handle)||!parent_map(parent,full)||(full&0x7ffu)!=handle)return 0;
 VoiceScope cached{};
 if(!TryAcquireSRWLockShared(&voiceLock))return 0;
 cached=baseScopes[handle];
 ReleaseSRWLockShared(&voiceLock);
 VoiceKey k{};
 if(cached.entity&&LiveVoicePool::matches(handle,cached.handle,full)&&
    still_native(cached)&&key_of(reinterpret_cast<void*>(cached.voice),k)&&same(cached,k)){
  generation=cached.nativeHandle;
  if(observeVoice)observeVoice(cached.entity);
  waveReceives++;
  return cached.entity;
 }
 // A sound may have acquired its parent AFTER being observed; find its
 // current exact handle from the independently recorded native generation.
 // This is independent of distance, previous seat or shared sample asset.
 if(!TryAcquireSRWLockShared(&voiceLock))return 0;
 const auto found=sourceVoices.resolve_parent([&](const SourceRegistry::Source& v){
   VoiceKey live{};
   return key_of(reinterpret_cast<void*>(v.voice),live)&&LiveVoicePool::matches(handle,live.handle,full)&&live_source(v);
 });
 ReleaseSRWLockShared(&voiceLock);
 if(!found.voice){sourceMissing++;return 0;}
 if(!live_source(found))return 0;
 remember(reinterpret_cast<void*>(found.voice),found.entity,found.token);
 if(observeVoice)observeVoice(found.entity);
 generation=found.token;sourceRecovered++;waveReceives++;
 return found.entity;
}
// The audio-thread dispatcher sees the native parent and a fresh 24-byte
// layer command. Resolve the live generation again, not the last seat.
inline bool grain_routed(uint64_t entity,uint64_t now) noexcept {
 if(!grainActive.load(std::memory_order_relaxed)||!TryAcquireSRWLockShared(&grainLock))return false;
 const auto r=grainRoutes.get(entity,now);
 ReleaseSRWLockShared(&grainLock);
 if(!r.token)return false;
 __try {
  VoiceKey k{};
  return soundResolve&&key_of(soundResolve(&r.token),k)&&k.handle==r.full;
 }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
inline bool copy_grain_command(const void* input,BaseMix::Command& c) noexcept {
 __try {
  if(!input||*reinterpret_cast<const uint32_t*>(static_cast<const uint8_t*>(input)+4)!=0x28f9f9ecu)return false;
  std::memcpy(&c,input,sizeof(c));
  return GrainRoute::command(c);
 }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
// Native dispatcher selects all subvoices with the same low layer nibble.
// Verify every recipient is group 1 and has the precise dynamic gain
// parameter, using the same 0x2c-byte parameter lookup as 4ef0bf0.
inline bool grain_targets(void* parent,unsigned layer) noexcept {
 __try {
  const auto p=static_cast<const uint8_t*>(parent);
  const auto n=*reinterpret_cast<const uint32_t*>(p+0x10c);
  const auto waves=*reinterpret_cast<const uint8_t* const* const*>(p+0x110);
  if(!waves||!n||n>64)return false;
  bool accepted=false;
  for(unsigned i=0;i<n;i++){
   const auto w=waves[i];if(!w)return false;
   if((w[0x1a7]&0x3f)!=layer)continue;
   if(w[0x1a6]!=1)return false;
   const auto count=*reinterpret_cast<const uint32_t*>(w+0xd4);
   const auto params=*reinterpret_cast<const uint8_t* const*>(w+0xd8);
   if(!params||!count||count>128)return false;
   bool found=false;
   for(unsigned j=0;j<count;j++){
    const auto a=params+j*0x2c;
    if(*reinterpret_cast<const uint32_t*>(a+0x24)==GrainRoute::gainKey&&!(a[0x28]&1)){found=true;break;}
   }
   if(!found)return false;
   accepted=true;
  }
  return accepted;
 }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
inline void grain_dispatch(void* parent,const void* input) noexcept {
 grainCalls++;
 BaseMix::Command c{};
 if(!boostEnabled.load(std::memory_order_relaxed)||!copy_grain_command(input,c)){
  grainDispatch(parent,input);return;
 }
 grainCandidates++;
 // An unowned traffic sound must not scan the registry on the mixer thread.
 unsigned handle=0;uint16_t full=0xffff;
 if(!parent_handle(parent,handle)||((c.header>>11)&0x7ffu)!=handle||!parent_map(parent,full)||
    (full&0x7ffu)!=handle||!TryAcquireSRWLockShared(&voiceLock)){
  grainRejected++;grainDispatch(parent,input);return;
 }
 const auto cached=baseScopes[handle];
 ReleaseSRWLockShared(&voiceLock);
 VoiceKey k{};
 const auto entity=cached.entity,generation=cached.nativeHandle;
 if(!entity||!generation||!LiveVoicePool::matches(handle,cached.handle,full)||!still_native(cached)||
    !key_of(reinterpret_cast<void*>(cached.voice),k)||!same(cached,k)||
    !voiceAllowed||!voiceAllowed(entity)||!grain_targets(parent,c.selector)){
  grainRejected++;grainDispatch(parent,input);return;
 }
 grainMatched++;
 const auto now=GetTickCount64();
 float ratio=LiveWave::gain(1.f,LiveWave::output_db(profileDb));
 if(TryAcquireSRWLockShared(&rebindLock)){
  rebindGains.get(entity,now,ratio);
  ReleaseSRWLockShared(&rebindLock);
 }
 const float next=GrainRoute::adjust(c,ratio,true);
 if(next==c.value||!TryAcquireSRWLockExclusive(&grainLock)){grainDispatch(parent,input);return;}
 grainRoutes.note(entity,generation,full,now);
 ReleaseSRWLockExclusive(&grainLock);
 c.value=next;
 grainApplied++;
 grainDispatch(parent,&c);
}
inline bool install_grain_dispatch(uintptr_t base){
 // Exact native tail jump to the dispatcher: RCX is resolved parent,
 // RDX is the unmodified command. Never overwrite its virtual function.
 constexpr uint8_t tail[]={0xe9,0x7c,0x24,0,0};
 constexpr uint8_t args[]={0x48,0x89,0xc1,0x48,0x89,0xf2};
 constexpr uint8_t entry[]={0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54};
 constexpr uint8_t hash[]={0x3d,0xec,0xf9,0xf9,0x28};
 constexpr uint8_t targetLayer[]={0x0f,0xb6,0x87,0xa7,0x01,0,0};
 constexpr uint8_t lookup[]={0x44,0x39,0x40,0x24,0x75,0x06,0xf6,0x40,0x28,0x01};
 constexpr uint8_t curve[]={0xc5,0xfa,0x11,0x52,0x20};
 constexpr uint8_t commandHeader[]={0xb8,0xf8,0x07,0xc0,0xff,0x41,0x23,0x00,0x81,0xe1,0xff,0x07,0,0};
 const uint32_t key=GrainRoute::gainKey;
 if(!verify(base,0x4eedb82,args,sizeof(args))||!verify(base,0x4ef0010,entry,sizeof(entry))||
    !verify(base,0x4ef0142,hash,sizeof(hash))||!verify(base,0x4ef0b85,targetLayer,sizeof(targetLayer))||
    !verify(base,0x7ac0d,lookup,sizeof(lookup))||!verify(base,0x4ef0cb0,curve,sizeof(curve))||
    !verify(base,0x507bb40,commandHeader,sizeof(commandHeader))||!verify(base,0x65f4bb8,reinterpret_cast<const uint8_t*>(&key),sizeof(key)))return false;
 grainDispatch=reinterpret_cast<GrainDispatchFn>(base+0x4ef0010);
 if(!grainDispatchHook.prepare_call(base+0x4eedb8f,reinterpret_cast<uintptr_t>(&grain_dispatch),base+0x4ef0010,tail)||
    !commit_hooks(&grainDispatchHook,1)){grainDispatchHook.discard();return false;}
 grainActive=true;return true;
}
// Only group 1 is exhaust: original creation initializes groups as
// {0,1,0,1,0,1} at 8438c7 -> 8438d9. The consumer copies group
// into +1a6 and layer into +1a7. Verify all live group members anyway.
inline bool exhaust_group(uint32_t n,void* const* waves,unsigned mode=0) noexcept {
 LiveWave::Groups groups{};bool audible=false;
 __try {
  for(uint32_t i=0;i<n;i++){
   const auto* p=static_cast<const unsigned char*>(waves[i]);
   if(!p)return false;
   const unsigned group=p[0x1a6],layer=p[0x1a7]&0x3f;
   if(group>=6)return false;
   groups.add(group,layer);
   if(group==1&&LiveWave::exhaust(layer)){
    int16_t waveDb=0;float dynamic=0,weight=0;
    std::memcpy(&waveDb,p+0x23,2);
    for(unsigned lane=0;lane<2;lane++)if(mode==2||mode==lane){
     std::memcpy(&dynamic,p+0x154+lane*0x20,4);
     std::memcpy(&weight,p+0x158,4);
     audible|=waveDb>-9900&&std::isfinite(dynamic)&&std::isfinite(weight)&&dynamic>0.f&&weight>0.f;
    }
   }
  }
 }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
 return audible&&groups.eligible(1);
}
}
extern "C" void QualyMixBridge();
inline void adjust_mix(uint32_t n,void* const* waves,float* output,void* parent,unsigned mode) noexcept {
 using namespace NativeInstance;
 pendingWrite={};
 if(!boostEnabled.load(std::memory_order_relaxed)||!n||n>64)return;
 if(!exhaust_group(n,waves,mode)){waveMixedRefused++;return;}
 unsigned handle=0;
 uint64_t generation=0;uint16_t full=0xffffu;
 const auto entity=mix_entity(parent,handle,generation,full);
 if(!entity)return;
 if(!voiceAllowed||!voiceAllowed(entity)){sourceUnauthorized++;lastMissingAuthorization=entity;return;}
 // The next native call consumes only output[1] for parameter D166E54A.
 // Output[0] (engine), all source waves and the spatial graph stay native.
 const float old=output[1];
 const int targetDb=LiveWave::output_db(profileDb);
 float correction=0.f,reflection=0.f;
 DrivePresence::Load load{};
 const bool valid=drivePhase?drivePhase(entity,&load.rpm,&load.throttle,&load.downshiftAge):(driveLoad&&driveLoad(entity,&load.rpm,&load.throttle));
 if(valid)presenceReads++;
 if(TryAcquireSRWLockExclusive(&presenceLock)){
   const auto now=GetTickCount64();
   correction=presenceStates[handle].update(entity,now,old,profileDb,valid,load);
   reflection=reflectionStates[handle].update(entity,generation,now,old,profileDb,valid,load);
   if(presenceStates[handle].reference)presenceReferences++;
   ReleaseSRWLockExclusive(&presenceLock);
 }
 const float baseline=LiveWave::gain(old,targetDb);
 const float extra=correction+((correction<0.f)?0.f:reflection)+DrivePresence::overrun_adjust(load,profileDb,valid);
 const float withoutReflection=DrivePresence::apply(old,targetDb,correction);
 const float next=DrivePresence::apply(old,targetDb,extra);
 const int roomCenti=withoutReflection>0.f&&next>withoutReflection?int(std::lround(2000.f*std::log10(next/withoutReflection))):0;
 reflectionLastCenti=roomCenti;
 if(roomCenti>0){reflectionRaised++;auto peak=reflectionPeakCenti.load();while(roomCenti>peak&&!reflectionPeakCenti.compare_exchange_weak(peak,roomCenti)){}}
 const int centi=std::isfinite(next)&&std::isfinite(baseline)&&next>0.f&&baseline>0.f
   ?int(std::lround(2000.f*std::log10(next/baseline))):0;
 if(centi>0){presenceRaised++;auto prev=presencePeakCenti.load();while(centi>prev&&!presencePeakCenti.compare_exchange_weak(prev,centi)){}}
 if(centi<0)presenceClamped++;
 presenceLastCenti=centi;
 if(std::isfinite(old)&&old>0.f&&targetDb>0&&
    20.f*std::log10(next/old)+.01f<float(targetDb)+extra)gainLimited++;
 if(next>old&&old>0.f){
   pendingWrite={parent,entity,generation,handle,full,old,next,mode==2};
 }
}
extern "C" void QualyMixCall(uint32_t n,void* const* waves,float* output,uint8_t mode,void* parent) noexcept {
 using namespace NativeInstance;
 mix(n,waves,output,mode);
 waveMixCalls++;
 pendingWrite={};
 // The sole gain stage is now the component read.
}
extern "C" void QualyAlternateMixBridge();
extern "C" void QualyAlternateMixCall(uint32_t n,void* const* waves,float* output,uint8_t mode,void* parent,const float* first) noexcept {
 using namespace NativeInstance;
 mix(n,waves,output,mode);
 alternateMixCalls++;
 pendingWrite={};
 if(mode!=1||!first||!std::isfinite(first[1])||!std::isfinite(output[1]))return;
 // The original caller takes max(mode0, mode1) before publishing group 1.
 // Boost only that maximum once; mode0 and engine group are untouched.
 float candidate[2]{0.f,GraphGainControl::combined(first[1],output[1])};
 // Native maximum is published unchanged.
}
// Both verified publication routes write D166E54A through the very same
// native map setter. The alternate route is a tail JMP, not a CALL.
// Do not change intermediate normalization or replay stale graph values.
inline bool native_map_value(unsigned index,uint16_t full,uint32_t key,float& value) noexcept {
 using namespace NativeInstance;
 __try {
  if(index>=64||full==0xffffu)return false;
  const auto map=image+0xa9240e8+uintptr_t(index)*24;
  if(*reinterpret_cast<const uint16_t*>(map+0x10)!=full)return false;
  const auto count=*reinterpret_cast<const uint32_t*>(map+4);
  const auto entries=*reinterpret_cast<const uintptr_t*>(map+8);
  if(!entries||!count||count>4096)return false;
  for(unsigned i=0;i<count;i++)if(*reinterpret_cast<const uint32_t*>(entries+8ull*i)==key){
   value=*reinterpret_cast<const float*>(entries+8ull*i+4);return true;
  }
 }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
 return false;
}
inline bool current_generation(uint64_t token,unsigned handle,uint16_t full) noexcept {
 using namespace NativeInstance;
 __try{
  if(!token||!soundResolve)return false;
  auto* voice=soundResolve(&token);VoiceKey k{};
  return key_of(voice,k)&&LiveVoicePool::matches(handle,k.handle,full);
 }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
extern "C" void QualyWriteCall(uint32_t index,uint32_t key,float value) noexcept {
 using namespace NativeInstance;
 pendingWrite={};
 // Never store Qualy gain in shared native maps. This is deliberately a pass-through.
 writeNative(index,key,value);
}
// Native vehicle positional selector 5 uses +14c/+150/+154,
// also used by backfire and exhaust-distance calculation. This callsite
// is the vehicle-local position writer, not a general sound/mixer hook.
extern "C" void QualyCabinBridge();
extern "C" void QualyCabinCombinedBridge();
extern "C" void QualyCabinGranularBridge();
namespace NativeInstance {
inline uint64_t exhaust_emitter(void* spatial,void* owner) noexcept {
 __try {
  if(!spatial||!owner)return 0;
  const auto sel=*reinterpret_cast<const uint32_t*>(reinterpret_cast<uintptr_t>(spatial)+0x5e8);
  if(sel!=1&&sel!=5)return 0; // direct engine and exhaust offsets, not segment/scratch RDI
  auto vehicle=*reinterpret_cast<const uintptr_t*>(reinterpret_cast<uintptr_t>(owner)+0x40);
  if(!vehicle)return 0;
  using Getter=uintptr_t(*)(uintptr_t);
  auto ecs=reinterpret_cast<Getter>(image+0x4da3240)(vehicle);
  return ecs?uint64_t(*reinterpret_cast<const uint32_t*>(ecs+0x9c))+1:0;
 }__except(EXCEPTION_EXECUTE_HANDLER){return 0;}
}
// 507A590/507A830 consume the published emitter XYZ and query the
// active sound-manager listeners using these exact functions. Prefer the
// dominant nearby active listener for the FINAL publication step; the
// earlier game-camera position is not necessarily the mixer origin.
inline bool mixer_listener(const float* cam,float* out) noexcept {
 using namespace CabinSpatial;
 __try{
  const auto manager=*reinterpret_cast<const uintptr_t*>(image+0x9e50650);
  if(!manager)return false;
  using Resolve=void*(*)(void*,uint32_t);
  using Get=void(*)(void*,float*);
  auto resolve=reinterpret_cast<Resolve>(image+0x4db2b70);
  auto get=reinterpret_cast<Get>(image+0x4daf0b0);
  float weightBest=0.f;
  for(unsigned i=0;i<2;i++){
   auto* l=resolve(reinterpret_cast<void*>(manager+0x4c50),i);
   if(!l)continue;
   const auto ptr=reinterpret_cast<uintptr_t>(l);
   const float weight=*reinterpret_cast<const float*>(ptr+0x1080);
   if(!std::isfinite(weight)||weight<=weightBest||! *reinterpret_cast<const uint32_t*>(ptr+0x150))continue;
   alignas(16) float v[4]{};
   get(l,v);
   const Vec pos{v[0],v[1],v[2]},head{cam[0],cam[1],cam[2]};
   const auto delta=sub(pos,head);
   if(!finite(pos)||dot(delta,delta)>4.f)continue;
   weightBest=weight;std::memcpy(out,v,16);
  }
  return weightBest>0.f;
 }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
inline bool centered_position(const float* original,float* adjusted,uint64_t entity,bool preferMixer=true) noexcept {
 using namespace CabinSpatial;
 float cam[4]{};
 if(!camera||!camera(entity,cam))return false;
 alignas(16) float listener[4]{},basis[16]{};
 __try {
  using Getter=void(*)(float*);
  reinterpret_cast<Getter>(image+0x4ec37c0)(listener);
  if(preferMixer){
   alignas(16) float audioListener[4]{};
   if(mixer_listener(cam,audioListener)){std::memcpy(listener,audioListener,16);cabinMixerListener++;}
  }
  // 520BD90 copies the three native camera/listener basis vectors and
  // decodes the exact packed position read by 4F2B0E0.
  reinterpret_cast<Getter>(image+0x520bd90)(basis);
  std::memcpy(adjusted,original,16);
 }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
 Vec l{listener[0],listener[1],listener[2]},s{adjusted[0],adjusted[1],adjusted[2]},c{cam[0],cam[1],cam[2]};
 Vec r{basis[0],basis[1],basis[2]},f{basis[4],basis[5],basis[6]},u{basis[8],basis[9],basis[10]},origin{basis[12],basis[13],basis[14]};
 auto d=sub(l,c),range=sub(s,l),mismatch=sub(l,origin);
 // A nearby alternate audio listener can use the camera yaw when its
 // native pose origin differs. Use the actual listener position, never
 // the vehicle center. Reject distant listener or non-finite telemetry.
 if(!finite(l)||!finite(s)||!finite(c)||dot(d,d)>4.f||dot(range,range)>144.f)return false;
 Vec right{},forward{};
 if(!finite(origin)||dot(mismatch,mismatch)>.04f||!resolve_axes(r,f,u,cam[3],right,forward)){
   cabinBasisRejected++;
   if(!yaw_axes(cam[3],right,forward))return false;
   cabinCameraAxes++;
 }
 r=right;f=forward;
 const auto p=center(s,l,r,f,true,true,0.f);
 if(!finite(p))return false;
 const float radius=std::sqrt(dot(range,range));
 const float before=radius>.001f?std::abs(dot(range,r))/radius:0.f;
 const float after=radius>.001f?std::abs(dot(sub(p,l),r))/radius:0.f;
 cabinBeforeMilli+=uint64_t(std::lround(1000.f*std::clamp(before,0.f,1.f)));
 cabinAfterMilli+=uint64_t(std::lround(1000.f*std::clamp(after,0.f,1.f)));
 if(dot(sub(p,s),sub(p,s))<0.000001f){cabinAlreadyCentered++;return false;}

 adjusted[0]=p.x;adjusted[1]=p.y;adjusted[2]=p.z;
 return true;
}
}
namespace NativeInstance {
inline uint64_t cabin_granular_entity(void* voice) noexcept {
 return source_entity(voice);
}
inline bool publish_position(void* spatial,const int32_t* indices,uint64_t entity) noexcept {
 alignas(16) float orig[4]{},adjusted[4]{};
 __try{
  if(!spatial||indices!=reinterpret_cast<const int32_t*>(image+0x9e68a08))return false;
  const int stage=indices[0],dest=indices[1],prev=indices[2];
  if(stage<0||stage>2||dest<0||dest>2||prev<0||prev>2||
     stage!=*reinterpret_cast<const int32_t*>(image+0x764e82c))return false;
  auto* xyz=reinterpret_cast<float*>(reinterpret_cast<uintptr_t>(spatial)+0x398+0xa0*stage);
  std::memcpy(orig,xyz,12);
  if(!centered_position(orig,adjusted,entity,true))return false;
  // Only the position written by the original setter; preserve flags,
  // orientation, spatial send, occlusion, and all other staging fields.
  std::memcpy(xyz,adjusted,12);
  return true;
 }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
inline void cabin_position(void* spatial,const float* original,uint8_t flags,uint64_t entity) noexcept {
 alignas(16) float candidate[4]{};
 if(entity&&cabinVoice&&cabinVoice(entity)&&voiceAllowed&&voiceAllowed(entity)){
   cabinMatched++;
   if(centered_position(original,candidate,entity)){
     cabinCentered++;position(spatial,candidate,flags);return;
   }
   cabinRejected++;
 }
 position(spatial,original,flags);
}
}
extern "C" void QualyCabinCall(void* spatial,const float* original,uint8_t flags,void* owner) noexcept {
 using namespace NativeInstance;
 cabinSelectorCalls++;
 const auto entity=boostEnabled.load(std::memory_order_relaxed)&&flags==1?exhaust_emitter(spatial,owner):0;
 cabin_position(spatial,original,flags,entity);
}
extern "C" void QualyCabinCombinedCall(void* spatial,const float* original,uint8_t flags,void* component) noexcept {
 using namespace NativeInstance;
 cabinCombinedCalls++;
 // 83A374 writes the average of the verified engine & exhaust positions
 // during the same component update as six layer gain calls.
 const auto entity=boostEnabled.load(std::memory_order_relaxed)&&flags==1?id(component,false):0;
 cabin_position(spatial,original,flags,entity);
}
extern "C" void QualyCabinGranularCall(void* spatial,const float* original,uint8_t flags,void* voice) noexcept {
 using namespace NativeInstance;
 cabinGranularCalls++;
 const auto entity=boostEnabled.load(std::memory_order_relaxed)&&flags==0?cabin_granular_entity(voice):0;
 cabin_position(spatial,original,flags,entity);
}
extern "C" void QualyCabinPublishBridge();
extern "C" void QualyCabinPublishCall(void* spatial,uint32_t frame,float dt,const int32_t* indices,void* voice) noexcept {
 using namespace NativeInstance;
 if(boostEnabled.load(std::memory_order_relaxed)){
  const auto entity=source_entity(voice);
  if(entity&&cabinVoice&&cabinVoice(entity)&&voiceAllowed&&voiceAllowed(entity)){
   publishMatched++;
   if(publish_position(spatial,indices,entity))publishCentered++;
   else publishBypassed++;
  }
 }
 publish(spatial,frame,dt,indices);
}
extern "C" void QualyTurboCall(void* voice,float original,void* component,float currentPressure) noexcept {
 using namespace NativeInstance;
 turboCalls.fetch_add(1,std::memory_order_relaxed);
 const auto entity=id(component,true);
 if(entity&&observeVoice)observeVoice(entity);
 const bool authorized=boostEnabled.load(std::memory_order_relaxed)&&entity&&voiceAllowed&&voiceAllowed(entity);
 const bool releaseWindow=authorized&&released&&released(entity);
 const float releaseSignal=native_float(component,0x158);
 if(releaseWindow&&std::isfinite(releaseSignal)&&releaseSignal>0.f)turboCandidates.fetch_add(1,std::memory_order_relaxed);
 const float v=InstanceMix::turbo(original,releaseSignal,currentPressure,authorized,releaseWindow,turboDb);
 if(v!=original&&std::isfinite(v)){turboChanged.fetch_add(1,std::memory_order_relaxed);turboOriginal=int(original*100.f);turboTarget=int(v*100.f);}
 turbo(voice,v);
}
extern "C" void QualyDirectVolumeBridge();
extern "C" void QualyDirectVolumeCall(void* target,float db,void* component) noexcept {
 using namespace NativeInstance;
 directWrites++;
 const auto entity=id(component,false);
 const auto actual=direct_target(component,entity);
 const auto now=GetTickCount64();
 const auto epoch=directEpoch.load(std::memory_order_acquire);
 float next=db;
 bool verifiedWrite=false,track=false;
 if(actual.valid()&&actual.address==reinterpret_cast<uintptr_t>(target)){
  verifiedWrite=true;
  directLiveWrites++;lastDirectToken=actual.token;
  const float extra=directTickets.consume(actual,now,epoch);
  const bool authorized=voiceAllowed&&voiceAllowed(entity);
  const bool enabled=boostEnabled.load(std::memory_order_acquire)&&epoch==directEpoch.load(std::memory_order_acquire);
  if(primary_component_route(component)){
   if(authorized&&TryAcquireSRWLockExclusive(&emitterLock)){
    emitterTable.observe({actual.voice,actual.component,actual.token,entity,now,ExhaustEmitters::Route::direct});
    ReleaseSRWLockExclusive(&emitterLock);
   }
   // The primary lane—not this secondary field—receives the extra.
   next=db;
  }else{
   next=DirectWrite::apply(db,extra,authorized,enabled);
   if(extra<=0.f&&authorized&&enabled)directTicketMiss++;
  }
  track=authorized||extra>0.f;
 }else{
  directTickets.cancel(reinterpret_cast<uintptr_t>(component));
  directTargetMismatch++;
 }
 // Single fresh native write, no read-modify-write or repeated gain.
 directVolume(target,next);
 if(verifiedWrite){
  if(next!=db&&std::isfinite(next)){directApplied++;lastEntity=entity;seen(entity);}
  if(std::isfinite(next)&&next>=-1000.f&&next<=1100.f)lastDirectDb=int(std::lround(next*100.f));
  if(track&&TryAcquireSRWLockExclusive(&directStatsLock)){
   directStats.note(actual,now,db,next);
   ReleaseSRWLockExclusive(&directStatsLock);
  }
 }
}
namespace NativeInstance {
inline void install_direct_trace(uintptr_t base){
 constexpr uint8_t call[]={0xe8,0xea,0xa6,0xbb,0x04};
 constexpr uint8_t entry[]={0xc4,0xe3,0x79,0x1d,0xc8,0x03};
 constexpr uint8_t targetFields[]={0x0f,0xb7,0x88,0xd4,0,0,0,0x0f,0xb6,0x40,0x7e};
 constexpr uint8_t targetCalc[]={0x48,0x69,0xc0,0xd0,0x8a,0,0,0x0f,0xaf,0xcd,0x49,0x03,0x8c,0x06,0xc0,0x8a,0,0};
 if(!verify(base,0x53f6280,entry,sizeof(entry))||!verify(base,0x83bb5e,targetFields,sizeof(targetFields))||
    !verify(base,0x83bb7f,targetCalc,sizeof(targetCalc)))return;
 directVolume=reinterpret_cast<DirectVolumeFn>(base+0x53f6280);
 if(directTraceHook.prepare_call(base+0x83bb91,reinterpret_cast<uintptr_t>(&QualyDirectVolumeBridge),base+0x53f6280,call)&&
    commit_hooks(&directTraceHook,1)){directTrace=true;return;}
 directTraceHook.discard();
}
inline bool install_rebind(uintptr_t base){
 constexpr uint8_t updateOwner[]={0x48,0x89,0xce,0x48,0x8b,0x49,0x10};
 constexpr uint8_t createOwner[]={0x48,0x8b,0x41,0x10,0x48,0x89,0xce,0x48,0x8b,0x48,0x40};
 constexpr uint8_t rootState[]={0x8a,0x80,0xfe,0,0,0,0x24,0x03,0x3c,0x02};
 constexpr uint8_t childLookup[]={0x48,0x8d,0x8c,0xde,0x20,0x05,0,0};
 constexpr uint8_t createRoot[]={0x48,0x8d,0x8c,0x06,0,0x05,0,0};
 constexpr uint8_t createChild[]={0x48,0x8d,0x8c,0xfe,0x20,0x05,0,0};
 constexpr uint8_t dirtyGate[]={0xf6,0x81,0x14,0x02,0,0,0x01,0x74,0x26,0x44,0x8a,0x81,0xfe,0,0,0,0x41,0x80,0xe0,0x03,0x41,0x80,0xf8,0x02};
 if(!verify(base,LayerRva,LayerEntry,sizeof(LayerEntry))||
    !verify(base,0x83abcd,updateOwner,sizeof(updateOwner))||
    !verify(base,0x84378b,createOwner,sizeof(createOwner))||
    !verify(base,0x83ad71,rootState,sizeof(rootState))||
    !verify(base,0x83ad81,childLookup,sizeof(childLookup))||
    !verify(base,0x843898,createRoot,sizeof(createRoot))||
    !verify(base,0x8438ae,createChild,sizeof(createChild))||
    !verify(base,0x53f624d,dirtyGate,sizeof(dirtyGate)))return false;
 layer=reinterpret_cast<LayerFn>(base+LayerRva);
 for(unsigned i=0;i<6;i++)if(!rebindHooks[i].prepare_call(base+LayerCalls[i].rva,
    reinterpret_cast<uintptr_t>(&QualyLayerBridge),base+LayerRva,LayerCalls[i].bytes)){
  for(auto& h:rebindHooks)h.discard();return false;
 }
 if(!commit_hooks(rebindHooks,6)){for(auto& h:rebindHooks)h.discard();return false;}
 layerRebind=true;
 return true;
}
inline bool install_layers(uintptr_t base,int db){
 image=base;
 auto mod=GetModuleHandleW(L"ShiftPopBang.asi");
 if(!mod)return false;
 allowed=reinterpret_cast<AllowedFn>(GetProcAddress(mod,"QualyExhaustAuthorized"));
 released=reinterpret_cast<AllowedFn>(GetProcAddress(mod,"QualyTurboReleaseActive"));
 voiceAllowed=reinterpret_cast<AllowedFn>(GetProcAddress(mod,"QualyExhaustVoiceAuthorized"));
 observeVoice=reinterpret_cast<ObserveFn>(GetProcAddress(mod,"QualyObserveExhaustVoice"));
 cabinVoice=reinterpret_cast<AllowedFn>(GetProcAddress(mod,"QualyFirstPersonExhaust"));
 driveLoad=reinterpret_cast<DriveLoadFn>(GetProcAddress(mod,"QualyDriveLoad"));
 drivePhase=reinterpret_cast<DrivePhaseFn>(GetProcAddress(mod,"QualyDrivePhase"));
 coquetteExhaust=reinterpret_cast<AllowedFn>(GetProcAddress(mod,"QualyCoquetteExhaust"));
 // This component accesses vehicle owner +0x10 -> +0x40, and the
 // existing verified owner accessor supplies the complete ECS identity.
 constexpr uint8_t ownerLoad[]={0x48,0x8b,0x41,0x10};
 constexpr uint8_t ownerSave[]={0x48,0x89,0xcf};
 constexpr uint8_t ownerVehicle[]={0x4c,0x8b,0x60,0x40};
 if(!voiceAllowed||!observeVoice||!drivePhase||!coquetteExhaust||
    !verify(base,0x83cb34,ownerLoad,sizeof(ownerLoad))||
    !verify(base,0x83cb55,ownerSave,sizeof(ownerSave))||
    !verify(base,0x83cb70,ownerVehicle,sizeof(ownerVehicle))||
    !verify(base,0x4da3240,AccessorThunk,sizeof(AccessorThunk))||
    !verify(base,0x4da326b,Accessor,sizeof(Accessor)))return false;
 profileDb=db;factor=std::pow(10.f,db/20.f);
 constexpr uint8_t lookupCall[]={0xe8,0x4a,0,0,0};
 constexpr uint8_t lookupEntry[]={0x56,0x57,0x48,0x83,0xec,0x28,0x48,0x63,0xb9,0x38,0x05,0,0};
 constexpr uint8_t lookupFull[]={0x0f,0xb7,0x90,0,0x02,0,0};
 constexpr uint8_t lookupCompare[]={0x66,0x39,0x54,0x01,0x10};
 mapNative=reinterpret_cast<MapFn>(base+0x53f60c0);
 if(!verify(base,0x53f60c0,lookupEntry,sizeof(lookupEntry))||
    !verify(base,0x53f6109,lookupFull,sizeof(lookupFull))||
    !verify(base,0x53f6120,lookupCompare,sizeof(lookupCompare))||
    !lh[0].prepare_call(base+0x53f6071,reinterpret_cast<uintptr_t>(&QualyMapLookup),base+0x53f60c0,lookupCall)){
  for(auto& h:lh)h.discard();return false;
 }
 constexpr uint8_t fallbackCall[]={0xe8,0x51,0x90,0xbb,0x04};
 constexpr uint8_t fallbackKey[]={0xba,0x4a,0xe5,0x66,0xd1,0xc5,0xf8,0x28,0xd6,0xc5,0xf8,0x28,0xf8};
 constexpr uint8_t fallbackEntry[]={0x56,0x48,0x83,0xec,0x40,0xc5,0xf8,0x29,0x74,0x24,0x30};
 constexpr uint8_t fallbackReturn[]={0xc5,0xfa,0x11,0x44,0x24,0x28};
 constexpr uint8_t fallbackMultiply[]={0xc5,0x9a,0x59,0x4c,0x24,0x28};
 constexpr uint8_t fallbackOutput[]={0xc4,0xc1,0x7a,0x11,0x06};
 constexpr uint8_t engineKey[]={0xba,0xc1,0x41,0xa2,0xbf};
 constexpr uint8_t neutral[]={0,0,0x80,0x3f};
 exhaustRead=reinterpret_cast<ExhaustReadFn>(base+0x53f6060);
 if(!verify(base,0x83cffd,fallbackKey,sizeof(fallbackKey))||
    !verify(base,0x53f6060,fallbackEntry,sizeof(fallbackEntry))||
    !verify(base,0x83d013,fallbackReturn,sizeof(fallbackReturn))||
    !verify(base,0x83d175,fallbackMultiply,sizeof(fallbackMultiply))||
    !verify(base,0x83d213,fallbackOutput,sizeof(fallbackOutput))||
    !verify(base,0x83cfd9,engineKey,sizeof(engineKey))||
    !verify(base,0x5fc6ed8,neutral,sizeof(neutral))||
    !lh[1].prepare_call(base+0x83d00a,reinterpret_cast<uintptr_t>(&QualyExhaustFallback),base+0x53f6060,fallbackCall)){
  for(auto& h:lh)h.discard();return false;
 }
 constexpr uint8_t resolveEntry[]={0x44,0x0f,0xb6,0x41,0x06,0x44,0x89,0xc2,0x83,0xe2,0x0f};
 constexpr uint8_t directHandle[]={0x48,0x8d,0x9e,0xe0,0x01,0,0};
 constexpr uint8_t directResolve[]={0xe8,0x17,0x78,0x56,0x04};
 constexpr uint8_t directGate[]={0x48,0x85,0xc0,0x0f,0x84,0x47,0x03,0,0};
 constexpr uint8_t graphSource[]={0x0f,0xb7,0x81,0x18,0x01,0,0,0x48,0x89,0xce};
 constexpr uint8_t graphArgs[]={0x42,0x8b,0x4c,0x33,0x04,0x4a,0x8b,0x54,0x33,0x08,0x49,0x89,0xf9,0x45,0x8b,0x47,0xf8};
 constexpr uint8_t graphCall[]={0xe8,0x3c,0,0,0};
 constexpr uint8_t graphStore[]={0xe8,0x3f,0xf0,0x01,0};
 soundResolve=reinterpret_cast<SoundResolveFn>(base+0x4da31b0);
 graphRead=reinterpret_cast<GraphReadFn>(base+0x4e53040);
 if(!verify(base,0x4da31b0,resolveEntry,sizeof(resolveEntry))||
    !verify(base,0x83b98a,directHandle,sizeof(directHandle))||
    !verify(base,0x83b994,directResolve,sizeof(directResolve))||
    !verify(base,0x83b999,directGate,sizeof(directGate))||
    !verify(base,0x4e52f74,graphSource,sizeof(graphSource))||
    !verify(base,0x4e52fee,graphArgs,sizeof(graphArgs))||
    !verify(base,0x4e5301c,graphStore,sizeof(graphStore))||
    !lh[2].prepare_call(base+0x4e52fff,reinterpret_cast<uintptr_t>(&QualyGraphReadBridge),base+0x4e53040,graphCall)){
  for(auto& h:lh)h.discard();return false;
 }
 if(!commit_hooks(lh,3)){for(auto& h:lh)h.discard();return false;}
 install_rebind(base);
 install_direct_trace(base);
 install_emitters(base);
 install_hq_lifetime(base);
 install_grain_output(base);
 // One gain route: the verified native synthesized wave contribution.
 // Do not install the earlier private decoder hooks.

 install_physical_output(base);
 install_wave_recovery(base);
 // Render the actual per-wave contribution, regardless of its decoder type.
 active=true;return true;
}
// These calls are on the native renderer thread; scope never escapes a
// render invocation. No global stereo or listener position is changed.
using RenderFn=void(*)(void*,void*,void*);
using ListenerFn=void(*)(void*,uint32_t,void*,void*,void*);
using PannerFn=void(*)(void*,uint32_t,void*,const float*,const float*,float,float);
inline RenderFn renderNative=nullptr;
using MatrixFn=void(*)(uint32_t,const float*,void*,uint32_t);
inline MatrixFn matrixNative=nullptr;
inline std::atomic<uint64_t> matrixCalls{0},matrixCentered{0};
inline ListenerFn listenerNative=nullptr;
inline PannerFn pannerNative=nullptr;
inline thread_local uint64_t renderEntity=0;
inline void* sound_parent(void* voice) noexcept {
 __try{
  const auto* v=static_cast<const uint8_t*>(voice);
  const auto index=*reinterpret_cast<const uint16_t*>(v+0xe0);
  if(index==0xffff)return nullptr;
  const auto bucket=v[0x7e];
  const auto pool=*reinterpret_cast<const uintptr_t*>(image+0xab73aa0);
  const auto stride=*reinterpret_cast<const uint32_t*>(image+0xab73a88);
  if(!pool||!stride||bucket>=15)return nullptr;
  const auto start=*reinterpret_cast<const uintptr_t*>(pool+uintptr_t(bucket)*0x8ad0+0x8ab8);
  return start?reinterpret_cast<void*>(start+uintptr_t(index)*stride):nullptr;
 }__except(EXCEPTION_EXECUTE_HANDLER){return nullptr;}
}
// The two +508/+518 handles are created from config +18c with spatial
// classification 8, independently of the +1e0 main exhaust and of +500/+510
// combined engine roots. Observe them outside the primary exhaust update gate.
struct EmitterSlot {void* voice=nullptr;uint64_t token=0;};
inline EmitterSlot emitter_slot(void* component,unsigned offset) noexcept {
 __try {
  const auto p=reinterpret_cast<const uint64_t*>(reinterpret_cast<uintptr_t>(component)+offset);
  if(!component||!soundResolve)return {};
  const uint64_t token=*p;
  if(!token)return {};
  auto* v=static_cast<const uint8_t*>(soundResolve(&token));
  if(!v||*p!=token||(v[0xfe]&3)!=2)return {};
  return {const_cast<uint8_t*>(v),token};
 }__except(EXCEPTION_EXECUTE_HANDLER){return {};}
}
// Only the native resource lifetime decision is replaced. No PCM, mixer,
// gain, EQ, position, decoder or pop settings are accessed here.
inline Hook hqLifetimeHook{};
using HQPollFn=void(*)(void*);
using HQRequestFn=void(*)(void*,bool);
inline HQPollFn hqNative=nullptr,hqPoll=nullptr;
inline HQRequestFn hqRequest=nullptr;
inline std::atomic<bool> hqLifetimeActive{false};
inline std::atomic<unsigned> hqRegistered{0};
inline std::atomic<uint64_t> hqCheckedAt{0},hqRetained{0},hqNativeCalls{0};
inline SRWLOCK hqHistoryLock=SRWLOCK_INIT;
inline HQLifetime::History hqHistory{};
inline unsigned hq_registry_count() noexcept {
 const auto m=image+0x9e2ced0;
 uintptr_t records=0;uint16_t count=0,cap=0;
 if(!readmem(m+8,&records,8)||!readmem(m+16,&count,2)||
    !readmem(m+18,&cap,2)||!records||count>cap||cap>512)return 0;
 constexpr uint32_t names[]={0x956b3958,0x87219cc5,0x7448778f,0x4e972c2d};
 uintptr_t resources[4]{};uint16_t indices[4]{};
 for(unsigned i=0;i<count;++i){
  const auto r=records+i*64;uint32_t name=0;
  if(!readmem(r+0x18,&name,4))return 0;
  for(unsigned j=0;j<4;++j)if(name==names[j]){
   uintptr_t types=0,resource=0;uint16_t n=0;
   if(!readmem(r,&types,8)||!readmem(r+8,&n,2)||!n||n>32||
      !readmem(r+0x10,&resource,8)||!resource||
      !readmem(resource+0xb4,&indices[j],2)||indices[j]==0xffff)return 0;
   bool found=false;
   for(unsigned k=0;k<n;++k){uint32_t tag=0;if(!readmem(types+k*8,&tag,4))return 0;if(tag==0x7d27b1e8)found=true;}
   if(!found)return 0;
   resources[j]=resource;
  }
 }
 uintptr_t verifyRecords=0;uint16_t verifyCount=0;
 if(!readmem(m+8,&verifyRecords,8)||!readmem(m+16,&verifyCount,2)||
    records!=verifyRecords||count!=verifyCount)return 0;
 unsigned found=0;
 for(unsigned j=0;j<4;++j)if(resources[j]){
  for(unsigned k=0;k<j;++k)if(resources[k]&&(resources[k]==resources[j]||indices[k]==indices[j]))return 0;
  ++found;
 }
 return found;
}
inline bool hq_capacity(uint64_t now) noexcept {
 auto last=hqCheckedAt.load(std::memory_order_relaxed);
 if(now-last>=1000&&hqCheckedAt.compare_exchange_strong(last,now))
  hqRegistered.store(hq_registry_count(),std::memory_order_release);
 return hqRegistered.load(std::memory_order_acquire)==4;
}
inline bool hq_focus(void* component,unsigned& selector) noexcept {
 __try {
  const auto* c=static_cast<const uint8_t*>(component);
  selector=*reinterpret_cast<const uint32_t*>(c+0x538);
  if(selector>1)return false;
  auto p=*reinterpret_cast<const uintptr_t*>(c+0x10);
  p=p?*reinterpret_cast<const uintptr_t*>(p+0x40):0;
  return p&&(*reinterpret_cast<const uint8_t*>(p+0x120)&1)!=0;
 }__except(EXCEPTION_EXECUTE_HANDLER){selector=2;return false;}
}
inline void hq_lifetime(void* component) noexcept {
 const auto now=GetTickCount64();
 if(hqLifetimeActive.load(std::memory_order_relaxed)&&boostEnabled.load(std::memory_order_relaxed)&&
    hq_capacity(now)&&voiceAllowed&&component){
  unsigned selector=2;const bool focus=hq_focus(component,selector);
  const auto entity=id(component,false);
  if(entity&&selector<2){
   const bool live=emitter_slot(component,0x520+8*selector).voice!=nullptr;
   if(live&&observeVoice)observeVoice(entity);
   const bool auth=voiceAllowed(entity);
   bool keep=false;
   AcquireSRWLockExclusive(&hqHistoryLock);
   keep=hqHistory.selected(entity,now,focus,auth,live);
   ReleaseSRWLockExclusive(&hqHistoryLock);
   if(keep&&id(component,false)==entity){
    // Exactly the native poll/request order; its own state machine manages
    // allocation, streaming, wave rebuild and release. No manual flag writes.
    hqPoll(component);hqRequest(component,true);++hqRetained;return;
   }
  }
 }
 ++hqNativeCalls;hqNative(component);
}
inline bool install_hq_lifetime(uintptr_t base){
 constexpr uint8_t call[]={0xe8,0xae,0x03,0,0};
 constexpr uint8_t nativeEntry[]={0x56,0x48,0x83,0xec,0x20,0x48,0x89,0xce};
 constexpr uint8_t pollEntry[]={0x56,0x48,0x83,0xec,0x20,0x83,0xb9,0x50,0x05,0,0,0};
 constexpr uint8_t requestEntry[]={0x41,0x57,0x41,0x56,0x56,0x57,0x53,0x48,0x83,0xec,0x30};
 constexpr uint8_t gate[]={0x48,0x8b,0x46,0x10,0x48,0x8b,0x40,0x40,0xf6,0x80,0x20,0x01,0,0,0x01};
 if(!verify(base,0x836670,nativeEntry,sizeof(nativeEntry))||
    !verify(base,0x836730,pollEntry,sizeof(pollEntry))||
    !verify(base,0x8369a0,requestEntry,sizeof(requestEntry))||
    !verify(base,0x83669d,gate,sizeof(gate)))return false;
 hqNative=reinterpret_cast<HQPollFn>(base+0x836670);
 hqPoll=reinterpret_cast<HQPollFn>(base+0x836730);
 hqRequest=reinterpret_cast<HQRequestFn>(base+0x8369a0);
 if(!hqLifetimeHook.prepare_call(base+0x8362bd,reinterpret_cast<uintptr_t>(&hq_lifetime),base+0x836670,call)||
    !commit_hooks(&hqLifetimeHook,1)){hqLifetimeHook.discard();return false;}
 hqLifetimeActive=true;return true;
}
inline bool emitter_ancestor(void* voice,void* ancestor) noexcept {
 if(!voice||!ancestor)return false;
 for(unsigned i=0;i<16&&voice;++i){
  if(voice==ancestor)return true;
  auto* parent=sound_parent(voice);
  if(parent==voice)break;
  voice=parent;
 }
 return false;
}
inline bool emitter_distinct(void* voice,const EmitterSlot* other,unsigned n) noexcept {
 // An alternate root must not contain the primary or a combined engine
 // branch. A combined ancestor alone is fine; its sibling is not modified.
 for(unsigned i=0;i<n;++i){
  auto* v=other[i].voice;
  if(v&&(voice==v||emitter_ancestor(v,voice)||(i>=4&&emitter_ancestor(voice,v))))return false;
 }
 return !other[0].voice||!emitter_ancestor(voice,other[0].voice);
}
// Independent *combined* child: prevent double gain when a dedicated
// exhaust root is the same source, an ancestor/descendant, or references
// the same valid native physical audio/matrix slot. Native handles are
// freshly resolved every callback, including after a fall or respawn.
inline bool independent_combined_layer(void* component,void* child) noexcept {
 if(!component||!child)return false;
 const EmitterSlot roots[]={emitter_slot(component,0x1e0),
                           emitter_slot(component,0x508),emitter_slot(component,0x518)};
 // Only actual native ancestry is an overlap proof. A mixer slot is not
 // a source identity; the wave callback has the actual parent and group.
 for(const auto& root:roots){
   if(root.voice&&(root.voice==child||emitter_ancestor(root.voice,child)||emitter_ancestor(child,root.voice)))return false;
 }
 return true;
}
using WaveOutputFn=void(*)(void*,float*);
inline WaveOutputFn waveOutputNative=nullptr;
// Route identity proven at the real native command sender. RBX is the
// exact game sound object; RCX is its +200 handle. The sender masks it
// to 11 bits and the consumer resolves that same occupied parent slot.
using PCMCommandFn=void(*)(uint32_t,uint32_t,void*);
inline PCMCommandFn pcmCommandNative=nullptr;
inline bool pcm_source_live(const GrainPCM::Source& src) noexcept {
 if(!src.valid()||src.full==0xffff||src.role!=0)return false;
 auto* child=reinterpret_cast<void*>(src.child);auto* component=reinterpret_cast<void*>(src.component);
 __try{
  VoiceKey k{};
  return soundResolve&&soundResolve(&src.token)==child&&key_of(child,k)&&k.handle==src.full&&
   id(component,false)==src.entity&&voiceAllowed&&voiceAllowed(src.entity)&&
   live_layer(component,child)==src.token&&independent_combined_layer(component,child);
 }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
inline void pcm_offer_command_owner(const GrainPCM::Source& src,unsigned layer) noexcept {
 const auto index=src.full&0x7ffu;const auto now=GetTickCount64();
 GrainPCM::CommandSlot snapshot{};
 if(!TryAcquireSRWLockShared(&pcmLock))return;
 snapshot=pcmCommandOwners[index];ReleaseSRWLockShared(&pcmLock);
 // Never evict another living slot claimant. Reclaim only native
 // generations that no longer refer to that command handle.
 bool retired[4]{};
 for(unsigned i=0;i<4;++i)if(snapshot.claims[i].source.valid()&&
    (!snapshot.claims[i].source.same(src)||snapshot.claims[i].source.full!=src.full))
  retired[i]=!pcm_source_live(snapshot.claims[i].source);
 if(!TryAcquireSRWLockExclusive(&pcmLock))return;
 for(unsigned i=0;i<4;++i)if(retired[i])pcmCommandOwners[index].retire(snapshot.claims[i]);
 pcmCommandOwners[index].offer(src,layer,now);
 physicalCommandTracked[index].store(true,std::memory_order_release);
 ReleaseSRWLockExclusive(&pcmLock);
}
inline bool pcm_source(void* component,void* child,uint64_t entity,uint64_t token) noexcept {
 if(!grainOutputActive.load(std::memory_order_acquire)||!component||!child||!entity||!token||
    !voiceAllowed||!voiceAllowed(entity)||!independent_combined_layer(component,child)||
    live_layer(component,child)!=token||id(component,false)!=entity)return false;
 VoiceKey k{};if(!key_of(child,k)||k.handle==0xffff)return false;
 GrainPCM::Source src{reinterpret_cast<uintptr_t>(component),reinterpret_cast<uintptr_t>(child),entity,token,k.handle};
 if(!TryAcquireSRWLockExclusive(&pcmLock))return true;
 pcmSourceTable[k.handle&0x7ffu]=src;
 pcmChildTable.bind(src,GetTickCount64());
 ReleaseSRWLockExclusive(&pcmLock);
 pcm_offer_command_owner(src,0); // exact current command handle, even before the first dirty packet
 observe_physical(child,{},GetTickCount64()); // same live combined child, actual physical channel when allocated
 pcmSources++;return true;
}
extern "C" void QualyPCMCommandBridge();
extern "C" void QualyPCMCommandCall(uint32_t full,uint32_t hash,void* command,void* voice) noexcept {
 unsigned layer=0;
 __try{
  if(grainOutputActive.load(std::memory_order_acquire)&&hash==0x28f9f9ecu&&command&&voice&&full<0xffffu){
   const auto* c=static_cast<const BaseMix::Command*>(command);
   if(c->header==0x06000030u&&(c->selector==1||c->selector==3||c->selector==5)){
    layer=c->selector;pcmCommandObserved++;
   }
  }
 }__except(EXCEPTION_EXECUTE_HANDLER){layer=0;}
 if(layer){
  GrainPCM::Source src{};
  if(TryAcquireSRWLockShared(&pcmLock)){
   src=pcmChildTable.get(reinterpret_cast<uintptr_t>(voice));ReleaseSRWLockShared(&pcmLock);
  }
  if(src.valid()&&src.full==full&&pcm_source_live(src)){
   pcm_offer_command_owner(src,layer);pcmCommandClaimed++;
  }
 }
 // Forward every native command unchanged, exactly once. The native
 // sender publishes the header, hash and command to the game's queue.
 pcmCommandNative(full,hash,command);
}
inline GrainPCM::Source pcm_parent_source(void* parent) noexcept {
 unsigned h=0;uint16_t full=0xffff;
 if(!parent_handle(parent,h)||h>=2048)return {};
 // The verified 4EE79D0 wave callback is already the concrete granular consumer.
 GrainPCM::CommandSlot command{};
 GrainPCM::Source logical{};
 if(!TryAcquireSRWLockShared(&pcmLock))return {};
 command=pcmCommandOwners[h];logical=pcmSourceTable[h];ReleaseSRWLockShared(&pcmLock);
 const auto src=command.unique(h,GetTickCount64(),[](const GrainPCM::Source& candidate){return pcm_source_live(candidate);});
 if(src.valid()){
  if(command.sent_for(src))pcmCommandMatched++;else pcmHandleMatched++;
  // The parameter map is telemetry only. A missing or different map
  // can no longer veto a proven native command target.
  if(!parent_map(parent,full))pcmCommandNoMap++;
  else if(full!=src.full)pcmCommandMismatch++;
  return src;
 }
 // Compatibility with the previously verified map route only if there
 // is no competing native command owner; never use it to defeat ambiguity.
 unsigned liveClaims=0;
 for(const auto& c:command.claims)if(c.source.valid()&&pcm_source_live(c.source))++liveClaims;
 if(liveClaims||command.overflowAt){pcmCommandAmbiguous++;return {};}
 if(parent_map(parent,full)&&LiveVoicePool::matches(h,logical.full,full)&&pcm_source_live(logical)){
  pcmLogicalMatches++;return logical;
 }
 return {};
}
inline bool pcm_wave_layer(void* wave,unsigned& layer) noexcept {
 __try{
  const auto* w=static_cast<const uint8_t*>(wave);
  if(!w||w[0x1a6]!=1||!(w[0x1a7]&0x40))return false;
  layer=w[0x1a7]&0x3f;return layer==1||layer==3||layer==5;
 }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
// The actual native audio producer 4F2A520 obtains the current parent
// in RSI, chooses the group buffer via 4D9F6A0 (256 floats per slot),
// then invokes 96370 for every selected wave. 96370 renders all of its
// subvoices via 4F4F9C0, which selects compressed or direct PCM synthesis.
// No decoder object, compressed bank or physical voice slot is needed.
inline bool wave_output_scope(void* parent,void* wave,float* output,unsigned layer,
                              bool* raw=nullptr,bool* decoded=nullptr) noexcept {
 __try {
  unsigned current=0;
  if(!parent||!wave||!output||!pcm_wave_layer(wave,current)||current!=layer)return false;
  const auto* p=static_cast<const uint8_t*>(parent);
  const auto* w=static_cast<const uint8_t*>(wave);
  const auto n=*reinterpret_cast<const uint32_t*>(p+0x10c);
  const auto waves=*reinterpret_cast<const uintptr_t* const*>(p+0x110);
  if(!n||n>64||!waves)return false;
  bool found=false;for(unsigned i=0;i<n;i++)if(waves[i]==reinterpret_cast<uintptr_t>(wave)){found=true;break;}
  if(!found)return false;
  const auto slot=*reinterpret_cast<const uint16_t*>(p+0xa); // group 1
  if(slot==0xffff)return false;
  const auto manager=*reinterpret_cast<const uintptr_t*>(image+0xa923120);
  if(!manager)return false;
  const auto start=*reinterpret_cast<const uintptr_t*>(manager+0x28);
  if(!start||start+uintptr_t(slot)*0x400!=reinterpret_cast<uintptr_t>(output))return false;
  if(raw&&decoded){
   *raw=false;*decoded=false;
   const auto count=*reinterpret_cast<const uint32_t*>(w+0xc4);
   const auto subs=*reinterpret_cast<const uint8_t* const* const*>(w+0xc8);
   if(subs&&count&&count<=64)for(unsigned i=0;i<count;i++){
    const auto* sub=subs[i];if(!sub||sub[0xc8]!=1)continue;
    if(sub[0x113]==1)*decoded=true;else *raw=true;
   }
  }
  return true;
 }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
inline bool wave_output_snapshot(float* before,const float* output) noexcept {
 __try {std::memcpy(before,output,WaveOutputGain::samples*sizeof(float));return true;}
 __except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
inline WaveOutputGain::Result wave_output_add(const float* before,float* output,float db) noexcept {
 __try {return WaveOutputGain::apply(before,output,db);}
 __except(EXCEPTION_EXECUTE_HANDLER){return {};}
}
inline ExhaustClarityEQ::Key clarity_key(void* wave,void* parent,const GrainPCM::Source& src,unsigned layer,uint64_t epoch) noexcept {
 __try{
  const auto* w=static_cast<const uint8_t*>(wave);
  if(!wave||!parent||!src.valid())return {};
  const auto asset=*reinterpret_cast<const uint32_t*>(w+0x19c);
  if(asset==0xffffffffu)return {};
  return {reinterpret_cast<uintptr_t>(parent),reinterpret_cast<uintptr_t>(wave),
   src.entity,src.token,epoch,asset,*reinterpret_cast<const uint16_t*>(w+0x78),src.full,uint8_t(layer)};
 }__except(EXCEPTION_EXECUTE_HANDLER){return {};}
}
inline ExhaustClarityEQ::Result clarity_apply(const ExhaustClarityEQ::Key& key,uint64_t now,const float* before,float* output) noexcept {
 alignas(32) float local[ExhaustClarityEQ::frames];
 __try{std::memcpy(local,output,sizeof local);}
 __except(EXCEPTION_EXECUTE_HANDLER){return {};}
 const auto r=clarityEQ.process(key,now,before,local);
 if(!r.valid)return r;
 __try{std::memcpy(output,local,sizeof local);}
 __except(EXCEPTION_EXECUTE_HANDLER){return {};}
 return r;
}
extern "C" void QualyWaveOutputBridge();
extern "C" void QualyWaveOutputCall(void* wave,float* output,void* parent) noexcept {
 unsigned layer=0;
 if(!grainOutputActive.load(std::memory_order_acquire)||!pcm_wave_layer(wave,layer)){
  waveOutputNative(wave,output);return;
 }
 waveOutputCalls++;
 // Resolve the REAL render parent directly. This is not the decoder
 // parent cached from the earlier control update, or the last vehicle.
 auto src=pcm_parent_source(parent);
 bool physicalFallback=false;
 if(!src.valid()){
  src=physical_wave_owner(parent);
  if(src.valid()){physicalWaveRecovered++;physicalFallback=true;}
 }
 if(!src.valid()){waveOutputNoOwner++;waveOutputNative(wave,output);return;}
 waveOutputMatched++;
 bool raw=false,decoded=false;
 const bool enabled=boostEnabled.load(std::memory_order_acquire);
 const auto epoch=directEpoch.load(std::memory_order_acquire);
 alignas(32) float before[WaveOutputGain::samples];
 if(!enabled||!wave_output_scope(parent,wave,output,layer,&raw,&decoded)||
    !wave_output_snapshot(before,output)){
  if(enabled)waveOutputRejected++;
  waveOutputNative(wave,output);return;
 }
 const auto eqKey=clarity_key(wave,parent,src,layer,epoch);
 // Native engine, RPM, pitch, crossfade, and both compressed and raw
 // synthesis run exactly once to the ORIGINAL group-local buffer.
 waveOutputNative(wave,output);
 if(epoch!=directEpoch.load(std::memory_order_acquire)||!boostEnabled.load(std::memory_order_acquire)||
    !pcm_source_live(src)||(physicalFallback&&!physical_wave_owner(parent).same(src))||!wave_output_scope(parent,wave,output,layer)){
  waveOutputRejected++;return;
 }
 const auto now=GetTickCount64();
 const auto result=wave_output_add(before,output,emitter_gain(src.entity,now));
 if(!result.valid){waveOutputRejected++;return;}
 if(result.contributionPeak<=1e-9f)return;
 // Same ClarityEQ curve, after the sole gain route. The unchanged before
 // snapshot excludes earlier waves from both gain and EQ.
 if(eqKey.valid()&&eqKey.same(clarity_key(wave,parent,src,layer,epoch))){
  const auto eq=clarity_apply(eqKey,now,before,output);
  if(eq.valid){clarityBlocks++;if(eq.limited)clarityLimited++;}
  else claritySkipped++;
 }else claritySkipped++;

 if(raw)waveOutputRaw++;
 if(decoded)waveOutputDecoded++;
 if(result.limited)waveOutputLimited++;
 const auto db=20.f*std::log10(result.gain);
 if(result.gain>1.f){waveOutputBlocks++;waveOutputSamples+=WaveOutputGain::samples;lastEntity=src.entity;seen(src.entity);}
 if(TryAcquireSRWLockExclusive(&pcmLock)){
  ExhaustEmitters::Record stat{src.child,src.component,src.token,src.entity,now,static_cast<ExhaustEmitters::Route>(layer)};
  pcmStats.note(stat,now,0.f,db,float((raw?1:0)|(decoded?2:0)),result.contributionPeak);
  ReleaseSRWLockExclusive(&pcmLock);
 }
}
inline bool install_grain_output(uintptr_t base){
 constexpr uint8_t senderVoice[]={0x0f,0xb7,0x8b,0x00,0x02,0,0};
 constexpr uint8_t senderCall[]={0xe8,0x75,0x04,0,0};
 constexpr uint8_t senderThunk[]={0xe9,0x0b,0,0,0};
 constexpr uint8_t senderEncode[]={0xb8,0xf8,0x07,0xc0,0xff,0x41,0x23,0x00,0x81,0xe1,0xff,0x07,0,0};
 constexpr uint8_t consumerDecode[]={0xc1,0xe8,0x0b,0x89,0xc7,0x81,0xe7,0xff,0x07,0,0};
 constexpr uint8_t consumerResolve[]={0x89,0xf9,0xe8,0x14,0xbb,0xeb,0xff};
 constexpr uint8_t renderParent[]={0x0f,0xb7,0x51,0x08,0x48,0x89,0xce};
 constexpr uint8_t group0[]={0x0f,0xb6,0x87,0xa6,0x01,0,0,0x0f,0xb7,0x54,0x46,0x08};
 constexpr uint8_t group1[]={0x0f,0xb7,0x54,0x56,0x08,0x48,0x8b,0x49,0x28};
 constexpr uint8_t renderArgs[]={0x48,0x89,0xf9,0x48,0x89,0xc2};
 constexpr uint8_t renderCall0[]={0xe8,0xdb,0xbc,0x16,0xfb};
 constexpr uint8_t renderCall1[]={0xe8,0x66,0xbc,0x16,0xfb};
 constexpr uint8_t groupIndex[]={0xc1,0xe2,0x08,0x48,0x8d,0x04,0x91};
 constexpr uint8_t waveEntry[]={0x41,0x56,0x56,0x57,0x55,0x53,0x48,0x83,0xec,0x60};
 constexpr uint8_t subCall0[]={0xe8,0xc9,0x95,0xeb,0x04};
 constexpr uint8_t subCall1[]={0xe8,0xf4,0x94,0xeb,0x04};
 constexpr uint8_t branch[]={0x80,0xb9,0x13,0x01,0,0,0x01};
 constexpr uint8_t decodedCall[]={0xe8,0x72,0x4f,0x5d,0xfb};
 constexpr uint8_t rawCall[]={0xe8,0x75,0xbf,0x45,0xff};
 if(!renderVolumeActive.load()||
    !verify(base,0x507b6af,senderVoice,sizeof(senderVoice))||
    !verify(base,0x507bb30,senderThunk,sizeof(senderThunk))||
    !verify(base,0x507bb40,senderEncode,sizeof(senderEncode))||
    !verify(base,0x4eedabe,consumerDecode,sizeof(consumerDecode))||
    !verify(base,0x4eedaf5,consumerResolve,sizeof(consumerResolve))||
    !verify(base,0x4f2a535,renderParent,sizeof(renderParent))||
    !verify(base,0x4f2a666,group0,sizeof(group0))||
    !verify(base,0x4f2a6dc,group1,sizeof(group1))||
    !verify(base,0x4f2a68a,renderArgs,sizeof(renderArgs))||
    !verify(base,0x4f2a6ff,renderArgs,sizeof(renderArgs))||
    !verify(base,0x4d9f6a8,groupIndex,sizeof(groupIndex))||
    !verify(base,0x96370,waveEntry,sizeof(waveEntry))||
    !verify(base,0x963f2,subCall0,sizeof(subCall0))||
    !verify(base,0x964c7,subCall1,sizeof(subCall1))||
    !verify(base,0x4f4fa65,branch,sizeof(branch))||
    !verify(base,0x4f4fa89,decodedCall,sizeof(decodedCall))||
    !verify(base,0x4f4fad6,rawCall,sizeof(rawCall)))return false;
 pcmCommandNative=reinterpret_cast<PCMCommandFn>(base+0x507bb30);
 waveOutputNative=reinterpret_cast<WaveOutputFn>(base+0x96370);
 const bool ok=pcmHooks[0].prepare_call(base+0x507b6b6,reinterpret_cast<uintptr_t>(&QualyPCMCommandBridge),base+0x507bb30,senderCall)&&
               pcmHooks[1].prepare_call(base+0x4f2a690,reinterpret_cast<uintptr_t>(&QualyWaveOutputBridge),base+0x96370,renderCall0)&&
               pcmHooks[2].prepare_call(base+0x4f2a705,reinterpret_cast<uintptr_t>(&QualyWaveOutputBridge),base+0x96370,renderCall1);
 if(!ok||!commit_hooks(pcmHooks,3)){for(auto& h:pcmHooks)h.discard();return false;}
 grainOutputActive.store(true,std::memory_order_release);return true;
}
// Restore RC31's private decoder readback using the CURRENT command and
// physical generation proofs. The old RC31 map and slot association are not used.
using QualityWaveFn=void(*)(void*);
using QualityReadFn=uint32_t(*)(void*,int16_t*,uint32_t);
using QualityReleaseFn=void(*)(void*);
inline QualityWaveFn qualityWaveNative=nullptr;
inline QualityReadFn qualityReadNative=nullptr;
inline QualityReleaseFn qualityReleaseNative=nullptr;
inline Hook qualityHooks[6]{};
inline SRWLOCK qualityLock=SRWLOCK_INIT;
inline GrainPCM::Table<> qualityDecoders{};
inline ExhaustEmitters::Stats<> qualityStats{};
inline GrainPCM::Source quality_parent_source(void* parent) noexcept {
 auto src=pcm_parent_source(parent);
 if(!src.valid())src=physical_wave_owner(parent);
 return pcm_source_live(src)?src:GrainPCM::Source{};
}
inline void quality_bind_wave(void* parent,void* wave,const GrainPCM::Source& src,unsigned layer) noexcept {
 __try{
  const auto* w=static_cast<const uint8_t*>(wave);
  const auto n=*reinterpret_cast<const uint32_t*>(w+0xc4);
  const auto subs=*reinterpret_cast<const uint8_t* const* const*>(w+0xc8);
  if(!subs||!n||n>16)return;
  const auto now=GetTickCount64();
  for(unsigned i=0;i<n;++i){
   const auto* sub=subs[i];if(!sub||sub[0xc8]!=1||sub[0xc7]!=1)continue;
   const unsigned count=sub[0xc2];if(!count||count>3)continue;
   for(unsigned j=0;j<count;++j){
    const auto* obj=*reinterpret_cast<const uint8_t* const*>(sub+j*0x30);
    if(!obj||*reinterpret_cast<const uintptr_t*>(obj)!=image+0x65f4fc0)continue;
    GrainPCM::Record r{reinterpret_cast<uintptr_t>(obj+0x10),reinterpret_cast<uintptr_t>(parent),
     reinterpret_cast<uintptr_t>(wave),reinterpret_cast<uintptr_t>(sub),src,now,j,layer};
    if(TryAcquireSRWLockExclusive(&qualityLock)){qualityDecoders.bind(r);ReleaseSRWLockExclusive(&qualityLock);qualityBound++;}
   }
  }
 }__except(EXCEPTION_EXECUTE_HANDLER){}
}
inline bool quality_decoder_live(const GrainPCM::Record& r) noexcept {
 if(!r.valid())return false;
 const auto src=quality_parent_source(reinterpret_cast<void*>(r.parent));
 if(!src.same(r.source)||src.full!=r.source.full||!pcm_source_live(src))return false;
 __try {
  const auto* p=reinterpret_cast<const uint8_t*>(r.parent);
  const auto n=*reinterpret_cast<const uint32_t*>(p+0x10c);
  const auto waves=*reinterpret_cast<const uintptr_t* const*>(p+0x110);
  if(!waves||!n||n>64)return false;
  bool found=false;
  for(unsigned i=0;i<n;++i)if(waves[i]==r.wave){found=true;break;}
  if(!found)return false;
  unsigned layer=0;if(!pcm_wave_layer(reinterpret_cast<void*>(r.wave),layer)||layer!=r.layer)return false;
  const auto* w=reinterpret_cast<const uint8_t*>(r.wave);
  const auto m=*reinterpret_cast<const uint32_t*>(w+0xc4);
  const auto subs=*reinterpret_cast<const uintptr_t* const*>(w+0xc8);
  if(!subs||!m||m>16)return false;
  found=false;for(unsigned i=0;i<m;++i)if(subs[i]==r.subvoice){found=true;break;}
  if(!found)return false;
  const auto* sub=reinterpret_cast<const uint8_t*>(r.subvoice);
  if(sub[0xc8]!=1||sub[0xc7]!=1||r.slot>=sub[0xc2]||sub[0xc2]>3)return false;
  const auto obj=*reinterpret_cast<const uintptr_t*>(sub+r.slot*0x30);
  return obj&&obj+0x10==r.ring&&*reinterpret_cast<const uintptr_t*>(obj)==image+0x65f4fc0;
 }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
extern "C" void QualyQualityWaveBridge();
extern "C" void QualyQualityWaveCall(void* wave,void* parent) noexcept {
 unsigned layer=0;
 if(qualityPCMActive.load(std::memory_order_acquire)&&pcm_wave_layer(wave,layer)){
  qualityWaveUpdates++;
  const auto src=quality_parent_source(parent);
  if(src.valid()){
   quality_bind_wave(parent,wave,src,layer);
   qualityWaveNative(wave);
   if(pcm_wave_layer(wave,layer)){
    const auto current=quality_parent_source(parent);
    if(current.same(src)&&current.full==src.full)quality_bind_wave(parent,wave,current,layer);
   }
   return;
  }
 }
 qualityWaveNative(wave);
}
inline uint32_t quality_read(void* ring,int16_t* output,uint32_t bytes) noexcept {
 const uint32_t done=qualityReadNative(ring,output,bytes);
 if(!qualityPCMActive.load(std::memory_order_acquire)||!boostEnabled.load(std::memory_order_acquire)||
    !output||!done||done>bytes||done%2||done>16384)return done;
 qualityReads++;
 if(!TryAcquireSRWLockShared(&qualityLock))return done;
 const auto r=qualityDecoders.get(reinterpret_cast<uintptr_t>(ring));ReleaseSRWLockShared(&qualityLock);
 if(!r.valid())return done;
 if(!quality_decoder_live(r)){qualityRejected++;return done;}
 const auto epoch=directEpoch.load(std::memory_order_acquire);
 const auto now=GetTickCount64();const float db=emitter_gain(r.source.entity,now);
 if(epoch!=directEpoch.load(std::memory_order_acquire)||!boostEnabled.load(std::memory_order_acquire)||!pcm_source_live(r.source))return done;
 qualityMatched++;
 const float gain=QualityPCM::apply(output,done/2,std::min(db,float(qualityPCMCAP.load(std::memory_order_acquire))));
 if(gain<=1.f)return done;
 qualitySamples+=done/2;
 const float effective=20.f*std::log10(gain);
 if(effective<db-.05f)qualityLimited++;
 if(TryAcquireSRWLockExclusive(&qualityLock)){
  ExhaustEmitters::Record stat{r.source.child,r.source.component,r.source.token,r.source.entity,now,static_cast<ExhaustEmitters::Route>(r.layer)};
  qualityStats.note(stat,now,0.f,effective);ReleaseSRWLockExclusive(&qualityLock);
 }
 return done;
}
inline void quality_release(void* obj) noexcept {
 // These are all four direct callers of the native release enqueue.
 if(obj){AcquireSRWLockExclusive(&qualityLock);qualityDecoders.erase(reinterpret_cast<uintptr_t>(obj)+0x10);ReleaseSRWLockExclusive(&qualityLock);qualityReleased++;}
 qualityReleaseNative(obj);
}
inline bool install_quality_pcm(uintptr_t base){
 constexpr uint8_t waveContext[]={0x4a,0x8b,0x0c,0x3f,0xf6,0x81,0xa7,0x01,0,0,0x40,0x74,0x05};
 constexpr uint8_t waveCall[]={0xe8,0xde,0x05,0,0};
 constexpr uint8_t copyContext[]={0x48,0x83,0xec,0x28,0x48,0x83,0xc1,0x10,0x45,0x01,0xc0};
 constexpr uint8_t copyCall[]={0xe8,0x30,0x8b,0x81,0xff};
 constexpr uint8_t ctor[]={0x48,0x8d,0x05,0xf2,0xb8,0x70,0x01,0x4c,0x89,0xf9,0x48,0x89,0x06};
 constexpr uint8_t copyEntry[]={0x41,0x56,0x56,0x57,0x53,0x48,0x83,0xec,0x58};
 constexpr uint8_t waveSubvoices[]={0x48,0x8b,0x8e,0xc8,0,0,0,0x48,0x8b,0x0c,0xd9};
 constexpr uint8_t decoderCreate[]={0xe8,0x5a,0x10,0xe7,0x04,0x48,0x89,0x06};
 constexpr uint8_t decoderSlots[]={0x0f,0xb6,0x81,0xc2,0,0,0};
 constexpr uint8_t releaseEntry[]={0x0f,0xb7,0x15,0x89,0xfa,0xbf,0x04};
 constexpr CallSite releases[]={{0x59b9b,{0xe8,0x20,0xf3,0xe8,0x04}},{0x77fa0,{0xe8,0x1b,0x0f,0xe7,0x04}},
  {0x4da9761,{0xe8,0x5a,0xf7,0x13,0}},{0x50267cb,{0xe8,0xf0,0x26,0xec,0xff}}};
 uintptr_t readSlot=0;
 if(!hqLifetimeActive.load()||!grainOutputActive.load()||!renderVolumeActive.load()||!verify(base,0x4ee7a60,waveContext,sizeof(waveContext))||
    !verify(base,0x55945d0,copyContext,sizeof(copyContext))||!verify(base,0x4ee96c7,ctor,sizeof(ctor))||
    !verify(base,0x4dad110,copyEntry,sizeof(copyEntry))||
    !verify(base,0x4ee80b7,waveSubvoices,sizeof(waveSubvoices))||!verify(base,0x78591,decoderCreate,sizeof(decoderCreate))||
    !verify(base,0x4ee86c3,decoderSlots,sizeof(decoderSlots))||!verify(base,0x4ee8ec0,releaseEntry,sizeof(releaseEntry))||!readmem(base+0x65f5008,&readSlot,sizeof(readSlot))||readSlot!=base+0x55945d0)return false;
 qualityWaveNative=reinterpret_cast<QualityWaveFn>(base+0x4ee8050);qualityReadNative=reinterpret_cast<QualityReadFn>(base+0x4dad110);
 qualityReleaseNative=reinterpret_cast<QualityReleaseFn>(base+0x4ee8ec0);
 bool ok=qualityHooks[0].prepare_call(base+0x4ee7a6d,reinterpret_cast<uintptr_t>(&QualyQualityWaveBridge),base+0x4ee8050,waveCall)&&
         qualityHooks[1].prepare_call(base+0x55945db,reinterpret_cast<uintptr_t>(&quality_read),base+0x4dad110,copyCall);
 for(unsigned i=0;i<4&&ok;++i)ok=qualityHooks[i+2].prepare_call(base+releases[i].rva,reinterpret_cast<uintptr_t>(&quality_release),base+0x4ee8ec0,releases[i].bytes);
 if(!ok||!commit_hooks(qualityHooks,6)){for(auto& h:qualityHooks)h.discard();return false;}
 qualityPCMActive.store(true,std::memory_order_release);return true;
}
inline bool primary_component_route(void* component) noexcept {
 if(!emitterActive.load(std::memory_order_relaxed)||!component)return false;
 if(direct_state(component)==VoiceRebind::Direct::active)return true;
 const EmitterSlot other[]={emitter_slot(component,0x1e0),emitter_slot(component,0x1d8),
  emitter_slot(component,0x500),emitter_slot(component,0x510),
  emitter_slot(component,0x520),emitter_slot(component,0x528)};
 const EmitterSlot alt[]={emitter_slot(component,0x508),emitter_slot(component,0x518)};
 for(unsigned i=0;i<2;++i)if(alt[i].voice&&emitter_distinct(alt[i].voice,other,6)&&
  !emitter_ancestor(alt[1-i].voice,alt[i].voice))return true;
 return false;
}
inline bool emitter_live(const ExhaustEmitters::Record& r,void* voice) noexcept {
 __try{
  return r.voice==reinterpret_cast<uintptr_t>(voice)&&soundResolve(&r.token)==voice&&
   (static_cast<const uint8_t*>(voice)[0xfe]&3)==2;
 }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
inline void component_update(void* component) noexcept {
 componentUpdate(component);
 if(!emitterActive.load(std::memory_order_relaxed))return;
 emitterUpdates++;
 const auto entity=id(component,false);
 if(!entity)return;
 const EmitterSlot other[]={emitter_slot(component,0x1e0),emitter_slot(component,0x1d8),
  emitter_slot(component,0x500),emitter_slot(component,0x510),
  emitter_slot(component,0x520),emitter_slot(component,0x528)};
 const EmitterSlot alt[]={emitter_slot(component,0x508),emitter_slot(component,0x518)};
 // This per-component update also runs after a native child is recreated.
 // Do not require the direct exhaust root or a player's seat to exist.
 if(grainOutputActive.load(std::memory_order_acquire)&&(other[4].voice||other[5].voice)){
  if(observeVoice)observeVoice(entity);
  for(unsigned i=4;i<6;++i)if(other[i].voice)pcm_source(component,other[i].voice,entity,other[i].token);
 }
 if(!other[0].voice&&!alt[0].voice&&!alt[1].voice)return;
 if(observeVoice)observeVoice(entity);
 if(!voiceAllowed||!voiceAllowed(entity)||id(component,false)!=entity)return;
 emitterAuthorized++;
 const auto now=GetTickCount64();
 ExhaustEmitters::Record records[3]{};
 unsigned n=0;
 if(other[0].voice)records[n++]={reinterpret_cast<uintptr_t>(other[0].voice),reinterpret_cast<uintptr_t>(component),other[0].token,entity,now,ExhaustEmitters::Route::direct};
 for(unsigned i=0;i<2;++i){
  auto* v=alt[i].voice;
  if(!v)continue;
  // Never boost overlapping crossfade roots twice in the same ancestry.
  if(!emitter_distinct(v,other,6)||emitter_ancestor(alt[1-i].voice,v)){emitterRejected++;continue;}
  records[n++]={reinterpret_cast<uintptr_t>(v),reinterpret_cast<uintptr_t>(component),alt[i].token,entity,now,
      i?ExhaustEmitters::Route::graph1:ExhaustEmitters::Route::graph0};
  emitterRoots++;
 }
 if(TryAcquireSRWLockExclusive(&emitterLock)){
  for(unsigned i=0;i<n;++i)emitterTable.observe(records[i]);
  ReleaseSRWLockExclusive(&emitterLock);
 }
 for(unsigned i=0;i<n;++i)observe_physical(reinterpret_cast<void*>(records[i].voice),records[i],now);
}
inline float emitter_gain(uint64_t entity,uint64_t now) noexcept {
 float ratio=1.f;bool fresh=false;
 if(TryAcquireSRWLockShared(&rebindLock)){
  fresh=rebindGains.get(entity,now,ratio);
  ReleaseSRWLockShared(&rebindLock);
 }
 // No primary scalar update? Use the approved baseline immediately.
 if(!fresh)ratio=LiveWave::gain(1.f,LiveWave::output_db(profileDb));
 return DirectWrite::delta(1.f,ratio);
}
// Follow the same pool links used by 5046BE0. Validate the slot before
// reading a parent; ownership is always checked by the full live root token.
inline void* render_volume_parent(void* voice) noexcept {
 __try {
  const auto* v=static_cast<const uint8_t*>(voice);
  const unsigned index=*reinterpret_cast<const uint16_t*>(v+0xe0),bank=v[0x7e];
  if(index>=2048||bank>=15)return nullptr;
  const auto pool=*reinterpret_cast<const uintptr_t*>(image+0xab73aa0);
  const auto stride=*reinterpret_cast<const uint32_t*>(image+0xab73a88);
  if(!pool||stride<0x240||stride>0x10000)return nullptr;
  const auto start=*reinterpret_cast<const uintptr_t*>(pool+uintptr_t(bank)*0x8ad0+0x8ab8);
  unsigned slot=0;
  if(!LiveVoicePool::handle_from_parent(start,2048,stride,reinterpret_cast<uintptr_t>(voice),slot))return nullptr;
  auto* parent=reinterpret_cast<uint8_t*>(start+uintptr_t(index)*stride);
  if(parent==v||parent[0x7e]!=bank||(parent[0xfe]&3)!=2)return nullptr;
  return parent;
 }__except(EXCEPTION_EXECUTE_HANDLER){return nullptr;}
}
inline bool render_relative(void* voice) noexcept {
 __try{return (static_cast<const uint8_t*>(voice)[0x23e]&2)!=0;}
 __except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
inline ExhaustEmitters::Record render_volume_owner(void* voice,uint64_t now) noexcept {
 ExhaustEmitters::Record result{};
 if(!TryAcquireSRWLockShared(&emitterLock))return result;
 for(unsigned depth=0;voice&&depth<16;++depth){
  const auto found=emitterTable.get(reinterpret_cast<uintptr_t>(voice),now);
  if(found.entity){
   // Do not walk past a registered (but no longer live) owner.
   if(emitter_live(found,voice))result=found;
   break;
  }
  voice=render_volume_parent(voice);
 }
 ReleaseSRWLockShared(&emitterLock);
 return result;
}
// The common native scheduler calls 4E37E50 for *each* occupied physical
// slot in both immediate and deferred paths (43A72ED/43A7363).  It invokes
// the first vtable entry of that native producer, then publishes state.
// No private decoder ABI, command-slot coincidence or player-seat cache.
inline void* physical_parent(unsigned slot) noexcept {
 if(slot>=2048)return nullptr;
 __try{
  using Lookup=void*(*)(uint16_t);
  return reinterpret_cast<Lookup>(image+0x4da95c0)(uint16_t(slot));
 }__except(EXCEPTION_EXECUTE_HANDLER){return nullptr;}
}
inline unsigned physical_type(void* parent) noexcept {
 __try {
  if(!parent)return 255;
  const auto* p=static_cast<const uint8_t*>(parent);
  const auto v=*reinterpret_cast<const uintptr_t*>(p);
  if(p[0x36]==0&&v==image+0x65f4e20)return 0; // normal, 34EB0
  if(p[0x36]==1&&v==image+0x65f4ad0)return 1; // granular, 4F2A520
  if(p[0x36]==5&&v==image+0x65f49e0)return 5; // resampling producer, 54CEB60
  return 255;
 }__except(EXCEPTION_EXECUTE_HANDLER){return 255;}
}
// Native granular start (4EF252C -> 7BC50) is a one-shot operation.
// It can leave definitions uninitialized when their subvoice allocation
// is unavailable. A subsequent positive dynamic packet does not retry
// that operation. Retry only an existing, live, requested exhaust wave
// on the same native command consumer thread; do not force a decoder,
// overwrite an audio field, increase a pool, or synthesize any signal.
using WaveInitFn=void(*)(void*);
inline WaveInitFn waveInitNative=nullptr,waveEnableNative=nullptr;
inline GrainDispatchFn waveRecoveryNative=nullptr;
inline Hook waveRecoveryHook{};
inline std::atomic<bool> waveRecoveryActive{false};
inline std::atomic<uint64_t> waveRecoveryAttempts{0},waveRecoveryCreated{0},waveRecoveryEnabled{0},waveRecoveryMissingAsset{0},waveRecoveryNoPool{0},waveRecoveryRefused{0};
inline std::atomic<uint64_t> waveRecoveryPackets{0},waveRecoveryTracked{0},waveRecoveryOwned{0},
 waveRecoveryTargets{0},waveRecoveryDue{0},waveRecoveryPhaseBlocked{0},waveRecoveryStartBlocked{0},
 waveRecoveryRefBlocked{0},waveRecoveryBufferBlocked{0},waveRecoveryListBlocked{0},
 waveRecoveryGroupBlocked{0},waveRecoveryCandidates{0},waveRecoverySubBlocked{0};
inline thread_local std::array<WaveRecovery::Stamp,2048> waveRecoveryStamps{};
inline bool lifecycle_packet(const void* input,BaseMix::Command& c,unsigned& layer) noexcept {
 __try{
  if(!input)return false;
  std::memcpy(&c,input,sizeof(c));
  layer=c.selector&0xfu;
  return c.hash==0x28f9f9ecu&&(c.header&0xffc007ffu)==0x06000032u&&
   (layer==1||layer==3||layer==5)&&(c.selector&0x80u)==0&&
   (c.selector>>4)<=2&&std::isfinite(c.value)&&c.value>0.f;
 }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
inline void retry_exhaust_wave(void* parent,unsigned layer) noexcept {
 __try{
  const auto* p=static_cast<const uint8_t*>(parent);
  // 6D8DEC drains commands; 6D8EFD schedules producers afterwards.
  // 4EE7C82 returns the previous completed producer to state 0.
  // State 1/2 belongs to render/update, not the command-phase allocator.
  if(!WaveRecovery::command_phase(*reinterpret_cast<const uint32_t*>(p+0x1e8))){++waveRecoveryPhaseBlocked;return;}
  if(p[0x1fc]!=1){++waveRecoveryStartBlocked;return;}
  if(*reinterpret_cast<const uint16_t*>(p+0x26)==0){++waveRecoveryRefBlocked;return;}
  if(*reinterpret_cast<const uint16_t*>(p+0xa)==0xffff){++waveRecoveryBufferBlocked;return;}
  const auto n=*reinterpret_cast<const uint32_t*>(p+0x10c);
  const auto list=*reinterpret_cast<uint8_t* const* const*>(p+0x110);
  if(!list||!n||n>64){++waveRecoveryListBlocked;return;}
  bool groupRequested=false;
  // Native group start/stop sets/clears bit 7 on every member of a group.
  // Require a still-requested sibling as proof; never restart a stopped
  // group or increment the parent's group reference count.
  for(unsigned i=0;i<n;++i){
   auto* w=list[i];if(!w){++waveRecoveryListBlocked;return;}
   if(w[0x1a6]!=1)continue;
   const auto l=w[0x1a7]&0x3f;
   if(l!=1&&l!=3&&l!=5){++waveRecoveryGroupBlocked;return;}
   groupRequested|=(w[0x1a7]&0x80)!=0;
  }
  if(!groupRequested){++waveRecoveryGroupBlocked;return;}
  for(unsigned i=0;i<n;++i){
   auto* w=list[i];
   if(!WaveRecovery::candidate(w[0x1a6],w[0x1a7],layer))continue; // existing sound is never touched
   ++waveRecoveryCandidates;
   if(*reinterpret_cast<const uint32_t*>(w+0x19c)==0xffffffffu||
      !*reinterpret_cast<const uintptr_t*>(w+0x30)){
    ++waveRecoveryMissingAsset;continue;
   }
   if(*reinterpret_cast<const uint32_t*>(w+0xc4)!=0||
      *reinterpret_cast<const uintptr_t*>(w+0xc8)!=0){++waveRecoverySubBlocked;continue;}
   const auto pool=*reinterpret_cast<const uintptr_t*>(image+0x9aea528);
   if(!pool||!*reinterpret_cast<const uintptr_t*>(pool+0x20)){
    ++waveRecoveryNoPool;continue;
   }
   ++waveRecoveryAttempts;
   waveInitNative(w);
   if(!(w[0x1a7]&0x40))continue;
   ++waveRecoveryCreated;
   // Idempotent native per-wave group request (not parent start).
   if(!(w[0x1a7]&0x80)){waveEnableNative(w);++waveRecoveryEnabled;}
  }
 }__except(EXCEPTION_EXECUTE_HANDLER){++waveRecoveryRefused;}
}
inline void wave_recovery_receive(void* parent,const void* input) noexcept {
 BaseMix::Command c{};unsigned layer=0;
 if(waveRecoveryActive.load(std::memory_order_acquire)&&boostEnabled.load(std::memory_order_acquire)&&
    lifecycle_packet(input,c,layer)){
  ++waveRecoveryPackets;
  const unsigned channel=(c.header>>11)&0x7ffu;
  unsigned actual=0;
  if(physical_type(parent)==1&&parent_handle(parent,actual)&&actual==channel&&
     physicalCommandTracked[channel].load(std::memory_order_acquire)){
   ++waveRecoveryTracked;
   const auto src=pcm_parent_source(parent);
   if(src.valid()&&(src.full&0x7ffu)==channel&&pcm_source_live(src)){
    ++waveRecoveryOwned;
    if(grain_targets(parent,layer)){
     ++waveRecoveryTargets;
     auto& stamp=waveRecoveryStamps[channel];
     if(stamp.due(src.entity,src.token,reinterpret_cast<uintptr_t>(parent),layer,GetTickCount64())){
      ++waveRecoveryDue;retry_exhaust_wave(parent,layer);
     }
    }
   }
  }
 }
 // Preserve every original packet, including all gain/pitch controls.
 waveRecoveryNative(parent,input);
}
inline bool install_wave_recovery(uintptr_t base){
 if(!grainOutputActive.load())return false;
 constexpr uint8_t tail[]={0xe9,0x7c,0x24,0,0};
 constexpr uint8_t args[]={0x48,0x89,0xc1,0x48,0x89,0xf2};
 constexpr uint8_t initCall[]={0xe8,0x1f,0x97,0x18,0xfb};
 constexpr uint8_t initEntry[]={0x41,0x56,0x56,0x57,0x53,0x48,0x83,0xec,0x28};
 constexpr uint8_t initFlag[]={0x80,0x8e,0xa7,0x01,0,0,0x40};
 constexpr uint8_t enableEntry[]={0x8a,0x81,0xa7,0x01,0,0,0x84,0xc0};
 constexpr uint8_t poolRead[]={0x48,0x8b,0x0d,0x8c,0xd7,0xa6,0x09};
 constexpr uint8_t stateWrite[]={0xc6,0x86,0xfc,0x01,0,0,0x01};
 constexpr uint8_t initGuard[]={0x83,0xb9,0x9c,0x01,0,0,0xff};
 constexpr uint8_t drainCall[]={0xe8,0x4f,0xdd,0xcc,0x03};
 constexpr uint8_t renderScheduleCall[]={0xe8,0x9e,0xe2,0xcc,0x03};
 constexpr uint8_t resetState[]={0xc7,0x86,0xe8,0x01,0,0,0,0,0,0};
 if(!verify(base,0x6d8dec,drainCall,sizeof(drainCall))||!verify(base,0x6d8efd,renderScheduleCall,sizeof(renderScheduleCall))||
    !verify(base,0x4ee7c82,resetState,sizeof(resetState))||!verify(base,0x4eedb82,args,sizeof(args))||!verify(base,0x4ef252c,initCall,sizeof(initCall))||
    !verify(base,0x7bc50,initEntry,sizeof(initEntry))||!verify(base,0x7bc59,initGuard,sizeof(initGuard))||
    !verify(base,0x7bdd7,initFlag,sizeof(initFlag))||!verify(base,0x878ae0,enableEntry,sizeof(enableEntry))||
    !verify(base,0x7cd95,poolRead,sizeof(poolRead))||!verify(base,0x4ef253a,stateWrite,sizeof(stateWrite)))return false;
 waveInitNative=reinterpret_cast<WaveInitFn>(base+0x7bc50);
 waveEnableNative=reinterpret_cast<WaveInitFn>(base+0x878ae0);
 waveRecoveryNative=reinterpret_cast<GrainDispatchFn>(base+0x4ef0010);
 if(!waveRecoveryHook.prepare_call(base+0x4eedb8f,reinterpret_cast<uintptr_t>(&wave_recovery_receive),base+0x4ef0010,tail)||
    !commit_hooks(&waveRecoveryHook,1)){waveRecoveryHook.discard();return false;}
 waveRecoveryActive.store(true,std::memory_order_release);return true;
}
// Read both generation arrays used by 4DA31B0. Never infer a generation
// from a naked pointer or physical slot. A reused logical allocation
// or a change in either native generation invalidates the claim.
inline uint64_t physical_leaf_generation(void* voice) noexcept {
 __try {
  if(!voice)return 0;
  const auto* v=static_cast<const uint8_t*>(voice);
  const auto bank=v[0x7e];
  if(bank>=15||(v[0xfe]&3)!=2)return 0;
  const auto pool=*reinterpret_cast<const uintptr_t*>(image+0xab73aa0);
  const auto stride=*reinterpret_cast<const uint32_t*>(image+0xab73a88);
  if(!pool||stride<0x240||stride>0x10000)return 0;
  const auto b=pool+uintptr_t(bank)*0x8ad0;
  const auto start=*reinterpret_cast<const uintptr_t*>(b+0x8ab8);
  unsigned index=0;
  if(!LiveVoicePool::handle_from_parent(start,2048,stride,reinterpret_cast<uintptr_t>(voice),index)||index==2047)return 0;
  const auto a=*reinterpret_cast<const uint32_t*>(b+0x6208+index*4);
  const auto z=*reinterpret_cast<const uint32_t*>(b+0x7608+index*4);
  if(!a&&!z)return 0;
  const uint64_t tokenA=uint64_t(a)|(uint64_t(index)<<32)|(uint64_t(bank)<<48);
  const uint64_t tokenZ=uint64_t(z)|(uint64_t(index)<<32)|(uint64_t(bank|0x10)<<48);
  if((!a||soundResolve(&tokenA)!=voice)&&(!z||soundResolve(&tokenZ)!=voice))return 0;
  return uint64_t(a)|(uint64_t(z)<<32);
 }__except(EXCEPTION_EXECUTE_HANDLER){return 0;}
}
inline uint16_t physical_channel(void* voice) noexcept {
 __try {return voice?*reinterpret_cast<const uint16_t*>(static_cast<const uint8_t*>(voice)+0x21c):0xffff;}
 __except(EXCEPTION_EXECUTE_HANDLER){return 0xffff;}
}
inline bool physical_claim_live(const PhysicalOutput::Claim& c) noexcept {
 if(!c.present())return false;
 auto* leaf=reinterpret_cast<void*>(c.leaf);
 return physical_leaf_generation(leaf)==c.generation&&physical_channel(leaf)==c.slot&&
        physical_parent(c.slot)==reinterpret_cast<void*>(c.parent)&&physical_type(reinterpret_cast<void*>(c.parent))==c.type;
}
inline bool physical_source_live(const PhysicalOutput::Claim& c) noexcept {
 if(!physical_claim_live(c)||!c.source.valid())return false;
 const auto& src=c.source;
 auto* leaf=reinterpret_cast<void*>(c.leaf);
 auto* root=reinterpret_cast<void*>(src.child);
 auto* component=reinterpret_cast<void*>(src.component);
 __try {
  if(!voiceAllowed||!voiceAllowed(src.entity)||id(component,false)!=src.entity||
     !soundResolve||soundResolve(&src.token)!=root)return false;
  bool descendant=false;
  for(unsigned depth=0;leaf&&depth<16;++depth){
   if(leaf==root){descendant=true;break;}
   leaf=render_volume_parent(leaf);
  }
  if(!descendant)return false;
  if(src.role==0)return pcm_source_live(src);
  constexpr unsigned offsets[]={0,0x1e0,0x508,0x518};
  if(src.role>3)return false;
  auto current=emitter_slot(component,offsets[src.role]);
  if(current.voice!=root||current.token!=src.token)return false;
  // Revalidate the two crossfade roots against the combined engine roots
  // even after a live token has survived a vehicle representation change.
  if(src.role>1){
   const EmitterSlot other[]={emitter_slot(component,0x1e0),emitter_slot(component,0x1d8),
    emitter_slot(component,0x500),emitter_slot(component,0x510),emitter_slot(component,0x520),emitter_slot(component,0x528)};
   if(!emitter_distinct(root,other,6))return false;
   const auto otherAlt=emitter_slot(component,src.role==2?0x518:0x508);
   if(emitter_ancestor(otherAlt.voice,root))return false;
  }
  return true;
 }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
inline PhysicalOutput::Claim physical_owner(unsigned slot,uint64_t now) noexcept {
 if(slot>=2048||!physicalTracked[slot].load(std::memory_order_acquire))return {};
 PhysicalOutput::Slot snapshot{};
 if(!TryAcquireSRWLockShared(&physicalLock))return {};
 snapshot=physicalClaims[slot];ReleaseSRWLockShared(&physicalLock);
 auto c=snapshot.unique(now,[](const PhysicalOutput::Claim& candidate){return physical_claim_live(candidate);});
 return c.present()&&physical_source_live(c)?c:PhysicalOutput::Claim{};
}
inline GrainPCM::Source physical_wave_owner(void* parent) noexcept {
 if(!physicalOutputActive.load(std::memory_order_acquire)||physical_type(parent)!=1)return {};
 unsigned slot=0;if(!parent_handle(parent,slot))return {};
 const auto c=physical_owner(slot,GetTickCount64());
 // Combined voices only: the existing wave callback has its own
 // proof of exhaust layer membership. Dedicated ordinary sources
 // are handled separately and cannot be processed twice here.
 return c.present()&&c.source.role==0?c.source:GrainPCM::Source{};
}
inline void observe_physical(void* voice,const ExhaustEmitters::Record& root,uint64_t now) noexcept {
 if(!physicalOutputActive.load(std::memory_order_relaxed))return;
 const auto slot=physical_channel(voice);
 auto* parent=physical_parent(slot);
 const auto type=physical_type(parent);
 if(type==255)return;
 const auto generation=physical_leaf_generation(voice);
 if(!generation)return;
 GrainPCM::Source src{};
 if(root.entity){
  src={root.component,root.voice,root.entity,root.token,0xffff,reinterpret_cast<uintptr_t>(voice),slot,uint8_t(unsigned(root.route)+1)};
 }else if(type==1){
  // Match a live combined child or its leaf, not only a command handle.
  if(TryAcquireSRWLockShared(&pcmLock)){
   auto* v=voice;
   for(unsigned d=0;v&&d<16;++d){
    src=pcmChildTable.get(reinterpret_cast<uintptr_t>(v));
    if(src.valid())break;
    v=render_volume_parent(v);
   }
   ReleaseSRWLockShared(&pcmLock);
  }
 }
 PhysicalOutput::Claim c{reinterpret_cast<uintptr_t>(voice),reinterpret_cast<uintptr_t>(parent),generation,now,src,slot,uint8_t(type)};
 if(src.valid()&&!physical_source_live(c))c.source={};
 // A publication can race with an emitter-table reader. Retain an
 // existing positive identity only while all native proofs still hold
 // for this exact leaf allocation, root, physical channel and entity.
 if(!c.source.valid()&&physicalTracked[slot].load(std::memory_order_acquire)){
  PhysicalOutput::Slot snapshot{};
  if(TryAcquireSRWLockShared(&physicalLock)){
   snapshot=physicalClaims[slot];ReleaseSRWLockShared(&physicalLock);
  }
  for(const auto& old:snapshot.claims)if(old.same_leaf(c)&&old.source.valid()&&physical_source_live(old)){
   c.source=old.source;break;
  }
 }
 // Record unclassified native voices too. A shared live physical channel
 // must fail closed rather than amplifying a potentially unrelated source.
 if(!TryAcquireSRWLockExclusive(&physicalLock))return;
 physicalClaims[slot].offer(c);
 if(c.source.valid()){physicalStats[slot].bind(c);physicalTracked[slot].store(true,std::memory_order_release);physicalBound++;}
 ReleaseSRWLockExclusive(&physicalLock);
}
struct PhysicalBuffers {float* p[4]{};uint16_t slots[4]{};unsigned n=0;};
inline PhysicalBuffers physical_buffers(void* parent,unsigned type) noexcept {
 PhysicalBuffers out{};
 __try {
  if(!parent||physical_type(parent)!=type||type==255)return {};
  const auto* p=static_cast<const uint8_t*>(parent);
  if(*reinterpret_cast<const uint16_t*>(p+8)==0xffff)return {}; // native dispatcher skips renderer
  unsigned count=type==0?*reinterpret_cast<const uint16_t*>(p+0x78):type==5?p[0x7c]:type==1?4:0;
  if(!count||count>4)return {};
  const auto manager=*reinterpret_cast<const uintptr_t*>(image+0xa923120);
  if(!manager)return {};
  const auto base=*reinterpret_cast<const uintptr_t*>(manager+0x28);
  if(!base)return {};
  for(unsigned i=0;i<count;++i){
   const auto slot=*reinterpret_cast<const uint16_t*>(p+8+2*i);
   if(slot==0xffff)continue;
   // In granular mode observe group 1 only, never gain the engine.
   if(type==1&&i!=1)continue;
   out.slots[out.n]=slot;out.p[out.n++]=reinterpret_cast<float*>(base+uintptr_t(slot)*0x400);
  }
  return out;
 }__except(EXCEPTION_EXECUTE_HANDLER){return {};}
}
inline bool physical_grain_group(void* parent) noexcept {
 __try{
  if(physical_type(parent)!=1)return false;
  const auto* p=static_cast<const uint8_t*>(parent);
  const auto slot=*reinterpret_cast<const uint16_t*>(p+0xa);
  if(slot==0xffff)return false;
  for(unsigned i=0;i<4;++i)if(i!=1&&*reinterpret_cast<const uint16_t*>(p+8+2*i)==slot)return false;
  const auto n=*reinterpret_cast<const uint32_t*>(p+0x10c);
  const auto list=*reinterpret_cast<const uint8_t* const* const*>(p+0x110);
  if(!list||!n||n>64)return false;
  bool found=false;
  for(unsigned i=0;i<n;++i){
   const auto* w=list[i];if(!w)return false;
   if(w[0x1a6]!=1)continue;
   const auto layer=w[0x1a7]&0x3f;
   if(layer!=1&&layer!=3&&layer!=5)return false;
   found|=(w[0x1a7]&0x40)!=0;
  }
  return found;
 }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
inline PhysicalOutput::Result physical_apply(const PhysicalBuffers& before,const PhysicalBuffers& after,float db,bool enabled) noexcept {
 __try{
  if(!before.n||before.n!=after.n)return {};
  for(unsigned i=0;i<before.n;++i)if(before.slots[i]!=after.slots[i]||before.p[i]!=after.p[i])return {};
  return PhysicalOutput::apply(after.p,after.n,db,enabled);
 }__except(EXCEPTION_EXECUTE_HANDLER){return {};}
}
using PhysicalRenderFn=void(*)(uint32_t);
inline PhysicalRenderFn physicalRenderNative=nullptr;
inline GrainPCM::Source physical_command_trace_owner(unsigned channel,uint64_t now) noexcept {
 if(channel>=2048||!physicalCommandTracked[channel].load(std::memory_order_acquire))return {};
 GrainPCM::CommandSlot slot{};
 if(!TryAcquireSRWLockShared(&pcmLock))return {};
 slot=pcmCommandOwners[channel];ReleaseSRWLockShared(&pcmLock);
 return slot.unique(channel,now,[](const GrainPCM::Source& s){return pcm_source_live(s);});
}
inline unsigned granular_state(void* p) noexcept {
 __try{return p?*reinterpret_cast<const uint32_t*>(static_cast<const uint8_t*>(p)+0x1e8):0;}
 __except(EXCEPTION_EXECUTE_HANDLER){return 0;}
}
inline void physical_render(uint32_t channel) noexcept {
 physicalCalls++;
 const auto now=GetTickCount64();
 const bool active=physicalOutputActive.load(std::memory_order_acquire);
 const auto owned=active?physical_owner(channel,now):PhysicalOutput::Claim{};
 // Independently trace command-owned granular channels even when the
 // logical leaf's physical binding is absent, ambiguous or stale.
 const auto cmd=active?physical_command_trace_owner(channel,now):GrainPCM::Source{};
 auto* cp=cmd.valid()?physical_parent(channel):nullptr;
 if(physical_type(cp)!=1)cp=nullptr;
 const auto cmdBefore=physical_buffers(cp,1);
 const auto startState=granular_state(cp);
 if(!owned.present()&&!cp){physicalRenderNative(channel);return;}
 auto* p=reinterpret_cast<void*>(owned.parent);
 const auto before=physical_buffers(p,owned.type);
 const bool isolatedGrain=!qualityPCMActive.load(std::memory_order_acquire)&&owned.present()&&owned.type==1&&owned.source.role>0&&
     !cmd.valid()&&!pcm_parent_source(p).valid()&&physical_grain_group(p);
 const auto epoch=directEpoch.load(std::memory_order_acquire);
 physicalRenderNative(channel);
 if(cp&&physical_parent(channel)==cp&&pcm_source_live(cmd)){
  const auto cv=physical_apply(cmdBefore,physical_buffers(cp,1),0.f,false);
  if(TryAcquireSRWLockExclusive(&physicalLock)){
   physicalCommandTrace[channel].note(cmd,GetTickCount64(),cv.valid?cv.peak:0.f,startState);
   ReleaseSRWLockExclusive(&physicalLock);
  }
 }
 if(!owned.present())return;
 // Native production has completed. No decoder or cached sample is
 // modified. Confirm ownership again before the buffer reaches the mixer.
 if(!physical_source_live(owned))return;
 const auto renewed=physical_owner(channel,GetTickCount64());
 if(!renewed.same_leaf(owned)||!renewed.source.same(owned.source))return;
 const auto after=physical_buffers(p,owned.type);
 const bool enabled=boostEnabled.load(std::memory_order_acquire)&&epoch==directEpoch.load(std::memory_order_acquire);
 // Whole ordinary buffers only for a verified dedicated exhaust root.
 // For a dedicated granular representation, only its proven exclusive
 // exhaust group and only in absence of the old per-wave command route.
 const bool ordinary=(owned.type==0||owned.type==5)&&owned.source.role>0;
 const bool dedicatedGrain=!qualityPCMActive.load(std::memory_order_acquire)&&isolatedGrain&&!pcm_parent_source(p).valid()&&physical_grain_group(p);
 const auto result=physical_apply(before,after,emitter_gain(owned.source.entity,now),(ordinary||dedicatedGrain)&&enabled);
 if(!result.valid)return;
 physicalMatched++;
 if(result.gain>1.f){
  if(ordinary)physicalPCMBlocks++;else if(dedicatedGrain)physicalDedicatedGrain++;
  lastEntity=owned.source.entity;seen(owned.source.entity);
 }
 if(TryAcquireSRWLockExclusive(&physicalLock)){
  auto& stat=physicalStats[channel];
  if(stat.claim.parent==owned.parent&&stat.claim.slot==owned.slot&&stat.claim.type==owned.type&&stat.claim.source.same(owned.source))
   stat.note(GetTickCount64(),result.peak,result.gain);
  ReleaseSRWLockExclusive(&physicalLock);
 }
}
inline bool install_physical_output(uintptr_t base){
 if(!grainOutputActive.load()||!publishObserverActive.load())return false;
 constexpr uint8_t call0[]={0xe8,0x5e,0x0b,0xa9,0};
 constexpr uint8_t call1[]={0xe8,0xe8,0x0a,0xa9,0};
 constexpr uint8_t dispatch[]={0x56,0x57,0x53,0x48,0x83,0xec,0x20,0x89,0xcf,0x0f,0xbf,0xc9};
 constexpr uint8_t slotRead[]={0x41,0x0f,0xb7,0x8c,0x24,0x1c,0x02,0,0};
 constexpr uint8_t indirect[]={0x48,0x89,0xf1,0xff,0xd0,0x84,0xc0};
 constexpr uint8_t generationA[]={0x41,0x39,0x8c,0x80,0x08,0x62,0,0};
 constexpr uint8_t generationZ[]={0x41,0x39,0x8c,0x80,0x08,0x76,0,0};
 constexpr uint8_t count0[]={0x0f,0xb7,0x49,0x78};
 constexpr uint8_t count5[]={0x8b,0x41,0x7c};
 constexpr uint8_t type5Ctor[]={0xba,0x05,0,0,0,0x48,0x89,0xce};
 constexpr uint8_t firstBuffer[]={0x66,0x83,0x78,0x08,0xff};
 constexpr uint8_t normalOut[]={0x42,0x0f,0xb7,0x54,0x66,0x08,0x48,0x8b,0x48,0x28};
 constexpr uint8_t resampleOut[]={0x42,0x0f,0xb7,0x54,0x66,0x08,0x48,0x8b,0x48,0x28};
 constexpr uint8_t bufferIndex[]={0xc1,0xe2,0x08,0x48,0x8d,0x04,0x91};
 if(!verify(base,0x4e37e50,dispatch,sizeof(dispatch))||!verify(base,0x1481c74,slotRead,sizeof(slotRead))||
    !verify(base,0x4e37f54,indirect,sizeof(indirect))||!verify(base,0x4da31fe,generationA,sizeof(generationA))||
    !verify(base,0x4da3229,generationZ,sizeof(generationZ))||!verify(base,0x34f1c,count0,sizeof(count0))||
    !verify(base,0x54ceba6,count5,sizeof(count5))||!verify(base,0x7f9c5,type5Ctor,sizeof(type5Ctor))||
    !verify(base,0x4e37e61,firstBuffer,sizeof(firstBuffer))||!verify(base,0x3564a,normalOut,sizeof(normalOut))||
    !verify(base,0x54ceda1,resampleOut,sizeof(resampleOut))||!verify(base,0x4d9f6a8,bufferIndex,sizeof(bufferIndex)))return false;
 uintptr_t f0=0,f1=0,f5=0;
 if(!readmem(base+0x65f4e20,&f0,sizeof(f0))||f0!=base+0x34eb0||
    !readmem(base+0x65f4ad0,&f1,sizeof(f1))||f1!=base+0x4f2a520||
    !readmem(base+0x65f49e0,&f5,sizeof(f5))||f5!=base+0x54ceb60)return false;
 physicalRenderNative=reinterpret_cast<PhysicalRenderFn>(base+0x4e37e50);
 const bool ok=physicalHooks[0].prepare_call(base+0x43a72ed,reinterpret_cast<uintptr_t>(&physical_render),base+0x4e37e50,call0)&&
  physicalHooks[1].prepare_call(base+0x43a7363,reinterpret_cast<uintptr_t>(&physical_render),base+0x4e37e50,call1);
 if(!ok||!commit_hooks(physicalHooks,2)){for(auto& h:physicalHooks)h.discard();return false;}
 physicalOutputActive.store(true,std::memory_order_release);return true;
}
extern "C" void QualyRenderVolumeBridge();
extern "C" float QualyRenderVolumeCall(void* voice,float native) noexcept {
 if(!renderVolumeActive.load(std::memory_order_acquire)||!boostEnabled.load(std::memory_order_acquire)||
    !voice||!std::isfinite(native)||native<=-99.f)return native;
 renderVolumeCalls.fetch_add(1,std::memory_order_relaxed);

 const auto epoch=directEpoch.load(std::memory_order_acquire),now=GetTickCount64();
 const auto r=render_volume_owner(voice,now);
 if(!r.entity||!voiceAllowed||!voiceAllowed(r.entity))return native;
 renderVolumeMatched.fetch_add(1,std::memory_order_relaxed);
 if(render_relative(voice))renderVolumeRelative.fetch_add(1,std::memory_order_relaxed);
 const float extra=emitter_gain(r.entity,now);
 const float next=RenderExhaustGain::apply(native,extra,true,true);
 if(epoch!=directEpoch.load(std::memory_order_acquire)||!boostEnabled.load(std::memory_order_acquire)||
    !emitter_live(r,reinterpret_cast<void*>(r.voice)))return native;
 if(next>native){
  renderVolumeBoosted.fetch_add(1,std::memory_order_relaxed);
  if(next<native+extra-.01f)renderVolumeHeadroom.fetch_add(1,std::memory_order_relaxed);
  lastEntity=r.entity;seen(r.entity);
 }
 if(TryAcquireSRWLockExclusive(&emitterLock)){
  renderVolumeStats.note(r,now,native,next);
  ReleaseSRWLockExclusive(&emitterLock);
 }
 return next;
}
inline bool install_render_volume(uintptr_t base){
 constexpr uint8_t entry[]={0x55,0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x56,0x57,0x53};
 constexpr uint8_t voiceLoad[]={0x48,0x8b,0xb5,0xa8,0x0a,0,0,0xc5,0xfa,0x10,0x3a};
 constexpr uint8_t relative[]={0xf6,0x86,0x3e,0x02,0,0,0x02,0x74,0x2b};
 constexpr uint8_t subtract[]={0xc5,0xc2,0x5c,0xf8};
 constexpr uint8_t overwritten[5]={0xc5,0x7a,0x10,0x42,0x04};
 constexpr uint8_t next[]={0xc5,0x79,0x6e,0x62,0x38};
 constexpr uint8_t parentEntry[]={0x44,0x0f,0xb7,0x89,0xe0,0,0,0,0x48,0x89,0xc8};
 constexpr uint8_t convert[]={0xc5,0xb8,0x59,0xf8};
 constexpr uint8_t publish[]={0xc5,0xf8,0x13,0x87,0x30,0x05,0,0};
 if(!verify(base,0x147e780,entry,sizeof(entry))||!verify(base,0x147ebbf,voiceLoad,sizeof(voiceLoad))||
    !verify(base,0x147ebd1,relative,sizeof(relative))||!verify(base,0x147ec01,subtract,sizeof(subtract))||
    !verify(base,0x147ec0a,next,sizeof(next))||!verify(base,0x5046be0,parentEntry,sizeof(parentEntry))||
    !verify(base,0x147ed4d,convert,sizeof(convert))||!verify(base,0x147ed9f,publish,sizeof(publish)))return false;
 if(!renderVolumeHook.prepare_inline_call(base+0x147ec05,reinterpret_cast<uintptr_t>(&QualyRenderVolumeBridge),overwritten)||
    !commit_hooks(&renderVolumeHook,1)){renderVolumeHook.discard();return false;}
 renderVolumeActive.store(true,std::memory_order_release);
 return true;
}
inline void accumulate_exhaust(void* voice,void* accumulator) noexcept {
 // Fast path: unregistered voices are untouched. Never dereference a stale
 // vehicle component on the renderer thread, only the native live token.
 ExhaustEmitters::Record r{};
 if(emitterActive.load(std::memory_order_relaxed)&&TryAcquireSRWLockShared(&emitterLock)){
  r=emitterTable.get(reinterpret_cast<uintptr_t>(voice),GetTickCount64());
  ReleaseSRWLockShared(&emitterLock);
 }
 if(!r.entity||!accumulator||!emitter_live(r,voice)){
  accumulateNative(voice,accumulator);return;
 }
 const auto epoch=directEpoch.load(std::memory_order_acquire);
 // Accumulator belongs to the current call; the original function always
 // runs exactly once. This is not a persistent physical fader write.
 auto* lanes=static_cast<float*>(accumulator);
 const ExhaustEmitters::Lanes before{lanes[0],lanes[1],lanes[14]};
 accumulateNative(voice,accumulator);
 const ExhaustEmitters::Lanes native{lanes[0],lanes[1],lanes[14]};
 const auto now=GetTickCount64();
 if(!emitter_live(r,voice)||!r.live(now))return;
 const bool authorized=voiceAllowed&&voiceAllowed(r.entity);
 const bool enabled=boostEnabled.load(std::memory_order_acquire)&&epoch==directEpoch.load(std::memory_order_acquire);
 const bool parallel=static_cast<const uint8_t*>(accumulator)[0x50]==1;
 const float extra=emitter_gain(r.entity,now);
 // The final renderer now owns the gain. Keep the upstream cache and
 // inherited volume fully native, so later relative subtraction cannot
 // cancel it. Only if the final hook was refused, retain RC28's route.
 const auto next=renderVolumeActive.load(std::memory_order_acquire)?native:
  ExhaustEmitters::apply(before,native,extra,authorized,enabled,parallel);
 if(next.main!=native.main&&std::isfinite(next.main)&&epoch==directEpoch.load(std::memory_order_acquire)&&boostEnabled.load(std::memory_order_acquire)){
  lanes[0]=next.main;
  if(parallel)lanes[14]=next.parallel;
  // +4 is explicitly preserved, so RC26/27 gain cannot stack here.
  emitterBoosted++;lastEntity=r.entity;seen(r.entity);
 }
 emitterReads++;
 if(TryAcquireSRWLockExclusive(&emitterLock)){
  emitterStats.note(r,now,native.main,lanes[0],lanes[1],lanes[14]);
  ReleaseSRWLockExclusive(&emitterLock);
 }
}
inline bool install_emitters(uintptr_t base){
 // Only this exact build and proven call context; do not chain replacements.
 constexpr uint8_t caller[]={0x4a,0x8b,0x5c,0x3e,0x68,0x48,0x89,0xd9};
 constexpr uint8_t call[]={0xe8,0xab,0x0a,0,0};
 constexpr uint8_t entry[]={0x56,0x57,0x53,0x48,0x83,0xec,0x70};
 constexpr uint8_t owner[]={0x48,0x8b,0x46,0x10,0x48,0x8b,0x40,0x40};
 constexpr uint8_t roots[]={0x48,0x63,0x96,0x38,0x05,0,0,0x48,0x8d,0x86,0,0x05,0,0};
 constexpr uint8_t alt[]={0x48,0x8d,0x7c,0x10,0x08};
 constexpr uint8_t spatial[]={0xc7,0x83,0,0x03,0,0,0x08,0,0,0};
 constexpr uint8_t config[]={0x48,0x8b,0x90,0x8c,0x01,0,0,0xe8,0x01,0x30,0,0};
 constexpr uint8_t accumulator[]={0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x56,0x57,0x55,0x53};
 constexpr uint8_t accumDb[]={0xc5,0xea,0x58,0x16,0xc5,0xfa,0x11,0x16};
 constexpr uint8_t primaryCache[]={0xc5,0xfa,0x10,0x07,0xc4,0xe3,0x79,0x1d,0xc0,0x03,0xc4,0xe3,0x79,0x15,0x86,0x98,0,0,0,0};
 constexpr uint8_t normalFade[]={0xc5,0xfa,0x58,0x0f,0xc5,0xfa,0x11,0x0f,0x80,0x7f,0x50,0x01};
 constexpr uint8_t parallelFade[]={0xc5,0xfa,0x58,0x47,0x38,0xc5,0xfa,0x11,0x47,0x38};
 constexpr uint8_t childCopy[]={0xc5,0xfc,0x10,0x06,0xc5,0xfc,0x10,0x4e,0x20,0xc5,0xfc,0x10,0x56,0x34};
 if(!directTrace.load()||!verify(base,0x8357e8,caller,sizeof(caller))||
  !verify(base,0x8362a0,entry,sizeof(entry))||!verify(base,0x8362c2,owner,sizeof(owner))||
  !verify(base,0x840334,roots,sizeof(roots))||!verify(base,0x84034e,alt,sizeof(alt))||
  !verify(base,0x8403b9,spatial,sizeof(spatial))||!verify(base,0x840423,config,sizeof(config))||
  !verify(base,0x4ddb9e8,accumDb,sizeof(accumDb))||
  !verify(base,0x4ddac49,primaryCache,sizeof(primaryCache))||
  !verify(base,0x4ddb64c,normalFade,sizeof(normalFade))||
  !verify(base,0x4ddb65e,parallelFade,sizeof(parallelFade))||
  !verify(base,0x4f1e1f1,childCopy,sizeof(childCopy)))return false;
 if(!emitterHooks[0].prepare_call(base+0x8357f0,reinterpret_cast<uintptr_t>(&component_update),base+0x8362a0,call)||
    !emitterHooks[1].prepare(base+0x4ddb920,reinterpret_cast<uintptr_t>(&accumulate_exhaust),accumulator,sizeof(accumulator),false)){
  for(auto& h:emitterHooks)h.discard();return false;
 }
 componentUpdate=reinterpret_cast<ComponentUpdateFn>(emitterHooks[0].original);
 accumulateNative=reinterpret_cast<AccumulatorFn>(emitterHooks[1].original);
 if(!commit_hooks(emitterHooks,2)){for(auto& h:emitterHooks)h.discard();return false;}
 emitterActive=true;if(install_render_volume(base))install_publish_observer(base);return true;
}
// Exact renderer voice or its dedicated exhaust ancestor. No model/hash or
// current-seat matching; reject generation reuse and stock/unknown voices.
inline bool final_owner(void* voice,uint64_t now,OutputRepair::Record& record) noexcept {
 for(unsigned depth=0;voice&&depth<3;depth++){
  bool found=false;
  if(TryAcquireSRWLockShared(&outputLock)){
   found=outputRecords.get(reinterpret_cast<uintptr_t>(voice),now,record);
   ReleaseSRWLockShared(&outputLock);
  }
  if(found){
   __try {
    return record.matrixRoute&&!grain_routed(record.entity,now)&&soundResolve(&record.token)==voice&&voiceAllowed&&voiceAllowed(record.entity);
   }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
  }
  auto* parent=sound_parent(voice);
  if(!parent||parent==voice)return false;
  voice=parent;
 }
 return false;
}
inline bool final_slot(void* voice,void* spatial,float*& matrix,uintptr_t& pool) noexcept {
 __try{
  if(!voice||!spatial)return false;
  auto* v=static_cast<const uint8_t*>(voice);
  auto* s=static_cast<const uint8_t*>(spatial);
  const auto index=*reinterpret_cast<const uint16_t*>(v+0x22e);
  pool=*reinterpret_cast<const uintptr_t*>(image+0x9ce1160);
  matrix=*reinterpret_cast<float* const*>(s+0x548);
  return index!=0xffffu&&pool&&matrix&&reinterpret_cast<uintptr_t>(matrix)==pool+uintptr_t(index)*0x5c0;
 }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
}
extern "C" void QualyFinalMatrixBridge();
extern "C" void QualyFinalMatrixCall(void* manager,void* spatial,void* output,void* aux,void* voice) noexcept {
 using namespace NativeInstance;
 matrixCallsFinal++;
 // Native renderer writes its channel matrices from scratch on every callback.
 finalMatrixNative(manager,spatial,output,aux);
 const auto now=GetTickCount64();
 if(!boostEnabled.load(std::memory_order_relaxed)||!matrixMode.load(std::memory_order_relaxed)||
    now-matrixSwitch.load(std::memory_order_relaxed)<250)return;
 OutputRepair::Record r{};
 if(!final_owner(voice,now,r))return;
 matrixMatchedFinal++;
 float* matrix=nullptr;uintptr_t pool=0;
 if(!final_slot(voice,spatial,matrix,pool)){matrixRejectedFinal++;return;}
 __try {
  // Verify the native pool owner key that was copied immediately before
  // renderer invocation. Never alter another voice's physical slot.
  const auto v=static_cast<const uint8_t*>(voice);
  const auto m=reinterpret_cast<const uint8_t*>(matrix);
  if(*reinterpret_cast<const uintptr_t*>(m+0x5a0)!=*reinterpret_cast<const uintptr_t*>(v+0x1f0)||
     soundResolve(&r.token)!=reinterpret_cast<void*>(r.voice)||!voiceAllowed(r.entity)){matrixRejectedFinal++;return;}
  uint16_t routes[FinalMatrix::groups]{};
  for(unsigned i=0;i<FinalMatrix::groups;i++)routes[i]=*reinterpret_cast<const uint16_t*>(m+0x3c0+4*i);
  const auto result=FinalMatrix::apply(matrix,routes,r.boost);
  if(result.groups){
   matrixAppliedFinal++;matrixGroupsFinal+=result.groups;
   // Per-entity diagnostics: verify that multiple final matrices were modified.
   if(TryAcquireSRWLockExclusive(&outputLock)){
    auto* latest=outputRecords.find(r.voice);
    if(latest&&latest->token==r.token&&latest->entity==r.entity){latest->reads++;latest->repairs+=result.groups;latest->lastRead=20.f*std::log10(result.ratio);}
    ReleaseSRWLockExclusive(&outputLock);
   }
  }
 }__except(EXCEPTION_EXECUTE_HANDLER){matrixRejectedFinal++;}
}
extern "C" void QualyPublishObserverBridge();
extern "C" void QualyPublishObserverCall(void* manager,void* spatial,void* output,void* aux,void* voice) noexcept {
 using namespace NativeInstance;
 finalMatrixNative(manager,spatial,output,aux);
 if(!renderVolumeActive.load(std::memory_order_relaxed)||!boostEnabled.load(std::memory_order_relaxed))return;
 publishedCalls.fetch_add(1,std::memory_order_relaxed);
 const auto now=GetTickCount64();
 const auto record=render_volume_owner(voice,now);
 observe_physical(voice,record,now);
 if(!record.entity||!voiceAllowed||!voiceAllowed(record.entity))return;
 publishedMatched.fetch_add(1,std::memory_order_relaxed);
 float* matrix=nullptr;uintptr_t pool=0;
 if(!final_slot(voice,spatial,matrix,pool))return;
 float peak=0.f;
 __try {
  const auto* v=static_cast<const uint8_t*>(voice);
  const auto* m=reinterpret_cast<const uint8_t*>(matrix);
  if(*reinterpret_cast<const uintptr_t*>(m+0x5a0)!=*reinterpret_cast<const uintptr_t*>(v+0x1f0))return;
  for(unsigned i=0;i<FinalMatrix::groups;i++){
   if((*reinterpret_cast<const uint16_t*>(m+0x3c0+4*i)&0x7fffu)==0x7fffu)continue;
   for(unsigned j=0;j<FinalMatrix::channels;j++){
    const float x=matrix[i*FinalMatrix::channels+j];
    if(std::isfinite(x))peak=std::max(peak,std::abs(x));
   }
  }
 }__except(EXCEPTION_EXECUTE_HANDLER){return;}
 if(peak>1e-8f)publishedNonzero.fetch_add(1,std::memory_order_relaxed);
 if(TryAcquireSRWLockExclusive(&emitterLock)){
  const float db=peak>1e-8f?20.f*std::log10(peak):-160.f;
  publishedMatrixStats.note(record,now,db,db);
  ReleaseSRWLockExclusive(&emitterLock);
 }
}
namespace NativeInstance {
inline bool install_publish_observer(uintptr_t base){
 // Same verified native final-matrix call previously used for RC24.
 // Observe only: never rewrite the coefficients, and never install twice.
 constexpr uint8_t call[]={0xe8,0x0d,0x4a,0x96,0x03};
 constexpr uint8_t voice[]={0x4c,0x8b,0xa5,0xa8,0x0a,0,0};
 constexpr uint8_t matrixOwner[]={0x49,0x8b,0x84,0x24,0xf0,0x01,0,0,0x49,0x89,0x87,0xa0,0x05,0,0};
 constexpr uint8_t matrixCallEntry[]={0x41,0x56,0x56,0x57,0x55,0x53};
 constexpr uint8_t poolStride[]={0x48,0x69,0xc0,0xc0,0x05,0,0,0x49,0x01,0xc7};
 if(!renderVolumeActive.load()||!verify(base,0x1481910,voice,sizeof(voice))||
    !verify(base,0x14814ba,matrixOwner,sizeof(matrixOwner))||!verify(base,0x1481461,poolStride,sizeof(poolStride))||
    !verify(base,0x4de6410,matrixCallEntry,sizeof(matrixCallEntry)))return false;
 finalMatrixNative=reinterpret_cast<FinalMatrixFn>(base+0x4de6410);
 if(!matrixFinalHook.prepare_call(base+0x14819fe,reinterpret_cast<uintptr_t>(&QualyPublishObserverBridge),base+0x4de6410,call)||
    !commit_hooks(&matrixFinalHook,1)){matrixFinalHook.discard();return false;}
 publishObserverActive.store(true,std::memory_order_release);return true;
}
inline bool install_final_matrix(uintptr_t base){
 // Only one direct caller of 4DE6410 in the original PE. R12 is the
 // actual rendering sound; matrix pool and its owner slot are verified.
 if(!directTrace.load())return false;
 constexpr uint8_t call[]={0xe8,0x0d,0x4a,0x96,0x03};
 constexpr uint8_t voiceLoad[]={0x4c,0x8b,0xa5,0xa8,0x0a,0,0};
 constexpr uint8_t ownerIndex[]={0x41,0x0f,0xb7,0x84,0x24,0x2e,0x02,0,0};
 constexpr uint8_t poolLoad[]={0x4c,0x8b,0x3d,0x08,0xfd,0x85,0x08};
 constexpr uint8_t poolStride[]={0x48,0x69,0xc0,0xc0,0x05,0,0,0x49,0x01,0xc7};
 constexpr uint8_t poolOwner[]={0x49,0x8b,0x84,0x24,0xf0,0x01,0,0,0x49,0x89,0x87,0xa0,0x05,0,0};
 constexpr uint8_t matrixEntry[]={0x41,0x56,0x56,0x57,0x55,0x53};
 constexpr uint8_t matrixClear[]={0x41,0xb8,0xc0,0x03,0,0,0x31,0xd2};
 constexpr uint8_t matrixCopy[]={0xc4,0xa1,0x7c,0x11,0x4c,0x07,0x20,0xc4,0xa1,0x7c,0x11,0x04,0x07};
 constexpr uint8_t parentLink[]={0x44,0x0f,0xb7,0x8b,0xe0,0,0,0};
 if(!verify(base,0x1481910,voiceLoad,sizeof(voiceLoad))||
    !verify(base,0x148143c,ownerIndex,sizeof(ownerIndex))||!verify(base,0x1481451,poolLoad,sizeof(poolLoad))||
    !verify(base,0x1481461,poolStride,sizeof(poolStride))||!verify(base,0x14814ba,poolOwner,sizeof(poolOwner))||
    !verify(base,0x4de6410,matrixEntry,sizeof(matrixEntry))||!verify(base,0x4de6809,matrixClear,sizeof(matrixClear))||
    !verify(base,0x4de6991,matrixCopy,sizeof(matrixCopy))||!verify(base,0x147e86d,parentLink,sizeof(parentLink)))return false;
 finalMatrixNative=reinterpret_cast<FinalMatrixFn>(base+0x4de6410);
 if(!matrixFinalHook.prepare_call(base+0x14819fe,reinterpret_cast<uintptr_t>(&QualyFinalMatrixBridge),base+0x4de6410,call)||
    !commit_hooks(&matrixFinalHook,1)){matrixFinalHook.discard();return false;}
 outputActive=true;return true;
}
inline uint64_t render_owner(void* voice) noexcept {
 for(unsigned step=0;voice&&step<3;step++){
  const auto entity=source_entity(voice);
  if(entity)return entity;
  void* parent=sound_parent(voice);
  if(parent==voice)break;
  voice=parent;
 }
 return 0;
}
inline bool local_center(void* sublistener,const float* original,float* adjusted) noexcept {
 using namespace CabinSpatial;
 if(!renderEntity||!camera)return false;
 float cam[4]{};
 if(!camera(renderEntity,cam))return false;
 __try{
  const auto* ls=static_cast<const float*>(sublistener);
  std::memcpy(adjusted,original,16);
  Vec l{ls[16],ls[17],ls[18]},s{original[0],original[1],original[2]},c{cam[0],cam[1],cam[2]};
  Vec right{},forward{};
  const Vec axes[3]{{ls[4],ls[5],ls[6]},{ls[8],ls[9],ls[10]},{ls[12],ls[13],ls[14]}};
  const auto range=sub(s,l),delta=sub(l,c);
  if(!finite(l)||!finite(c)||!finite(s)||dot(delta,delta)>9.f||dot(range,range)>144.f)return false;
  if(!resolve_listener_axes(axes,cam[3],right,forward)){
   cabinBasisRejected++;
   if(!yaw_axes(cam[3],right,forward))return false;
   cabinCameraAxes++;
  }
  const auto next=center(s,l,right,forward,true,true);
  if(!finite(next))return false;
  const float radius=std::sqrt(dot(range,range));
  if(radius<.01f)return false;
  const auto diff=sub(next,s);
  if(dot(diff,diff)<.000001f){cabinAlreadyCentered++;return false;}
  cabinBeforeMilli+=uint64_t(std::lround(1000.f*std::clamp(std::abs(dot(range,right))/radius,0.f,1.f)));
  cabinAfterMilli+=uint64_t(std::lround(1000.f*std::clamp(std::abs(dot(sub(next,l),right))/radius,0.f,1.f)));
  adjusted[0]=next.x;adjusted[1]=next.y;adjusted[2]=next.z;
  return true;
 }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
}
extern "C" void QualyRenderBridge();
extern "C" void QualyRenderCall(void* manager,void* spatial,void* output,void* voice) noexcept {
 using namespace NativeInstance;
 const auto saved=renderEntity;
 renderEntity=0;
 if(boostEnabled.load(std::memory_order_relaxed)&&cabinVoice&&voiceAllowed){
  const auto entity=render_owner(voice);
  if(entity&&cabinVoice(entity)&&voiceAllowed(entity)){renderEntity=entity;renderScoped++;}
 }
 renderNative(manager,spatial,output);
 renderEntity=saved;
}
extern "C" void QualyListenerCall(void* listener,uint32_t index,void* scratch,void* out,void* aux) noexcept {
 using namespace NativeInstance;
 // 4DAE2C0 reads the scratch +10 position. Native sub-listener zero is
 // listener+10, so its basis/origin are at listener+20..+50.
 alignas(16) float saved[4]{},adjusted[4]{};
 auto* xyz=reinterpret_cast<float*>(static_cast<uint8_t*>(scratch)+0x10);
 bool change=false;
 if(renderEntity&&listener&&scratch){
  std::memcpy(saved,xyz,16);
  change=local_center(static_cast<uint8_t*>(listener)+0x10,saved,adjusted);
 }
 if(change){std::memcpy(xyz,adjusted,16);listenerCentered++;cabinCentered++;}
 listenerNative(listener,index,scratch,out,aux);
 if(change)std::memcpy(xyz,saved,16);
}
extern "C" void QualyPannerCall(void* listener,uint32_t index,void* scratch,const float* vectors,const float* pos,float spread,float distance) noexcept {
 using namespace NativeInstance;
 // In the original call the second vector is an exact copy of the
 // scratch XYZ; correct for the actual sub-listener, not camera center.
 alignas(16) float adjusted[8]{};
 if(renderEntity&&listener&&scratch&&vectors&&pos==vectors+4&&local_center(listener,pos,adjusted+4)){
  std::memcpy(adjusted,vectors,16);
  pannerCentered++;cabinCentered++;
  pannerNative(listener,index,scratch,adjusted,adjusted+4,spread,distance);
  return;
 }
 pannerNative(listener,index,scratch,vectors,pos,spread,distance);
}
extern "C" void QualyCabinMatrixCall(uint32_t flags,const float* directions,void* output,uint32_t layout) noexcept {
 using namespace NativeInstance;
 alignas(16) float local[8]{};
 if(renderEntity&&directions){
  matrixCalls++;
  if(CabinDirection::center_pair(directions,local)){
   matrixCentered++;cabinCentered++;
   matrixNative(flags,local,output,layout);
   return;
  }
 }
 matrixNative(flags,directions,output,layout);
}
namespace NativeInstance {
inline bool install_cabin(uintptr_t base){
 if(!active||!cabinVoice||!voiceAllowed)return false;
 constexpr uint8_t renderCall[]={0xe8,0x75,0xbb,0x92,0x03};
 constexpr uint8_t renderOwner[]={0x4c,0x8b,0xa5,0xa8,0x0a,0,0};
 constexpr uint8_t renderStore[]={0x48,0x89,0x9d,0xa8,0x0a,0,0};
 constexpr uint8_t parentLink[]={0x44,0x0f,0xb7,0x8b,0xe0,0,0,0};
 constexpr uint8_t parentPool[]={0x4e,0x8b,0x84,0x00,0xb8,0x8a,0,0};
 constexpr uint8_t parentStride[]={0x44,0x8b,0x1d,0xee,0x51,0x6f,0x09};
 constexpr uint8_t matrixOne[]={0xe8,0x59,0x95,0x25,0xfb};
 constexpr uint8_t matrixTwo[]={0xe8,0x39,0x93,0x25,0xfb};
 constexpr uint8_t matrixEntry[]={0x41,0x57,0x41,0x56,0x56,0x57,0x55,0x53,0x48,0x81,0xec,0x98,0,0,0};
 constexpr uint8_t directionOne[]={0xc5,0xc1,0xdb,0x03};
 constexpr uint8_t directionTwo[]={0xc5,0xc1,0xdb,0x4b,0x10};
 constexpr uint8_t argsOne[]={0x48,0x8b,0x97,0x48,0x05,0,0,0x4a,0x8d,0x94,0x3a,0x20,0x05,0,0};
 constexpr uint8_t argsTwo[]={0x48,0x8d,0x94,0x08,0x20,0x05,0,0};
 if(!verify(base,0x1481910,renderOwner,sizeof(renderOwner))||
    !verify(base,0x147eb9b,renderStore,sizeof(renderStore))||
    !verify(base,0x147e86d,parentLink,sizeof(parentLink))||
    !verify(base,0x147e882,parentPool,sizeof(parentPool))||
    !verify(base,0x147e893,parentStride,sizeof(parentStride))||
    !verify(base,0x7f90,matrixEntry,sizeof(matrixEntry))||
    !verify(base,0x7ff7,directionOne,sizeof(directionOne))||
    !verify(base,0x8010,directionTwo,sizeof(directionTwo))||
    !verify(base,0x4daea23,argsOne,sizeof(argsOne))||
    !verify(base,0x4daec45,argsTwo,sizeof(argsTwo)))return false;
 renderNative=reinterpret_cast<RenderFn>(base+0x4dad4b0);
 matrixNative=reinterpret_cast<MatrixFn>(base+0x7f90);
 if(!cabinHooks[0].prepare_call(base+0x1481936,reinterpret_cast<uintptr_t>(&QualyRenderBridge),base+0x4dad4b0,renderCall)||
    !cabinHooks[1].prepare_call(base+0x4daea32,reinterpret_cast<uintptr_t>(&QualyCabinMatrixCall),base+0x7f90,matrixOne)||
    !cabinHooks[2].prepare_call(base+0x4daec52,reinterpret_cast<uintptr_t>(&QualyCabinMatrixCall),base+0x7f90,matrixTwo)||
    !commit_hooks(cabinHooks,3)){for(auto& h:cabinHooks)h.discard();return false;}
 cabinActive=true;return true;
}
inline bool install_turbo(uintptr_t base,int db){
 constexpr uint8_t turboSelf[]={0x48,0x89,0xce,0x48,0x8b,0x49,0x40};
 if(!active||!released||db<=0||!verify(base,0xa9f429,turboSelf,sizeof(turboSelf))||!verify(base,TurboRva,TurboEntry,sizeof(TurboEntry)))return false;
 turboDb=float(db);turbo=reinterpret_cast<TurboFn>(base+TurboRva);
 if(!th.prepare_call(base+TurboCall.rva,reinterpret_cast<uintptr_t>(&QualyTurboBridge),base+TurboRva,TurboCall.bytes)||!commit_hooks(&th,1)){th.discard();return false;}
 turboActive=true;return true;
}
}
