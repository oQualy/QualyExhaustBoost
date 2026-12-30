#include <cstddef>
#include "pops/FlameQueue.h"
#include <cassert>
#include <cstdio>
int main(){
 using namespace QualyFlames;
 FlameQueue q;auto id=identity(42);
 assert(q.push(event_stamp(id,100)));assert(q.push(event_stamp(id,110)));
 assert(!q.pop(id,115,false));assert(q.pop(id,165,true));
 assert(!q.pop(id,170,false));assert(q.pop(id,230,true));assert(!q.pop(id,260,true));
 assert(q.push(event_stamp(id,300)));assert(!q.pop(identity(99),320,true));
 assert(q.push(event_stamp(id,400)));assert(!q.pop(id,751,true));assert(q.expired==2);
 assert(q.push(event_stamp(id,0xfffffff0)));assert(q.pop(id,5,true));
 for(int i=0;i<8;++i)assert(q.push(event_stamp(id,1000+i)));
 assert(!q.push(event_stamp(id,1010)));assert(q.overflow==1);q.clear();
 assert(!q.pop(id,1011,true));
 FlameQueue sync;
 const auto a=event_stamp(id,2000),b=event_stamp(id,2090);
 assert(sync.push(a));assert(sync.push(b));
 assert(sync.acknowledge(b));assert(!sync.pop_confirmed(id,2100,false));
 assert(sync.pop_confirmed(id,2100,true)); // B, never A
 assert(!sync.pop_confirmed(id,2101,true));
 assert(sync.acknowledge(b));assert(sync.confirmed==1);
 assert(sync.acknowledge(a));assert(sync.pop_confirmed(id,2102,true));
 assert(!sync.pop_confirmed(id,2103,true));
 const auto c=event_stamp(id,2200);assert(sync.acknowledge(c));assert(sync.push(c));
 assert(!sync.pop_confirmed(identity(99),2250,true));assert(!sync.pop_confirmed(id,2251,true));
 const auto d=event_stamp(id,2300);assert(sync.push(d));assert(sync.acknowledge(d));
 assert(!sync.pop_confirmed(id,2651,true)); // stale
 assert(sync.push(event_stamp(id,2700)));assert(!sync.pop_confirmed(id,2710,true));
 FlameBudget budget;assert(!budget.permit_visual());
 for(int i=0;i<3;i++)budget.emitted(true);
 assert(budget.permit_visual());budget.emitted(false);assert(!budget.permit_visual());
 for(int i=0;i<30;i++){budget.emitted(true);if(budget.permit_visual())budget.emitted(false);}
 assert(budget.synced==33&&budget.visualOnly==11);
 FlameQueue visual;assert(visual.push(event_stamp(id,3000)));
 assert(!visual.pop_unconfirmed(id,3324,true));
 assert(visual.pop_unconfirmed(id,3325,true));assert(!visual.pop_confirmed(id,3326,true));
 assert(visual.push(event_stamp(id,3400)));assert(visual.acknowledge(event_stamp(id,3400)));
 assert(!visual.pop_unconfirmed(id,3725,true));assert(visual.pop_confirmed(id,3725,true));
 FlameQueue late;
 const auto token=event_stamp(id,5000);
 assert(late.push(token));assert(!late.pop_unconfirmed(id,5290,true));
 assert(late.acknowledge(token));assert(late.pop_confirmed(id,5290,true));
 puts("PASS: queued pops survive cooldown; identity, expiry, wrap, overflow.");
}
