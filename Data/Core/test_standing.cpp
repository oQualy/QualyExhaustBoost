#include "pops/StandingFlame.h"
#include <cassert>
#include <cstdio>
int main(){
 QualyFlames::StandingFlame s;
 assert(!s.step(1000,true,.82f,.9f));
 assert(!s.step(1120,true,.82f,.9f));
 assert(!s.step(1200,true,.80f,.8f));
 assert(s.step(1225,true,.7f,.02f));
 assert(!s.step(1250,true,.65f,.02f));
 assert(!s.step(2000,true,.82f,.9f));
 assert(!s.step(2200,true,.82f,.9f));
 assert(!s.step(2250,false,.7f,0));
 assert(!s.step(2275,true,.7f,0));
 assert(!s.step(2500,true,.82f,.9f));
 assert(!s.step(2700,true,.82f,.9f));
 assert(!s.step(3000,true,.7f,0));
 puts("PASS: stopped throttle release, no repeats, movement and stale sample reject.");
}
