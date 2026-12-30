#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
namespace BaseMix {
// Native layer config at +0x73+2*layer is signed centidecibels.
// This is the static component applied to a real subvoice, not slot 0
// (the animated crossfade). Quiet base layers receive a bounded assist.
inline float gain(int centidb,unsigned layer,int db,bool authorized,bool cabin=false,float cabinFactor=0.f) noexcept {
 if(centidb<-9900)return 0.f; // native 99 + dB >= 0 gate
 const float original=std::pow(10.f,centidb/2000.f);
 if(!authorized||db<=0||(layer!=1&&layer!=3&&layer!=5))return original;
 const float strength=std::clamp(db/8.f,0.f,1.f);
 const float extra=(cabin?3.f:layer==5?2.f:4.f)*strength;
 const float quiet=cabin?0.f:std::clamp((-centidb/100.f-3.f)*.5f,0.f,4.f)*strength;
 const float wanted=original*(cabin&&cabinFactor>0.f?cabinFactor:std::pow(10.f,(db+extra+quiet)/20.f));
 // Up to a +12 dB absolute layer fader, never reduce native value.
 return std::min(wanted,std::max(original,3.9810717f));
}
// For the cabin compute one scalar from the loudest of the three layers.
// This avoids asymmetric capping of an individual layer of the same parent.
inline float cabin_factor(const int (&centidb)[3],int profile) noexcept {
 const float strength=std::clamp(profile/8.f,0.f,1.f);
 float maxBase=0.f;
 for(auto db:centidb)maxBase=std::max(maxBase,gain(db,1,0,false));
 const float desired=std::pow(10.f,(profile+3.f*strength)/20.f);
 return maxBase>0.f?std::min(desired,std::max(1.f,3.9810717f/maxBase)):1.f;
}
struct Command {
 uint32_t header=0x06000030,hash=0;
 float value=0.f,a=1.f,b=1.f;
 uint8_t flag=1,selector=0,pad[2]{};
};
static_assert(sizeof(Command)==24);
inline Command command(unsigned layer,float value) noexcept {
 Command c;c.value=value;c.selector=static_cast<uint8_t>(0x80u|layer);return c;
}
inline bool is_dynamic(uint32_t hash,const Command& c) noexcept {
 return hash==0x28f9f9ecu&&c.header==0x06000030u&&(c.selector==1||c.selector==3||c.selector==5);
}
}
