#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <intrin.h>
#include <atomic>
#include <filesystem>
#include <fstream>
#include <unordered_map>
#include <unordered_set>
#include <string>
#include <sstream>
#include <vector>
#include <cstdio>
#include "hooks.hpp"
#include "instance_hooks.hpp"
#include "stock_rel_guard.hpp"
#include "dsp.hpp"
#include "cleanmix.hpp"
#include "engine_balance.hpp"
#include "road_owners.hpp"
#include "exhaust_calibration.hpp"
#include "vehicle_polish.hpp"
#include "voice_cache.hpp"
#include "cache_exhaust.hpp"
#include "cache_families.hpp"
#include "opus_pop_state.hpp"
#include "dumpvalve_state.hpp"
extern "C" {uintptr_t getGameBase();void logLine(const char*);void scriptRegister(HMODULE,void(*)());void scriptWait(DWORD);}
namespace {
constexpr uintptr_t QUEUE=0x785D0, UPDATE=0x78120, RING=0x4E64F00;
constexpr DWORD BUILD=0x6AF783D4;
constexpr uint8_t EXPECTED[]={0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54};
using QueueFn=void(*)(void*,const void*);
using UpdateFn=void(*)(void*);
using RingFn=uint32_t(*)(void*,const int16_t*,uint32_t,uint32_t,uint8_t);
QueueFn queue_orig=nullptr;UpdateFn update_orig=nullptr;RingFn ring_orig=nullptr;
Hook hooks[3];HMODULE self_module=nullptr;std::atomic<bool> started{false};
std::atomic<unsigned> matches{0},processed{0},queue_calls{0},ring_calls{0};thread_local void* active=nullptr;
void log(const char* msg){char b[2048];sprintf_s(b,"[QualyDSP] %s",msg);logLine(b);}
// Optional documented ViceHook compatibility export (VISE). Resolve
// dynamically so older bridge releases without UI support still load.
void profile_notice(int db) {
 const char* message=db==3?"Qualy Exhaust Boost - CUTE":db==5?"Qualy Exhaust Boost - SPORT":db==8?"Qualy Exhaust Boost - FULL POWER":"Qualy Exhaust Boost - OFF";
 auto m=GetModuleHandleW(L"ViceHook.dll");
 using Notify=void(*)(const char*);
 auto f=m?reinterpret_cast<Notify>(GetProcAddress(m,"showNotification")):nullptr;
 if(f)f(message);
 log(message);
}

struct Pair{uint64_t a,b;bool operator==(const Pair& p)const{return a==p.a&&b==p.b;}};
struct Hash{size_t operator()(Pair p)const{return static_cast<size_t>(p.a^(p.b+0x9e3779b97f4a7c15ULL+(p.a<<6)+(p.a>>2)));}};
std::unordered_map<Pair,Kind,Hash> catalog;
Settings settings;
GranularSettings granular_settings;
std::unordered_map<uint64_t,Kind> granular;
std::unordered_set<uint64_t> super_catalog,body_catalog,bus_catalog;
bool clean_mix=true;
bool native_turbo_enabled=true,instance_mode=false,cabin_enabled=true;
int native_turbo_db=4;bool neutral_rel=false;
std::atomic<int> vehicle_gain_db{8};bool vehicle_eq=true;
std::atomic<uint64_t> model_eq_samples{0},native_tone_samples{0},cache_samples{0};
std::atomic<unsigned> road_scope_misses{0},road_owner_misses{0},voice_tag_misses{0};
struct RoadPacket {std::vector<uint32_t> banks;uint32_t rate=0;};
std::unordered_map<uint64_t,RoadPacket> road_catalog;
std::unordered_map<uint64_t,std::unordered_set<uint32_t>> road_models;
std::atomic<unsigned> road_matches{0},road_samples{0},pop_matches{0},pop_samples{0};
std::atomic<uint64_t> balanced_samples{0};
std::unordered_map<uint64_t,uint32_t> pop_catalog,turbo_catalog;
std::atomic<unsigned> turbo_matches{0},turbo_samples{0};
uint64_t turbo_scope(){
 auto mod=GetModuleHandleW(L"ShiftPopBang.asi");if(!mod)return 0;
 using Fn=uint64_t(*)();auto get=reinterpret_cast<Fn>(GetProcAddress(mod,"QualyTurboScope"));
 return get?get():0;
}
uint64_t pop_scope(){
 auto mod=GetModuleHandleW(L"ShiftPopBang.asi");if(!mod)return 0;
 using Fn=uint64_t(*)();auto get=reinterpret_cast<Fn>(GetProcAddress(mod,"QualyPopScope"));
 return get?get():0;
}
std::atomic<uint64_t> last_road_model{0};
uint64_t tuned_model(){
 auto mod=GetModuleHandleW(L"ShiftPopBang.asi");if(!mod)return 0;
 using Fn=uint64_t(*)();auto get=reinterpret_cast<Fn>(GetProcAddress(mod,"QualyTunedModel"));
 return get?get():0;
}
uint64_t exhaust_model(){
 auto mod=GetModuleHandleW(L"ShiftPopBang.asi");if(!mod)return 0;
 using Fn=uint64_t(*)();auto get=reinterpret_cast<Fn>(GetProcAddress(mod,"QualyExhaustModel"));
 return get?get():tuned_model(); // backwards compatibility
}
uint64_t tuned_entity(){
 auto mod=GetModuleHandleW(L"ShiftPopBang.asi");if(!mod)return 0;
 using Fn=uint64_t(*)();auto get=reinterpret_cast<Fn>(GetProcAddress(mod,"QualyTunedEntity"));
 return get?get():0;
}
uint64_t exhaust_entity(){
 auto mod=GetModuleHandleW(L"ShiftPopBang.asi");if(!mod)return 0;
 using Fn=uint64_t(*)();auto get=reinterpret_cast<Fn>(GetProcAddress(mod,"QualyExhaustEntity"));
 return get?get():0;
}
unsigned active_exhaust_models(uint64_t* models,unsigned capacity){
 auto mod=GetModuleHandleW(L"ShiftPopBang.asi");if(!mod)return 0;
 using Fn=unsigned(*)(uint64_t*,unsigned);auto get=reinterpret_cast<Fn>(GetProcAddress(mod,"QualyActiveExhaustModels"));
 return get?get(models,capacity):0;
}
uint32_t dump_root_scope(){
 auto mod=GetModuleHandleW(L"ShiftPopBang.asi");if(!mod||!native_turbo_enabled)return 0;
 using Fn=uint32_t(*)();auto get=reinterpret_cast<Fn>(GetProcAddress(mod,"QualyDumpRoot"));return get?get():0;
}
void confirm_pop(uint64_t driver,uint64_t model){
 auto mod=GetModuleHandleW(L"ShiftPopBang.asi");if(!mod)return;
 using Fn=void(*)(uint64_t,uint64_t);auto f=reinterpret_cast<Fn>(GetProcAddress(mod,"QualyConfirmPop"));if(f)f(driver,model);
}
uint64_t pop_event_stamp(){
 auto mod=GetModuleHandleW(L"ShiftPopBang.asi");if(!mod)return 0;
 using Fn=uint64_t(*)();auto f=reinterpret_cast<Fn>(GetProcAddress(mod,"QualyPopEventStamp"));return f?f():0;
}
void confirm_pop_event(uint64_t stamp,uint64_t model){
 auto mod=GetModuleHandleW(L"ShiftPopBang.asi");if(!mod||!stamp)return;
 using Fn=void(*)(uint64_t,uint64_t);auto f=reinterpret_cast<Fn>(GetProcAddress(mod,"QualyConfirmPopEvent"));if(f)f(stamp,model);
}
bool downshift_pop(uint64_t stamp){
 auto mod=GetModuleHandleW(L"ShiftPopBang.asi");if(!mod||!stamp)return false;
 using Fn=bool(*)(uint64_t);auto f=reinterpret_cast<Fn>(GetProcAddress(mod,"QualyDownshiftPop"));return f&&f(stamp);
}
#include "opus_pop_hooks.hpp"
std::atomic<unsigned> body_grains{0};
std::atomic<unsigned> high_rpm_grains{0};
float super_spark(){
 auto module=GetModuleHandleW(L"ShiftPopBang.asi");
 if(!module)return 0.f;
 using GetAmount=float(*)();
 auto get=reinterpret_cast<GetAmount>(GetProcAddress(module,"QualySuperRpm"));
 if(!get)return 0.f;
 float v=get();
 return std::isfinite(v)?std::clamp(v,0.f,1.f):0.f;
}
float vehicle_rpm(){
 auto mod=GetModuleHandleW(L"ShiftPopBang.asi");if(!mod)return 0.f;
 using Fn=float(*)();auto get=reinterpret_cast<Fn>(GetProcAddress(mod,"QualyVehicleRpm"));
 float v=get?get():0.f;return std::isfinite(v)?std::clamp(v,0.f,1.f):0.f;
}
std::atomic<unsigned> granular_matches{0},granular_samples{0},bike_matches{0},bike_samples{0};
struct BikeWave{Kind kind;uint32_t rate;};
std::unordered_map<uint64_t,BikeWave> bike_catalog;
float bike_makeup=1.f;
uint64_t hash(const uint8_t* p){uint64_t h=0xcbf29ce484222325ULL;for(int i=0;i<2048;i++)h=(h^p[i])*0x100000001b3ULL;return h;}
bool load_catalog(){
 wchar_t path[32768];DWORD n=GetModuleFileNameW(self_module,path,32768);if(!n||n==32768)return false;
 auto dir=std::filesystem::path(path).parent_path()/L"QualyDSP";
 auto ini=dir/L"QualyDSP.ini";
 clean_mix=GetPrivateProfileIntW(L"Timbre",L"CleanMix",1,ini.c_str())!=0;
 native_turbo_enabled=GetPrivateProfileIntW(L"Turbo",L"Enabled",1,ini.c_str())!=0;
 native_turbo_db=std::clamp(int(GetPrivateProfileIntW(L"Turbo",L"GainDb",6,ini.c_str())),0,6);
 instance_mode=GetPrivateProfileIntW(L"NativeInstance",L"Enabled",0,ini.c_str())!=0;
 cabin_enabled=GetPrivateProfileIntW(L"Cabin",L"Enabled",1,ini.c_str())!=0;
 if(instance_mode){neutral_rel=StockRel::neutral(dir.parent_path().parent_path()/L"mods/audio/config/sounds_common.dat166.rel");if(!neutral_rel)log("Instance mix OFF: DAT166 absent or existing wave gains not neutral");}
 vehicle_eq=GetPrivateProfileIntW(L"VehicleEQ",L"Enabled",1,ini.c_str())!=0;
 vehicle_gain_db=std::clamp(int(GetPrivateProfileIntW(L"VehicleEQ",L"ProfileGainDb",8,ini.c_str())),0,8);
 NativeInstance::qualityPCMCAP.store(std::clamp(int(GetPrivateProfileIntW(L"NativeInstance",L"PCMCapDb",8,ini.c_str())),0,8));
 PopTuning::extraCenti.store(PopTuning::defaultCenti);
 wchar_t profile[64]{};GetPrivateProfileStringW(L"DSP",L"Profile",L"Sport",profile,64,ini.c_str());
 if(!_wcsicmp(profile,L"Forte"))settings=Settings::db(8,3,-1);
 else if(!_wcsicmp(profile,L"Custom")){
    auto val=[&](const wchar_t* key,int def){return static_cast<int>(GetPrivateProfileIntW(L"DSP",key,def,ini.c_str()));};
    settings=Settings::db(static_cast<float>(val(L"GainDb",6)),static_cast<float>(val(L"BassDb",2)),static_cast<float>(val(L"CeilingDb",-1)));
 }
 else settings=Settings::db(6,2,-1);
 auto fpath=dir/L"catalog.tsv";
 std::error_code ec;auto bytes=std::filesystem::file_size(fpath,ec);if(ec||!bytes||bytes>32*1024*1024)return false;
 std::ifstream in(fpath);std::string line;if(!std::getline(in,line)||line!="QUALY_XMA_PAIRS_V1")return false;
 while(std::getline(in,line)){
  std::istringstream ss(line);uint64_t a,b;char k;std::string extra;
  if(!(ss>>std::hex>>a>>b>>k)||(ss>>extra))return false;
  Kind kind=k=='a'?Kind::Accel:k=='d'?Kind::Decel:k=='i'?Kind::Idle:Kind::None;
  if(kind==Kind::None||!catalog.emplace(Pair{a,b},kind).second)return false;
 }
 // A new installation can use continuous exhaust only, with no legacy pair DSP.
 // Preserve the previously working profile and pair catalog verbatim.
 wchar_t mode[64]{};GetPrivateProfileStringW(L"Granular",L"Profile",L"Competicao",mode,64,ini.c_str());
 int gain=10,bass=3;
 if(!_wcsicmp(mode,L"Original")){gain=0;bass=0;}
 else if(!_wcsicmp(mode,L"Esportivo")){gain=7;bass=2;}
 else if(!_wcsicmp(mode,L"Diretao")){gain=14;bass=5;}
 else if(!_wcsicmp(mode,L"Personalizado")){
 gain=static_cast<int>(GetPrivateProfileIntW(L"Granular",L"GainDb",10,ini.c_str()));
 bass=static_cast<int>(GetPrivateProfileIntW(L"Granular",L"BassDb",3,ini.c_str()));}
 granular_settings=GranularSettings::db(static_cast<float>(gain),static_cast<float>(bass));
 if(gain==0&&bass==0&&GetPrivateProfileIntW(L"Timbre",L"Metallic",0,ini.c_str())!=0){
  granular_settings=exhaust_timbre();
  log("QualyExhaustBoost 1.0: individual model eq and rpm | native split owners v7 | clean headroom v1 | retained voice v2 | fleet audio scope | verified packet bridge | instance mix v36 physical source dispatch | native wave recovery v2");
 }
 std::ifstream extra(dir/L"granular.tsv");
 if(!std::getline(extra,line)||line!="QUALY_GRANULAR_V1")return false;
 while(std::getline(extra,line)){
  std::istringstream ss(line);uint64_t key;char k;std::string trailing;
  if(!(ss>>std::hex>>key>>k)||(ss>>trailing))return false;
  Kind kind=k=='a'?Kind::Accel:k=='d'?Kind::Decel:k=='i'?Kind::Idle:Kind::None;
  if(kind==Kind::None||!granular.emplace(key,kind).second)return false;
 }
 std::ifstream super(dir/L"super.tsv");
 if(std::getline(super,line)&&line=="QUALY_SUPER_V1"){
  bool good=true;std::unordered_set<uint64_t> verified;
  while(std::getline(super,line)){
   std::istringstream row(line);uint64_t key;std::string tail;
   if(!(row>>std::hex>>key)||(row>>tail)||!granular.count(key)||granular.at(key)!=Kind::Accel||!verified.insert(key).second){good=false;break;}
  }
  if(good)super_catalog=std::move(verified);
 }
 {char msg[160];sprintf_s(msg,"Performance engine high-RPM packets: %zu",super_catalog.size());log(msg);}
 std::ifstream body(dir/L"body.tsv");
 if(std::getline(body,line)&&line=="QUALY_BODY_V1"){
  bool good=true;std::unordered_set<uint64_t> verified;
  while(std::getline(body,line)){
   std::istringstream row(line);uint64_t key;std::string tail;
   if(!(row>>std::hex>>key)||(row>>tail)||!granular.count(key)||granular.at(key)!=Kind::Accel||!verified.insert(key).second){good=false;break;}
  }
  if(good)body_catalog=std::move(verified);
 }
 {char msg[160];sprintf_s(msg,"Body balance packets: %zu (Tempesta reference excluded)",body_catalog.size());log(msg);}
 std::ifstream bus(dir/L"bus.tsv");
 if(std::getline(bus,line)&&line=="QUALY_BUS_V1"){
  bool good=true;std::unordered_set<uint64_t> verified;
  while(std::getline(bus,line)){
   std::istringstream row(line);uint64_t key;std::string tail;
   if(!(row>>std::hex>>key)||(row>>tail)||!verified.insert(key).second){good=false;break;}
  }
  if(good)bus_catalog=std::move(verified);
 }
 {char msg[160];sprintf_s(msg,"Excluded bus-bank packets: %zu; clean mix=%d",bus_catalog.size(),clean_mix);log(msg);}
 std::ifstream road(dir/L"road.tsv");
 if(std::getline(road,line)&&line=="QUALY_ROAD_V1"){
  bool good=true;std::unordered_map<uint64_t,RoadPacket> packets;
  std::unordered_map<uint64_t,std::unordered_set<uint32_t>> models;
  while(std::getline(road,line)){
   std::istringstream row(line);uint64_t key;uint32_t bank,rate;std::string tail;
   if(line.rfind("model ",0)==0){std::string marker;if(!(row>>marker>>std::hex>>key>>bank)||(row>>tail)||!key||!bank){good=false;break;}models[key].insert(bank);}
   else {
    if(!(row>>std::hex>>key>>bank>>std::dec>>rate)||(row>>tail)||rate<16000||rate>48000){good=false;break;}
    auto& packet=packets[key];
    if((packet.rate&&packet.rate!=rate)||std::find(packet.banks.begin(),packet.banks.end(),bank)!=packet.banks.end()){good=false;break;}
    packet.rate=rate;packet.banks.push_back(bank);
   }
  }
  if(good){road_catalog=std::move(packets);road_models=std::move(models);}
 }
 {std::unordered_set<uint32_t> covered;size_t shared=0,models=0;
  for(const auto& row:road_catalog){for(auto bank:row.second.banks)covered.insert(bank);if(row.second.banks.size()>1)++shared;}
  for(const auto& model:road_models)for(auto bank:model.second)if(covered.count(bank)){++models;break;}
  char msg[220];sprintf_s(msg,"Tuned road: %zu acceleration packets (%zu shared), %zu banks, %zu/%zu models with catalog packets",road_catalog.size(),shared,covered.size(),models,road_models.size());log(msg);
 }
 std::ifstream pop_file(dir/L"pop.tsv");
 if(std::getline(pop_file,line)&&line=="QUALY_POP_V1"){
  std::unordered_map<uint64_t,uint32_t> verified;bool good=true;
  while(std::getline(pop_file,line)){
   std::istringstream row(line);uint64_t key;uint32_t rate;std::string tail;
   if(!(row>>std::hex>>key>>std::dec>>rate)||(row>>tail)||rate<16000||rate>48000||!verified.emplace(key,rate).second){good=false;break;}
  }
  if(good)pop_catalog=std::move(verified);
 }
 {char msg[120];sprintf_s(msg,"Alternate pop wave packets: %zu",pop_catalog.size());log(msg);}
 log(native_turbo_enabled?"Turbo: main instance release-gated route requested":"Turbo: disabled");
 int bike_db=std::clamp(int(GetPrivateProfileIntW(L"Timbre",L"BikeGainDb",0,ini.c_str())),0,8);
 if(bike_db){
  std::ifstream bike(dir/L"bike.tsv");
  std::unordered_map<uint64_t,BikeWave> verified;
  unsigned waves=0;bool good=bool(std::getline(bike,line))&&line=="QUALY_BIKE_V1";
  while(good&&std::getline(bike,line)){
   if(line.rfind("wave ",0)==0){if(line.size()!=22){good=false;break;}++waves;continue;}
   std::istringstream ss(line);uint64_t key;char k;uint32_t rate;std::string rest;
   if(!(ss>>std::hex>>key>>k>>std::dec>>rate)||(ss>>rest)||rate<16000||rate>48000){good=false;break;}
   Kind kind=k=='a'?Kind::Accel:k=='d'?Kind::Decel:k=='i'?Kind::Idle:Kind::None;
   if(kind==Kind::None||!verified.emplace(key,BikeWave{kind,rate}).second){good=false;break;}

  }
  if(good&&waves&&!verified.empty()){
   bike_catalog=std::move(verified);bike_makeup=std::pow(10.f,bike_db/20.f);
   char msg[160];sprintf_s(msg,"Double T/FCR: %zu verified exhaust packets, dedicated +%d dB PCM route",bike_catalog.size(),bike_db);log(msg);
  }else log("Double T/FCR: incomplete dedicated catalog; PCM gain bypassed");
 }
 return !granular.empty()||!road_catalog.empty()||!bike_catalog.empty()||!pop_catalog.empty()||!turbo_catalog.empty();
}
template<class T> T field(const void* p,size_t off){T v;std::memcpy(&v,static_cast<const uint8_t*>(p)+off,sizeof(v));return v;}
struct Match{Kind kind=Kind::None;bool continuous=false;bool bike=false;uint32_t rate=32000;float spark=0.f;bool fullBody=false;uint32_t roadBank=0;uint64_t popModel=0;RoadOwners roadOwners{};uint8_t calibration=ExhaustCalibration::Unknown;CacheExhaust::F cacheFamily=CacheExhaust::F::Unknown;};
Match identify(const void* obj,const void* req){
 const auto rate=field<uint32_t>(obj,0xc);
 if(rate<16000||rate>48000||field<uint32_t>(obj,0x2004)!=1)return {};
 uintptr_t data=field<uintptr_t>(req,0);uint32_t bytes=field<uint32_t>(req,16);
 if(!data||data%2048||bytes<2048||bytes%2048||bytes>32*1024*1024)return {};
 size_t n=bytes/2048;Kind kind=Kind::None;uint8_t packet[2048];bool all=true;
 // Turbo is handled only by the verified native dumpvalve event/Opus path.
 // Scope a recognized pop packet to our own recent event and the current
 // tuned vehicle. Refuse mixed/unrecognized requests, preserving stock PCM.
 if(!pop_catalog.empty()&&n<=1024&&clean_mix){
  const auto model=pop_scope();
  if(model){
   bool valid=true;
   for(size_t i=0;i<n;++i){
    if(!readmem(data+i*2048,packet,sizeof(packet))){valid=false;break;}
    const auto key=hash(packet);auto it=pop_catalog.find(key);
    if(it==pop_catalog.end()||it->second!=rate||bus_catalog.count(key)){valid=false;break;}
   }
   if(valid){pop_matches.fetch_add(1,std::memory_order_relaxed);return {Kind::Pop,false,false,rate,0.f,false,0,model};}
  }
 }
 // Dedicated motorcycle catalog requires every packet to agree on class
 // and the sample rate observed in its own original AWC header.
 if(!bike_catalog.empty()&&n<=1024){
  bool valid=true;ExhaustCalibration::Consensus cal;
  for(size_t i=0;i<n;++i){
   if(!readmem(data+i*2048,packet,sizeof(packet))){valid=false;break;}
   auto key=hash(packet);if(bus_catalog.count(key)){valid=false;break;}
   auto it=bike_catalog.find(key);
   if(it==bike_catalog.end()||it->second.rate!=rate||(kind!=Kind::None&&it->second.kind!=kind)){valid=false;break;}
   kind=it->second.kind;cal.add(key);
  }
  if(valid&&kind!=Kind::None){Match m{kind,true,true,rate};m.calibration=cal.get();return m;}
 }
 // Route only complete requests from the same proven acceleration bank,
 // including XMA streams without the 32 kHz granular tag.
 if(!road_catalog.empty()&&n<=1024&&clean_mix&&granular_settings.accelBody>0.f){
  // The same acceleration packet can be shared by multiple proven road
  // banks. Intersect ownership across the whole XMA request, then select
  // a bank belonging to the currently tuned vehicle.
  RoadOwners common{};bool matched=true;ExhaustCalibration::Consensus cal;
  for(size_t i=0;i<n;i++){
   if(!readmem(data+i*2048,packet,sizeof(packet))){matched=false;break;}
   auto key=hash(packet);if(bus_catalog.count(key))return {};
   auto it=road_catalog.find(key);
   if(it==road_catalog.end()||it->second.rate!=rate){matched=false;break;}
   cal.add(key);const auto& banks=it->second.banks;
   if(!(i==0?common.add(banks):common.intersect(banks))){matched=false;break;}
  }
  if(matched&&common.count){
   // Ownership may not be known yet at queue time. Store the whole
   // intersection, and resolve it against the driver on each PCM write.
   road_matches.fetch_add(1,std::memory_order_relaxed);
   Match m{Kind::Accel,true,false,rate,0.f,true,common.banks[0]};m.roadOwners=common;m.calibration=cal.get();return m;
  }
 }
 if(rate!=32000)return {};
 kind=Kind::None;
 // A granular request may contain just one XMA packet. Require every packet
 // to be independently classified, and all to agree. No partial match.
 if(n<=1024){
  bool exclusive=!super_catalog.empty(),body=!body_catalog.empty();ExhaustCalibration::Consensus cal;CacheExhaust::Consensus cacheFamily;
  for(size_t i=0;i<n;i++){
   if(!readmem(data+i*2048,packet,sizeof(packet))){all=false;break;}
   auto key=hash(packet);if(bus_catalog.count(key))return {};auto it=granular.find(key);
   exclusive=exclusive&&super_catalog.count(key)!=0;
   body=body&&body_catalog.count(key)!=0;
   if(it==granular.end()||(kind!=Kind::None&&it->second!=kind)){all=false;break;}
   kind=it->second;cal.add(key);cacheFamily.add(CacheFamilies::find(key));
  }
  if(all&&kind!=Kind::None){
   float spark=exclusive&&kind==Kind::Accel&&granular_settings.brilliance>0.f?super_spark():0.f;
   if(spark>0.f)high_rpm_grains.fetch_add(1,std::memory_order_relaxed);
   body=body&&kind==Kind::Accel;
   if(body)body_grains.fetch_add(1,std::memory_order_relaxed);
   Match m{kind,true,false,rate,spark,body};m.calibration=cal.get();m.cacheFamily=cacheFamily.get();return m;
  }
 }
 // Existing proven pop / pair path unchanged.
 if(n<2)return {};
 kind=Kind::None;uint8_t pair[4096];
 for(size_t i:{size_t(0),(n-2)/2,n-2}){
  if(!readmem(data+i*2048,pair,sizeof(pair)))return {};
  auto it=catalog.find(Pair{hash(pair),hash(pair+2048)});
  if(it==catalog.end()||(kind!=Kind::None&&it->second!=kind))return {};
  kind=it->second;
 }
 if(!bus_catalog.empty()){
  if(n>1024)return {};
  for(size_t i=0;i<n;++i)if(!readmem(data+i*2048,packet,sizeof(packet))||bus_catalog.count(hash(packet)))return {};
 }
 return {kind,false};
}
struct Slot{Kind kind=Kind::None;Dsp dsp{};int32_t number=-1;bool continuous=false;GranularDsp gdsp{};bool bike=false;uint32_t rate=32000;float spark=0.f;bool fullBody=false;CleanMix clean{};uint32_t roadBank=0;uint64_t popModel=0;EngineBalance balance{};RoadOwners roadOwners{};uint8_t calibration=ExhaustCalibration::Unknown;uint64_t generation=0;RoadSelection bound{};CacheExhaust::F cacheFamily=CacheExhaust::F::Unknown;};
struct Voice{void* key=nullptr;Slot slots[2];};
LiveVoiceCache<Voice> voices{}; VoiceGeneration slotGeneration{}; SRWLOCK lock=SRWLOCK_INIT;
void on_queue(void* obj,const void* req){
 queue_calls.fetch_add(1,std::memory_order_relaxed);
 if(!obj||!req){queue_orig(obj,req);return;}
 unsigned place=field<uint32_t>(obj,0x1ffc)&1;
 // Must be an empty record, per XMA object contract.
 bool vacant=field<int32_t>(obj,0x1f68+place*0x48)<0;
 Match m=vacant?identify(obj,req):Match{};Kind k=m.kind;
 queue_orig(obj,req);
 int32_t num=field<int32_t>(obj,0x1f68+place*0x48);
 // Refusal leaves the slot empty; never tag it.
 if(!vacant||num<0||(field<uint32_t>(obj,0x1ffc)&1)==place)return;
 AcquireSRWLockExclusive(&lock);
 auto* v=voices.record(obj,k!=Kind::None);
 if(v){
 v->slots[place]=Slot{k,Dsp{},num,m.continuous,GranularDsp{},m.bike,m.rate,m.spark,m.fullBody,CleanMix{},m.roadBank,m.popModel};
 v->slots[place].roadOwners=m.roadOwners;v->slots[place].calibration=m.calibration;v->slots[place].cacheFamily=m.cacheFamily;v->slots[place].generation=slotGeneration.issue();}
 ReleaseSRWLockExclusive(&lock);
 if(m.continuous)granular_matches.fetch_add(1,std::memory_order_relaxed);
 if(m.bike)bike_matches.fetch_add(1,std::memory_order_relaxed);
 if(k!=Kind::None&&matches.fetch_add(1)==0)log("exhaust packet pair match accepted");
}
void on_update(void* obj){
 void* old=active;active=obj;update_orig(obj);active=old;
 if(!obj)return;
 AcquireSRWLockExclusive(&lock);
 if(auto* v=voices.find(obj)){
  for(unsigned i=0;i<2;++i){
   int32_t n=-1;
   if(!readmem(reinterpret_cast<uintptr_t>(obj)+0x1f68+i*0x48,&n,sizeof(n))||n<0||n!=v->slots[i].number)v->slots[i]=Slot{};
  }
  if(v->slots[0].kind==Kind::None&&v->slots[1].kind==Kind::None)voices.erase(obj);
 }
 ReleaseSRWLockExclusive(&lock);
}
uint32_t on_ring(void* ring,const int16_t* in,uint32_t bytes,uint32_t reader,uint8_t counts){
 void* obj=active;
 if(obj)ring_calls.fetch_add(1,std::memory_order_relaxed);
 if(!obj||reinterpret_cast<uintptr_t>(ring)!=reinterpret_cast<uintptr_t>(obj)+0x10||
 !in||!bytes||bytes%2||bytes>8192||reader!=0||counts!=1)return ring_orig(ring,in,bytes,reader,counts);
 unsigned place=field<uint32_t>(obj,0x1ff8)&1;
 int32_t num=field<int32_t>(obj,0x1f68+place*0x48);
 if(num<0)return ring_orig(ring,in,bytes,reader,counts);
 Kind k=Kind::None;Dsp state{};GranularDsp gs{};CleanMix cs{};EngineBalance eb{};RoadOwners owners{};RoadSelection priorOwner{};uint8_t calibration=ExhaustCalibration::Unknown;uint32_t selectedBank=0;uint64_t selectedModel=0,generation=0;bool continuous=false,bike=false;uint32_t rate=32000;float spark=0.f;bool fullBody=false;uint32_t roadBank=0;uint64_t popModel=0;CacheExhaust::F cacheFamily=CacheExhaust::F::Unknown;
 AcquireSRWLockShared(&lock);auto* v=voices.find(obj);
 if(v&&v->slots[place].number==num){k=v->slots[place].kind;state=v->slots[place].dsp;continuous=v->slots[place].continuous;gs=v->slots[place].gdsp;bike=v->slots[place].bike;rate=v->slots[place].rate;spark=v->slots[place].spark;fullBody=v->slots[place].fullBody;cs=v->slots[place].clean;eb=v->slots[place].balance;owners=v->slots[place].roadOwners;calibration=v->slots[place].calibration;roadBank=v->slots[place].roadBank;popModel=v->slots[place].popModel;generation=v->slots[place].generation;priorOwner=v->slots[place].bound;cacheFamily=v->slots[place].cacheFamily;}
 ReleaseSRWLockShared(&lock);
 // Native instance mode must leave shared continuous PCM untouched. A bank
 // can feed a stock car and a tuned car at the same time. Only the native
 // per-entity output stage can safely discriminate the installed exhaust.
 if(k!=Kind::Pop&&k!=Kind::Turbo)return ring_orig(ring,in,bytes,reader,counts);
 if((k==Kind::Pop||k==Kind::Turbo)&&(!popModel||tuned_model()!=popModel))return ring_orig(ring,in,bytes,reader,counts);

 auto currentModel=exhaust_model();if(!currentModel)currentModel=tuned_model();
 if(roadBank){
  uint64_t retained[32]{};const auto n=active_exhaust_models(retained,32);
  auto match=retain_road(owners,road_models,priorOwner,currentModel,retained,n);
  selectedModel=match.model;selectedBank=match.bank;
  if(!selectedModel){
   (currentModel?road_owner_misses:road_scope_misses).fetch_add(1,std::memory_order_relaxed);
   return ring_orig(ring,in,bytes,reader,counts);
  }
  {
   AcquireSRWLockExclusive(&lock);
   if(auto* live=voices.find(obj)){auto& slot=live->slots[place];
    if(VoiceGeneration::same(generation,slot.generation)&&slot.number==num)slot.bound=match;
   }
   ReleaseSRWLockExclusive(&lock);
  }
  last_road_model.store(selectedModel,std::memory_order_relaxed);
  spark=selectedModel==currentModel?super_spark():0.f;
 }
 const float rpmBlend=roadBank&&selectedModel!=currentModel?0.f:vehicle_rpm();
 const auto driverModel=roadBank?selectedModel:exhaust_model();
 if(roadBank&&VehiclePolish::native_tone(driverModel)&&k!=Kind::Pop&&k!=Kind::Turbo){
  const auto done=ring_orig(ring,in,bytes,reader,counts);
  if(roadBank)native_tone_samples.fetch_add(done/2,std::memory_order_relaxed);
  return done;
 }
 int16_t out[4096];Dsp previous=state;GranularDsp gp=gs;
 GranularSettings timbre=granular_settings;timbre.brilliance+=1.65f*spark;timbre.fullBody=fullBody;
 const bool useClean=clean_mix&&(!continuous||bike||(k==Kind::Accel&&(timbre.brilliance>0.f||timbre.accelBody>0.f)));
 // Only proven non-reference acceleration waves get the new weight curve.
 // The old body route is shared, so require a currently eligible driver even
 // there; the packet-owned road route still requires its exact bank match.
 const bool weighted=continuous&&!bike&&k==Kind::Accel&&(roadBank!=0||(fullBody&&tuned_model()!=0));
 // Calibrated acceleration route only; the reference, idle, pops and
 // motorcycle-specific route retain their previously installed processing.
 const auto model=roadBank?selectedModel:bike?exhaust_model():weighted?tuned_model():0;
 uint64_t bikes[32]{};auto bikeCount=bike?active_exhaust_models(bikes,32):0;
 const bool fleetBike=std::find(bikes,bikes+bikeCount,VehiclePolish::DoubleT)!=bikes+bikeCount||std::find(bikes,bikes+bikeCount,VehiclePolish::Fcr)!=bikes+bikeCount;
 const bool doubleT=bike&&k==Kind::Accel&&(model==VehiclePolish::DoubleT||(instance_mode&&fleetBike));
 const bool fcr=bike&&k==Kind::Accel&&model==VehiclePolish::Fcr&&vehicle_eq&&vehicle_gain_db>0;
 if(useClean&&(!instance_mode||k==Kind::Pop||k==Kind::Turbo||NativeInstance::active.load())&&((weighted&&(!instance_mode||roadBank))||doubleT||fcr||k==Kind::Pop||k==Kind::Turbo)){
  const auto profile=ExhaustCalibration::choose(calibration,selectedBank);
  auto tuning=ExhaustCalibration::profiles[profile];
  if(weighted&&model==VehiclePolish::Cheetah2)tuning=VehiclePolish::cheetah(tuning,spark);
  if(weighted&&model==VehiclePolish::Elegy)tuning=VehiclePolish::elegy(tuning,spark);
  // Exact road bank match is required: never apply per-model color to
  // the generic full-body path or a different bank. Keep proven curves.
  const auto* specific=ModelEQ::find(model);
  const bool individual=vehicle_eq&&(roadBank||(fcr&&specific&&specific->active))&&vehicle_gain_db>0;
  if(individual)tuning=roadBank?VehiclePolish::family(tuning,selectedBank,model,rpmBlend,vehicle_gain_db):VehiclePolish::model(tuning,model,rpmBlend,vehicle_gain_db);
  auto curve=k==Kind::Turbo?VehiclePolish::turbo(rate):k==Kind::Pop?PopTuning::curve(rate,RoadPopModels::contains(popModel),0.f,PopTuning::extraCenti.load(std::memory_order_acquire)):(doubleT||fcr)?VehiclePolish::double_t(rate,tuning,instance_mode?NativeInstance::factor.load(std::memory_order_relaxed):bike_makeup):
    (roadBank&&individual?(model==VehiclePolish::Elegy?VehiclePolish::elegy_quality(rate,vehicle_gain_db,rpmBlend):VehiclePolish::road_quality(rate,spark,tuning,vehicle_gain_db,rpmBlend)):EngineBalance::curve(rate,spark,tuning));
  auto prior=eb;
  auto plan=eb.plan(in,bytes/2,curve);
  eb.process(in,out,bytes/2,curve,plan);
  const uint32_t done=ring_orig(ring,out,bytes,reader,counts);
  if(done<bytes){eb=prior;eb.process(in,out,done/2,curve,plan);}
  AcquireSRWLockExclusive(&lock);auto* current=voices.find(obj);
  if(current){auto& slot=current->slots[place];
  if(VoiceGeneration::same(generation,slot.generation)&&slot.number==num&&slot.kind==k&&slot.bike==bike&&slot.roadBank==roadBank&&slot.popModel==popModel)slot.balance=eb;}
  ReleaseSRWLockExclusive(&lock);
  if(roadBank)road_samples.fetch_add(done/2,std::memory_order_relaxed);
  if(individual)model_eq_samples.fetch_add(done/2,std::memory_order_relaxed);
  if(continuous)granular_samples.fetch_add(done/2,std::memory_order_relaxed);
  if(bike)bike_samples.fetch_add(done/2,std::memory_order_relaxed);
  if(k==Kind::Turbo)turbo_samples.fetch_add(done/2,std::memory_order_relaxed);else if(k==Kind::Pop){pop_samples.fetch_add(done/2,std::memory_order_relaxed);if(done&&popModel)confirm_pop(tuned_entity(),popModel);}else balanced_samples.fetch_add(done/2,std::memory_order_relaxed);
  if(processed.fetch_add(1)==0)log("DSP ACTIVE: identified exhaust PCM processed before mixer");
  return done;
 }
 if(instance_mode&&k!=Kind::Pop&&k!=Kind::Turbo)return ring_orig(ring,in,bytes,reader,counts);
 const auto curve=CleanMix::curve(k,continuous,bike,rate,timbre,settings,bike_makeup,roadBank!=0,weighted);
 CleanMix priorClean=cs;CleanPlan plan{};
 float cap=1.f;
 if(useClean){plan=cs.plan(in,bytes/2,curve,continuous&&k==Kind::Accel,roadBank!=0);cs.process(in,out,bytes/2,curve,plan,rate);}
 else cap=bike?gs.bike(k,in,out,bytes/2,granular_settings,bike_makeup,rate):continuous?gs.run(k,in,out,bytes/2,timbre):state.run(k,in,out,bytes/2,settings);
 uint32_t done=ring_orig(ring,out,bytes,reader,counts);
 if(done<bytes){state=previous;gs=gp;cs=priorClean;
 if(useClean)cs.process(in,out,done/2,curve,plan,rate);
 else if(bike)gs.bike(k,in,out,done/2,granular_settings,bike_makeup,rate,cap);else if(continuous)gs.run(k,in,out,done/2,timbre,cap);else state.run(k,in,out,done/2,settings,cap);}
 AcquireSRWLockExclusive(&lock);auto* current=voices.find(obj);
 if(current&&VoiceGeneration::same(generation,current->slots[place].generation)&&current->slots[place].number==num&&current->slots[place].kind==k&&current->slots[place].bike==bike){current->slots[place].dsp=state;current->slots[place].gdsp=gs;current->slots[place].clean=cs;}
 ReleaseSRWLockExclusive(&lock);
 if(k==Kind::Pop){pop_samples.fetch_add(done/2,std::memory_order_relaxed);if(done&&popModel)confirm_pop(tuned_entity(),popModel);}
 if(roadBank)road_samples.fetch_add(done/2,std::memory_order_relaxed);
 if(continuous)granular_samples.fetch_add(done/2,std::memory_order_relaxed);
 if(bike)bike_samples.fetch_add(done/2,std::memory_order_relaxed);
 if(processed.fetch_add(1)==0)log("DSP ACTIVE: identified exhaust PCM processed before mixer");
 return done;
}
// Verify disk image of the game build, including ring entry bytes, not a guessed signature.
bool disk_signature(uintptr_t base,std::array<uint8_t,32>& ring,bool& opus_verified,bool& dump_verified){
 wchar_t path[32768];DWORD n=GetModuleFileNameW(reinterpret_cast<HMODULE>(base),path,32768);
 if(!n||n==32768)return false;
 std::ifstream f(std::filesystem::path(path),std::ios::binary);
 auto rd=[&](uint64_t off,void* p,size_t len){f.seekg(off);return bool(f.read(static_cast<char*>(p),len));};
 IMAGE_DOS_HEADER dos{};IMAGE_NT_HEADERS64 nt{};
 if(!rd(0,&dos,sizeof(dos))||dos.e_magic!=IMAGE_DOS_SIGNATURE||dos.e_lfanew<0||
 !rd(dos.e_lfanew,&nt,sizeof(nt))||nt.Signature!=IMAGE_NT_SIGNATURE||
 nt.FileHeader.Machine!=IMAGE_FILE_MACHINE_AMD64||nt.FileHeader.TimeDateStamp!=BUILD||
 nt.OptionalHeader.Magic!=IMAGE_NT_OPTIONAL_HDR64_MAGIC||nt.FileHeader.NumberOfSections>96)return false;
 auto at=uint64_t(dos.e_lfanew)+24+nt.FileHeader.SizeOfOptionalHeader;
 auto bytes_at=[&](uintptr_t rva,void* out,size_t sz){
  for(unsigned i=0;i<nt.FileHeader.NumberOfSections;i++){
   IMAGE_SECTION_HEADER s{};if(!rd(at+i*sizeof(s),&s,sizeof(s)))return false;
   if(rva>=s.VirtualAddress&&rva-s.VirtualAddress+sz<=s.SizeOfRawData)
    return (s.Characteristics&IMAGE_SCN_MEM_EXECUTE)&&rd(uint64_t(s.PointerToRawData)+rva-s.VirtualAddress,out,sz);
  }return false;
 };
 uint8_t q[8],u[8],od[sizeof(NativeOpusPop::DecodeEntry)],orr[sizeof(NativeOpusPop::ResultsEntry)];
 opus_verified=bytes_at(NativeOpusPop::DecodeRva,od,sizeof(od))&&bytes_at(NativeOpusPop::ResultsRva,orr,sizeof(orr))&&!memcmp(od,NativeOpusPop::DecodeEntry,sizeof(od))&&!memcmp(orr,NativeOpusPop::ResultsEntry,sizeof(orr));
 uint8_t dc[sizeof(NativeOpusPop::DumpCall)],de[sizeof(NativeOpusPop::DispatchEntry)],dr[sizeof(NativeOpusPop::ResolveEntry)];
 dump_verified=bytes_at(NativeOpusPop::DumpCallRva,dc,sizeof(dc))&&bytes_at(NativeOpusPop::DispatchRva,de,sizeof(de))&&bytes_at(NativeOpusPop::ResolveRva,dr,sizeof(dr))&&!memcmp(dc,NativeOpusPop::DumpCall,sizeof(dc))&&!memcmp(de,NativeOpusPop::DispatchEntry,sizeof(de))&&!memcmp(dr,NativeOpusPop::ResolveEntry,sizeof(dr));
 return bytes_at(QUEUE,q,8)&&bytes_at(UPDATE,u,8)&&!memcmp(q,EXPECTED,8)&&!memcmp(u,EXPECTED,8)&&bytes_at(RING,ring.data(),ring.size());
}
bool install(){
 uintptr_t base=getGameBase();if(!base){log("OFF: game base not available");return false;}
 std::array<uint8_t,32> ring{};bool opus_verified=false,dump_verified=false;
 if(!disk_signature(base,ring,opus_verified,dump_verified)){log("OFF: game image/build/known entry mismatch");return false;}
 HMODULE pinned=nullptr;
 if(!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_PIN,
 reinterpret_cast<LPCWSTR>(&on_ring),&pinned))return false;
 if(instance_mode){
  if(neutral_rel&&NativeInstance::install_layers(base,vehicle_gain_db)){
   log("Instance mix: individual exhaust voices; original mixer maps unchanged");
   log(NativeInstance::layerRebind.load()?"Live voice rebind: six native exhaust-layer callbacks active":"Live voice rebind OFF: signatures or hook transaction refused; previous direct path retained");
   log(NativeInstance::directTrace.load()?"Exhaust: secondary native setter retained as fallback; competing matrix/grain routes OFF":"Dedicated setter unavailable: approved scalar path retained; competing matrix/grain routes OFF");
   log(NativeInstance::emitterActive.load()?"Exhaust emitters: independent native roots registered; secondary lane native":"Exhaust emitters OFF: primary hook signature or transaction refused; RC26 route retained");
   log(NativeInstance::renderVolumeActive.load()?"Exhaust renderer: post-normalization per-voice gain and soft headroom active; upstream caches native":"Exhaust renderer OFF: exact hook verification/transaction refused; previous gain route retained");
   log(NativeInstance::renderVolumeActive.load()&&NativeInstance::layerRebind.load()?"Exhaust combined: RC29 renderer retained, no RC30 layer-fader stacking":"Exhaust combined: previous route retained");
   log(NativeInstance::grainOutputActive.load()?"Exhaust PCM: native command sender to per-vehicle private decoder active; bank untouched":"Exhaust PCM OFF: native signatures or transaction refused; RC29 renderer retained");
   log(NativeInstance::physicalOutputActive.load()?"Exhaust physical source: immediate/deferred native mixer producer; dedicated PCM and granular identity recovery active":"Exhaust physical source OFF: exact native signature or hook transaction refused");
   log(NativeInstance::waveRecoveryActive.load()?"Native wave recovery: live requested exhaust definitions retry on command thread":"Native wave recovery OFF: signature or transaction refused");
   log("QUALY_UNIFIED_RENDER_V1: one post-synthesis gain route, with Clarity EQ; private decoder gain disabled");
   log("Cabin: original spatial routing (no cabin hooks)");
   if(native_turbo_enabled&&NativeInstance::install_turbo(base,native_turbo_db))log("Turbo: release-gated main instance gain enabled; separate output not proven");
   else log("Turbo: unchanged (disabled or signature not matched)");
  }else log("Instance mix OFF: incompatible native callsites or missing scope export; no gain applied");
 }
 // Require an existing, completed XMA replacement chain. Original game
 // entries are never overwritten by this build, even on a late callback.
 uint8_t q[8]{},u[8]{};
 if(!readmem(base+QUEUE,q,sizeof(q))||!readmem(base+UPDATE,u,sizeof(u))||
 q[0]!=0xe9||u[0]!=0xe9||q[5]!=0xcc||q[6]!=0xcc||q[7]!=0xcc||
 u[5]!=0xcc||u[6]!=0xcc||u[7]!=0xcc){
  log("PCM OFF: XMA replacement chain not ready or not supported; native instance hooks are independent");return false;
 }
 // Check the confirmed game function starts, refuse already modified ring writer.
 if(!hooks[0].prepare(base+QUEUE,reinterpret_cast<uintptr_t>(&on_queue),EXPECTED,8,true)||
 !hooks[1].prepare(base+UPDATE,reinterpret_cast<uintptr_t>(&on_update),EXPECTED,8,true)||
 !hooks[2].prepare(base+RING,reinterpret_cast<uintptr_t>(&on_ring),ring.data(),ring.size(),false)){
  for(auto& h:hooks)h.discard();log("OFF: incompatible hook or unsafe ring prologue");return false;
 }
 queue_orig=reinterpret_cast<QueueFn>(hooks[0].original);update_orig=reinterpret_cast<UpdateFn>(hooks[1].original);ring_orig=reinterpret_cast<RingFn>(hooks[2].original);
 // Stay resident until exit; do not allow hot-unload of live code/trampolines.
 if(!commit_hooks(hooks,3)){
  for(auto& h:hooks)h.discard();log("OFF: hook transaction refused");return false;
 }
 if(clean_mix){if(NativeOpusPop::install(base,opus_verified,dump_verified&&native_turbo_enabled&&!instance_mode))log("Opus dry-pop chain installed; no match = unchanged PCM");else log("Opus dry-pop chain unavailable; native pop preserved");}
 char msg[180];sprintf_s(msg,"hooks installed; %zu legacy pairs; %zu granular packets",catalog.size(),granular.size());log(msg);return true;
}
}
void install_after_game_tick(){
 if(started.exchange(true))return;
 try{if(!load_catalog()){log("OFF: invalid or missing catalog.tsv");return;}install();}
 catch(...){log("OFF: initialization exception");}
}
extern "C" __declspec(dllexport) void ViceHookOnLoad(){
 // VISE may load before the launcher installs the XMA replacement.
 // Never patch from this callback.
 log("loaded; deferred until game script thread");
}
void script_main(){
 // scriptWait yields to the game's scheduler; there is no startup patch.
 scriptWait(1000);
 install_after_game_tick();
 bool held=false;uint64_t report=0;
 auto save_tuning=[](const wchar_t* section,const wchar_t* key,int value){
  wchar_t module[32768];const DWORD n=GetModuleFileNameW(self_module,module,32768);
  if(!n||n>=32768)return false;
  const auto path=std::filesystem::path(module).parent_path()/L"QualyDSP"/L"QualyDSP.ini";
  const auto text=std::to_wstring(value);
  return WritePrivateProfileStringW(section,key,text.c_str(),path.c_str())!=0;
 };
 log("QUALY_LIVE_TUNING_V1 Ctrl+B cycles CUTE/SPORT/FULL POWER/OFF.");
 log("QUALY_POP_TUNING_V1 fixed +1.5 dB / low shelf.");
 for(;;){scriptWait(50);
  const bool key=(GetAsyncKeyState(VK_CONTROL)&0x8000)&&(GetAsyncKeyState('B')&0x8000);
  if(key&&!held&&NativeInstance::active.load(std::memory_order_acquire)){
   const int next=NativeInstance::next_profile(NativeInstance::profileDb.load(std::memory_order_acquire),
       NativeInstance::boostEnabled.load(std::memory_order_acquire));
   if(!next){
    NativeInstance::directEpoch.fetch_add(1,std::memory_order_acq_rel);
    NativeInstance::boostEnabled.store(false,std::memory_order_release);
    log("AB: native exhaust/turbo OFF (original gain; pops/flames unchanged)");
   }else{
    NativeInstance::change_profile(next);
    vehicle_gain_db.store(next,std::memory_order_release);
    NativeInstance::boostEnabled.store(true,std::memory_order_release);
    const bool saved=save_tuning(L"VehicleEQ",L"ProfileGainDb",next);
    char detail[192];sprintf_s(detail,"QUALY_LIVE_TUNING_V1 boost=ON profile_target_db=%d pcm_cap_db=%d saved=%d",
     LiveWave::output_db(next),NativeInstance::qualityPCMCAP.load(),int(saved));log(detail);
   }
   profile_notice(next);
  }
  held=key;
  const auto now=GetTickCount64();if(now-report<15000)continue;report=now;
  char msg[900];sprintf_s(msg,"queue=%u ring=%u matched=%u processed=%u granular_matches=%u granular_samples=%u bike_matches=%u bike_samples=%u high_rpm_grains=%u body_grains=%u road_matches=%u road_samples=%u last_road_model=%016llX pop_matches=%u pop_samples=%u balanced_samples=%llu model_eq_samples=%llu turbo_matches=%u turbo_samples=%u road_scope_misses=%u road_owner_misses=%u voice_tag_misses=%u opus_pop_packets=%u opus_pop_samples=%u dumpvalve_events=%u dumpvalve_unknown=%u dumpvalve_samples=%u dumpvalve_root=%08X dumpvalve_calls=%u dumpvalve_owner_misses=%u native_tone_samples=%llu",queue_calls.load(),ring_calls.load(),matches.load(),processed.load(),granular_matches.load(),granular_samples.load(),bike_matches.load(),bike_samples.load(),high_rpm_grains.load(),body_grains.load(),road_matches.load(),road_samples.load(),static_cast<unsigned long long>(last_road_model.load()),pop_matches.load(),pop_samples.load(),static_cast<unsigned long long>(balanced_samples.load()),static_cast<unsigned long long>(model_eq_samples.load()),turbo_matches.load(),turbo_samples.load(),road_scope_misses.load(),road_owner_misses.load(),voice_tag_misses.load(),NativeOpusPop::completed.load(),NativeOpusPop::samples.load(),NativeOpusPop::dump_events.load(),NativeOpusPop::dump_unknown.load(),NativeOpusPop::dump_samples.load(),NativeOpusPop::last_dump_root.load(),NativeOpusPop::dump_calls.load(),NativeOpusPop::dump_owner_misses.load(),static_cast<unsigned long long>(native_tone_samples.load()));if(queue_calls.load())log(msg);
  if(instance_mode){
   unsigned count=0;char entities[32*19+32]="boosted_ecs=";size_t used=strlen(entities);
   for(auto& cell:NativeInstance::recentEntities)if(auto entity=cell.exchange(0,std::memory_order_relaxed)){
    ++count;int n=sprintf_s(entities+used,sizeof(entities)-used,"%016llX ",(unsigned long long)entity);if(n>0)used+=size_t(n);
   }
   log(entities);
   char info[1200];sprintf_s(info,"entities_updated=%u exhaust_read_calls=%llu mapped_read_boosted=%llu no_map_reads=%llu no_map_boosted=%llu unauthorized_reads=%llu gain_updates=%llu last_gain_centidb=%d rev_match_frames=%llu high_rpm_trim_frames=%llu telemetry_reads=%llu presence_raised=%llu presence_compressed=%llu reflection_raised=%llu read_state_busy=%llu turbo_release_boosted=%llu graph_bindings=%llu graph_direct_present=%llu graph_reads=%llu graph_boosted=%llu graph_rejected=%llu boost_on=%d",
    count,(unsigned long long)NativeInstance::fallbackCalls.load(),(unsigned long long)NativeInstance::mappedReadBoosted.load(),(unsigned long long)NativeInstance::fallbackNoMap.load(),(unsigned long long)NativeInstance::fallbackBoosted.load(),(unsigned long long)NativeInstance::fallbackDenied.load(),(unsigned long long)NativeInstance::waveMixedGroups.load(),NativeInstance::waveLastGainCenti.load(),(unsigned long long)NativeInstance::readBlips.load(),(unsigned long long)NativeInstance::readHeadroom.load(),(unsigned long long)NativeInstance::presenceReads.load(),(unsigned long long)NativeInstance::presenceRaised.load(),(unsigned long long)NativeInstance::presenceClamped.load(),(unsigned long long)NativeInstance::reflectionRaised.load(),(unsigned long long)NativeInstance::readStateBusy.load(),(unsigned long long)NativeInstance::turboChanged.load(),(unsigned long long)NativeInstance::graphBound.load(),(unsigned long long)NativeInstance::graphDirect.load(),(unsigned long long)NativeInstance::graphReads.load(),(unsigned long long)NativeInstance::graphRepaired.load(),(unsigned long long)NativeInstance::graphRejected.load(),int(NativeInstance::boostEnabled.load()));log(info);
   char route[512];sprintf_s(route,"voice_rebind=%d layer_calls=%llu layer_boosted=%llu direct_inactive=%llu layer_routed_reads=%llu layer_base_fallback=%llu last_layer_token=%016llX direct_trace=%d direct_writes=%llu direct_live_writes=%llu direct_target_mismatch=%llu last_direct_token=%016llX last_direct_centidb=%d",
    int(NativeInstance::layerRebind.load()),(unsigned long long)NativeInstance::layerCalls.load(),(unsigned long long)NativeInstance::layerChanged.load(),(unsigned long long)NativeInstance::directInactive.load(),(unsigned long long)NativeInstance::layerRouted.load(),(unsigned long long)NativeInstance::layerNoRatio.load(),(unsigned long long)NativeInstance::lastRebindToken.load(),int(NativeInstance::directTrace.load()),(unsigned long long)NativeInstance::directWrites.load(),(unsigned long long)NativeInstance::directLiveWrites.load(),(unsigned long long)NativeInstance::directTargetMismatch.load(),(unsigned long long)NativeInstance::lastDirectToken.load(),NativeInstance::lastDirectDb.load());log(route);
   char direct[512];sprintf_s(direct,"direct_offered=%llu direct_applied=%llu direct_ticket_miss=%llu scalar_fallback=%llu",
    (unsigned long long)NativeInstance::directOffered.load(),(unsigned long long)NativeInstance::directApplied.load(),
    (unsigned long long)NativeInstance::directTicketMiss.load(),(unsigned long long)NativeInstance::directNativeFallback.load());log(direct);
   char emit[512];sprintf_s(emit,"emitter_hooks=%d component_updates=%llu authorized_updates=%llu alternate_seen=%llu mixer_reads=%llu mixer_boosted=%llu overlap_rejected=%llu primary_routed=%llu",
    int(NativeInstance::emitterActive.load()),(unsigned long long)NativeInstance::emitterUpdates.load(),
    (unsigned long long)NativeInstance::emitterAuthorized.load(),(unsigned long long)NativeInstance::emitterRoots.load(),
    (unsigned long long)NativeInstance::emitterReads.load(),(unsigned long long)NativeInstance::emitterBoosted.load(),
    (unsigned long long)NativeInstance::emitterRejected.load(),(unsigned long long)NativeInstance::primaryRouted.load());log(emit);
   char hq[250];sprintf_s(hq,"HQ_LIFETIME_V1 hook=%d registered=%u retained=%llu native=%llu",
    int(NativeInstance::hqLifetimeActive.load()),NativeInstance::hqRegistered.load(),
    (unsigned long long)NativeInstance::hqRetained.load(),(unsigned long long)NativeInstance::hqNativeCalls.load());log(hq);
   char clarity[180];sprintf_s(clarity,"QUALY_CLARITY_EQ_V1 enabled=%d blocks=%llu limited=%llu skipped=%llu",
    int(NativeInstance::grainOutputActive.load()),(unsigned long long)NativeInstance::clarityBlocks.load(),
    (unsigned long long)NativeInstance::clarityLimited.load(),(unsigned long long)NativeInstance::claritySkipped.load());log(clarity);
   char popTuningLog[130];sprintf_s(popTuningLog,"QUALY_POP_TUNING_V1 extra_centi_db=%d",PopTuning::extraCenti.load());log(popTuningLog);
   char tuning[180];sprintf_s(tuning,"QUALY_LIVE_TUNING_V1 profile_target_db=%d pcm_cap_db=%d",
    LiveWave::output_db(NativeInstance::profileDb.load()),NativeInstance::qualityPCMCAP.load());log(tuning);
   char quality[500];sprintf_s(quality,"RC31_PCM_V1 hook=%d wave_updates=%llu decoder_bindings=%llu pcm_reads=%llu pcm_matched=%llu pcm_samples_boosted=%llu pcm_gain_limited=%llu pcm_rejected=%llu pcm_released=%llu post_wave_bypassed=%llu",
    int(NativeInstance::qualityPCMActive.load()),(unsigned long long)NativeInstance::qualityWaveUpdates.load(),
    (unsigned long long)NativeInstance::qualityBound.load(),(unsigned long long)NativeInstance::qualityReads.load(),
    (unsigned long long)NativeInstance::qualityMatched.load(),(unsigned long long)NativeInstance::qualitySamples.load(),
    (unsigned long long)NativeInstance::qualityLimited.load(),(unsigned long long)NativeInstance::qualityRejected.load(),
    (unsigned long long)NativeInstance::qualityReleased.load(),(unsigned long long)NativeInstance::qualityBypassed.load());log(quality);
   std::array<ExhaustEmitters::Stats<>::Entry,64> qualitySnapshot{};unsigned qualityN=0;
   if(TryAcquireSRWLockShared(&NativeInstance::qualityLock)){
    for(const auto& r:NativeInstance::qualityStats.entries)if(r.r.entity&&now>=r.when&&now-r.when<=15000&&qualityN<qualitySnapshot.size())qualitySnapshot[qualityN++]=r;
    ReleaseSRWLockShared(&NativeInstance::qualityLock);
   }
   for(unsigned i=0;i<qualityN;++i){const auto& r=qualitySnapshot[i];
    char detail[350];sprintf_s(detail,"rc31_pcm_ecs=%016llX child_token=%016llX layer=%u applied_pcm_centi=%d age_ms=%llu boosted_blocks=%llu",
     (unsigned long long)r.r.entity,(unsigned long long)r.r.token,unsigned(r.r.route),
     int(std::lround(r.applied*100.f)),(unsigned long long)(now-r.when),(unsigned long long)r.boosted);log(detail);
   }
   char render[400];sprintf_s(render,"render_volume_hook=%d render_volume_calls=%llu render_volume_matched=%llu render_volume_boosted=%llu render_volume_relative=%llu render_volume_headroom=%llu",
     int(NativeInstance::renderVolumeActive.load()),(unsigned long long)NativeInstance::renderVolumeCalls.load(),
     (unsigned long long)NativeInstance::renderVolumeMatched.load(),(unsigned long long)NativeInstance::renderVolumeBoosted.load(),
     (unsigned long long)NativeInstance::renderVolumeRelative.load(),(unsigned long long)NativeInstance::renderVolumeHeadroom.load());log(render);
   char combined[512];sprintf_s(combined,"combined_candidates=%llu combined_distinct=%llu combined_boosted=%llu combined_overlap_rejected=%llu published_hook=%d published_calls=%llu published_matched=%llu published_nonzero=%llu",
    (unsigned long long)NativeInstance::combinedCandidates.load(),(unsigned long long)NativeInstance::combinedAccepted.load(),
    (unsigned long long)NativeInstance::combinedChanged.load(),(unsigned long long)NativeInstance::combinedOverlap.load(),
    int(NativeInstance::publishObserverActive.load()),(unsigned long long)NativeInstance::publishedCalls.load(),(unsigned long long)NativeInstance::publishedMatched.load(),
    (unsigned long long)NativeInstance::publishedNonzero.load());log(combined);
   char pcm[512];sprintf_s(pcm,"wave_output_hook=%d render_waves=%llu source_bindings=%llu matched_waves=%llu boosted_blocks=%llu boosted_samples=%llu limited=%llu no_owner=%llu rejected=%llu native_raw=%llu native_decoded=%llu",
    int(NativeInstance::grainOutputActive.load()),(unsigned long long)NativeInstance::waveOutputCalls.load(),
    (unsigned long long)NativeInstance::pcmSources.load(),(unsigned long long)NativeInstance::waveOutputMatched.load(),
    (unsigned long long)NativeInstance::waveOutputBlocks.load(),(unsigned long long)NativeInstance::waveOutputSamples.load(),
    (unsigned long long)NativeInstance::waveOutputLimited.load(),(unsigned long long)NativeInstance::waveOutputNoOwner.load(),
    (unsigned long long)NativeInstance::waveOutputRejected.load(),(unsigned long long)NativeInstance::waveOutputRaw.load(),
    (unsigned long long)NativeInstance::waveOutputDecoded.load());log(pcm);
   char routing[512];sprintf_s(routing,"pcm_command_sent=%llu pcm_command_claimed=%llu pcm_command_matched=%llu pcm_native_handle_matched=%llu pcm_command_no_map=%llu pcm_command_different_map=%llu pcm_command_ambiguous=%llu pcm_legacy_map=%llu",
     (unsigned long long)NativeInstance::pcmCommandObserved.load(),(unsigned long long)NativeInstance::pcmCommandClaimed.load(),
     (unsigned long long)NativeInstance::pcmCommandMatched.load(),(unsigned long long)NativeInstance::pcmHandleMatched.load(),
     (unsigned long long)NativeInstance::pcmCommandNoMap.load(),(unsigned long long)NativeInstance::pcmCommandMismatch.load(),
     (unsigned long long)NativeInstance::pcmCommandAmbiguous.load(),(unsigned long long)NativeInstance::pcmLogicalMatches.load());log(routing);
   char phy[350];sprintf_s(phy,"physical_output_hook=%d physical_calls=%llu bindings=%llu matched=%llu dedicated_pcm_boosted=%llu granular_physical_recovered=%llu dedicated_granular_boosted=%llu",
     int(NativeInstance::physicalOutputActive.load()),(unsigned long long)NativeInstance::physicalCalls.load(),
     (unsigned long long)NativeInstance::physicalBound.load(),(unsigned long long)NativeInstance::physicalMatched.load(),
     (unsigned long long)NativeInstance::physicalPCMBlocks.load(),(unsigned long long)NativeInstance::physicalWaveRecovered.load(),(unsigned long long)NativeInstance::physicalDedicatedGrain.load());log(phy);
   char lifecycle[320];sprintf_s(lifecycle,"wave_recovery=%d attempts=%llu initialized=%llu requested=%llu missing_asset=%llu pool_busy=%llu refused=%llu",
    int(NativeInstance::waveRecoveryActive.load()),(unsigned long long)NativeInstance::waveRecoveryAttempts.load(),
    (unsigned long long)NativeInstance::waveRecoveryCreated.load(),(unsigned long long)NativeInstance::waveRecoveryEnabled.load(),
    (unsigned long long)NativeInstance::waveRecoveryMissingAsset.load(),(unsigned long long)NativeInstance::waveRecoveryNoPool.load(),
    (unsigned long long)NativeInstance::waveRecoveryRefused.load());log(lifecycle);
   char recoveryGates[640];sprintf_s(recoveryGates,"wave_gates packets=%llu tracked=%llu owned=%llu targets=%llu due=%llu phase_blocked=%llu start_blocked=%llu ref_blocked=%llu buffer_blocked=%llu list_blocked=%llu group_blocked=%llu candidates=%llu sub_blocked=%llu",
    (unsigned long long)NativeInstance::waveRecoveryPackets.load(),
    (unsigned long long)NativeInstance::waveRecoveryTracked.load(),
    (unsigned long long)NativeInstance::waveRecoveryOwned.load(),
    (unsigned long long)NativeInstance::waveRecoveryTargets.load(),
    (unsigned long long)NativeInstance::waveRecoveryDue.load(),
    (unsigned long long)NativeInstance::waveRecoveryPhaseBlocked.load(),
    (unsigned long long)NativeInstance::waveRecoveryStartBlocked.load(),
    (unsigned long long)NativeInstance::waveRecoveryRefBlocked.load(),
    (unsigned long long)NativeInstance::waveRecoveryBufferBlocked.load(),
    (unsigned long long)NativeInstance::waveRecoveryListBlocked.load(),
    (unsigned long long)NativeInstance::waveRecoveryGroupBlocked.load(),
    (unsigned long long)NativeInstance::waveRecoveryCandidates.load(),
    (unsigned long long)NativeInstance::waveRecoverySubBlocked.load());log(recoveryGates);
   std::array<PhysicalOutput::Stats,64> physSnapshot{};unsigned physN=0;
   std::array<PhysicalOutput::CommandTrace,64> cmdSnapshot{};unsigned cmdN=0;
   if(TryAcquireSRWLockShared(&NativeInstance::physicalLock)){
    for(const auto& r:NativeInstance::physicalStats)if(r.claim.source.valid()&&now>=r.claim.seen&&now-r.claim.seen<=15000&&physN<physSnapshot.size())physSnapshot[physN++]=r;
    for(const auto& r:NativeInstance::physicalCommandTrace)if(r.source.valid()&&now>=r.when&&now-r.when<=15000&&cmdN<cmdSnapshot.size())cmdSnapshot[cmdN++]=r;
    ReleaseSRWLockShared(&NativeInstance::physicalLock);
   }
   for(unsigned i=0;i<physN;++i){const auto& r=physSnapshot[i];const auto& c=r.claim;
    char detail[450];sprintf_s(detail,"physical_ecs=%016llX root_token=%016llX slot=%04X producer_type=%u role=%u age_ms=%llu render_age_ms=%llu dispatch_blocks=%llu nonzero_blocks=%llu boosted=%llu peak_milli=%d gain_centi=%d",
     (unsigned long long)c.source.entity,(unsigned long long)c.source.token,unsigned(c.slot),unsigned(c.type),unsigned(c.source.role),
     (unsigned long long)(now-c.seen),(unsigned long long)(r.at&&now>=r.at?now-r.at:0),
     (unsigned long long)r.rendered,(unsigned long long)r.nonzero,(unsigned long long)r.boosted,
     int(std::lround(std::min(r.peak,1000.f)*1000.f)),int(std::lround(2000.f*std::log10(r.gain))));log(detail);
   }
   for(unsigned i=0;i<cmdN;++i){const auto& r=cmdSnapshot[i];
    char detail[350];sprintf_s(detail,"dispatch_cmd_ecs=%016llX child_token=%016llX command=%04X render_state=%u dispatch_blocks=%llu nonzero_group1=%llu peak_milli=%d age_ms=%llu",
     (unsigned long long)r.source.entity,(unsigned long long)r.source.token,unsigned(r.source.full),r.state,
     (unsigned long long)r.calls,(unsigned long long)r.nonzero,int(std::lround(std::min(r.peak,1000.f)*1000.f)),(unsigned long long)(now-r.when));log(detail);
   }
   std::array<ExhaustEmitters::Stats<>::Entry,64> pcmSnapshot{};unsigned pcmn=0;
   std::array<GrainPCM::SourceTable<>::Entry,64> pcmOwnerSnapshot{};unsigned ownern=0;
   if(TryAcquireSRWLockShared(&NativeInstance::pcmLock)){
    for(const auto& r:NativeInstance::pcmChildTable.cells)if(r.source.entity&&now>=r.seen&&now-r.seen<=15000&&ownern<pcmOwnerSnapshot.size())pcmOwnerSnapshot[ownern++]=r;
    for(const auto& r:NativeInstance::pcmStats.entries)if(r.r.entity&&now>=r.when&&now-r.when<=15000&&pcmn<pcmSnapshot.size())pcmSnapshot[pcmn++]=r;
    ReleaseSRWLockShared(&NativeInstance::pcmLock);
   }
   for(unsigned i=0;i<pcmn;++i){const auto& r=pcmSnapshot[i];
    char detail[350];sprintf_s(detail,"wave_render_ecs=%016llX child_token=%016llX layer=%u applied_wave_centi=%d age_ms=%llu boosted_blocks=%llu native_blocks=%llu mode_mask=%u contribution_peak_milli=%d",
     (unsigned long long)r.r.entity,(unsigned long long)r.r.token,unsigned(r.r.route),
     int(std::lround(r.applied*100.f)),(unsigned long long)(now-r.when),(unsigned long long)r.boosted,(unsigned long long)r.reads,unsigned(r.secondary),int(std::lround(r.parallel*1000.f)));log(detail);
   }
   for(unsigned i=0;i<ownern;++i){const auto& r=pcmOwnerSnapshot[i];
    char detail[300];sprintf_s(detail,"pcm_source_ecs=%016llX child_token=%016llX native_command_handle=%04X age_ms=%llu",
     (unsigned long long)r.source.entity,(unsigned long long)r.source.token,unsigned(r.source.full),(unsigned long long)(now-r.seen));log(detail);
   }
   std::array<ExhaustEmitters::Stats<>::Entry,64> combinedSnapshot{},publishSnapshot{};unsigned cn=0,pn=0;
   std::array<ExhaustEmitters::Stats<>::Entry,64> renderSnapshot{};unsigned rcn=0;
   std::array<ExhaustEmitters::Stats<>::Entry,64> emitterSnapshot{};unsigned en=0;
   std::array<ExhaustEmitters::Record,64> rootSnapshot{};unsigned rn=0;
   if(TryAcquireSRWLockShared(&NativeInstance::emitterLock)){
    for(const auto& r:NativeInstance::combinedLayerStats.entries)if(r.r.entity&&now>=r.when&&now-r.when<=15000&&cn<combinedSnapshot.size())combinedSnapshot[cn++]=r;
    for(const auto& r:NativeInstance::publishedMatrixStats.entries)if(r.r.entity&&now>=r.when&&now-r.when<=15000&&pn<publishSnapshot.size())publishSnapshot[pn++]=r;
    for(const auto& r:NativeInstance::renderVolumeStats.entries)if(r.r.entity&&now>=r.when&&now-r.when<=15000&&rcn<renderSnapshot.size())renderSnapshot[rcn++]=r;
    for(const auto& r:NativeInstance::emitterStats.entries)if(r.r.entity&&now>=r.when&&now-r.when<=15000&&en<emitterSnapshot.size())emitterSnapshot[en++]=r;
    for(const auto& r:NativeInstance::emitterTable.entries)if(r.live(now)&&rn<rootSnapshot.size())rootSnapshot[rn++]=r;
    ReleaseSRWLockShared(&NativeInstance::emitterLock);
   }
   for(unsigned i=0;i<cn;++i){const auto& r=combinedSnapshot[i];
    char detail[350];sprintf_s(detail,"combined_ecs=%016llX child_token=%016llX layer=%u native_centi=%d applied_centi=%d age_ms=%llu reads=%llu boosted=%llu",
      (unsigned long long)r.r.entity,(unsigned long long)r.r.token,unsigned(r.r.route),
      int(std::lround(r.native*100.f)),int(std::lround(r.applied*100.f)),(unsigned long long)(now-r.when),
      (unsigned long long)r.reads,(unsigned long long)r.boosted);log(detail);
   }
   for(unsigned i=0;i<pn;++i){const auto& r=publishSnapshot[i];
    char detail[350];sprintf_s(detail,"published_ecs=%016llX root_token=%016llX route=%u peak_centi=%d age_ms=%llu reads=%llu",
      (unsigned long long)r.r.entity,(unsigned long long)r.r.token,unsigned(r.r.route),int(std::lround(r.native*100.f)),
      (unsigned long long)(now-r.when),(unsigned long long)r.reads);log(detail);
   }
   for(unsigned i=0;i<rcn;++i){const auto& r=renderSnapshot[i];
    char detail[350];sprintf_s(detail,"render_volume_ecs=%016llX root_token=%016llX route=%u native_centi=%d applied_centi=%d age_ms=%llu reads=%llu boosted=%llu",
     (unsigned long long)r.r.entity,(unsigned long long)r.r.token,unsigned(r.r.route),
     int(std::lround(r.native*100.f)),int(std::lround(r.applied*100.f)),(unsigned long long)(now-r.when),
     (unsigned long long)r.reads,(unsigned long long)r.boosted);log(detail);
   }
   for(unsigned i=0;i<rn;++i){const auto& r=rootSnapshot[i];
    char detail[200];sprintf_s(detail,"emitter_root_ecs=%016llX token=%016llX route=%u age_ms=%llu",
     (unsigned long long)r.entity,(unsigned long long)r.token,unsigned(r.route),(unsigned long long)(now-r.seen));log(detail);
   }
   for(unsigned i=0;i<en;++i){const auto& r=emitterSnapshot[i];
    char detail[420];sprintf_s(detail,"emitter_ecs=%016llX token=%016llX route=%u primary_native_centi=%d primary_applied_centi=%d secondary_native_centi=%d parallel_centi=%d age_ms=%llu reads=%llu boosted=%llu",
      (unsigned long long)r.r.entity,(unsigned long long)r.r.token,unsigned(r.r.route),
      int(std::lround(r.native*100.f)),int(std::lround(r.applied*100.f)),int(std::lround(r.secondary*100.f)),int(std::lround(r.parallel*100.f)),(unsigned long long)(now-r.when),
      (unsigned long long)r.reads,(unsigned long long)r.boosted);log(detail);
   }
   std::array<DirectWrite::Stats<>::Entry,128> snapshot{};unsigned n=0;
   if(TryAcquireSRWLockShared(&NativeInstance::directStatsLock)){
    for(const auto& r:NativeInstance::directStats.entries)
     if(r.target.valid()&&now>=r.when&&now-r.when<=15000&&n<snapshot.size())snapshot[n++]=r;
    ReleaseSRWLockShared(&NativeInstance::directStatsLock);
   }
   for(unsigned i=0;i<n;++i){const auto& r=snapshot[i];
    char detail[350];sprintf_s(detail,"direct_ecs=%016llX token=%016llX target=%016llX native_db_centi=%d applied_db_centi=%d delta_centi=%d age_ms=%llu writes=%llu boosted=%llu",
     (unsigned long long)r.target.entity,(unsigned long long)r.target.token,(unsigned long long)r.target.address,
     int(std::lround(r.native*100.f)),int(std::lround(r.applied*100.f)),
     int(std::lround((r.applied-r.native)*100.f)),(unsigned long long)(now-r.when),
     (unsigned long long)r.writes,(unsigned long long)r.boosted);log(detail);
   }
  }
 }
}
BOOL APIENTRY DllMain(HMODULE module,DWORD reason,LPVOID){
 if(reason==DLL_PROCESS_ATTACH){self_module=module;DisableThreadLibraryCalls(module);scriptRegister(module,script_main);}
 return TRUE;
}
