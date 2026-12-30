#pragma once
#include "drive_presence.hpp"
#include "live_wave_gain.hpp"
namespace FallbackExhaust {
// Only the native isolated exhaust scalar's actual neutral fallback.
// A returned map may already contain the adjusted gain: never multiply it.
inline float adjust(float native,float defaultValue,uint32_t key,bool lookupSeen,bool mapPresent,
                    bool authorized,bool enabled,int profile,DrivePresence::Load load={},bool valid=false) noexcept {
 if(!enabled||!authorized||!lookupSeen||mapPresent||key!=0xd166e54au||defaultValue!=1.f||native!=defaultValue)return native;
 return DrivePresence::apply(native,LiveWave::output_db(profile),DrivePresence::overrun_adjust(load,profile,valid));
}
}
