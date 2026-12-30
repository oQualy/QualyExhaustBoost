#pragma once
#include <cmath>
#include <algorithm>
namespace CabinSpatial {
// Position-only math for a verified exhaust emitter, in the native listener
// coordinate system. No memory access, no hooks, no channel duplication.
struct Vec {float x,y,z;};
inline bool finite(Vec v) noexcept {return std::isfinite(v.x)&&std::isfinite(v.y)&&std::isfinite(v.z);}
inline Vec sub(Vec a,Vec b) noexcept {return {a.x-b.x,a.y-b.y,a.z-b.z};}
inline Vec add(Vec a,Vec b) noexcept {return {a.x+b.x,a.y+b.y,a.z+b.z};}
inline Vec mul(Vec a,float k) noexcept {return {a.x*k,a.y*k,a.z*k};}
inline float dot(Vec a,Vec b) noexcept {return a.x*b.x+a.y*b.y+a.z*b.z;}
inline bool orthonormal(Vec r,Vec f,Vec u) noexcept {
 return finite(r)&&finite(f)&&finite(u)&&
 std::abs(dot(r,r)-1.f)<.01f&&std::abs(dot(f,f)-1.f)<.01f&&std::abs(dot(u,u)-1.f)<.01f&&
 std::abs(dot(r,f))<.01f&&std::abs(dot(r,u))<.01f&&std::abs(dot(f,u))<.01f;
}
// Native matrix ordering is not assumed to be identical to the gameplay
// camera orientation. Validate the horizontal right direction against yaw;
// selecting the opposite sign makes no difference for zero lateral offset.
inline bool resolve_axes(Vec a,Vec b,Vec up,float yaw,Vec& right,Vec& forward) noexcept {
 if(!orthonormal(a,b,up)||!std::isfinite(yaw)||std::abs(yaw)>360.f)return false;
 const float rad=yaw*.01745329252f;
 const Vec expected{std::cos(rad),std::sin(rad),0.f};
 const float da=dot(a,expected),db=dot(b,expected);
 const float aa=std::abs(da),ab=std::abs(db);
 if(std::max(aa,ab)<.80f||std::abs(aa-ab)<.20f)return false;
 if(aa>ab){right=mul(a,std::copysign(1.f,da));forward=b;}
 else {right=mul(b,std::copysign(1.f,db));forward=a;}
 return true;
}
// The native sub-listener may store its vertical axis in a different slot.
inline bool resolve_listener_axes(const Vec* axes,float yaw,Vec& right,Vec& forward) noexcept {
 if(!orthonormal(axes[0],axes[1],axes[2]))return false;
 unsigned up=0;
 for(unsigned i=1;i<3;i++)if(std::abs(axes[i].z)>std::abs(axes[up].z))up=i;
 return resolve_axes(axes[(up+1)%3],axes[(up+2)%3],axes[up],yaw,right,forward);
}
// Camera yaw is supplied by the verified gameplay camera native.
// Use only as fallback when the native sound listener is close to that
// camera but its primary matrix was rejected.
inline bool yaw_axes(float yaw,Vec& right,Vec& forward) noexcept {
 if(!std::isfinite(yaw)||std::abs(yaw)>360.f)return false;
 const float rad=yaw*.01745329252f;
 right={std::cos(rad),std::sin(rad),0.f};
 forward={-right.y,right.x,0.f};
 return true;
}
// Remove lateral azimuth without raising the source, changing its distance,
// or moving an exterior sound in the wrong camera mode. Caller must supply
// separately verified native listener orientation and exhaust ownership.
// For a pitched basis, listener-relative elevation is preserved.
inline Vec center(Vec source,Vec listener,Vec right,Vec forward,
                  bool cabin,bool exclusiveExhaust,float leftDegrees=0.f) noexcept {
 if(!cabin||!exclusiveExhaust||!finite(source)||!finite(listener)||!finite(right)||!finite(forward))return source;
 if(std::abs(dot(right,right)-1.f)>.01f||std::abs(dot(forward,forward)-1.f)>.01f||std::abs(dot(right,forward))>.01f)return source;
 const Vec delta=sub(source,listener);
 const float lateral=dot(delta,right),depth=dot(delta,forward);
 const float radius=std::hypot(lateral,depth);
 if(!std::isfinite(radius)||radius<.01f)return source;
 const float angle=std::isfinite(leftDegrees)?std::clamp(leftDegrees,0.f,15.f)*.01745329252f:0.f;
 const auto planar=add(mul(forward,std::copysign(radius*std::cos(angle),std::abs(depth)<.01f?1.f:depth)),mul(right,-radius*std::sin(angle)));
 return add(listener,add(sub(sub(delta,mul(right,lateral)),mul(forward,depth)),planar));
}
}
