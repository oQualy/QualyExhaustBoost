"""Generate fingerprints only from dry, mono native pop wave sequences.
No sample data is included. Both packets must be exclusive to the dry branch.
"""
import argparse,collections,struct,json
from pathlib import Path
from inspect_effects_opus import packets
from scan_catalog import layout
def fingerprint(p):
 h=0xcbf29ce484222325
 for b in p:h=((h^b)*0x100000001b3)&0xffffffffffffffff
 return h
def build(path):
 data=path.read_bytes();streams,_=layout(data,0)
 m=json.loads(Path(__file__).with_name('pop_map.json').read_text())
 dry={int(x,16) for x in set(m['dry_candidates'])&set(m['exclusive_ids'])}
 bank={};owners=collections.defaultdict(set);contents={}
 for sid,t in streams.items():
  if not {0x55,0x76}<=t.keys():continue
  o,n=t[0x55];f,l=t[0x76];fmt=data[f:f+l]
  if l!=32 or fmt[28]!=11:continue
  p=list(packets(data[o:o+n]));bank[sid]=(fmt[29],p)
  for x in p:
   k=fingerprint(x)
   if k in contents and contents[k]!=x:raise ValueError('fingerprint collision')
   contents[k]=x;owners[k].add(sid)
 pairs=set();coverage=set();total=0
 for sid,(ch,p) in bank.items():
  if sid not in dry or ch!=1:continue
  for a,b in zip(p,p[1:]):
   x,y=fingerprint(a),fingerprint(b)
   if not (2<=len(a)<=640 and 2<=len(b)<=640 and owners[x]<=dry and owners[y]<=dry):continue
   pairs.add((x,y));coverage.add(sid);total+=1
 assert coverage==dry
 return sorted(pairs),len(coverage),total
if __name__=='__main__':
 p=argparse.ArgumentParser();p.add_argument('bank',type=Path);p.add_argument('out',type=Path);a=p.parse_args()
 pairs,waves,total=build(a.bank)
 a.out.write_text('#pragma once\n#include <array>\n#include <cstdint>\n#include <utility>\n// Native dry pop pair fingerprints; no compressed or PCM data.\nnamespace OpusPopPairs {\ninline constexpr std::array<std::pair<uint64_t,uint64_t>,'+str(len(pairs))+'> pairs={{\n'+''.join(f' {{0x{x:016x}ull,0x{y:016x}ull}},\n' for x,y in pairs)+'}};\n}\n')
 print(f'{waves} dry waves, {total} accepted adjacent packet occurrences, {len(pairs)} distinct pairs')
