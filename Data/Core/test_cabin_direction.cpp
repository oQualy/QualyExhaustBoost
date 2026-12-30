#include "dsp/cabin_direction.hpp"
#include <cassert>
#include <limits>
int main(){
 float in[8]{.6f,.8f,0,.23f,-.6f,-.48f,.64f,.91f},out[8]{};
 assert(CabinDirection::center_pair(in,out));
 assert(out[0]==0&&out[4]==0&&out[1]>.99f&&out[5]<0);
 assert(out[2]==in[2]&&out[6]==in[6]&&out[3]==in[3]&&out[7]==in[7]);
 assert(std::abs(out[5]*out[5]+out[6]*out[6]-1)<1e-5f);
 assert(in[0]==.6f&&in[4]==-.6f);
 float invalid[8]{0,0,0,1,2,0,0,1};
 assert(!CabinDirection::center_pair(invalid,out));
 for(int i=0;i<8;i++)assert(invalid[i]==out[i]);
 float nan[4]{std::numeric_limits<float>::quiet_NaN(),0,0,1};
 assert(!CabinDirection::center(nan));
}
