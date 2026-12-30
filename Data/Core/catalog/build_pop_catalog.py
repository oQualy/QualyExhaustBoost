"""Build a local, collision-checked fingerprint table of alternate pop branch waves."""
import argparse,json,mmap,collections,struct
from pathlib import Path
from scan_catalog import layout
from build_granular_catalog import all_mono_xma
from make_catalog import h,P
MAP=json.loads(Path(__file__).with_name('pop_map.json').read_text())
SIGNATURE={int(s,16) for s in MAP['expanded_signature']}
DRY={int(s,16) for s in MAP['dry_candidates']}
EXCLUSIVE={int(s,16) for s in MAP['exclusive_ids']} & DRY
def scan(archive, exact_offsets=None, inventory=None):
 wanted={};bad=set();prefixes=set();other=[];stats=collections.Counter()
 with archive.open('rb') as f,mmap.mmap(f.fileno(),0,access=mmap.ACCESS_READ) as mm:
  pos=0
  while True:
   pos=mm.find(b'ADAT',pos)
   if pos<0:break
   info=layout(mm,pos)
   if not info:pos+=4;continue
   streams,end=info
   known=set(streams)&SIGNATURE
   # Split bank support: a singleton is allowed only for a stock REL wave
   # exclusive to this bank and absent from engine/exhaust layer IDs.
   candidate=len(known)>=2 and len(known)*2>=len(streams)
   singleton=len(streams)==1 and bool(set(streams)&EXCLUSIVE)
   if exact_offsets is not None:
    candidate=pos in exact_offsets
    singleton=False
   if candidate and inventory is not None:
    for sid in sorted(EXCLUSIVE & streams.keys()):
     fmt=streams[sid].get(0x76)
     item={'wave':f'{sid:08x}','tags':[f'{x:02x}' for x in sorted(streams[sid])]}
     if fmt and fmt[1]==32:
      off=pos+fmt[0]
      item.update(codec=mm[off+28],channels=mm[off+29],rate=struct.unpack_from('<H',mm,off+8)[0])
     inventory.append(item)
   if candidate or singleton:stats['banks']+=1
   for sid,o,n,rate in all_mono_xma(mm,pos,streams):
    if not (candidate or singleton) or sid not in EXCLUSIVE:
     other.append((o,n));continue
    stats['waves']+=1
    for q in range(o,o+n,P):
     pkt=mm[q:q+P]
     if len(set(pkt))<16:continue
     k=h(pkt)
     if k in wanted and wanted[k]!=rate:bad.add(k)
     wanted[k]=rate;prefixes.add(pkt[16:32])
   pos+=max(end,4)
  if prefixes:
   for o,n in other:
    for q in range(o,o+n,P):
     if mm[q+16:q+32] in prefixes:
      k=h(mm[q:q+P])
      if k in wanted:bad.add(k)
 return {k:v for k,v in wanted.items() if k not in bad},dict(stats)
def main():
 a=argparse.ArgumentParser();a.add_argument('archive',type=Path);a.add_argument('out',type=Path);v=a.parse_args()
 d,stats=scan(v.archive)
 v.out.write_text('QUALY_POP_V1\n'+''.join(f'{k:016x} {v}\n' for k,v in sorted(d.items())),encoding='ascii')
 print(json.dumps({**stats,'packets':len(d)}))
if __name__=='__main__':main()
