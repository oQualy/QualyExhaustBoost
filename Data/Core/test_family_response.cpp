#include "dsp/vehicle_polish.hpp"
#include <cassert>
#include <cmath>
#include <iostream>
double measure(const EngineBalance::Curve& c,float hz){
 EngineBalance s;double p=0;
 for(int i=0;i<32000;i++){
  auto y=s.shape(.1f*std::sin(6.28318530718f*hz*i/32000),c);
  if(i>=16000)p+=y*y;
 }
 return 10*std::log10(p/(16000*.005));
}
int main(){
 using namespace EngineFamily;
 assert(find(0x7aad37c0)==Family::F6&&find(0xea39f060)==Family::F6);
 assert(find(0x20a94e6c)==Family::Unknown);
 assert(find(0x2383a45d)==Family::V10&&find(0x4d234b95)==Family::I4);
 auto old=EngineBalance::curve(32000,0,{6,6,-10,.60,3});
 for(int db:{3,5,8}){
  auto t=VehiclePolish::family({},0x7aad37c0,VehiclePolish::Comet,1,db);
  auto c=EngineBalance::curve(32000,0,t);
  assert(measure(c,80)<measure(old,80));
  assert(measure(c,1550)>measure(old,1550));
  std::cout<<"F6 +"<<db<<": low "<<measure(c,80)<<" dB, presence "<<measure(c,1550)<<" dB\n";
 }
}
