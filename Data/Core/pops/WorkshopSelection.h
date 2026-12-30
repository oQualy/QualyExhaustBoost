#pragma once
#include "WorkshopData.h"
#include <cstddef>
namespace QualyFlames {
inline constexpr uint32_t PhysicalSlot=0x80116e55u, ColorSlot=0x2a1b3fe0u;
inline constexpr unsigned FamilySize=11, OutletCount=22;
template<size_t N>
constexpr const ItemValue* lookup(uint32_t id,const ItemValue (&data)[N]) noexcept {
 size_t lo=0,hi=N;
 while(lo<hi){size_t mid=lo+(hi-lo)/2;if(data[mid].item<id)lo=mid+1;else hi=mid;}
 return lo<N&&data[lo].item==id?&data[lo]:nullptr;
}
constexpr bool installed(uint32_t id) noexcept{return id!=0&&id!=UINT32_MAX;}
constexpr bool modified_exhaust(uint32_t id) noexcept {
 if(!installed(id))return false;
 size_t lo=0,hi=sizeof(LinkedExhaustItems)/sizeof(*LinkedExhaustItems);
 while(lo<hi){const size_t mid=lo+(hi-lo)/2;if(LinkedExhaustItems[mid]<id)lo=mid+1;else hi=mid;}
 return lo<sizeof(LinkedExhaustItems)/sizeof(*LinkedExhaustItems)&&LinkedExhaustItems[lo]==id;
}
struct RGB {int r,g,b;bool tint;};
constexpr RGB workshop_color(uint32_t item) noexcept {
 const auto* c=lookup(item,WorkshopColors);
 // The metadata uses packed opaque 32-bit colors; interpret as AABBGGRR. Confirmed by the player's purple item
 // 4B04CC43: FF FF 00 8E => RGB(142,0,255), not pink.
 if(!c||!c->value)return {-1,-1,-1,false};
 return {int(c->value&255),int((c->value>>8)&255),int((c->value>>16)&255),true};
}
// Candidate mask includes only bones that the native actually resolved and
// for which a valid, noncentral world position was returned.
constexpr uint32_t select_outlets(uint32_t item,uint32_t candidates) noexcept {
 constexpr uint32_t stock=(1u<<FamilySize)-1,mod=stock<<FamilySize;
 if(!installed(item))return candidates&stock;
 auto* p=lookup(item,PartBoneMasks);
 if(!p)return candidates&mod; // Unknown installed item: no phantom stock effect.
 if(p->value) {
  // An equipped replacement lists competing factory bones. Never emit there.
  // Permit surviving base outlets, but prefer all actual modification tips.
  return candidates&((stock&~p->value)|mod);
 }
 // No stock exclusion is present in the item record. Prefer its surviving
 // stock tips; if none exist, allow the explicit mod-exhaust family.
 return candidates&stock?candidates&stock:candidates&mod;
}
}
