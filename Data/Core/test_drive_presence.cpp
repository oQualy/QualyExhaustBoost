#include "dsp/drive_presence.hpp"
#include "dsp/live_wave_gain.hpp"
#include <cassert>
#include <cstdio>
using namespace DrivePresence;
static bool near(float a,float b,float eps=.001f){return std::abs(a-b)<eps;}
static float db(float x){return 20.f*std::log10(x);}
int main(){
 Telemetry<32> t;Load l{};
 t.publish(2,.6f,.7f,100);t.publish(3,.2f,.0f,100);
 assert(t.read(2,101,l)&&near(l.rpm,.6f)&&near(l.throttle,.7f));
 assert(t.read(3,101,l)&&near(l.rpm,.2f));
 assert(!t.read(4,101,l)&&!t.read(2,401,l)&&!t.read(2,65636,l));
 t.publish(2,NAN,.5f,500);assert(!t.read(2,500,l));
 for(int profile:{3,5,8}){
  State s;const float idle=.25f,quiet=.125f,loud=.75f;
  const int base=LiveWave::output_db(profile);
  assert(s.update(2,100,idle,profile,true,{.15f,0})==0);
  float adj=0;
  for(uint64_t ms=110;ms<=910;ms+=10)adj=s.update(2,ms,quiet,profile,true,{.6f,.8f});
  assert(adj>0.7f*profile/8.f&&adj<=2.25f*profile/8.f);
  const float gained=apply(quiet,base,adj);
  assert(gained>apply(quiet,base,0)&&gained<=apply(idle,base,0));
  const float quietAdj=adj;
  State normal,unknown;
  normal.update(2,100,idle,profile,true,{.15f,0});
  unknown.update(4,100,idle,profile,true,{.6f,.8f});
  float same=0,unref=0;
  for(uint64_t ms=110;ms<=910;ms+=10){
    same=normal.update(2,ms,idle,profile,true,{.6f,.8f});
    unref=unknown.update(4,ms,idle,profile,true,{.6f,.8f});
  }
  assert(same>1.0f*profile/8.f&&same<=1.15f*profile/8.f);
  assert(near(same,unref)&&!unknown.reference);
  assert(normal.update(2,920,idle,profile,true,{.15f,0})==0);
  printf("profile %d: ordinary acceleration +%.2f dB, no idle reference +%.2f dB\n",base,same,unref);

  // No leftover positive gain at a loud gear-change peak.
  assert(s.update(2,920,loud,profile,true,{.55f,.8f})<=0);
  for(uint64_t ms=930;ms<=1730;ms+=10)adj=s.update(2,ms,loud,profile,true,{.6f,.8f});
  assert(adj<0&&adj>=-1.f*profile/8.f);
  assert(s.update(2,1740,idle,profile,true,{.15f,0})==0);
  assert(s.update(2,1750,quiet,profile,false,{.6f,.8f})==0);
  assert(s.update(3,1760,quiet,profile,true,{.6f,.8f})==0);
  assert(s.update(2,1770,quiet,profile,true,{.6f,.8f})==0);
  assert(apply(0,base,quietAdj)==0&&apply(quiet,0,quietAdj)==quiet);
  assert(apply(100,base,quietAdj)==100);
  printf("profile %d: quiet load %+0.2f dB, mid peak %+0.2f dB, idle unchanged\n",base,db(gained/quiet)-base,adj);
 }
 puts("PASS: same-entity idle reference, quieter load, peak suppression, bypass, stale and recycled entity isolation.");
}
