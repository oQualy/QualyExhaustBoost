#include "dsp/cabin_spatial.hpp"
#include <cassert>
#include <cstdio>
using namespace CabinSpatial;
static bool near(float a,float b){return std::abs(a-b)<.0001f;}
int main(){
 Vec l{3,5,1},r{1,0,0},f{0,1,0},s{5,2,0};
 auto a=center(s,l,r,f,true,true);
 assert(near(a.x,l.x)&&near(a.z,s.z)&&a.y<l.y);
 assert(near(dot(sub(a,l),sub(a,l)),dot(sub(s,l),sub(s,l))));
 auto b=center(s,l,r,f,false,true);assert(near(b.x,s.x));
 b=center(s,l,r,f,true,false);assert(near(b.x,s.x));
 b=center(s,l,{2,0,0},f,true,true);assert(near(b.x,s.x));
 a=center({5,5,1},l,r,f,true,true);
 assert(near(a.x,l.x)&&near(a.y,7.f)&&near(a.z,1.f));
 // Rotation with the camera and preservation of the sign of the depth.
 a=center({0,7,2},l,{0,1,0},{-1,0,0},true,true);
 assert(near(a.y,l.y)&&near(a.z,2.f)&&a.x<l.x);
 assert(near(dot(sub(a,l),sub(a,l)),dot(sub({0,7,2},l),sub({0,7,2},l))));
 // Tilted native pose: the lateral axis must vanish in its own basis,
 // and projection along listener-up and distance remain unchanged.
 const float k=std::sqrt(.5f); Vec rr{k,0,k},ff{0,1,0},uu{-k,0,k};
 assert(orthonormal(rr,ff,uu)&&!orthonormal(rr,rr,uu));
 s=add(l,add(mul(rr,2),add(mul(ff,-3),mul(uu,.4f))));
 a=center(s,l,rr,ff,true,true);
 assert(near(dot(sub(a,l),rr),0)&&near(dot(sub(a,l),uu),.4f));
 assert(near(dot(sub(a,l),sub(a,l)),dot(sub(s,l),sub(s,l))));
 a=center(s,l,rr,ff,true,true,8.f);
 assert(dot(sub(a,l),rr)<0&&near(dot(sub(a,l),uu),.4f));
 assert(near(dot(sub(a,l),sub(a,l)),dot(sub(s,l),sub(s,l))));
 b=center(s,l,rr,ff,false,true,8.f);assert(near(b.x,s.x)&&near(b.y,s.y)&&near(b.z,s.z));
 Vec right{},forward{};
 assert(resolve_axes({1,0,0},{0,1,0},{0,0,1},0,right,forward));
 assert(near(right.x,1.f)&&near(forward.y,1.f));
 assert(resolve_axes({0,1,0},{-1,0,0},{0,0,1},0,right,forward));
 assert(near(right.x,1.f)&&near(forward.y,1.f));
 assert(resolve_axes({1,0,0},{0,1,0},{0,0,1},90,right,forward));
 assert(near(right.y,1.f)&&near(forward.x,1.f));
 assert(!resolve_axes({1,0,0},{0,1,0},{0,0,1},45,right,forward));
 assert(yaw_axes(90,right,forward));
 assert(near(right.y,1.f)&&near(forward.x,-1.f));
 a=center({0,7,2},l,right,forward,true,true);
 assert(near(a.y,l.y)&&near(a.z,2.f)&&a.x<l.x);
 assert(!yaw_axes(361,right,forward));
 const Vec perm[3]{{0,0,1},{1,0,0},{0,1,0}};
 assert(resolve_listener_axes(perm,0,right,forward)&&near(right.x,1.f));
 a=center({5,2,0},l,right,forward,true,true);
 assert(near(a.x,l.x)&&near(dot(sub(a,l),sub(a,l)),dot(sub({5,2,0},l),sub({5,2,0},l))));
 puts("Cabin spatial math: PASS (distance, elevation, orientation, bypass)");
}
