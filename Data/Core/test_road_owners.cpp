#include "dsp/road_owners.hpp"
#include <unordered_set>
#include <vector>
#include <cassert>
#include <iostream>
int main(){
 RoadOwners q;
 const uint32_t a=0xe41199d1,b=0x518d4bdc,c=0x85298ef1;
 assert(q.add(std::vector<uint32_t>{a,b}));
 assert(q.intersect(std::vector<uint32_t>{a,b,c}));
 assert(q.select(std::unordered_set<uint32_t>{a})==a);
 assert(q.select(std::unordered_set<uint32_t>{b})==b);
 assert(q.select(std::unordered_set<uint32_t>{c})==0);
 assert(q.intersect(std::vector<uint32_t>{b,c}));
 assert(q.select(std::unordered_set<uint32_t>{a})==0);
 assert(q.select(std::unordered_set<uint32_t>{b})==b);
 assert(!q.intersect(std::vector<uint32_t>{a,c}));
 std::cout<<"PASS: complete packet intersection and late model ownership\n";
}
