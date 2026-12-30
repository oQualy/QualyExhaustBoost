#pragma once
#include <array>
#include <cstdint>
#include <cstddef>
// Caller provides synchronization and native-generation validation.
// Entries are keyed by actual native sound object, not bank/model/seat.
// Observe even when the mixer parent has not yet been assigned.
namespace SourceRegistry {
struct Source {
 uintptr_t voice=0;
 uint64_t token=0,entity=0,seen=0;
 bool granular=false;
};
template<size_t N=2048> struct Table {
 static_assert(N>=8 && !(N&(N-1)));
 std::array<Source,N> entries{};
 static size_t index(uintptr_t p) noexcept {
  return size_t(((uint64_t(p)>>4)*0x9e3779b97f4a7c15ull)>>32)&(N-1);
 }
 const Source* find(uintptr_t voice) const noexcept {
  if(!voice)return nullptr;
  for(size_t i=0;i<8;i++){
   const auto& s=entries[(index(voice)+i)&(N-1)];
   if(s.voice==voice)return &s;
  }
  return nullptr;
 }
 void observe(uintptr_t voice,uint64_t token,uint64_t entity,bool granular,uint64_t now) noexcept {
  if(!voice||!token||!entity)return;
  Source* oldest=nullptr;
  for(size_t i=0;i<8;i++){
   auto& s=entries[(index(voice)+i)&(N-1)];
   if(s.voice==voice){
    // Reuse is safe only with the new token. Never carry the previous
    // owner's classification across a generation/identity change.
    s={voice,token,entity,now,granular||(s.token==token&&s.entity==entity&&s.granular)};
    return;
   }
   if(!oldest||s.seen<oldest->seen)oldest=&s;
  }
  if(oldest)*oldest={voice,token,entity,now,granular};
 }
 // Caller validates token and exact current parent, including occupancy.
 // A competing valid source belonging to another entity is ambiguous:
 // bypass instead of transferring the effect between vehicles.
 template<class Match> Source resolve_parent(Match match) const noexcept {
  Source found{};
  for(const auto& s:entries){
   if(!s.voice||!s.granular||!match(s))continue;
   if(found.voice&&found.entity!=s.entity)return {};
   // Multiple live voices of one ECS owner are not competing owners.
   if(!found.voice||s.token<found.token)found=s;
  }
  return found;
 }
};
}
