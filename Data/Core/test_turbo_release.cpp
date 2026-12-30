#include "pops/TurboRelease.h"
#include <cassert>
#include <cstdio>
using namespace QualyFlames;
int main(){
 TurboRelease r;auto a=identity(100),b=identity(101);
 r.observe(a,.8f,.85f,100);r.observe(a,.8f,.45f,130);r.observe(a,.79f,.25f,180);r.observe(a,.75f,.16f,210);r.observe(a,.70f,.10f,240);
 assert(r.active(a,240)&&r.releases==1&&!r.active(b,240));
 r.observe(a,.7f,0,250);assert(r.releases==1);
 r.observe(a,.7f,.3f,270);assert(!r.active(a,270));
 r.observe(a,.7f,.9f,300);r.observe(b,.7f,0,320);assert(!r.active(b,320));
 r.observe(a,.7f,.9f,500);r.observe(a,.7f,0,701);assert(!r.active(a,701));
 r.observe(a,.7f,.9f,800);r.observe(a,.7f,0,900);assert(r.active(a,900)&&!r.active(a,1451));
 puts("PASS: gradual analog release, abrupt release, no repeats, stale and other entity rejected.");
}
