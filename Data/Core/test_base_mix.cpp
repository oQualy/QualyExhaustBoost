#include "dsp/base_mix.hpp"
#include <cassert>
#include <iostream>
int main(){
 using namespace BaseMix;
 for(int base:{-1200,-800,-400,0,500})for(unsigned l=0;l<6;l++){
  auto original=gain(base,l,8,false);
  assert(gain(base,l,0,true)==original);
  auto low=gain(base,l,3,true),mid=gain(base,l,5,true),high=gain(base,l,8,true);
  assert(original<=low&&low<=mid&&mid<=high&&high<=std::max(original,3.9810717f));
  if(l%2==0)assert(high==original);else assert(high>original);
 }
 assert(gain(-10000,1,8,true)==0);
 assert(gain(-1200,1,8,true)>gain(-1200,1,8,false)*5.8f);
 for(int a:{-1800,-1200,-800})for(unsigned l:{1u,3u,5u})assert(std::abs(gain(a,l,8,true,true)/gain(a,l,8,false)-std::pow(10.f,11.f/20.f))<.0001f);
 int b[3]={-1200,-600,100};const float f=cabin_factor(b,8);
 for(unsigned i=0;i<3;++i){unsigned l=1+2*i;assert(std::abs(gain(b[i],l,8,true,true,f)/gain(b[i],l,0,false)-f)<.0001f);}
 const auto c=command(3,.8f);assert(c.selector==0x83&&c.value==.8f&&c.a==1&&c.b==1&&c.flag==1);
 auto d=c;d.selector=3;assert(is_dynamic(0x28f9f9ec,d));d.selector=2;assert(!is_dynamic(0x28f9f9ec,d));
 assert(!is_dynamic(0x28f9f9ec,c));
 std::cout<<"PASS: separate native base gain, quiet-layer assist, no engine or mute changes, exact command format\n";
}
