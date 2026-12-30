#include "dsp/write_gate.hpp"
#include <cassert>
#include <cstdio>
#include <limits>
int main(){
 using namespace ExhaustPublication;
 assert(candidate(Key,.3f,.3f,.6f,true));
 assert(!candidate(0xbfa241c1,.3f,.3f,.6f,true)); // engine
 assert(!candidate(Key,.3f,.4f,.6f,true));      // different call
 assert(!candidate(Key,.3f,.3f,.6f,false));     // hotkey bypass
 assert(!candidate(Key,.3f,.3f,std::numeric_limits<float>::quiet_NaN(),true));
 assert(!candidate(Key,0,0,.6f,true));
 assert(owner(4,4,true,true,true)&&owner(9,9,true,true,true));
 assert(!owner(4,9,true,true,true));             // two nearby vehicles
 assert(!owner(4,4,false,true,true));            // recycled voice
 assert(!owner(4,4,true,false,true));            // stock exhaust
 assert(!owner(4,4,true,true,false));            // map not allocated
 assert(confirmed(.6f,.6f)&&!confirmed(.6f,.3f));
 puts("PASS: exact native write, engine bypass, separate owners, stale/stock rejection, readback.");
}
