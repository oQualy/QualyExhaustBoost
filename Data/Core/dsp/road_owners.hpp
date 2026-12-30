#pragma once
#include <array>
#include <algorithm>
#include <cstdint>
#include <cstddef>
// Runtime ownership of a complete queued XMA request. Deliberately stored
// independently of the script thread, which may identify the tuned driver
// after the request was queued.
struct RoadOwners {
 std::array<uint32_t,140> banks{};
 size_t count=0;
 template<class Range> bool add(const Range& owners) noexcept{
  if(owners.size()>banks.size())return false;
  count=0;for(auto b:owners)banks[count++]=b;
  return count!=0;
 }
 template<class Range> bool intersect(const Range& owners) noexcept{
  size_t next=0;for(size_t j=0;j<count;++j)
   if(std::find(owners.begin(),owners.end(),banks[j])!=owners.end())banks[next++]=banks[j];
  count=next;return count!=0;
 }
 template<class Set> uint32_t select(const Set& allowed) const noexcept{
  for(size_t j=0;j<count;++j)if(allowed.count(banks[j]))return banks[j];
  return 0;
 }
};

// Resolve a packet against all authorized models; current driver has priority.
struct RoadSelection {uint64_t model=0;uint32_t bank=0;};
template<class Models> RoadSelection select_road(const RoadOwners& owners,const Models& models,uint64_t current,const uint64_t* retained,unsigned n) noexcept {
 auto select=[&](uint64_t m)->RoadSelection {
  auto it=models.find(m);if(it==models.end())return {};
  auto b=owners.select(it->second);return b?RoadSelection{m,b}:RoadSelection{};
 };
 if(auto match=select(current);match.model)return match;
 for(unsigned i=0;i<n;i++)if(auto match=select(retained[i]);match.model)return match;
 return {};
}

// A decoded generation's bank/model decision is stable across seat changes,
// but only while the model remains authorized and the bank remains verified.
// Do not use a previous generation's decision for a recycled decoder slot.
template<class Models> RoadSelection retain_road(const RoadOwners& owners,const Models& models,
 RoadSelection previous,uint64_t current,const uint64_t* retained,unsigned n) noexcept {
 if(previous.model&&previous.bank){
  const bool authorized=previous.model==current||(retained&&
   std::find(retained,retained+n,previous.model)!=retained+n);
  auto it=models.find(previous.model);
  if(authorized&&it!=models.end()&&it->second.count(previous.bank)&&
     std::find(owners.banks.begin(),owners.banks.begin()+owners.count,previous.bank)!=owners.banks.begin()+owners.count)
   return previous;
 }
 return select_road(owners,models,current,retained,n);
}
