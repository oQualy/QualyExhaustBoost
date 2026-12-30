#pragma once
#include "native_branch_keys.hpp"
#include <cstddef>
#include <cstdint>
namespace NativeBranch {
inline unsigned record_size(const uint8_t* p,size_t n) noexcept {
 if(n<4||p[0]!=44)return 0;
 if(p[1]==0)return 135;
 if(p[1]==9&&p[2]==0&&p[3]==8)return 139;
 return 0;
}
inline uint64_t fingerprint(const uint8_t* p,size_t n) noexcept {
 uint64_t h=0xcbf29ce484222325ULL;for(size_t i=0;i<n;i++)h=(h^p[i])*0x100000001b3ULL;return h;
}
inline bool known(const uint8_t* p,size_t n) noexcept {
 if(record_size(p,n)!=n)return false;
 auto hash=fingerprint(p,n);
 for(auto k:keys)if(k.length==n&&k.fingerprint==hash)return true;
 return false;
}
// Gain in signed centidecibels, confirmed by native disassembly.
// Reject unexpected source values rather than adding arbitrary volume.
inline bool gain(int16_t old,int16_t& result) noexcept {
 if(old<-30000||old>2100)return false;
 result=static_cast<int16_t>(old+300);return true;
}
}
