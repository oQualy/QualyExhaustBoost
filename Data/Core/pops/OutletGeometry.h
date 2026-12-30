#pragma once
#include <cmath>
#include <cstdint>
#include <algorithm>
namespace QualyFlames {
struct OutletPoint {float x,y,z;};
enum class OutletRoute { Bone, Rear, Left, Right, Top };
inline constexpr float RearRiseMin=15.f,RearRiseMax=55.f;
inline float rear_rise(float random01) noexcept {return RearRiseMin+(RearRiseMax-RearRiseMin)*std::clamp(random01,0.f,1.f);}
inline bool valid_bounds(OutletPoint lo,OutletPoint hi) noexcept {
 const float w=hi.x-lo.x,l=hi.y-lo.y,h=hi.z-lo.z;
 return std::isfinite(w)&&std::isfinite(l)&&std::isfinite(h)&&w>.2f&&w<12.f&&l>.5f&&l<30.f&&h>.2f&&h<10.f;
}
// The entity-local native emits along -Y with zero rotation (previously
// confirmed by the user). Use spatially clear outlets; uncertain positions
// stay bone-attached. These tolerances are mod geometry heuristics, not
// game layout fields or claimed pipe-direction metadata.
inline OutletRoute outlet_route(OutletPoint p,OutletPoint lo,OutletPoint hi) noexcept {
 if(!valid_bounds(lo,hi)||!std::isfinite(p.x)||!std::isfinite(p.y)||!std::isfinite(p.z))return OutletRoute::Bone;
 float w=hi.x-lo.x,l=hi.y-lo.y,h=hi.z-lo.z;
 float y=(p.y-lo.y)/l,z=(p.z-lo.z)/h;
 float rear=std::abs(p.y-lo.y),left=std::abs(p.x-lo.x),right=std::abs(p.x-hi.x);
 float side=std::min(left,right);
 // Rear bumper tips can also lie close to lateral edges. Prefer rear
 // when that surface is clearly close, including both sides of a supercar.
 if(y<=.28f&&rear<=std::min(.28f*l,side+.18f))return OutletRoute::Rear;
 // An elevated outlet in the rear quarter is not proof of a vertical stack.
 if(y<=.18f)return OutletRoute::Rear;
 if(z>=.66f&&y>.28f&&y<.90f)return OutletRoute::Top;
 if(y>.08f&&y<.90f&&z<.66f&&side<=.24f*w&&side+.08f<rear)
  return left<right?OutletRoute::Left:OutletRoute::Right;
 return OutletRoute::Bone;
}
// Exact model ID from the runtime log, corroborated by equipped item B51766A5.
inline constexpr uint64_t Caracara4x4=0x72FF33CB56CBAFCBull;
// Verified in the user vehicle list and runtime QualyOutlet logs.
inline constexpr uint64_t Tempesta=0xC5DFEB180225A12Aull;
constexpr bool extra_flames_allowed(bool car,bool bike,bool quad) noexcept {
 return !bike&&(car||quad);
}
// All equipped outlets follow their native local bone orientation; a
// position-only inference cannot prove the direction of a curved tip.
constexpr OutletRoute vehicle_outlet_route(uint64_t,OutletPoint,OutletPoint,OutletPoint) noexcept {
 return OutletRoute::Bone;
}
inline float flame_scale(float lo,float hi,float random01,bool tint) noexcept {
 const float u=std::clamp(random01,0.f,1.f);
 // Use the full configured scale range, regardless of color.
 const float t=u; (void)tint;
 return lo+(hi-lo)*t;
}
inline OutletPoint outlet_rotation(OutletRoute r,float rise) noexcept {
 switch(r){
 // Native helper RVA 0x029849E0 performs sin/cos range reduction
 // directly on its input (2/pi, pi/2 constants), i.e. radians.
 case OutletRoute::Rear:return {-std::clamp(rise,0.f,RearRiseMax)*.0174532925199433f,0,0};
 // The lateral/stack inputs are intentionally unchanged from the visually approved build.
 case OutletRoute::Left:return {0,0,-90};
 case OutletRoute::Right:return {0,0,90};
 case OutletRoute::Top:return {-90,0,0};
 default:return {};
 }
}
// Small forward displacement in the particle attachment frame. Zero
// rotation preserves the equipped bone direction, including side and stacks.
// -Y is the established particle forward axis for this effect; actual mesh
// tip geometry is not exposed by the native. Offset is a tuning heuristic.
inline OutletPoint flame_tip_offset(float centimeters) noexcept {
 if(!std::isfinite(centimeters))return {};
 return {0.f,-std::clamp(centimeters,0.f,35.f)*.01f,0.f};
}
inline bool same_position(OutletPoint a,OutletPoint b) noexcept {
 const float x=a.x-b.x,y=a.y-b.y,z=a.z-b.z;return x*x+y*y+z*z<.04f*.04f;
}
}
