#include "logic.hpp"
#include <cassert>
#include <cmath>
#include <iostream>
using namespace interior;
static void identity(float* m){for(int i=0;i<16;i++)m[i]=0;m[0]=m[5]=m[10]=1;}
static bool near(float a,float b){return std::fabs(a-b)<0.001f;}
int main(){
 float car[16],listener[16],shift;
 identity(car);identity(listener);
 car[12]=10;car[13]=20;car[14]=3;
 listener[12]=9.4f;listener[13]=21;listener[14]=4;
 assert(center_lateral(listener,car,shift));assert(near(shift,.6f));assert(near(listener[12],10));assert(near(listener[13],21));assert(near(listener[14],4));
 assert(!center_lateral(listener,car,shift));
 // Car heading rotated 90 deg; camera looks opposite direction.
 identity(car);identity(listener);car[0]=0;car[1]=1;car[4]=-1;car[5]=0;
 listener[0]=-1;listener[5]=-1;
 std::int16_t cell[2]={-2,3};std::memcpy(car+15,cell,4);car[12]=2;car[13]=10;car[14]=5;
 listener[12]=-60;listener[13]=105.4f;listener[14]=6;
 assert(center_lateral(listener,car,shift));assert(near(shift,.6f));assert(near(listener[12],-60));assert(near(listener[13],106));assert(near(listener[14],6));assert(listener[0]==-1&&listener[5]==-1);
 // Invalid, far, excessive lateral and nonorthogonal transforms: unchanged.
 listener[13]=103;assert(!center_lateral(listener,car,shift));assert(listener[13]==103);
 listener[13]=105.4f;listener[12]=999;assert(!center_lateral(listener,car,shift));assert(listener[12]==999);
 listener[12]=-60;car[0]=1;assert(!center_lateral(listener,car,shift));
 identity(car);identity(listener);listener[12]=NAN;assert(!center_lateral(listener,car,shift));
 // Tilted, valid car: native longitudinal and vertical projections remain invariant.
 identity(car);identity(listener);float q=std::sqrt(.5f);car[0]=q;car[2]=q;car[8]=-q;car[10]=q;
 listener[12]=-.5f*q-.7f*q;listener[13]=-1;listener[14]=-.5f*q+.7f*q;
 Vec old=v3(listener+12);const auto f=v3(car+4),u=v3(car+8);
 assert(center_lateral(listener,car,shift));Vec now=v3(listener+12);
 assert(near(dot(old,f),dot(now,f)));assert(near(dot(old,u),dot(now,u)));assert(near(dot(now,v3(car)),0));
 std::cout<<"PASS: lateral, rotated car, rear-facing camera, packed cells, invalid guards, tilted vehicle, preserve other axes.\n";
}
