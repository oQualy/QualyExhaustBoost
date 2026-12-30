#include "dsp/wave_recovery.hpp"
#include <cassert>
#include <cstdio>
int main(){
 using namespace WaveRecovery;
 assert(command_phase(0)&&!command_phase(1)&&!command_phase(2)&&!command_phase(3));
 assert(candidate(1,0x81,1)&&candidate(1,0x03,3)&&candidate(1,0x85,5));
 assert(!candidate(1,0xc1,1)&&!candidate(1,0x41,1)); // initialized: untouched
 assert(!candidate(0,0x81,1)&&!candidate(1,0x82,2)&&!candidate(1,0x85,1));
 Stamp bike,car;
 assert(bike.due(1,100,0x1000,1,1000));
 assert(car.due(2,200,0x2000,1,1001));
 assert(!bike.due(1,100,0x1000,1,1002));
 assert(bike.due(1,100,0x1000,3,1002));
 assert(!car.due(2,200,0x2000,1,1003));
 assert(bike.due(1,101,0x1000,1,1004)); // remount/native generation change
 assert(car.due(2,200,0x2000,1,1251));
 assert(bike.due(3,300,0x1000,1,1252)); // recycled slot, no inheritance
 assert(!bike.due(3,300,0x1000,0,1500));
 puts("PASS: independent vehicle recovery, generation reset, bounded retry, initialized/engine layers untouched.");
}
