#include "pops/ExhaustScope.h"
#include <cassert>
#include <cstdio>
using namespace ExhaustScope;
int main(){
 constexpr uint64_t bike=0x440003,truck=0x440004,elegy=0xC40053,stock=0xC40054;
 Registry<> r;
 SeatEvidence seat;
 auto verified=[](uint32_t){return Inspection::tuned;};
 auto missing=[](uint32_t){return Inspection::absent;};
 auto unknown=[](uint32_t){return Inspection::unknown;};
 auto rejected=[](uint32_t){return Inspection::rejected;};
 // Both distinct native vehicles, tuned parts directly inspected.
 assert(r.prioritize(bike,100,verified)&&r.prioritize(truck,100,verified));
 assert(r.authorized(bike,100)&&r.authorized(truck,100));
 // User mounts bike: physical native is temporarily false while the
 // actual per-vehicle native exhaust flag remains on (pops work).
 seat.publish(bike,250,false);r.observe(bike,250);r.observe_native(bike,250,true);
 assert(r.prioritize(bike,250,missing));
 assert(seat.read(bike,250)==0&&r.authorized(bike,250)&&r.authorized(truck,250));
 // Sustained acceleration, even past the original proof timeout.
 for(uint32_t t=400;t<325000;t+=150){
  r.observe(bike,t);r.observe_native(bike,t,true);
  assert(r.prioritize(bike,t,unknown));
  r.observe(truck,t);assert(r.prioritize(truck,t,verified));
  assert(r.authorized(bike,t)&&r.authorized(truck,t));
 }
 // Newly spawned tuned Elegy can enter without shutting motorcycle down.
 r.observe(bike,325000);r.observe_native(bike,325000,true);
 assert(r.prioritize(bike,325000,missing));
 seat.publish(elegy,325000,true);
 assert(r.prioritize(elegy,325000,verified));
 assert(r.authorized(bike,325000)&&r.authorized(elegy,325000));
 // Fall and re-entry: no old seat authority; exact source is refreshed.
 seat.publish(0,325160,false);
 assert(r.prioritize(bike,325160,verified));
 seat.publish(bike,325320,false);r.observe(bike,325320);r.observe_native(bike,325320,true);
 assert(r.prioritize(bike,325320,missing));
 assert(r.authorized(bike,325320)&&r.authorized(elegy,325320));
 // Never bootstrap from a factory backfire or any other vehicle's proof.
 r.observe(stock,325320);r.observe_native(stock,325320,true);
 assert(!r.prioritize(stock,325320,missing));
 assert(!r.authorized(stock,325320));
 // A recycled entity generation cannot inherit permission.
 constexpr uint64_t recycled=bike+0x400000;
 r.observe(recycled,325320);r.observe_native(recycled,325320,true);
 assert(!r.prioritize(recycled,325320,unknown));
 // Removing native tuned attribute stops corroboration immediately.
 r.observe_native(bike,325350,false);
 assert(!r.authorized(bike,325350));
 // Reinstalling the physical part works; explicit other item kills proof.
 assert(r.prioritize(bike,325500,verified));r.observe_native(bike,325500,true);
 assert(!r.prioritize(bike,325650,rejected));
 assert(!r.previously_confirmed(bike,325650)&&!r.authorized(bike,325650));
 r.observe_native(bike,325700,true);assert(!r.authorized(bike,325700));
 // A fresh flag is required, not a remembered globally enabled state.
 assert(r.prioritize(bike,325800,verified));
 r.observe_native(bike,325800,true);assert(r.prioritize(bike,325950,missing));
 assert(!r.authorized(bike,326310)); // flag expired
 assert(r.bridged.load()>2000);
 puts("PASS: simultaneous tuned vehicles, seat false, long acceleration, fall/reentry, new Elegy, stock, native false/stale, explicit replacement and ECS generation isolation.");
}
