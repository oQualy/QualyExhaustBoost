#pragma once
// Only player-controlled road vehicles carrying the native exhaust-mod flag.
// Factory backfire is left to the original engine routine.
constexpr bool qualy_tuned_pop(bool driver,bool hasBank,bool exhaustMod) noexcept {
 return driver&&hasBank&&exhaustMod;
}
