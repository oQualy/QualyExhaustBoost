#include "dsp/live_voice_pool.hpp"
#include <cassert>
#include <iostream>
int main(){
 const uintptr_t pool=0x10000000; const unsigned stride=0x260;
 unsigned h=999;
 for(unsigned i: {2u,8u,55u,8u,2u,55u}) {
  assert(LiveVoicePool::handle_from_parent(pool,128,stride,pool+i*stride,h)&&h==i);
 }
 assert(!LiveVoicePool::handle_from_parent(pool,128,stride,pool-1,h));
 assert(!LiveVoicePool::handle_from_parent(pool,128,stride,pool+stride+1,h));
 assert(!LiveVoicePool::handle_from_parent(pool,128,stride,pool+128*stride,h));
 assert(!LiveVoicePool::handle_from_parent(pool,4096,stride,pool+2048*stride,h));
 assert(LiveVoicePool::handle_from_parent(pool,4096,stride,pool+2047*stride,h)&&h==2047);
 assert(!LiveVoicePool::handle_from_parent(0,128,stride,pool,h));
 assert(!LiveVoicePool::handle_from_parent(pool,128,0,pool,h));
 // Full identity includes bits outside the dispatch index. A reused slot
 // must not match an older generation's map, even if its index matches.
 assert(LiveVoicePool::matches(4,0x0804u,0x0804u));
 assert(LiveVoicePool::matches(9,0x9009u,0x9009u));
 assert(!LiveVoicePool::matches(4,0x0804u,0x1004u));
 assert(!LiveVoicePool::matches(9,0x9009u,0x0009u));
 assert(!LiveVoicePool::matches(4,0x0809u,0x0809u));
 assert(!LiveVoicePool::matches(2047,0xffffu,0xffffu));
 std::cout<<"PASS: three interleaved native parent indices; bounds, alignment, 11-bit handle gate\n";
}
