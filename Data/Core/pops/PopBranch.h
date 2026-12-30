#pragma once
#include <cstdint>
// Existing native graph gate; alternate branch is only selected for known
// overrun events, and never if either branch is null or invalid.
inline bool alternate_pop_branch(bool enabled,uint32_t event,uint32_t lhs,uint32_t rhs,
                                 uint32_t t,uint32_t f) noexcept {
 return enabled&&(event==0xD09AE492u||event==0x4F40F76Cu)
      &&lhs==0xE326FBEAu&&rhs==0x56048C52u
      &&t!=0x00100003u&&f!=0x00100003u&&t!=0&&f!=0&&t!=f;
}
