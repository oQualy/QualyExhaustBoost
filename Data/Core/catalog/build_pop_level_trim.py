"""Build only a gain lookup from the original local effects bank and verified pair table."""
import argparse,collections,hashlib,math,json
from pathlib import Path
from build_opus_pop_pairs import build,fingerprint
from inspect_effects_opus import packets
from scan_catalog import layout
def main():
 p=argparse.ArgumentParser();p.add_argument('bank',type=Path);p.add_argument('out',type=Path);a=p.parse_args()
 data=a.bank.read_bytes();streams,_=layout(data,0)
 report=json.loads((Path(__file__).parent.parent/'effects-opus-validation.json').read_text())
 assert hashlib.sha256(data).hexdigest()==report['sha256']
 rms={int(w['wave'],16):w['rms_dbfs'] for w in report['dry_pop_graph']}
 pairs,_,_=build(a.bank);pairs=set(pairs);owners=collections.defaultdict(set)
 for sid,t in streams.items():
  if not {0x55,0x76}<=t.keys():continue
  o,n=t[0x55];f,l=t[0x76];fmt=data[f:f+l]
  if len(fmt)!=32 or fmt[28]!=11:continue
  pk=list(packets(data[o:o+n]))
  for x,y in zip(pk,pk[1:]):
   k=fingerprint(x),fingerprint(y)
   if k in pairs:owners[k].add(sid)
 rows=[]
 for (x,y),ws in sorted(owners.items()):
  if len(ws)!=1:continue
  w=next(iter(ws))
  if w not in rms:continue
  trim=round(max(-2.5,min(4.0,(-14.675-rms[w])*.45)),3)
  rows.append((x,y,trim))
 a.out.write_text('#pragma once\n#include <algorithm>\n#include <array>\n#include <cstdint>\n#include <utility>\nnamespace PopLevelTrim {\nstruct Entry{uint64_t a,b;float db;};\ninline constexpr std::array<Entry,'+str(len(rows))+'> rows={{\n'+''.join(f'{{0x{x:016x}ull,0x{y:016x}ull,{v:.3f}f}},\n' for x,y,v in rows)+'}};\ninline float get(uint64_t a,uint64_t b){auto it=std::lower_bound(rows.begin(),rows.end(),std::make_pair(a,b),[](const Entry& x,const auto& k){return std::make_pair(x.a,x.b)<k;});return it!=rows.end()&&it->a==a&&it->b==b?it->db:0.f;}\n}\n')
 print('verified unique pop level pairs',len(rows))
if __name__=='__main__':main()
