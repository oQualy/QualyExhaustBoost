#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
// Vehicle model IDs from the supplied Darner trainer vehicle table.
// The eight banks and their owners below were audited via the original REL graphs;
// the user explicitly includes non-supercars with the same audio banks.
constexpr uint64_t ThraxModel=0x98616824B640027Aull;
constexpr uint64_t VitelloModel=0xB6D4DCD1E5ACCBE0ull;
constexpr uint64_t Cheetah2Model=0xA7F6AF9F0637077Cull;
constexpr uint64_t CoquetteD10Model=0x96F79E5E3405B7E9ull;
constexpr bool performance_engine(uint64_t model) noexcept {
 switch(model){
 case ThraxModel:case VitelloModel:case Cheetah2Model:
 case 0xD3A19CECE719C563ull: // Elegy only; Cypher retains previous curve
 case 0xC5DFEB180225A12Aull: // Tempesta
 case 0xE2DB600C92AC9F01ull: // Zorrusso
 case 0x53A3F4AE497E0C3Bull: // Furia
 case 0x9132B1FA6B156C7Cull: // Emerus
 case 0x541613F9417C82BAull: // Infernus2, shared with Emerus
 case 0xFC18EF4CCE88602Dull: // Itali RSX, shared with Furia
 case CoquetteD10Model:     // shared with Furia
 case 0xA01897A6CC17886Aull: // Toros, shared with Tempesta
  return true;
 default:return false;
 }
}
inline float high_rpm_amount(float rpm,float throttle) noexcept {
 if(throttle<.55f)return 0.f;
 float t=std::clamp((rpm-.78f)/.18f,0.f,1.f);
 return t*t*(3.f-2.f*t);
}
inline float varied_flame(float draw,float prior) noexcept {
 float u=std::clamp(draw,0.f,1.f);
 // Small, medium and large bursts; favor the larger native effect.
 float x=u<.25f?u*.8f:u<.5f?.38f+(u-.25f)*.8f:.78f+(u-.5f)*.44f;
 // Avoid successive nearly identical sizes, including the tinted effects.
 if(prior>=0.f&&std::abs(x-prior)<.26f)x=prior<.5f?.92f:.10f;
 return x;
}
