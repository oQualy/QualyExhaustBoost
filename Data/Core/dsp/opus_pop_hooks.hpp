#pragma once
#include "../pops/FlameIdentity.h"
// Included inside the ASI's anonymous namespace, after pop_scope/tuned_model.
#include "opus_pop_state.hpp"
namespace NativeOpusPop {
constexpr uintptr_t DecodeRva=0x4F20AD0,ResultsRva=0x4EAA840;
constexpr uintptr_t DumpCallRva=0xA9F7A0,DispatchRva=0x4A72C0,ResolveRva=0x4E66270;
constexpr uint8_t DumpCall[]={0xE8,0x1B,0x7B,0xA0,0xFF};
constexpr uint8_t DispatchEntry[]={0x41,0x56,0x56,0x57,0x53,0x48,0x83,0xEC,0x28};
constexpr uint8_t ResolveEntry[]={0x48,0x83,0xEC,0x38,0x48,0x8D,0x54,0x24,0x2C};
constexpr uintptr_t EntriesRva=0x9AE8C90,MemoryRva=0x9AE98A8;
constexpr uint8_t DecodeEntry[]={0x56,0x57,0x53,0x48,0x83,0xEC,0x60};
constexpr uint8_t ResultsEntry[]={0x41,0x56,0x56,0x57,0x53,0x48,0x83,0xEC,0x78};
constexpr size_t StreamCount=256,SlotCount=128,PacketBytes=0x280,SampleBytes=0x1e00;
struct Entry{uint32_t state,bytes;int32_t slot;};
struct Request{uintptr_t packet;uint64_t bytes;uint32_t unused;int32_t stream;uint32_t unknown[2];uint32_t drop;uint8_t channels;};
static_assert(sizeof(Entry)==12&&offsetof(Request,stream)==0x14&&offsetof(Request,drop)==0x20&&offsetof(Request,channels)==0x24);
using Decode=void(*)(const void*);using Results=void(*)();
Decode decode_orig=nullptr;Results results_orig=nullptr;
Hook hooks[2];uintptr_t base=0;
std::array<OpusPop::Stream,StreamCount> tracks{};
std::array<uint64_t,StreamCount> pop_drivers{};
std::array<Dumpvalve::Stream,StreamCount> dump_tracks{};
Dumpvalve::Event dump_event{};
Hook dump_hook;
using Dispatch=uint32_t(*)(void*,uint64_t,void*,void*,uint8_t);
using Resolve=uint32_t(*)(uint32_t);
Dispatch dispatch_orig=nullptr;Resolve resolve_hash=nullptr;
SRWLOCK lock=SRWLOCK_INIT;
std::atomic<unsigned> dump_events{0},dump_unknown{0},dump_samples{0},last_dump_root{0},dump_calls{0},dump_owner_misses{0};
__declspec(noinline) uint32_t on_dispatch(void* module,uint64_t ref,void* slot,void* params,uint8_t flag){
 // Native dumpvalve field (+0x34) has its own verified call site. The
 // same generic dispatcher is used by other effects; leave those alone.
 if(reinterpret_cast<uintptr_t>(_ReturnAddress())==base+DumpCallRva+5){
  uintptr_t vehicle=0,ecs=0;uint32_t raw=0;
  dump_calls.fetch_add(1,std::memory_order_relaxed);
  const auto driver=exhaust_entity(),model=exhaust_model();
  if(driver&&model&&readmem(reinterpret_cast<uintptr_t>(module)+0x40,&vehicle,sizeof(vehicle))&&
   readmem(vehicle+0xb0,&ecs,sizeof(ecs))&&readmem(ecs+0x9c,&raw,sizeof(raw))&&uint64_t(raw)+1==driver&&exhaust_entity()==driver&&exhaust_model()==model){
   const uint32_t root=resolve_hash(uint32_t(ref));
   last_dump_root.store(root,std::memory_order_relaxed);
   if(Dumpvalve::root_known(root)){
    AcquireSRWLockExclusive(&lock);dump_event={root,driver,model,GetTickCount64()};ReleaseSRWLockExclusive(&lock);
    dump_events.fetch_add(1,std::memory_order_relaxed);
   }else {AcquireSRWLockExclusive(&lock);dump_event={};ReleaseSRWLockExclusive(&lock);dump_unknown.fetch_add(1,std::memory_order_relaxed);}
  }else dump_owner_misses.fetch_add(1,std::memory_order_relaxed);
 }
 return dispatch_orig(module,ref,slot,params,flag);
}
std::atomic<unsigned> completed{0},samples{0};
void on_decode(const void* request){
 Request req{};Entry entry{};
 if(readmem(reinterpret_cast<uintptr_t>(request),&req,sizeof(req))&&req.stream>=0&&req.stream<int(StreamCount)){
  uint8_t packet[PacketBytes+2]{};uint64_t hash=0;
  const bool valid=req.channels==1&&req.drop<=960&&req.bytes>=4&&req.bytes<=sizeof(packet)&&
   readmem(base+EntriesRva+req.stream*sizeof(Entry),&entry,sizeof(entry))&&entry.state==4&&
   entry.slot>=0&&entry.slot<int(SlotCount)&&readmem(req.packet,packet,size_t(req.bytes));
  if(valid){
   const unsigned n=unsigned(req.bytes)-2;
   if((unsigned(packet[0])|(unsigned(packet[1])<<8))==n)hash=OpusPop::fingerprint(packet+2,n);
  }
  const auto model=tuned_model(),scope=pop_scope(),driver=tuned_entity(),now=GetTickCount64();
  const auto dumpModel=exhaust_model(),dumpDriver=exhaust_entity();
  const auto cfgRoot=dump_root_scope();
  if(cfgRoot){last_dump_root.store(cfgRoot,std::memory_order_relaxed);if(!Dumpvalve::root_known(cfgRoot))dump_unknown.fetch_add(1,std::memory_order_relaxed);}
  AcquireSRWLockExclusive(&lock);
  auto& t=tracks[req.stream];
  if(pop_drivers[req.stream]!=driver){t.reset();pop_drivers[req.stream]=driver;}
  if(!hash||!driver)t.reset();
  else {const auto stamp=pop_event_stamp();t.submit(hash,unsigned(req.bytes)-2,entry.slot,scope,model,now,stamp,downshift_pop(stamp));}
  if(!hash||!dumpDriver)dump_tracks[req.stream].reset();
  else {
   auto event=dump_event;
   if(cfgRoot&&Dumpvalve::root_known(cfgRoot)&&dumpModel&&dumpDriver&&
      (Dumpvalve::first(cfgRoot,hash)||dump_tracks[req.stream].root==cfgRoot)){
    event={cfgRoot,dumpDriver,dumpModel,now};
    last_dump_root.store(cfgRoot,std::memory_order_relaxed);
    if(dump_tracks[req.stream].root!=cfgRoot)dump_events.fetch_add(1,std::memory_order_relaxed);
   }
   dump_tracks[req.stream].submit(hash,unsigned(req.bytes)-2,entry.slot,event,dumpModel,dumpDriver,now);
  }
  ReleaseSRWLockExclusive(&lock);
 }
 decode_orig(request);
}
void on_results(){
 std::array<Entry,StreamCount> before{},after{};
 const bool read_before=readmem(base+EntriesRva,before.data(),sizeof(before));
 results_orig();
 uintptr_t mem=0;
 if(!read_before||!readmem(base+EntriesRva,after.data(),sizeof(after))||
  !readmem(base+MemoryRva,&mem,sizeof(mem))||mem<0x10000){
   AcquireSRWLockExclusive(&lock);for(auto& t:tracks)t.reset();for(auto& t:dump_tracks)t.reset();dump_event={};ReleaseSRWLockExclusive(&lock);return;
 }
 const auto model=tuned_model(),driver=tuned_entity(),now=GetTickCount64();
 const auto dumpModel=exhaust_model(),dumpDriver=exhaust_entity();
 AcquireSRWLockExclusive(&lock);
 for(size_t i=0;i<StreamCount;i++){
  auto& t=tracks[i];auto& d=dump_tracks[i];
  if(!t.pending&&!t.last&&!d.pending&&!d.last)continue;
  const auto& a=before[i];const auto& b=after[i];
  if(a.state<4||b.state<4){t.reset();d.reset();continue;}
  if(model!=t.model||!driver||driver!=pop_drivers[i])t.reset();if(!dumpModel||!dumpDriver||dumpModel!=d.model||dumpDriver!=d.entity)d.reset();
  if(!t.pending&&!d.pending)continue;
  if(a.state!=4||b.state!=5){if(a.state!=4||b.state!=4){t.reset();d.reset();}continue;}
  if(a.slot!=b.slot||b.slot<0||b.slot>=int(SlotCount)||b.bytes>960*4||b.bytes%4){t.reset();d.reset();continue;}
  uint8_t packet[PacketBytes]{};
  const auto bytes=t.pending?t.bytes:d.bytes;
  if((t.pending&&d.pending&&t.bytes!=d.bytes)||!readmem(mem+size_t(b.slot)*PacketBytes,packet,bytes)){t.reset();d.reset();continue;}
  const auto hash=OpusPop::fingerprint(packet,bytes);
  const bool pop=t.pending&&t.complete(hash,b.slot,model,now);
  const bool dump=d.pending&&d.complete(hash,b.slot,dumpModel,dumpDriver,now);
  if(pop==dump||!b.bytes)continue; // exactly one verified route
  const uintptr_t destination=mem+SlotCount*PacketBytes+size_t(b.slot)*SampleBytes;
  std::array<float,960> pcm{};
  if(!readmem(destination,pcm.data(),b.bytes)||!(pop?t.filter(pcm.data(),b.bytes/4):d.filter(pcm.data(),b.bytes/4))){t.reset();d.reset();continue;}
  // Refuse non-writable or out-of-region sample buffers. Never touch
  // the game's memory allocation, channel count, position, or state.
  MEMORY_BASIC_INFORMATION m{};
  if(!VirtualQuery(reinterpret_cast<void*>(destination),&m,sizeof(m))||m.State!=MEM_COMMIT||
   (m.Protect&(PAGE_GUARD|PAGE_NOACCESS))||!(m.Protect&(PAGE_READWRITE|PAGE_WRITECOPY))||
   destination<reinterpret_cast<uintptr_t>(m.BaseAddress)||
   destination-reinterpret_cast<uintptr_t>(m.BaseAddress)>m.RegionSize||
   b.bytes>m.RegionSize-(destination-reinterpret_cast<uintptr_t>(m.BaseAddress))){t.reset();d.reset();continue;}
  SIZE_T done=0;
  if(!WriteProcessMemory(GetCurrentProcess(),reinterpret_cast<void*>(destination),pcm.data(),b.bytes,&done)||done!=b.bytes){t.reset();d.reset();continue;}
  if(pop){completed.fetch_add(1,std::memory_order_relaxed);samples.fetch_add(b.bytes/4,std::memory_order_relaxed);
   if(!t.acknowledged&&t.event&&(t.event>>32)==driver-1&&uint32_t(now-uint32_t(t.event))<=QualyFlames::PopConfirmationMs&&
      std::any_of(pcm.begin(),pcm.begin()+b.bytes/4,[](float v){return std::abs(v)>.025f;})){
      t.acknowledged=true;confirm_pop_event(t.event,model);
   }
  }else dump_samples.fetch_add(b.bytes/4,std::memory_order_relaxed);
 }
 ReleaseSRWLockExclusive(&lock);
}
template<size_t N> bool chain(uintptr_t address,const uint8_t (&expected)[N]){
 uint8_t bytes[N]{};
 if(!readmem(address,bytes,N)||bytes[0]!=0xe9)return false;
 for(size_t i=5;i<N;i++)if(bytes[i]!=0xcc)return false;
 (void)expected;return true;
}
bool install(uintptr_t image,bool verified,bool dump_verified){
 if(!verified||!chain(image+DecodeRva,DecodeEntry)||!chain(image+ResultsRva,ResultsEntry))return false;
 base=image;
 if(!hooks[0].prepare(base+DecodeRva,reinterpret_cast<uintptr_t>(&on_decode),DecodeEntry,sizeof(DecodeEntry),true)||
 !hooks[1].prepare(base+ResultsRva,reinterpret_cast<uintptr_t>(&on_results),ResultsEntry,sizeof(ResultsEntry),true)){
  for(auto& h:hooks)h.discard();return false;
 }
 decode_orig=reinterpret_cast<Decode>(hooks[0].original);results_orig=reinterpret_cast<Results>(hooks[1].original);
 if(!commit_hooks(hooks,2)){for(auto& h:hooks)h.discard();return false;}
 uint8_t call[sizeof(DumpCall)]{},resolver[sizeof(ResolveEntry)]{};
 if(dump_verified&&readmem(base+DumpCallRva,call,sizeof(call))&&!memcmp(call,DumpCall,sizeof(call))&&
  readmem(base+ResolveRva,resolver,sizeof(resolver))&&!memcmp(resolver,ResolveEntry,sizeof(resolver))&&
  dump_hook.prepare(base+DispatchRva,reinterpret_cast<uintptr_t>(&on_dispatch),DispatchEntry,sizeof(DispatchEntry),false)){
  dispatch_orig=reinterpret_cast<Dispatch>(dump_hook.original);resolve_hash=reinterpret_cast<Resolve>(base+ResolveRva);
  if(commit_hooks(&dump_hook,1))log("Native dumpvalve event route installed; root and packet match required");
  else dump_hook.discard();
 }else dump_hook.discard();
 return true;
}
}
