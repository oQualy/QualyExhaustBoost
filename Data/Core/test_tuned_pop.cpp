#include "pops/TunedPop.h"
#include <cassert>
#include <cstdio>
int main(){
 for(int d=0;d<2;++d)for(int b=0;b<2;++b)for(int m=0;m<2;++m)
  assert(qualy_tuned_pop(d,b,m)==(d&&b&&m));
 puts("PASS: stock, NPC, missing-bank are rejected; tuned player with valid bank accepted.");
}
