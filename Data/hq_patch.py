"""Activate only the existing platform HQ 2/3/4 Strippable slots."""
import hashlib,struct
from pathlib import Path
ROOT=Path(__file__).resolve().parent
REL_SHA='725398e5f5267e1da78a82b8582a68950d72c3dc8adb0d97b54eda40274c19f2'
NAMES_SHA='eb56162593f1cceb09dc3927738667eaf5b4c19c66e1d405f4a207499f6e1f2a'
LIST=0xa45a8aba
def sha(b):return hashlib.sha256(b).hexdigest()
def u32(b,o):return struct.unpack_from('<I',b,o)[0]
def p(x):return struct.pack('<I',x)
def joaat(s):
 h=0
 for c in s.lower():
  h=(h+c)&0xffffffff;h=(h+(h<<10))&0xffffffff;h^=h>>6
 h=(h+(h<<3))&0xffffffff;h^=h>>11;return (h+(h<<15))&0xffffffff
def parse(a):
 if u32(a,0)!=26:raise ValueError('not DAT26')
 e=8+u32(a,4)
 if a[e:e+16]!=bytes.fromhex('04000000000000000400000000000000'):raise ValueError('not platform DAT26')
 n=u32(a,e+16);at=e+20
 idx=dict(struct.iter_unpack('<II',a[at:at+n*8]))
 if len(idx)!=n or a[at+n*8:]!=bytes(20) or list(idx)!=sorted(idx,key=lambda h:(h&255,h>>8)):raise ValueError('bad index')
 return e,idx
def name(a,o):
 if not 0<=o<len(a) or (o and a[o-1]!=0):raise ValueError('invalid name offset')
 return a[o:a.index(0,o)]
def patch(rel,nt):
 if sha(rel)!=REL_SHA or sha(nt)!=NAMES_SHA:raise ValueError('unexpected originals')
 e,idx=parse(rel); lo=idx[LIST]+8; count=u32(rel,lo+8)
 assert lo+12+count*4==e
 out=bytearray(rel); names=bytearray(nt)
 hq1=idx[joaat(b'STREAM_VEHICLE_HIGH_QUALITY_1')]+8
 for n in range(2,5):
  new=f'STREAM_VEHICLE_HIGH_QUALITY_{n}'.encode(); old=new+b'_Strippable'
  oldh,newh=joaat(old),joaat(new); assert oldh in idx and newh not in idx
  rec=idx.pop(oldh); off=rec+8
  assert name(nt,u32(rel,off)>>8)==old
  assert rel[off+4:off+44]==rel[hq1+4:hq1+44] # exact full capacity already exists
  # Name offsets are file-relative and are resolved by native 0xFEE400.
  new_offset=len(names);names+=new+b'\x00'
  struct.pack_into('<I',out,off,8|(new_offset<<8))
  matches=[lo+12+j*4 for j in range(count) if u32(rel,lo+12+j*4)==oldh]
  assert len(matches)==1
  struct.pack_into('<I',out,matches[0],newh);idx[newh]=rec
 at=e+20
 out[at:at+8*len(idx)]=b''.join(struct.pack('<II',h,o) for h,o in sorted(idx.items(),key=lambda kv:(kv[0]&255,kv[0]>>8)))
 return bytes(out),bytes(names)
