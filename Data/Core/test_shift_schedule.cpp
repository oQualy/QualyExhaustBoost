#include "pops/ShiftSchedule.h"
#include <cassert>
#include <iostream>
int main(){
 using namespace QualyShift;
 assert(accept_replacement(false,false,false,false,true));
 assert(!accept_replacement(true,false,true,false,true)); // 6->4->5 coasting
 assert(!accept_replacement(true,false,true,true,true)); // preserve actual reduction
 assert(accept_replacement(true,true,false,false,true));
 assert(accept_replacement(true,false,false,false,true));
 assert(!accept_replacement(false,false,true,false,true));
 assert(downshift_rpm(.35f,.65f,4,4)==.65f);
 assert(downshift_rpm(.65f,.9f,5,4)==.65f);
 Cooldowns c;assert(!c.blocked(1000,1,200,35));
 c.commit(1000,2);assert(c.blocked(1040,1,200,35));assert(!c.blocked(1090,1,200,35));
 assert(c.remaining(1040,1,200,35)==45&&c.remaining(1090,1,200,35)==0);
 c.commit(1090,1);assert(c.blocked(1260,1,200,35));assert(!c.blocked(1290,1,200,35));
 assert(c.remaining(1260,1,200,35)==30&&c.remaining(1290,1,200,35)==0);
 ReductionQueue q; Reduction r;
 assert(q.push({6,5,.30f,0.f,1010,1000,10,false}));
 assert(q.push({5,4,.35f,0.f,1030,1020,10,true}));
 assert(q.push({4,3,.38f,0.f,1050,1040,10,true}));
 q.observe(4,.65f);
 assert(q.due(1050,r)&&r.prev==6&&r.cur==5&&r.rpm==.30f);q.drop_front();
 assert(q.due(1135,r)&&r.prev==5&&r.cur==4&&r.rpm==.65f);q.drop_front();
 assert(q.due(1220,r)&&r.prev==4&&r.cur==3);q.drop_front();
 assert(!q.due(1305,r));
 assert(!q.push({1,0,.5f,0.f,1305,1300,5,false})); // excludes neutral/reverse
 assert(q.push({3,2,.5f,0.f,1310,1300,10,false}));q.clear();assert(!q.due(1350,r));
 assert(q.push({3,2,.5f,0.f,1410,1400,10,false}));assert(!q.due(2401,r));
 std::cout<<"PASS: downshift priority, measured RPM, directional cooldown with global floor\n";
}
