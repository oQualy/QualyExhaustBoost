#pragma once
#include <array>
#include <cstdint>
namespace HQLifetime {
// Only native-selected, physically authorized entities enter this history.
// Three retained identities leave one of four HQ resources for native focus.
struct History {
 struct Entry {uint64_t id=0,last=0;};
 std::array<Entry,3> entries{};
 static constexpr uint64_t lifetime=60000;
 bool selected(uint64_t id,uint64_t now,bool nativeFocus,bool authorized,bool live) noexcept {
  if(!id)return false;
  for(auto& e:entries)if(e.id&&(now<e.last||now-e.last>lifetime))e={};
  if(!authorized)return false;
  for(auto& e:entries)if(e.id==id){
   if(live)e.last=now;
   return live;
  }
  if(!nativeFocus||!live)return false;
  auto* oldest=&entries[0];
  for(auto& e:entries){if(!e.id){oldest=&e;break;}if(e.last<oldest->last)oldest=&e;}
  *oldest={id,now};return true;
 }
};
}
