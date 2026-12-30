// Native callback integration harness. The fixture is generated locally from
// original bank packets and is deliberately not distributed with the source.
#include "dsp/opus_pop_state.hpp"
#include "dsp/dumpvalve_state.hpp"
#include <atomic>
#include <cassert>
#include <cstring>
#include <fstream>
#include <iostream>
#include <vector>
#define __declspec(x)
static uintptr_t return_address=0;
static void* _ReturnAddress(){return reinterpret_cast<void*>(return_address);}
using SRWLOCK=int;
#define SRWLOCK_INIT 0
void AcquireSRWLockExclusive(SRWLOCK*){}
void ReleaseSRWLockExclusive(SRWLOCK*){}
static uint64_t clock_now=100,model=7,entity=10,scope=7;
uint64_t GetTickCount64(){return clock_now;}
uint64_t tuned_model(){return model;}
uint64_t tuned_entity(){return entity;}
uint64_t pop_scope(){return scope;}
uint64_t exhaust_model(){return model;}
uint64_t exhaust_entity(){return entity;}
static uint32_t config_root=0;
uint32_t dump_root_scope(){return config_root;}
static unsigned confirmations=0;
uint64_t pop_event_stamp(){return scope?((entity-1)<<32)|100:0;}
void confirm_pop_event(uint64_t stamp,uint64_t m){assert(stamp==((entity-1)<<32|100)&&m==model);++confirmations;}
void log(const char*){}
struct Hook{uintptr_t original=0;bool prepare(uintptr_t,uintptr_t,const uint8_t*,size_t,bool){return false;}void discard(){}};
bool commit_hooks(Hook*,size_t){return false;}
using SIZE_T=size_t;
struct MEMORY_BASIC_INFORMATION{void* BaseAddress;size_t RegionSize;unsigned State,Protect;};
constexpr unsigned MEM_COMMIT=1,PAGE_GUARD=2,PAGE_NOACCESS=4,PAGE_READWRITE=8,PAGE_WRITECOPY=16;
static uintptr_t memory_base=0;
static size_t memory_size=0;
static bool writable=true;
size_t VirtualQuery(void* p,MEMORY_BASIC_INFORMATION* i,size_t){
 if(!writable||uintptr_t(p)<memory_base||uintptr_t(p)>=memory_base+memory_size)return 0;
 *i={reinterpret_cast<void*>(memory_base),memory_size,MEM_COMMIT,PAGE_READWRITE};return sizeof(*i);
}
void* GetCurrentProcess(){return nullptr;}
bool WriteProcessMemory(void*,void* out,const void* in,size_t n,size_t* done){
 memcpy(out,in,n);*done=n;return true;
}
bool readmem(uintptr_t,void*,size_t);
#include "dsp/opus_pop_hooks.hpp"
using namespace NativeOpusPop;
static std::array<Entry,StreamCount> entries{};
static std::vector<uint8_t> memory(SlotCount*(PacketBytes+SampleBytes));
static std::array<uint8_t,0x80> module{};
static std::array<uint8_t,0xc0> vehicle{};
static std::array<uint8_t,0xa0> ecs{};
bool readmem(uintptr_t a,void* out,size_t n){
 if(a>=base+EntriesRva&&a-base-EntriesRva+n<=sizeof(entries)){
  memcpy(out,reinterpret_cast<uint8_t*>(entries.data())+a-base-EntriesRva,n);return true;
 }
 if(a==base+MemoryRva&&n==sizeof(uintptr_t)){memcpy(out,&memory_base,n);return true;}
 if(a<0x10000)return false;
 memcpy(out,reinterpret_cast<void*>(a),n);return true;
}
void mock_decode(const void* v){
 auto& r=*static_cast<const Request*>(v);auto slot=entries[r.stream].slot;
 memcpy(memory.data()+slot*PacketBytes,reinterpret_cast<void*>(r.packet+2),r.bytes-2);
 std::array<float,960> pcm{};pcm.fill(.3f);
 memcpy(memory.data()+SlotCount*PacketBytes+slot*SampleBytes,pcm.data(),sizeof(pcm));
}
void mock_results(){for(auto& e:entries)if(e.state==4){e.state=5;e.bytes=960*4;}}
uint32_t root=0;
uint32_t mock_resolve(uint32_t){return root;}
uint32_t mock_dispatch(void*,uint64_t,void*,void*,uint8_t){return 123;}
std::vector<uint8_t> packet(std::ifstream& f){
 uint16_t n=0;f.read(reinterpret_cast<char*>(&n),2);assert(f&&n>=2&&n<=640);
 std::vector<uint8_t> b(n+2);memcpy(b.data(),&n,2);f.read(reinterpret_cast<char*>(b.data()+2),n);assert(f);return b;
}
float submit(const std::vector<uint8_t>& p,int stream,int slot,int ch=1){
 entries[stream]={4,0,slot};Request r{};r.packet=uintptr_t(p.data());r.bytes=p.size();r.stream=stream;r.channels=ch;
 ++clock_now;on_decode(&r);on_results();float result;
 memcpy(&result,memory.data()+SlotCount*PacketBytes+slot*SampleBytes+959*sizeof(float),4);return result;
}
int main(int argc,char** argv){
 assert(argc==2);std::ifstream f(argv[1],std::ios::binary);f.read(reinterpret_cast<char*>(&root),4);
 auto p1=packet(f),p2=packet(f),d1=packet(f),d2=packet(f);assert(f);
 base=0x100000000ull;memory_base=uintptr_t(memory.data());memory_size=memory.size();
 decode_orig=mock_decode;results_orig=mock_results;resolve_hash=mock_resolve;dispatch_orig=mock_dispatch;
 assert(submit(p1,0,0)==.3f);submit(p2,0,1);assert(completed==1&&samples==960&&confirmations==1);
 on_results();assert(completed==1);
 scope=0;assert(submit(p1,1,2)==.3f);assert(submit(p2,1,3)==.3f);
 assert(submit(p1,2,4,2)==.3f);assert(submit(p2,2,5,2)==.3f);
 uintptr_t v=uintptr_t(vehicle.data()),e=uintptr_t(ecs.data());uint32_t id=9;
 memcpy(module.data()+0x40,&v,8);memcpy(vehicle.data()+0xb0,&e,8);memcpy(ecs.data()+0x9c,&id,4);
 return_address=base+DumpCallRva;assert(on_dispatch(module.data(),0,nullptr,nullptr,0)==123);assert(dump_events==0);
 return_address+=5;assert(on_dispatch(module.data(),0,nullptr,nullptr,0)==123);assert(dump_events==1);
 assert(submit(d1,3,6)==.3f);float gain=submit(d2,3,7);assert(gain>.59f&&gain<=.598579f);assert(dump_samples==960);
 dump_event={};config_root=root;assert(submit(d1,6,12)==.3f);assert(submit(d2,6,13)>.59f);assert(dump_samples==1920);config_root=0;
 entity=11;assert(submit(d1,4,8)==.3f);assert(submit(d2,4,9)==.3f);assert(dump_samples==1920);
 entity=10;scope=7;assert(submit(p1,5,10)==.3f);writable=false;assert(submit(p2,5,11)==.3f);assert(completed==1);
 std::cout<<"PASS: actual packet fingerprints, native callbacks, original call, exact-once output, wrong event/driver/stereo/writable guards.\n";
}
