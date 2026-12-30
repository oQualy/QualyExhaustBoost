#pragma once
#include <windows.h>
#include <tlhelp32.h>
#include <cstdint>
#include <cstring>
#include <array>
#include <limits>
#include "prologue.hpp"
#include <initializer_list>
inline bool readmem(uintptr_t a,void* out,size_t n){
    SIZE_T got=0;return a>=0x10000 && ReadProcessMemory(GetCurrentProcess(),reinterpret_cast<const void*>(a),out,n,&got)&&got==n;
}
inline bool codeptr(uintptr_t a){
    MEMORY_BASIC_INFORMATION m{};if(!VirtualQuery(reinterpret_cast<void*>(a),&m,sizeof(m)))return false;
    return m.State==MEM_COMMIT&&!(m.Protect&(PAGE_GUARD|PAGE_NOACCESS))&&(m.Protect&(PAGE_EXECUTE|PAGE_EXECUTE_READ|PAGE_EXECUTE_READWRITE|PAGE_EXECUTE_WRITECOPY));
}
inline void absjump(uint8_t* at,uintptr_t dest){
    const uint8_t head[]={0xff,0x25,0,0,0,0};std::memcpy(at,head,6);std::memcpy(at+6,&dest,8);
}
struct Hook {
    uintptr_t at=0, original=0; uint8_t* page=nullptr;size_t n=0;
    std::array<uint8_t,32> before{},after{};
    bool prepare(uintptr_t a,uintptr_t dest,const uint8_t* expected,size_t expected_n,bool accept_chain){
        at=a;if(!codeptr(a)||!readmem(a,before.data(),before.size()))return false;
        if(accept_chain&&before[0]==0xe9){
            // Darner replacement uses E9 followed by INT3 up to the complete original prologue.
            if(expected_n<5)return false;
            for(size_t i=5;i<expected_n;i++)if(before[i]!=0xcc)return false;
            int32_t rel;std::memcpy(&rel,before.data()+1,4);original=a+5+rel;
            if(!codeptr(original))return false;n=5;
        }else{
            if(expected_n&&std::memcmp(before.data(),expected,expected_n))return false;
            while(n<5){size_t l=safe_len(before.data()+n,before.size()-n);if(!l)return false;n+=l;}
        }
        SYSTEM_INFO si{};GetSystemInfo(&si);uintptr_t gran=si.dwAllocationGranularity;
        uintptr_t center=a&~(gran-1);
        for(uintptr_t d=gran; d<0x60000000 && !page; d+=gran){
            for(int dir:{1,-1}){
                if(dir<0&&center<d)continue;uintptr_t candidate=dir>0?center+d:center-d;
                page=static_cast<uint8_t*>(VirtualAlloc(reinterpret_cast<void*>(candidate),4096,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE));
                if(page)break;
            }
        }
        if(!page)return false;
        absjump(page,dest);
        if(!original){std::memcpy(page+32,before.data(),n);absjump(page+32+n,a+n);original=reinterpret_cast<uintptr_t>(page+32);}
        auto delta=static_cast<int64_t>(reinterpret_cast<uintptr_t>(page))-static_cast<int64_t>(a+5);
        if(delta<INT32_MIN||delta>INT32_MAX)return false;
        after.fill(0xcc);after[0]=0xe9;int32_t r=static_cast<int32_t>(delta);std::memcpy(after.data()+1,&r,4);
        DWORD old=0;if(!VirtualProtect(page,4096,PAGE_EXECUTE_READ,&old))return false;
        FlushInstructionCache(GetCurrentProcess(),page,4096);return true;
    }
    bool prepare_call(uintptr_t a,uintptr_t dest,uintptr_t target,const uint8_t* expected){
        at=a;n=5;if(!codeptr(a)||!codeptr(target)||!readmem(a,before.data(),5)||(expected[0]!=0xe8&&expected[0]!=0xe9)||before[0]!=expected[0]||
           std::memcmp(before.data(),expected,5))return false;
        int32_t rel=0;std::memcpy(&rel,before.data()+1,4);
        if(a+5+rel!=target)return false;
        original=target;
        SYSTEM_INFO si{};GetSystemInfo(&si);uintptr_t gran=si.dwAllocationGranularity;
        uintptr_t center=a&~(gran-1);
        for(uintptr_t d=gran;d<0x60000000&&!page;d+=gran){
            for(int dir:{1,-1}){
                if(dir<0&&center<d)continue;
                page=static_cast<uint8_t*>(VirtualAlloc(reinterpret_cast<void*>(dir>0?center+d:center-d),4096,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE));
                if(page)break;
            }
        }
        if(!page)return false;
        absjump(page,dest);
        auto delta=static_cast<int64_t>(reinterpret_cast<uintptr_t>(page))-static_cast<int64_t>(a+5);
        if(delta<INT32_MIN||delta>INT32_MAX)return false;
        after[0]=expected[0];rel=static_cast<int32_t>(delta);std::memcpy(after.data()+1,&rel,4);
        DWORD old=0;if(!VirtualProtect(page,4096,PAGE_EXECUTE_READ,&old))return false;
        FlushInstructionCache(GetCurrentProcess(),page,4096);return true;
    }
    // Replace exactly one verified 5-byte instruction with a CALL to a
    // bridge that replays it. The bridge returns to the original next byte.
    bool prepare_inline_call(uintptr_t a,uintptr_t dest,const uint8_t (&expected)[5]){
        at=a;n=5;
        if(!codeptr(a)||!readmem(a,before.data(),n)||std::memcmp(before.data(),expected,n))return false;
        SYSTEM_INFO si{};GetSystemInfo(&si);uintptr_t gran=si.dwAllocationGranularity;
        uintptr_t center=a&~(gran-1);
        for(uintptr_t d=gran;d<0x60000000&&!page;d+=gran){
            for(int dir:{1,-1}){
                if(dir<0&&center<d)continue;uintptr_t candidate=dir>0?center+d:center-d;
                page=static_cast<uint8_t*>(VirtualAlloc(reinterpret_cast<void*>(candidate),4096,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE));
                if(page)break;
            }
        }
        if(!page)return false;
        absjump(page,dest);
        auto delta=static_cast<int64_t>(reinterpret_cast<uintptr_t>(page))-static_cast<int64_t>(a+5);
        if(delta<INT32_MIN||delta>INT32_MAX)return false;
        after[0]=0xe8;const int32_t rel=static_cast<int32_t>(delta);std::memcpy(after.data()+1,&rel,4);
        DWORD old=0;if(!VirtualProtect(page,4096,PAGE_EXECUTE_READ,&old))return false;
        FlushInstructionCache(GetCurrentProcess(),page,4096);return true;
    }
    void discard(){if(page){VirtualFree(page,0,MEM_RELEASE);page=nullptr;}}
};
// Freeze the other existing threads only for the short transactional write;
// refuse if a thread is in the overwritten range or cannot be inspected.
inline bool commit_hooks(Hook* hooks,size_t n) {
    std::array<HANDLE,512> threads{};size_t count=0;bool ok=true;
    HANDLE snap=CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD,0);if(snap==INVALID_HANDLE_VALUE)return false;
    THREADENTRY32 t{};t.dwSize=sizeof(t);DWORD pid=GetCurrentProcessId(),tid=GetCurrentThreadId();
    if(!Thread32First(snap,&t)){CloseHandle(snap);return false;}
    do{
        if(t.th32OwnerProcessID!=pid||t.th32ThreadID==tid)continue;
        if(count==threads.size()){ok=false;break;}
        HANDLE h=OpenThread(THREAD_SUSPEND_RESUME|THREAD_GET_CONTEXT|THREAD_QUERY_INFORMATION,FALSE,t.th32ThreadID);
        if(!h){ok=false;break;}threads[count++]=h;
    }while(Thread32Next(snap,&t));
    CloseHandle(snap);
    size_t stopped=0;
    if(ok)for(;stopped<count;stopped++){
        if(SuspendThread(threads[stopped])==DWORD(-1)){ok=false;break;}
    }
    if(ok)for(size_t i=0;i<stopped;i++){
        CONTEXT ctx{};ctx.ContextFlags=CONTEXT_CONTROL;
        if(!GetThreadContext(threads[i],&ctx)){ok=false;break;}
        for(size_t j=0;j<n;j++)if(ctx.Rip>=hooks[j].at&&ctx.Rip<hooks[j].at+hooks[j].n)ok=false;
    }
    std::array<DWORD,32> prot{};if(n>prot.size())ok=false;size_t writable=0;
    if(ok)for(;writable<n;writable++){
        auto& h=hooks[writable];
        if(std::memcmp(reinterpret_cast<void*>(h.at),h.before.data(),h.n)||!VirtualProtect(reinterpret_cast<void*>(h.at),h.n,PAGE_EXECUTE_READWRITE,&prot[writable])){ok=false;break;}
    }
    if(ok)for(size_t j=0;j<n;j++){
        auto& h=hooks[j];std::memcpy(reinterpret_cast<void*>(h.at),h.after.data(),h.n);
        FlushInstructionCache(GetCurrentProcess(),reinterpret_cast<void*>(h.at),h.n);
    }
    for(size_t j=writable;j-->0;){DWORD old;VirtualProtect(reinterpret_cast<void*>(hooks[j].at),hooks[j].n,prot[j],&old);}
    for(size_t i=0;i<stopped;i++)ResumeThread(threads[i]);
    for(size_t i=0;i<count;i++)CloseHandle(threads[i]);
    return ok;
}
