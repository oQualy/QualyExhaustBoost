"""Index original REL sound roots and their proven non-pop Opus leaves.
A root is selected at runtime ONLY by the game's actual dumpvalve call.
No name guesses, no audio payload or continuous turbo gain.
"""
import argparse,bisect,collections,json,struct
from pathlib import Path
from rel_reader import parse
from inspect_effects_opus import packets
from build_opus_pop_pairs import fingerprint
from scan_catalog import layout
def build(rel,awc):
 b,idx,_,ext,refs=parse(rel)
 parents=collections.defaultdict(set);leaves={}
 for h,(a,z) in idx.items():
  if b[a]==12 and z-a in (13,17,22) and b[z-3:z]==b'\0'*3:
   bank,w=struct.unpack_from('<II',b,z-11)
   if bank==0xfcde8b62:leaves[h]=w&0x1fffffff
  for p in refs[bisect.bisect_left(refs,a):bisect.bisect_left(refs,z)]:
   i=struct.unpack_from('<I',b,p)[0]
   if i<len(ext) and ext[i][1]==2 and ext[i][0] in idx:parents[ext[i][0]].add(h)
 roots={h:{w} for h,w in leaves.items()}
 q=collections.deque(roots)
 while q:
  h=q.popleft()
  for p in parents[h]:
   v=roots.setdefault(p,set());n=len(v);v.update(roots[h])
   if len(v)!=n:q.append(p)
 # Exclude all known pops and every leaf reachable from either continuous
 # turbo variable. The runtime root, not these variables, authorizes gain.
 pop=json.loads(Path(__file__).with_name('pop_map.json').read_text())
 blocked={int(x,16) for x in pop['all_candidates']}
 for h,(a,z) in idx.items():
  if b[a] in (29,30) and any(struct.pack('<I',x) in b[a:z] for x in (0x5ecf02f8,0x2e053e74)):
   blocked.update(roots.get(h,()))
 data=awc.read_bytes();streams,_=layout(data,0);wave_packets={};owners=collections.defaultdict(set);seen={}
 for w,t in streams.items():
  if not {0x55,0x76}<=t.keys():continue
  o,n=t[0x55];f,l=t[0x76];fmt=data[f:f+l]
  if l!=32 or fmt[28]!=11:continue
  pk=list(packets(data[o:o+n]))
  if fmt[29]==1:wave_packets[w]=pk
  for p in pk:
   k=fingerprint(p)
   if k in seen and seen[k]!=p:raise ValueError('hash collision')
   seen[k]=p;owners[k].add(w)
 pairs=set();included=set()
 for w in set(leaves.values())-blocked:
  pk=wave_packets.get(w,[])
  for a,b in zip(pk,pk[1:]):
   x,y=fingerprint(a),fingerprint(b)
   if owners[x]!={w} or owners[y]!={w} or min(len(a),len(b))<2 or max(len(a),len(b))>640:continue
   pairs.add((x,y,w));included.add(w)
 rows=sorted((h,w) for h,ws in roots.items() for w in ws&included)
 return sorted(pairs),rows,len(included),len(blocked)
if __name__=='__main__':
 p=argparse.ArgumentParser();p.add_argument('rel',type=Path);p.add_argument('awc',type=Path);p.add_argument('out',type=Path);a=p.parse_args()
 pairs,roots,inc,blocked=build(a.rel,a.awc)
 a.out.write_text('#pragma once\n#include <array>\n#include <utility>\n#include <cstdint>\n// Original sound root / exclusive wave fingerprints (no audio).\nnamespace DumpvalveCatalog {\nstruct Pair{uint64_t a,b;uint32_t wave;};\ninline constexpr std::array<Pair,'+str(len(pairs))+'> pairs={{\n'+''.join(f' {{0x{x:016x}ull,0x{y:016x}ull,0x{w:08x}u}},\n' for x,y,w in pairs)+'}};\ninline constexpr std::array<std::pair<uint32_t,uint32_t>,'+str(len(roots))+'> roots={{\n'+''.join(f' {{0x{r:08x}u,0x{w:08x}u}},\n' for r,w in roots)+'}};\n}\n')
 print('exclusive non-pop/non-continuous waves',inc,'root-wave links',len(roots),'pairs',len(pairs),'blocked IDs',blocked)
