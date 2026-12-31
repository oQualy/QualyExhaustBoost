#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <intrin.h>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cwchar>
#include <initializer_list>
#include "logic.hpp"

using interior::up;
namespace {
HMODULE self{};
up base{};
std::atomic<bool> enabled{false};
std::atomic<unsigned long long> calls{0}, candidates{0}, applied{0}, negative_other{0}, rejected{0};
std::atomic<float> last_shift{0.f};
using Native=void(*)(unsigned,const float*,unsigned,unsigned,float*);
Native original{};
FILE* logf{};
struct Read {
    template<class T> bool operator()(up p,T& out) const noexcept {
        SIZE_T got=0;
        return interior::ptr(p) && ReadProcessMemory(GetCurrentProcess(),reinterpret_cast<const void*>(p),&out,sizeof(T),&got)&&got==sizeof(T);
    }
};
bool equal(up p,const void* data,std::size_t n) noexcept{
    unsigned char buf[64]{}; SIZE_T got=0;
    return n<=sizeof(buf)&&ReadProcessMemory(GetCurrentProcess(),reinterpret_cast<const void*>(p),buf,n,&got)&&got==n&&!std::memcmp(buf,data,n);
}
bool verified(up b) noexcept{
    const unsigned char fn[]={0x56,0x57,0x53,0x48,0x81,0xec,0x80,0,0,0,0x48,0x8b,0x9c,0x24,0xc0,0,0,0,0x48,0x89,0xd6,0x85,0xc9,0x75,0x69};
    const unsigned char cam[]={0xc5,0xf9,0x6f,0x15,0xd8,0x11,0xe2,0x04,0xc5,0xfc,0x10,0x05,0xb0,0x11,0xe2,0x04};
    const unsigned char l[]={0x83,0xb9,0x50,0x01,0,0,0,0x74,0x0a,0xc5,0xf8,0x28,0x41,0x50,0xc5,0xf8,0x29,0x02,0xc3};
    const unsigned char ped[]={0x48,0x83,0xec,0x28,0xe8,0x27,0,0,0,0x48,0x85,0xc0,0x74,0x0f,0xf6,0x40,0x10,0x20,0x74,0x09,0x48,0x8b,0x80,0x98,0x08,0,0};
    const unsigned char vpos[]={0xc5,0xf8,0x28,0x40,0x70,0x48,0x8d,0x5c,0x24,0x50};
    const unsigned char vbasis[]={0xc5,0xf8,0x28,0x70,0x50,0xc5,0xc0,0x57,0xff};
    return interior::ptr(b)&&equal(b+0x934bf5,vpos,sizeof(vpos))&&equal(b+0xc49b5d,vbasis,sizeof(vbasis))&&equal(b+interior::block,interior::expected,16)&&equal(b+interior::native_fn,fn,sizeof(fn))&&
        equal(b+0x520bd90,cam,sizeof(cam))&&equal(b+0x4daf0b0,l,sizeof(l))&&equal(b+0x4dd7510,ped,sizeof(ped));
}
up locate() noexcept {
    for(up b:{reinterpret_cast<up>(GetModuleHandleW(nullptr)),reinterpret_cast<up>(GetModuleHandleW(L"game_scarlett_master.exe")),up(0x140000000)})if(verified(b))return b;
    SYSTEM_INFO si{};GetSystemInfo(&si);
    up p=reinterpret_cast<up>(si.lpMinimumApplicationAddress), last=0, limit=reinterpret_cast<up>(si.lpMaximumApplicationAddress);
    while(p<limit){
        MEMORY_BASIC_INFORMATION m{};if(!VirtualQuery(reinterpret_cast<void*>(p),&m,sizeof(m)))break;
        up a=reinterpret_cast<up>(m.AllocationBase);
        if(a&&a!=last){last=a;if(verified(a))return a;}
        up next=reinterpret_cast<up>(m.BaseAddress)+m.RegionSize;if(next<=p)break;p=next;
    }
    return 0;
}
void hook(unsigned selector,const float* offset,unsigned opt,unsigned extra,float* result) noexcept {
    calls.fetch_add(1,std::memory_order_relaxed);
    bool match=interior::candidate(selector,offset);
    if(match)candidates.fetch_add(1,std::memory_order_relaxed);
    else if(offset&&offset[0]==-1.f)negative_other.fetch_add(1,std::memory_order_relaxed);
    original(selector,offset,opt,extra,result);
    if(!match||!enabled.load(std::memory_order_relaxed)||!interior::first_person(Read{},base))return;
    const Read rd{};const up car=interior::current_car(rd,base);
    if(!car||!result)return;
    float pose[16]{};
    if(!rd(car+0x40,pose)||interior::current_car(rd,base)!=car){rejected.fetch_add(1);return;}
    float shift=0;
    if(interior::center_lateral(result,pose,shift)){
        last_shift.store(shift,std::memory_order_relaxed);applied.fetch_add(1,std::memory_order_relaxed);
    } else rejected.fetch_add(1,std::memory_order_relaxed);
}
void* relay_near(up call) noexcept {
    SYSTEM_INFO si{};GetSystemInfo(&si); const up gran=si.dwAllocationGranularity;
    const up reach=0x7fff0000;const up lo=call>reach?call-reach:0x10000, hi=call+reach;
    up p=(lo+gran-1)&~(gran-1);
    while(p<hi){
        MEMORY_BASIC_INFORMATION m{};if(!VirtualQuery(reinterpret_cast<void*>(p),&m,sizeof(m)))break;
        up next=reinterpret_cast<up>(m.BaseAddress)+m.RegionSize;
        if(m.State==MEM_FREE && next>p && next-p>=4096){
            if(auto a=VirtualAlloc(reinterpret_cast<void*>(p),4096,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE))return a;
        }
        if(next<=p)break;p=(next+gran-1)&~(gran-1);
    }
    return nullptr;
}
bool install() noexcept{
    if(!verified(base)||!IsProcessorFeaturePresent(PF_COMPARE_EXCHANGE128))return false;
    const up site=base+interior::site, block=base+interior::block;
    if(block&15)return false;
    original=reinterpret_cast<Native>(base+interior::native_fn);
    auto stub=static_cast<unsigned char*>(relay_near(site));if(!stub)return false;
    // Absolute jump through adjacent pointer, no register clobber.
    const unsigned char jmp[]={0xff,0x25,0,0,0,0};
    std::memcpy(stub,jmp,sizeof(jmp));const up dest=reinterpret_cast<up>(&hook);std::memcpy(stub+6,&dest,8);
    DWORD protect=0;
    if(!VirtualProtect(stub,4096,PAGE_EXECUTE_READ,&protect)){VirtualFree(stub,0,MEM_RELEASE);return false;}
    if(!FlushInstructionCache(GetCurrentProcess(),stub,14)){VirtualFree(stub,0,MEM_RELEASE);return false;}
    const auto disp64=static_cast<std::int64_t>(reinterpret_cast<up>(stub))-static_cast<std::int64_t>(site+5);
    if(disp64<INT32_MIN||disp64>INT32_MAX){VirtualFree(stub,0,MEM_RELEASE);return false;}
    const auto disp=static_cast<std::int32_t>(disp64);
    alignas(16) LONG64 compare[2]{},replacement[2]{};
    std::memcpy(compare,interior::expected,16);std::memcpy(replacement,interior::expected,16);
    std::memcpy(reinterpret_cast<unsigned char*>(replacement)+8,&disp,4);
    DWORD old=0;
    if(!VirtualProtect(reinterpret_cast<void*>(block),16,PAGE_EXECUTE_READWRITE,&old)){VirtualFree(stub,0,MEM_RELEASE);return false;}
    // Aligned 16-byte compare/exchange: only the CALL displacement is changed.
    const bool changed=_InterlockedCompareExchange128(reinterpret_cast<volatile LONG64*>(block),replacement[1],replacement[0],compare)!=0;
    FlushInstructionCache(GetCurrentProcess(),reinterpret_cast<void*>(block),16);
    DWORD ignored=0;VirtualProtect(reinterpret_cast<void*>(block),16,old,&ignored);
    if(!changed)VirtualFree(stub,0,MEM_RELEASE);
    // Once patched we leave the pinned module and stub alive until process exit.
    return changed;
}
void snapshot() noexcept {
    if(!logf)return;
    const Read rd{}; const bool fp=interior::first_person(rd,base),car=interior::in_car(rd,base);
    up manager=0;float c[16]{},pos[4]{};float along=999.f,lateral=999.f;
    if(rd(base+0xa02cf40,c)&&rd(base+0x9e50650,manager)&&interior::ptr(manager)&&rd(manager+0x4c50+0x10a0+0x50,pos)){
        std::int16_t cell[2]{};std::memcpy(cell,reinterpret_cast<unsigned char*>(c)+60,4);
        float d[]={pos[0]-(c[12]+32.f*cell[0]),pos[1]-(c[13]+32.f*cell[1]),pos[2]-c[14]};
        along=d[0]*c[4]+d[1]*c[5]+d[2]*c[6];lateral=d[0]*c[0]+d[1]*c[1]+d[2]*c[2];
    }
    std::fprintf(logf,"ms=%llu enabled=%d fp=%d car=%d calls=%llu candidate=%llu applied=%llu other_minus1=%llu listener_forward=%.3f listener_lateral=%.3f shift_vehicle_lateral=%.3f rejected=%llu\n",
        static_cast<unsigned long long>(GetTickCount64()),int(enabled.load()),int(fp),int(car),
        calls.load(),candidates.load(),applied.load(),negative_other.load(),along,lateral,last_shift.load(),rejected.load());std::fflush(logf);
}
DWORD WINAPI worker(void*) {
    // Pin before installing any code reference, including in VISE hot reload.
    HMODULE pinned{}; if(!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_PIN,reinterpret_cast<LPCWSTR>(&worker),&pinned))return 0;
    wchar_t path[32768]{}; DWORD n=GetModuleFileNameW(self,path,32768);
    if(n&&n<32768){if(auto slash=std::wcsrchr(path,L'\\')){*(slash+1)=0; if(std::wcslen(path)+40<32768){wcscat_s(path,32768,L"QualyInteriorAudioFix.log");_wfopen_s(&logf,path,L"w");}}}
    if(logf){std::fprintf(logf,"QualyInteriorAudioFix v1.0; mode=AUTO; cars only; vehicle lateral centering; native longitudinal preserved; no REL edits\n");std::fflush(logf);}
    for(int retry=0;retry<30&&!base;retry++){base=locate();if(!base)Sleep(1000);}
    if(!base||!install()){
        if(logf){std::fprintf(logf,"NOT INSTALLED: image/signature/relay/atomic patch unavailable. No hook active.\n");std::fclose(logf);}return 0;
    }
    if(logf){std::fprintf(logf,"HOOK OK base=%p site=%p; AUTO\n",reinterpret_cast<void*>(base),reinterpret_cast<void*>(base+interior::site));std::fflush(logf);}
    enabled.store(true,std::memory_order_relaxed);
    auto last=GetTickCount64();
    for(;;){
        const auto now=GetTickCount64();
        if(now-last>=1000){last=now;snapshot();}
        Sleep(30);
    }
}
}
BOOL WINAPI DllMain(HINSTANCE module,DWORD reason,LPVOID) {
    if(reason==DLL_PROCESS_ATTACH){self=module;DisableThreadLibraryCalls(module);HANDLE thread=CreateThread(nullptr,0,worker,nullptr,0,nullptr);if(thread)CloseHandle(thread);}
    return TRUE;
}
