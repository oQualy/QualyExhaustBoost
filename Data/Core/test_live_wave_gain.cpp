#include "dsp/live_wave_gain.hpp"
#include <cassert>
#include <iostream>
int main(){
 using namespace LiveWave;
 Groups g;g.add(0,0);g.add(0,2);g.add(0,4);g.add(1,1);g.add(1,3);g.add(1,5);
 assert(!g.eligible(0)&&g.eligible(1));
 g.add(1,2);assert(!g.eligible(1));
 assert(target(-1200,3)==-900 && target(-1200,5)==-700 && target(-1200,8)==-400);
 assert(target(-9900,8)==-9900 && target(0,0)==0);
 for(int db:{3,5,8}){
  const float w0=.2f,w1=.8f,k=3.5f;
  assert(std::abs(w0/(w0+w1)-k*w0/(k*w0+k*w1))<1e-6);
  const float baseline=std::pow(10.f,-600.f/2000.f);
  const float boosted=std::pow(10.f,target(-600,db)/2000.f);
  const float result=gain(baseline,db); assert(std::abs(result-boosted)<1e-6);
  assert(std::abs(20.f*std::log10(result/baseline)-db)<.001f);
 }
 assert(output_db(0)==0&&output_db(3)==3&&output_db(5)==5&&output_db(8)==9);
 for(int db:{3,5,8}){
  const auto targetDb=output_db(db);
  const float native=.25f;
  const auto adjusted=gain(native,targetDb);
  assert(std::abs(20.f*std::log10(adjusted/native)-targetDb)<.001f);
  assert(gain(0,targetDb)==0.f&&gain(native,0)==native);
  assert(gain(3.f,targetDb)<=7.943283f);
 }
 assert(bound(0,4,8)==0 && bound(1,.5,8)==1 && bound(1,4,0)==1);
 std::cout<<"PASS: normalization cancellation, wave gain +3/+5/+9, mixed group rejection, mute/bypass\n";
}
