#include "dsp/drive_presence.hpp"
#include "dsp/live_wave_gain.hpp"
#include "dsp/opus_pop_state.hpp"
#include <cassert>
#include <cstdio>
int main(){
 using namespace DrivePresence;
 Telemetry<64> t;Load l{};
 t.publish(1,.76f,0,1000,5);t.publish(2,.6f,0,1000,3);
 t.publish(1,.83f,.6f,1020,4); // automatic throttle at shift frame
 assert(t.read(1,1070,l)&&l.downshiftAge==50);
 assert(std::abs(overrun_adjust(l,8,true)-4.5f)<.001f);
 assert(t.read(2,1070,l)&&l.downshiftAge==0xffffffffu);
 assert(overrun_adjust(l,8,true)==-2.f);
 assert(t.read(1,1240,l)&&overrun_adjust(l,8,true)>0.f);
 assert(overrun_adjust({.8f,1.f,50},8,true)==4.5f);
 assert(overrun_adjust({.16f,0,50},8,true)==0);
 assert(overrun_adjust({.8f,0,50},8,false)==0);
 t.publish(1,.8f,.6f,1250,4);
 assert(t.read(1,1251,l)&&l.downshiftAge==231&&overrun_adjust(l,8,true)>0);
 assert(t.read(1,1350,l)&&l.downshiftAge==0xffffffffu&&overrun_adjust(l,8,true)==0);
 assert(apply(0,9,1.5f)==0&&apply(1,0,1.5f)==1);
 // Downshift tag binds to the first packet, not to whatever pop occurs later.
 OpusPop::Stream a,b;
 auto key=OpusPopPairs::pairs[0];
 a.submit(key.first,100,0,7,7,1,10,true);
 b.submit(key.first,100,0,7,7,1,11,false);
 assert(a.downshift&&!b.downshift);
 assert(!a.complete(key.first,0,7,2)&&!b.complete(key.first,0,7,2));
 a.submit(key.second,100,1,7,7,3,11,false);
 b.submit(key.second,100,1,7,7,3,10,true);
 assert(a.downshift&&!b.downshift);
 assert(a.complete(key.second,1,7,4)&&b.complete(key.second,1,7,4));
 float x[960],y[960];
 for(int i=0;i<960;i++)x[i]=y[i]=.04f*std::sin(i*.1f);
 assert(a.filter(x,960)&&b.filter(y,960));
 double ax=0,by=0;for(int i=0;i<960;i++){ax+=x[i]*x[i];by+=y[i]*y[i];assert(std::abs(x[i])<=.99f);}
 assert(ax>by);
 puts("PASS: separate coast, rev-match, acceleration and idle; independent vehicle telemetry; exact downshift event and safe PCM.");
}
