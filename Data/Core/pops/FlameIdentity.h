#pragma once
#include <cstdint>
namespace QualyFlames {
using Identity = uint64_t;
inline constexpr uint32_t PopConfirmationMs=350;
// A successful ECS field read returns the full 32-bit ID. Reserve token zero
// exclusively for a failed read; no assumed class or archetype.
constexpr Identity identity(uint32_t raw) noexcept { return Identity(raw)+1; }
constexpr bool follows(Identity current, Identity event) noexcept {
 return current!=0 && current==event;
}
// Pair the timestamp with the full entity ID. A late producer from the
// previous vehicle cannot be consumed for the next vehicle.
constexpr uint64_t event_stamp(Identity id,uint32_t ms) noexcept {
 return id ? ((id-1)<<32)|ms : 0;
}
constexpr bool fresh_event(uint64_t event,Identity current,uint32_t now) noexcept {
 return event && current && (event>>32)==current-1 &&
        uint32_t(now-uint32_t(event))<=180;
}
}
