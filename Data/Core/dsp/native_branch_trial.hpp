#pragma once
// Research-only route. Not enabled by the installer or runtime entry.
// The 36 records are graph members; audible release-only role is not yet
// demonstrated. Never enable globally until that is independently verified.
#include "native_branch_gain.hpp"
#include "hooks.hpp"
#include <intrin.h>
#include <atomic>
namespace NativeBranchTrial {
constexpr uintptr_t ParserRva=0x4ed7230,CallerRva=0x4ed69ab;
constexpr uint8_t ParserEntry[]={0x41,0x57,0x41,0x56,0x41,0x54,0x56,0x57,0x55,0x53,0x48,0x83,0xec,0x20};
constexpr uint8_t CallerEntry[]={0xe8,0x80,0x08,0x00,0x00};
using Parser=const uint8_t*(*)(const uint8_t*,void*);
inline Hook hook;
inline Parser original=nullptr;
inline uintptr_t image=0;
inline std::atomic<uint64_t> accepted{0},modified{0};
__declspec(noinline) inline const uint8_t* parse(const uint8_t* record,void* output){
 const bool caller=reinterpret_cast<uintptr_t>(_ReturnAddress())==image+CallerRva+sizeof(CallerEntry);
 const uint8_t* result=original(record,output);
 if(!caller||!record||!output)return result;
 uint8_t data[139]{};
 const auto address=reinterpret_cast<uintptr_t>(record);
 if(!readmem(address,data,4))return result;
 const auto length=NativeBranch::record_size(data,4);
 if(!length||!readmem(address,data,length)||!NativeBranch::known(data,length))return result;
 if(reinterpret_cast<uintptr_t>(result)!=address+(length==135?2:6))return result;
 accepted.fetch_add(1,std::memory_order_relaxed);
 const auto gainAddr=reinterpret_cast<uintptr_t>(output)+0x1a;
 int16_t originalGain=0,value=0;
 if(!readmem(gainAddr,&originalGain,sizeof(originalGain))||!NativeBranch::gain(originalGain,value))return result;
 SIZE_T done=0;
 if(WriteProcessMemory(GetCurrentProcess(),reinterpret_cast<void*>(gainAddr),&value,sizeof(value),&done)&&done==sizeof(value))
  modified.fetch_add(1,std::memory_order_relaxed);
 return result;
}
// Requires an independent disk-signature verification and release-role proof.
// The caller must pin the module for the lifetime of the game.
inline bool install(uintptr_t base,bool diskVerified,bool releaseRoleVerified){
 if(!diskVerified||!releaseRoleVerified||!base)return false;
 uint8_t bytes[sizeof(CallerEntry)]{};
 if(!readmem(base+CallerRva,bytes,sizeof(bytes))||memcmp(bytes,CallerEntry,sizeof(bytes)))return false;
 if(!hook.prepare(base+ParserRva,reinterpret_cast<uintptr_t>(&parse),ParserEntry,sizeof(ParserEntry),false)){hook.discard();return false;}
 image=base;original=reinterpret_cast<Parser>(hook.original);
 if(!commit_hooks(&hook,1)){hook.discard();original=nullptr;return false;}
 return true;
}
}
