#include "dsp/output_repair.hpp"
#include <cassert>
#include <cstdio>
using namespace OutputRepair;
int main(){
 Table<64> t;
 // Five simultaneous physical sounds, independent generated tokens and owners.
 for(unsigned i=1;i<=5;i++)t.put(100*i,1000*i,400+i,500+i,1000,-20.f+i,5.f);
 for(unsigned i=1;i<=5;i++){
  Record r{};assert(t.get(100*i,1010,r)&&r.entity==500+i&&r.token==400+i);
  float before=3.f,native=r.db-5.f+before;
  assert(std::abs(correction(r,1010,before,native)-5.f)<.001f);
  assert(correction(r,1010,before,native+5.f)==0);
 }
 Record r{};assert(t.get(100,1010,r));assert(correction(r,1010,0,-300.f)==0);
 assert(!t.get(100,1300,r));
 // First sound disappears and is recreated. Other sounds are unaffected.
 t.put(100,1000,900,501,1100,-12.f,5.f);
 assert(t.get(100,1100,r)&&r.token==900&&r.reads==0);
 assert(t.get(200,1100,r)&&r.token==402);
 // Normal previous buffer should not be interpreted as missing gain.
 t.put(200,2000,402,502,1020,-13.f,5.f);
 assert(t.get(200,1021,r));assert(correction(r,1021,0,-18.f)==0);
 // A reused address with a different entity but the same generation is ambiguous.
 t.put(200,2000,402,777,1030,-13.f,5.f);
 assert(!t.get(200,1031,r));
 t.put(200,2000,901,777,1032,-13.f,5.f);
 assert(t.get(200,1033,r)&&r.entity==777);
 t.put(200,2000,901,777,1034,-18.f,0.f);
 assert(!t.get(200,1035,r));
 puts("PASS: 5 independent output voices, generation reuse, delayed native ring, no compounded gain, silence and disable.");
}
