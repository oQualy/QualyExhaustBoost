#pragma once
#include <cstdint>
#include <cstddef>
#include <cmath>
#include <cstring>

namespace interior {
using up = std::uintptr_t;
constexpr up gameplay=0x99fece8, dominant=0x98c14e8, local_player=0xab56e38;
constexpr up ped_stride=0xabbeecc, ped_map=0xabbeed8, ped_pools=0xabbeee8;
constexpr up frontend=0x9848c01, user_pause=0xabbe2e0, menu_pause=0xabbe2e1;
constexpr up site=0xb428a7, block=0xb428a0, native_fn=0xb43240;
constexpr unsigned char expected[16]={0x89,0x44,0x24,0x20,0xc5,0xf8,0x77,0xe8,0x94,0x09,0,0,0x8b,0x15,0xf6,0x34};

inline bool ptr(up p) noexcept { return p>=0x10000 && p<0x00007fffffff0000ULL; }
template<class Read> up current_car(const Read& rd,up base) noexcept {
    up p=0,map=0,pools=0; std::uint8_t kind=0; std::uint32_t handle=0,stride=0;
    if(!rd(base+local_player,p)||!ptr(p)||!rd(p+0x30,kind)||kind!=3||
       !rd(p+0x9c,handle)||(handle&0x003e0000)!=0x60000||(handle&0x1ffff)>=0x10000||
       !rd(base+ped_stride,stride)||stride<=0x47||stride>0x400||
       !rd(base+ped_map,map)||!ptr(map)||(map&1)||!rd(base+ped_pools,pools)||!ptr(pools))return false;
    for(unsigned id=0x47;id>=0x46;--id) {
        std::uint16_t slot=0xffff;up pool=0,size=0,veh=0,model=0;
        std::uint8_t flags=0,kind2=0; std::uint32_t vehicle_type=~0u;
        const bool primary=id==0x47;
        const up flags_at=primary?0x10:0xdb2, veh_at=primary?0x898:0xda0;
        if(!rd(map+2*(up(handle&0x1ffff)*stride+id),slot)||slot==0xffff||
           !rd(pools+16*id,pool)||!ptr(pool)||!rd(pools+16*id+8,size)||
           size<veh_at+8||size>0x40000)continue;
        const up comp=pool+up(slot)*size;
        if(!ptr(comp)||!rd(comp+flags_at,flags)||!(flags&(primary?0x20:1))||
           !rd(comp+veh_at,veh)||!ptr(veh))continue;
        veh&=~up(0xf);
        if(!rd(veh+0x30,kind2)||kind2!=2||
           !rd(veh+0x20,model)||!ptr(model)||
           !rd(model+0x99,kind2)||(kind2&7)!=5||
           !rd(model+0x1dc,vehicle_type))continue;
        if(vehicle_type==0)return veh; // cars only; no bikes, boats, aircraft
    }
    return false;
}
template<class Read> bool in_car(const Read& rd,up base) noexcept { return current_car(rd,base)!=0; }
template<class Read> bool first_person(const Read& rd,up base) noexcept {
    up gp=0,dom=0; std::uint8_t fp=0,paused=0;
    if(!rd(base+gameplay,gp)||!ptr(gp)||!rd(base+dominant,dom)||gp!=dom||
       !rd(gp+0xbec,fp)||fp!=1)return false;
    if(!rd(base+frontend,paused)||paused)return false;
    if(!rd(base+user_pause,paused)||paused)return false;
    if(!rd(base+menu_pause,paused)||paused)return false;
    return true;
}

// Entity world transform: three basis rows and packed position at +0x40.
// The last position word stores signed X/Y cell indices, in 32 m units.
struct Vec { float x,y,z; };
inline Vec v3(const float* p) noexcept {return {p[0],p[1],p[2]};}
inline Vec sub(Vec a,Vec b) noexcept {return {a.x-b.x,a.y-b.y,a.z-b.z};}
inline float dot(Vec a,Vec b) noexcept {return a.x*b.x+a.y*b.y+a.z*b.z;}
inline bool finite(Vec v) noexcept {return std::isfinite(v.x)&&std::isfinite(v.y)&&std::isfinite(v.z);}
inline bool orthonormal(Vec a,Vec b,Vec c) noexcept {
    return finite(a)&&finite(b)&&finite(c)&&std::fabs(dot(a,a)-1)<0.06f&&
        std::fabs(dot(b,b)-1)<0.06f&&std::fabs(dot(c,c)-1)<0.06f&&
        std::fabs(dot(a,b))<0.06f&&std::fabs(dot(a,c))<0.06f&&std::fabs(dot(b,c))<0.06f;
}
inline Vec world_pos(const float* m) noexcept {
    std::int16_t cell[2]{};std::memcpy(cell,m+15,4);
    return {m[12]+32.f*cell[0],m[13]+32.f*cell[1],m[14]};
}
// Preserve native listener rotation, longitudinal and vertical vehicle-relative
// components. Move only along the car's local lateral axis. No gain changes.
inline bool center_lateral(float* listener,const float* car,float& displacement) noexcept {
    displacement=0;
    const Vec right=v3(car),forward=v3(car+4),upv=v3(car+8);
    if(!orthonormal(right,forward,upv)||!orthonormal(v3(listener),v3(listener+4),v3(listener+8)))return false;
    const Vec center=world_pos(car),old=v3(listener+12),d=sub(old,center);
    if(!finite(center)||!finite(old)||dot(d,d)>36.f)return false;
    const float lateral=dot(d,right)/dot(right,right);
    if(!std::isfinite(lateral)||std::fabs(lateral)>1.5f||std::fabs(lateral)<0.02f)return false;
    listener[12]-=lateral*right.x;listener[13]-=lateral*right.y;listener[14]-=lateral*right.z;
    displacement=-lateral;return true;
}

inline bool candidate(unsigned selector,const float* v) noexcept {
    return selector==0 && v && v[0]==-1.0f && v[1]==-1.0f && v[2]==-1.0f && v[3]==-1.0f;
}
template<class Read> bool apply(bool enabled,unsigned selector,const float* v,const Read& rd,up base) noexcept {
    return enabled&&candidate(selector,v)&&first_person(rd,base)&&in_car(rd,base);
}
}
