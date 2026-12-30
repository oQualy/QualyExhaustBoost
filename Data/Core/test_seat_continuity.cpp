#include "pops/ExhaustScope.h"
#include "dsp/exhaust_read_gain.hpp"
#include <cassert>
#include <cmath>
#include <cstdio>
int main(){
 using namespace ExhaustScope;
 SeatEvidence seat;
 Registry<64> road;
 auto physical=[](uint32_t raw){return raw==11||raw==22;};
 auto permit=[&](uint64_t id,uint32_t now){return road.authorized(id,now);};
 road.observe(12,100);road.refresh(100,physical);
 seat.publish(12,100,true);assert(permit(12,100));
 // New vehicle gets the same fresh seat evidence as pops without waiting
 // for the traffic registry; existing running vehicle retains own authorization.
 seat.publish(23,125,true);road.prioritize(23,125,physical);assert(permit(23,125)&&permit(12,125));
 seat.publish(0,150,false);assert(permit(23,150)); // fall
 seat.publish(23,175,true);assert(permit(23,175)); // reenter without a restart
 seat.publish(23,200,false);assert(permit(23,200)&&permit(12,200)); // a seat miss is not removal
 road.observe_native(23,275,true);assert(road.prioritize(23,275,[](uint32_t){return Inspection::absent;}));
 road.observe_native(23,280,false);assert(!permit(23,280)&&permit(12,280));
 assert(!permit(24,200)); // no generation reuse
 assert(seat.read(23,400)==-1);
 // Observe telemetry before authorizing so a new seat has fresh RPM/load.
 DrivePresence::Telemetry<64> telemetry;
 telemetry.publish(23,.8f,.9f,100,3);
 DrivePresence::Load load;
 assert(telemetry.read(23,125,load)&&load.rpm==.8f);
 // Distinct identities sharing a hash slot retain independent envelopes.
 ExhaustReadGain::Pool<64> pool;
 uint64_t b=13;
 while(DrivePresence::Telemetry<64>::index(uint32_t(b-1))!=DrivePresence::Telemetry<64>::index(11))++b;
 auto& aState=pool.get(12,100);aState.drive.entity=12;
 auto& bState=pool.get(b,101);bState.drive.entity=b;
 assert(&aState!=&bState&&pool.get(12,102).drive.entity==12&&pool.get(b,103).drive.entity==b);
 // Coquette at high RPM keeps +9 dB target, normal vehicles keep prior curve.
 ExhaustReadGain::State c,d;
 auto v=c.update(12,101,0xd166e54a,.5f,8,true,true,true,{.85f,.95f},true);
 auto w=d.update(23,101,0xd166e54a,.5f,8,true,true,true,{.85f,.95f},false);
 assert(v.gain>w.gain && std::abs(v.gain-.5f*std::pow(10.f,9.f/20.f))<.001f);
 puts("PASS: exact seat evidence, fall/reentry, stock and generation isolation, independent envelopes, Coquette high RPM");
}
