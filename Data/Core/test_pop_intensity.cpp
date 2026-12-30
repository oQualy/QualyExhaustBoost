#include "pops/PopIntensity.h"
#include <cassert>
#include <cstdio>
int main(){
 assert(pop_intensity(1,false,65,135,1234)==1);
 assert(pop_intensity(1,true,65,135,0)==.65f);
 assert(pop_intensity(1,true,135,65,10000)==1.35f);
 assert(pop_intensity(1,true,65,135,5000)==1.f);
 assert(pop_intensity(5,true,65,135,10000)==5.f);
 assert(pop_intensity(0,true,65,135,10000)==0.f);
 double avg=0;for(unsigned i=0;i<=10000;++i)avg+=pop_intensity(1,true,65,135,i);
 assert(std::abs(avg/10001-1)<.0001);
 printf("PASS: 65-135%% native intensity, centered at original setting, fixed bypass and bounds.\n");
}
