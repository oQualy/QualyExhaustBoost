#include "pops/OutletGeometry.h"
#include <cassert>
#include <cstdio>
using namespace QualyFlames;
int main(){
 OutletPoint lo{-1,-2.4f,-.5f},hi{1,2.4f,1.3f};
 assert(outlet_route({-.65f,-2.35f,-.2f},lo,hi)==OutletRoute::Rear);
 assert(outlet_route({ .65f,-2.35f,-.2f},lo,hi)==OutletRoute::Rear);
 assert(outlet_route({-1,-.8f,-.2f},lo,hi)==OutletRoute::Left);
 assert(outlet_route({ 1,-.8f,-.2f},lo,hi)==OutletRoute::Right);
 assert(outlet_route({.6f,.3f,1.2f},lo,hi)==OutletRoute::Top);
 assert(outlet_route({0,0,0},lo,hi)==OutletRoute::Bone);
 assert(outlet_route({0,0,0},{},{})==OutletRoute::Bone);
 assert(outlet_route({.45f,-2.15f,1.05f},lo,hi)==OutletRoute::Rear);
 assert(outlet_route({-.45f,-2.15f,1.05f},lo,hi)==OutletRoute::Rear);
 assert(std::abs(outlet_rotation(OutletRoute::Rear,65).x+55*.0174532925199433f)<1e-5f);
 assert(std::abs(outlet_rotation(OutletRoute::Rear,90).x+55*.0174532925199433f)<1e-5f);
 assert(outlet_rotation(OutletRoute::Rear,0).x==0);
 for(int i=0;i<=1000;++i){
  float a=rear_rise(i/1000.f);
  assert(a>=15&&a<=55);
  assert(outlet_rotation(OutletRoute::Rear,a).x>=-1.f);
  assert(std::cos(outlet_rotation(OutletRoute::Rear,a).x)>.57f);
 }

 assert(outlet_rotation(OutletRoute::Left,65).z==-90);
 assert(outlet_rotation(OutletRoute::Right,65).z==90);
 assert(outlet_rotation(OutletRoute::Top,65).x==-90);
 assert(!same_position({-.65f,-2.35f,-.2f},{.65f,-2.35f,-.2f}));
 assert(same_position({-.65f,-2.35f,-.2f},{-.66f,-2.35f,-.2f}));
 assert(vehicle_outlet_route(Tempesta,{.65f,-2.35f,-.2f},lo,hi)==OutletRoute::Bone);
 assert(vehicle_outlet_route(Tempesta,{-.65f,-2.35f,-.2f},lo,hi)==OutletRoute::Bone);
 assert(vehicle_outlet_route(Caracara4x4,{.756f,-1.197f,.861f},lo,hi)==OutletRoute::Bone);
 assert(vehicle_outlet_route(0x89A0FB6C8537830Eull,{-1,-.8f,-.2f},lo,hi)==OutletRoute::Bone);
 assert(vehicle_outlet_route(0x89A0FB6C8537830Eull,{1,-.8f,-.2f},lo,hi)==OutletRoute::Bone);
 for(auto p:{OutletPoint{.6f,.3f,1.2f},OutletPoint{.65f,-2.35f,-.2f},OutletPoint{0,0,0}}){
  assert(vehicle_outlet_route(0x123ull,p,lo,hi)==OutletRoute::Bone);
 }
 assert(extra_flames_allowed(true,false,false));
 assert(extra_flames_allowed(false,false,true));
 assert(!extra_flames_allowed(false,true,false));
 assert(!extra_flames_allowed(true,true,false));
 assert(!extra_flames_allowed(false,false,false));
 for(int i=0;i<=1000;i++){
  float u=i/1000.f;
  float plain=flame_scale(150,260,u,false),tinted=flame_scale(150,260,u,true);
  assert(plain>=150&&plain<=260&&tinted>=plain-.001f&&tinted<=260.001f);
 }
 assert(std::abs(flame_tip_offset(18.f).y+.18f)<1e-6f);
 assert(flame_tip_offset(0.f).y==0.f&&flame_tip_offset(-10.f).y==0.f);
 assert(std::abs(flame_tip_offset(100.f).y+.35f)<1e-6f);
 puts("PASS: native bone directions for all models, unchanged scale and duplicate tip rejection.");
}
