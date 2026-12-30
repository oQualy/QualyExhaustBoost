#pragma once
#include <atomic>
#include <algorithm>
#include <cmath>
#include "vehicle_polish.hpp"

namespace PopTuning {
// Additional gain relative to the already approved pop-only curve.
// Store centidB; +/- 50 is half a dB. 0 restores the previous curve exactly.
constexpr int defaultCenti=150,minCenti=-300,maxCenti=300;
inline std::atomic<int> extraCenti{defaultCenti};
inline int bounded(int n) noexcept {return std::clamp(n,minCenti,maxCenti);}
inline EngineBalance::Curve curve(unsigned rate,bool car,float trim,int centi) noexcept {
 auto c=car?VehiclePolish::car_pop(rate,trim):VehiclePolish::pop(rate);
 centi=bounded(centi);
 if(!centi)return c;
 const float db=float(centi)/100.f;
 c.fixedMakeup*=std::pow(10.f,db/20.f);
 // A small low-shelf lift only on verified pop audio; previous mids,
 // high frequencies, attack, release and peak ceiling are retained.
 // Recover the identical old timbre at 0 dB; do not boost bass when reducing.
 if(db>0.f)c.low=EngineBalance::shelf(115.f,4.5f+std::min(1.f,db*(2.f/3.f)),std::clamp(rate,16000u,48000u),false);
 return c;
}
}
