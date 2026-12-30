#pragma once
#include <cstdint>
namespace LiveVoicePool {
// The mixer dispatch masks to eleven bits. The actual parameter-map
// lookup at 53F6109/53F6120 uses the full 16-bit voice identifier.
inline constexpr bool matches(unsigned slot,uint16_t voice,uint16_t map) noexcept {
 return slot<2048&&voice!=0xffffu&&voice==map&&(voice&0x7ffu)==slot;
}
// Native dispatch command carries an 11-bit index. The parent address must
// be the exact start of a live pool slot; caller also verifies occupancy.
inline bool handle_from_parent(uintptr_t pool,unsigned count,unsigned stride,
                               uintptr_t parent,unsigned& handle) noexcept {
 if(!pool||!count||!stride||parent<pool)return false;
 const auto delta=parent-pool;
 if(delta%stride)return false;
 const auto index=delta/stride;
 if(index>=count||index>=2048)return false;
 handle=static_cast<unsigned>(index);
 return true;
}
}
