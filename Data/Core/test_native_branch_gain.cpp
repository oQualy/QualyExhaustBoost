#include "dsp/native_branch_gain.hpp"
#include <cassert>
#include <cstdio>
int main(){
 uint8_t bytes[139]{44,0};
 assert(NativeBranch::record_size(bytes,139)==135);
 assert(!NativeBranch::known(bytes,135));
 bytes[1]=9;bytes[3]=8;assert(NativeBranch::record_size(bytes,139)==139);
 assert(!NativeBranch::known(bytes,139));
 bytes[0]=12;assert(!NativeBranch::record_size(bytes,139));
 assert(!NativeBranch::known(bytes,139));
 int16_t result=0;assert(NativeBranch::gain(0,result)&&result==300);
 assert(NativeBranch::gain(-200,result)&&result==100);
 assert(!NativeBranch::gain(2400,result));
 assert(!NativeBranch::gain(-32000,result));
 puts("PASS: exact record size, unknown signature rejected, signed +3 dB, limits.");
}
