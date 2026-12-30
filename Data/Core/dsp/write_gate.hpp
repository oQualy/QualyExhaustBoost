#pragma once
#include <cstdint>
#include <cmath>
namespace ExhaustPublication {
inline constexpr uint32_t Key=0xd166e54au;
// The only allowed publication is the exact original value from this
// invocation, tagged with a live entity and a resolved parent.
inline bool candidate(uint32_t key,float native,float original,float adjusted,bool enabled) noexcept {
 return enabled&&key==Key&&std::isfinite(native)&&native>0.f&&native==original&&
        std::isfinite(adjusted)&&adjusted>native;
}
inline bool owner(unsigned handle,unsigned expected,bool generationLive,bool authorized,bool mapHasKey) noexcept {
 return handle<2048&&handle==expected&&generationLive&&authorized&&mapHasKey;
}
inline bool confirmed(float expected,float actual) noexcept {
 return std::isfinite(expected)&&expected>0.f&&actual==expected;
}
}
