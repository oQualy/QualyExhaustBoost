#pragma once
#include <cstdint>
namespace WaveRecovery {
inline bool exhaust(unsigned layer) noexcept {return layer==1||layer==3||layer==5;}
// Native command drain precedes render scheduling; the completed update resets this field to zero.
inline bool command_phase(unsigned state) noexcept {return state==0;}
inline bool candidate(unsigned group,unsigned flags,unsigned layer) noexcept {
 return group==1&&exhaust(layer)&&(flags&0x3fu)==layer&&!(flags&0x40u);
}
struct Stamp {
 uint64_t entity=0,token=0;uintptr_t parent=0;uint64_t at[3]{};
 bool due(uint64_t e,uint64_t t,uintptr_t p,unsigned layer,uint64_t now) noexcept {
  if(!e||!t||!p||!exhaust(layer))return false;
  if(entity!=e||token!=t||parent!=p){*this={};entity=e;token=t;parent=p;}
  auto& last=at[layer/2];
  if(last&&now>=last&&now-last<250)return false;
  last=now;return true;
 }
};
}
