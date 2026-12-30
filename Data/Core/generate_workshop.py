"""Derive item/stock-bone exclusion masks and color choices from supplied PRD0 resources.
The source archive is not distributed. Run: python generate_workshop.py vehicle_metadata.zip
"""
import sys, struct,zlib,zipfile
from pathlib import Path
def get(d,o,fmt): return struct.unpack_from('<'+fmt,d,o)
def read(z,suffix):
 n=next(n for n in z.namelist() if n.endswith(suffix))
 d=zlib.decompress(z.read(n))
 assert d[16:20]==b'0DRP'
 return d
def blocks(d):
 p=get(d,0x38,'Q')[0]-0x50000000
 count=get(d,0x4c,'H')[0]
 return [None]+[(h,s,ptr-0x50000000) for h,s,ptr in (get(d,p+16*i,'IIQ') for i in range(count))]
def arr(d,b,p,n):
 if not n:return ()
 i=p&0xfffff; off=p>>20
 assert 0<i<len(b)
 h,s,base=b[i]
 assert h==0x4a and off+n*4<=s
 return get(d,base+off,'I'*n)
def records(d,b,t,stride):
 for h,s,p in b[1:]:
  if h==t:
   assert s%stride==0
   for o in range(p,p+s,stride):yield o
def main():
 with zipfile.ZipFile(sys.argv[1]) as z:
  d=read(z,'hash_d8260e041dc27ebc');v=read(z,'hash_6c515f365f7bdf08')
 b=blocks(d); vb=blocks(v)
 boneblock=next(x for x in b[1:] if x[0]==0x4a)
 bones=get(d,boneblock[2],'22I')
 assert bones[0]==0x80116e55 and bones[11]==0xaec4534a
 colors={get(d,o+8,'I')[0]:get(d,o+48,'I')[0] for o in records(d,b,0xb97f4cb1,56)}
 items={}
 for o in records(d,b,0x0caef606,72):
  item,slot=get(d,o+8,'II'); n,m,p=get(d,o+48,'IIQ')
  assert slot==0x2a1b3fe0 and n==m==1
  items[item]=colors[arr(d,b,p,n)[0]]
 assert len(items)==14 and items[0x4b04cc43]==0xffff008e
 parts={}
 for o in records(v,vb,0x77f2b89e,48):
  item,bone,n,m,p=get(v,o+8,'IIIIQ')
  if n==m and n<100:
   try:parts[item]=arr(v,vb,p,n)
   except AssertionError:pass
 masks={}
 linked=[]
 for o in records(v,vb,0x0caef606,72):
  item,slot=get(v,o+8,'II')
  if slot!=bones[0]:continue
  n,m,p=get(v,o+32,'IIQ')
  assert n==m
  links=arr(v,vb,p,n)
  if not all(k in parts for k in links):continue
  mask=sum(1<<i for i,x in enumerate(bones[:11]) if any(x in parts[k] for k in links))
  assert item not in masks or masks[item]==mask
  masks[item]=mask
  if links:linked.append(item)
 assert len(masks)==547 and masks[0xdef7ba65]==5
 out=['#pragma once','#include <cstdint>','namespace QualyFlames {','// Hashes and packed colors derived from the supplied 1.0.2.1 metadata.','struct ItemValue {uint32_t item,value;};','inline constexpr uint32_t OutletHashes[]={'+','.join('0x%08Xu'%x for x in bones)+'};','inline constexpr ItemValue WorkshopColors[]={']
 out += [' {0x%08Xu,0x%08Xu},'%x for x in sorted(items.items())]
 out += ['};','// The part records list competing base bones; retain only stock candidates not listed.','inline constexpr ItemValue PartBoneMasks[]={']
 out += [' {0x%08Xu,0x%03Xu},'%x for x in sorted(masks.items())]
 out += ['};','// Physical-slot items with actual linked replacement parts; zero bone mask is valid.','inline constexpr uint32_t LinkedExhaustItems[]={']
 assert len(linked)==545
 out += [' 0x%08Xu,'%x for x in sorted(linked)]
 out += ['};','}']
 Path(__file__).with_name('pops').joinpath('WorkshopData.h').write_text('\n'.join(out)+'\n')
 print('14 colors,',len(masks),'physical exhaust items,',sum(bool(v) for v in masks.values()),'with base-bone exclusions')
if __name__=='__main__': main()
