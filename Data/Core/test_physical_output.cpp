#include "dsp/physical_output.hpp"
#include <cassert>
#include <cmath>
#include <iostream>
using namespace PhysicalOutput;
Claim owner(unsigned slot, uintptr_t leaf, uint64_t gen, uint64_t entity,uint64_t token,uint8_t type,uint8_t role,uint64_t at){
 GrainPCM::Source s{0x1000+entity,0x2000+entity,entity,token,uint16_t(role?0xffff:0x20+entity)};
 return {leaf,0x5000+slot*0x400,gen,at,s,uint16_t(slot),type};
}
int main(){
 Slot channels[2]{};
 auto bike=owner(11,0x10000,11,123,48,1,0,100);
 auto car=owner(12,0x20000,22,456,83,0,1,100);
 channels[0].offer(bike);channels[1].offer(car);
 auto valid=[](const Claim&){return true;};
 assert(channels[0].unique(101,valid).source.entity==123);
 assert(channels[1].unique(101,valid).source.entity==456);
 // One live vehicle cannot steal another's channel, even in the same block.
 auto conflicting=owner(11,0x20000,22,456,83,1,0,110);
 channels[0].offer(conflicting);
 assert(!channels[0].unique(111,valid).present());
 assert(channels[1].unique(111,valid).source.entity==456);
 assert(channels[0].unique(111,[](const Claim& c){return c.generation==22;}).source.entity==456);
 // An unrelated live voice claiming the same source must reject whole-channel gain.
 Slot mixed{};
 mixed.offer(car);auto radio=car;radio.leaf=0x30000;radio.generation=99;radio.source={};mixed.offer(radio);
 assert(!mixed.unique(101,valid).present());
 assert(mixed.unique(101,[](const Claim& c){return c.generation==22;}).source.entity==456);
 // Two descendants of the same verified dedicated root may share a channel.
 Slot shared{};shared.offer(car);auto same=car;same.leaf=0x22000;same.generation=23;shared.offer(same);
 assert(shared.unique(101,valid).source.entity==456);
 assert(!shared.unique(601,valid).present());
 // Mount/fall/recreate: different logical generation, no restart or prior vehicle shutdown.
 Slot recycled{};recycled.offer(bike);auto remount=owner(11,0x10000,12,123,49,0,1,150);
 recycled.offer(remount);
 assert(!recycled.unique(151,valid).present());
 auto current=recycled.unique(151,[](const Claim& c){return c.generation==12;});
 assert(current.source.token==49&&current.type==0);
 // Dedicated output, true shared stereo gain, no clipping or distortion.
 float left[256]{},right[256]{},untouchedEngine[256]{};
 left[0]=.2f;left[1]=-.3f;right[0]=.1f;right[1]=-.15f;untouchedEngine[0]=.4f;
 float* pcm[]={left,right};
 auto r=apply(pcm,2,6.f,true);
 assert(r.valid&&r.gain>1.f&&r.gain<=std::pow(10.f,2.5f/20.f)+1e-6f);
 assert(std::abs(left[0]/right[0]-2.f)<1e-6f&&untouchedEngine[0]==.4f);
 assert(std::abs(left[0]-.2f*r.gain)<1e-6f);
 left[0]=.95f;right[0]=.5f;r=apply(pcm,2,6.f,true);
 assert(r.valid&&left[0]<=.960001f&&right[0]>.5f);
 left[0]=1.1f;r=apply(pcm,2,6.f,true);assert(r.gain==1.f&&left[0]==1.1f);
 r=apply(pcm,2,6.f,false);assert(r.valid&&r.gain==1.f);
 float* duplicate[]={left,left};assert(!apply(duplicate,2,6.f,true).valid);
 left[0]=NAN;assert(!apply(pcm,2,6.f,true).valid);
 std::cout<<"PASS independent physical channels, collision, generation, shared-root, headroom and switching\n";
}
