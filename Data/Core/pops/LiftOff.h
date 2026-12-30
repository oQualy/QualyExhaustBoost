#pragma once
#include <cmath>
#include <cstdint>
// Mod-side scheduling settings, not game-native parameters.
struct LiftState {
    uint64_t held=0, due=0, last=0;
    unsigned remaining=0;
    int gear=0;
    bool armed=false;
    bool step(uint64_t now,int g,float rpm,float throttle,bool enabled) {
        if (!enabled || !std::isfinite(rpm) || !std::isfinite(throttle) ||
            rpm<0 || rpm>1.1f || throttle<0 || throttle>1.1f || g<=0 ||
            (last && (now<last || now-last>500)) || (gear && g!=gear)) {
            *this={}; gear=g; last=now; return false;
        }
        gear=g; last=now;
        if (throttle>=.45f && rpm>=.55f) {
            remaining=0; due=0;
            if (!held) held=now;
            if (now-held>=250) armed=true;
            return false;
        }
        held=0;
        if (throttle>.12f || rpm<.43f) { remaining=0; due=0; armed=false; return false; }
        if (armed) {
            armed=false;
            if (rpm>=.58f) { remaining=rpm>=.90f?2:1; due=now+100; }
        }
        if (!remaining || now<due) return false;
        --remaining;
        due=now+400;
        return true;
    }
};
