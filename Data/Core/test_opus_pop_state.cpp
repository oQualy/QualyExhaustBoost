#include "dsp/opus_pop_state.hpp"
#include <cassert>
#include <iostream>
int main(){
 using namespace OpusPop;
 Stream s;auto a=OpusPopPairs::pairs[0].first,b=OpusPopPairs::pairs[0].second;
 s.submit(a,100,3,0,7,1);assert(!s.pending); // no pop event: radio untouched
 s.submit(a,100,3,7,7,2,1234);assert(s.pending);assert(!s.complete(a,3,7,3)); // first packet untouched
 s.submit(b,100,4,0,7,4,5678);assert(s.event==1234);assert(s.pending&&s.eligible);assert(s.complete(b,4,7,5));
 float x[960];for(int i=0;i<960;i++)x[i]=.85f*std::sin(i*.1f);
 assert(s.filter(x,960));for(auto v:x)assert(std::abs(v)<=.89f);
 s.reset();s.submit(a,100,0,7,7,10);assert(!s.complete(a,0,8,11));assert(!s.last);
 s.submit(a,100,0,7,7,12);assert(!s.complete(a,1,7,13));
 s.submit(a,100,0,7,7,14);s.submit(b,100,0,7,7,15);assert(!s.pending);
 s.submit(a,100,0,7,7,16);assert(!s.complete(a,0,7,17));
 s.submit(b,100,0,0,7,300);assert(!s.pending);
 std::cout<<"PASS: Opus event scope, pair identity, slot and time guards, exact-once PCM filter, finite output."<<std::endl;
}
