#include "dsp/final_matrix.hpp"
#include "dsp/output_repair.hpp"
#include <cassert>
#include <cstdio>
int main(){
 using namespace FinalMatrix;
 OutputRepair::Table<64> bindings;
 std::array<std::array<float,groups*channels>,6> matrix{};
 std::array<uint16_t,groups> route{};route.fill(0x7fff);route[0]=1;route[2]=3;
 // Five sporting exhausts and one original exhaust. Independent gain, same spatial balance.
 for(unsigned i=0;i<6;i++){
  matrix[i][0]=.1f;matrix[i][1]=-.2f;matrix[i][32]=.3f;matrix[i][16]=.4f;
  bindings.put(100+i,200+i,300+i,400+i,1000,-10.f,i<5?9.f:0.f,i<5);
 }
 for(unsigned i=0;i<6;i++){
  OutputRepair::Record r{};
  if(bindings.get(100+i,1010,r)&&r.matrixRoute){
   auto out=apply(matrix[i].data(),route.data(),r.boost);
   assert(out.groups==2&&std::abs(out.ratio-2.81838f)<.001f);
   assert(std::abs(matrix[i][1]/matrix[i][0]+2.f)<.001f);
   assert(matrix[i][16]==.4f&&matrix[i][2]==0.f);
  }else assert(i==5&&matrix[i][0]==.1f);
 }
 // New matrix from native renderer every time, no gain compounding.
 float data[groups*channels]{};data[0]=.1f;auto result=apply(data,route.data(),9.f);
 assert(result.groups==2);data[0]=.1f;assert(std::abs(apply(data,route.data(),9.f).ratio-result.ratio)<.001f);
 // Stale generations cannot transfer gain; stock replacements stay native.
 OutputRepair::Record old{};assert(!bindings.get(101,1300,old));
 bindings.put(101,201,999,401,1300,-10,0,false);
 assert(!bindings.get(101,1301,old));
 float silence[groups*channels]{};assert(!apply(silence,route.data(),9.f).groups);
 float loud[groups*channels]{};loud[0]=4.f;loud[1]=-2.f;auto lim=apply(loud,route.data(),9.f);
 assert(lim.ratio==2.f&&loud[0]==8.f&&loud[1]==-4.f);
 puts("PASS: five independent tuned exhaust matrices, stock bypass, fresh generation, spatial ratio, silent/unused buses, uniform bound.");
}
