import struct as s,collections as c,re
from pathlib import Path
def j(x):
 h=0
 for v in x.lower().encode():
  h=(h+v)&0xffffffff;h=(h+(h<<10))&0xffffffff;h^=h>>6
 h=(h+(h<<3))&0xffffffff;h^=h>>11;return (h+(h<<15))&0xffffffff
def parse(f):
 b=f.read_bytes();u=lambda p:s.unpack_from('<I',b,p)[0]
 p=8+u(4);p+=4+u(p);p+=4+u(p)
 n=u(p);p+=4;idx=dict(s.iter_unpack('<II',b[p:p+8*n]));p+=8*n
 if u(0) in (61,581):p+=4+u(p)*12
 refs=[]
 for _ in range(3):
  n=u(p);p+=4;refs.append(set(s.unpack_from('<'+'I'*n,b,p)));p+=n*4
 n=u(p);p+=4;ext=list(s.iter_unpack('<II',b[p:p+8*n]));p+=n*8
 n=u(p);p+=4;eref=sorted(s.unpack_from('<'+'I'*n,b,p));p+=n*4
 assert p==len(b),(f,p,len(b))
 ends=sorted(set(idx.values())|{u(4)});lim=dict(zip(ends,ends[1:]))
 return b,{h:(o+8,lim[o]+8) for h,o in idx.items()},refs,ext,eref
