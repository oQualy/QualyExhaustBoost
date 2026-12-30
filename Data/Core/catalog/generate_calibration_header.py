"""Make a numeric-only calibration table. No AWC or PCM included in output."""
import sys,hashlib,json,collections
from pathlib import Path
from zipfile import ZipFile
from scan_catalog import layout
from make_catalog import h,P
ROOT=Path(__file__).resolve().parent.parent
def generate(cal,summary,parts,output):
 info=json.load(open(cal));report=json.load(open(summary))
 profiles=info['profiles'];wave={r['key']:r['profile'] for r in info['waves']}
 keys={};conflicts=set()
 for ix,path in enumerate(parts,1):
  with ZipFile(path) as z:
   for row in report['banks']:
    if row['part']!=ix or row['kind']!='exhaust':continue
    data=z.read(row['file']);assert hashlib.sha256(data).hexdigest()==row['sha256']
    streams,end=layout(data,0)
    for sid,t in streams.items():
     if row['waves'][f'{sid:08x}']['kind']!='a':continue
     o,n=t[0x55];f,l=t[0x76];w=hashlib.sha256(data[o:o+n]+data[f:f+l]).hexdigest()[:24]
     if w not in wave:continue
     for p in range(o,o+n,P):
      raw=data[p:p+P]
      if len(raw)!=P or len(set(raw))<16:continue
      key=h(raw);v=wave[w]
      if key in keys and keys[key]!=v:conflicts.add(key)
      keys[key]=v
 keys={k:v for k,v in keys.items() if k not in conflicts}
 lines=['// Generated from measured, user-provided exhaust waves. Numeric data only.','#pragma once','#include "engine_balance.hpp"','#include <algorithm>','#include <cstdint>','#include <iterator>','namespace ExhaustCalibration {','constexpr uint8_t Unknown=255;','inline constexpr EngineBalance::Tuning profiles[]={']
 fmt=lambda x: f'{float(x):.6g}f' if '.' in f'{float(x):.6g}' else f'{float(x):.6g}.0f'
 lines+=[' {'+','.join(map(fmt,v))+'},' for v in profiles]
 lines+=['};','struct Bank {uint32_t key;uint8_t profile;};','inline constexpr Bank banks[]={']
 lines += [f' {{0x{k}u,{v}}},' for k,v in sorted(info['bank_profiles'].items())]
 lines+=['};','struct Packet {uint64_t key;uint8_t profile;};','inline constexpr Packet packets[]={']
 lines += [f' {{0x{k:016x}ULL,{v}}},' for k,v in sorted(keys.items())]
 lines+=['};','inline uint8_t packet(uint64_t key) noexcept {auto it=std::lower_bound(std::begin(packets),std::end(packets),key,[](const Packet& a,uint64_t b){return a.key<b;});return it!=std::end(packets)&&it->key==key?it->profile:Unknown;}',
 'inline uint8_t bank(uint32_t key) noexcept {auto it=std::lower_bound(std::begin(banks),std::end(banks),key,[](const Bank& a,uint32_t b){return a.key<b;});return it!=std::end(banks)&&it->key==key?it->profile:0;}',
 'inline bool protected_bank(uint32_t k) noexcept{return k==0xd17325bau||k==0xfec58583u||k==0x2383a45du||k==0x8c49833au;}',
 'inline uint8_t choose(uint8_t packetProfile,uint32_t bankKey) noexcept {if(protected_bank(bankKey))return 0;return packetProfile<sizeof(profiles)/sizeof(*profiles)?packetProfile:bank(bankKey);}',
 'struct Consensus {uint8_t value=Unknown;bool first=true,valid=true;void add(uint64_t key) noexcept{const auto p=packet(key);if(first){value=p;first=false;}else if(value!=p)valid=false;if(p==Unknown)valid=false;} uint8_t get()const noexcept{return valid?value:Unknown;}};',
 '}']
 Path(output).write_text('\n'.join(lines)+'\n')
 print('calibrated packet IDs',len(keys),'conflicts excluded',len(conflicts),'bank fallbacks',len(info['bank_profiles']))
if __name__=='__main__':generate(sys.argv[1],sys.argv[2],sys.argv[3:5],sys.argv[5])
