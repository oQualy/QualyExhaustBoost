#pragma once
#include <cmath>
namespace CabinDirection {
// Native coordinates use X lateral, Y front/rear, Z up. Preserve
// directional length, elevation, and the fourth (gain) component.
inline bool center(float* d) noexcept {
 const float x=d[0], y=d[1], z=d[2];
 const float norm=x*x+y*y+z*z;
 if(!std::isfinite(norm)||norm<0.81f||norm>1.21f||!std::isfinite(d[3])||std::abs(x)<0.00001f) return false;
 d[0]=0.f;
 d[1]=std::copysign(std::hypot(x,y),y);
 return true;
}
inline bool center_pair(const float* in,float* out) noexcept {
 for(int i=0;i<8;++i)out[i]=in[i];
 const bool a=center(out), b=center(out+4);
 return a||b;
}
}
