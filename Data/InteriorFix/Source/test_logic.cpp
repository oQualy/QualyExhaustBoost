#include "logic.hpp"
#include <unordered_map>
#include <cstring>
#include <cassert>
#include <iostream>
struct Mem{
 std::unordered_map<interior::up,unsigned char> m;
 template<class T>void put(interior::up at,T v){auto p=reinterpret_cast<unsigned char*>(&v);for(size_t i=0;i<sizeof(v);i++)m[at+i]=p[i];}
 template<class T>bool operator()(interior::up at,T& v)const{auto p=reinterpret_cast<unsigned char*>(&v);for(size_t i=0;i<sizeof(v);i++){auto it=m.find(at+i);if(it==m.end())return false;p[i]=it->second;}return true;}
};
int main(){
 using namespace interior;Mem m;up base=0x140000000,gp=0x100000,ped=0x200000,map=0x300000,pools=0x400000,comp=0x500000,veh=0x600000,model=0x700000;
 m.put(base+gameplay,gp);m.put(base+dominant,gp);m.put(gp+0xbec,std::uint8_t(1));
 for(up addr:{frontend,user_pause,menu_pause})m.put(base+addr,std::uint8_t(0));
 m.put(base+local_player,ped);m.put(ped+0x30,std::uint8_t(3));m.put(ped+0x9c,std::uint32_t(0x60001));
 m.put(base+ped_stride,std::uint32_t(0x80));m.put(base+ped_map,map);m.put(base+ped_pools,pools);
 m.put(map+2*(0x80+0x47),std::uint16_t(0));m.put(pools+16*0x47,comp);m.put(pools+16*0x47+8,up(0x1000));
 m.put(comp+0x10,std::uint8_t(0x20));m.put(comp+0x898,veh);m.put(veh+0x30,std::uint8_t(2));m.put(veh+0x20,model);
 m.put(model+0x99,std::uint8_t(5));m.put(model+0x1dc,std::uint32_t(0));
 float neg[]={-1,-1,-1,-1},wrong[]={-1,-1,0,-1},other[]={0,0,0,0};
 assert(apply(true,0,neg,m,base));assert(!apply(false,0,neg,m,base));assert(!apply(true,3,neg,m,base));assert(!apply(true,0,wrong,m,base));assert(!apply(true,0,other,m,base));
 m.put(gp+0xbec,std::uint8_t(0));assert(!apply(true,0,neg,m,base));m.put(gp+0xbec,std::uint8_t(1));
 m.put(base+dominant,up(0x800000));assert(!apply(true,0,neg,m,base));m.put(base+dominant,gp);
 m.put(base+menu_pause,std::uint8_t(1));assert(!apply(true,0,neg,m,base));m.put(base+menu_pause,std::uint8_t(0));
 for(unsigned t:{1u,2u,5u,7u,8u,9u,13u}){m.put(model+0x1dc,std::uint32_t(t));assert(!apply(true,0,neg,m,base));}
 m.put(model+0x1dc,std::uint32_t(0));m.put(comp+0x10,std::uint8_t(0));assert(!apply(true,0,neg,m,base));
 m.put(map+2*(0x80+0x46),std::uint16_t(0));m.put(pools+16*0x46,comp);m.put(pools+16*0x46+8,up(0x1000));m.put(comp+0xdb2,std::uint8_t(1));m.put(comp+0xda0,veh);
 assert(apply(true,0,neg,m,base));m.put(comp+0xda0,up(0));assert(!apply(true,0,neg,m,base));
 std::cout<<"PASS: OFF, selector, offset, actual 1P, dominant camera, pause, car only, exit and alternate component.\n";
}
