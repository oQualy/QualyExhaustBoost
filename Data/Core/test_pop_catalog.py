import sys,tempfile,struct,random
from pathlib import Path
sys.path.insert(0,'catalog')
from build_pop_catalog import scan,SIGNATURE,DRY,EXCLUSIVE
from make_catalog import h
from collect_reference import collect,TARGETS
from build_granular_catalog import BANKS
rng=random.Random(18)
def adat(waves,rate=32000):
 n=len(waves);header=16+20*n;out=bytearray(header);out[:4]=b'ADAT';struct.pack_into('<III',out,4,1,n,header);tags=16+4*n
 for i,(sid,data) in enumerate(waves.items()):
  struct.pack_into('<I',out,16+4*i,(2<<29)|sid)
  o=len(out);out.extend(data);struct.pack_into('<Q',out,tags,(0x55<<56)|(len(data)<<28)|o);tags+=8
  fmt=bytearray(32);struct.pack_into('<H',fmt,8,rate);fmt[28]=5;fmt[29]=1
  o=len(out);out.extend(fmt);struct.pack_into('<Q',out,tags,(0x76<<56)|(32<<28)|o);tags+=8
 return out
with tempfile.TemporaryDirectory() as td:
 p=Path(td)/'audio.rpf';ids=set(sorted(DRY)[:5]+sorted(SIGNATURE-DRY)[:5])
 waves={sid:rng.randbytes(2048) for sid in ids};one=next(i for i in ids if i in DRY)
 p.write_bytes(adat(waves)+adat({123:waves[one]}))
 got,info=scan(p)
 assert got=={h(v):32000 for sid,v in waves.items() if sid in DRY and sid!=one}
 assert info['banks']==1
 single=next(iter(EXCLUSIVE));x=rng.randbytes(2048)
 p.write_bytes(adat({single:x}));assert scan(p)[0]=={h(x):32000}
 p.write_bytes(adat({single:x})+adat({123:x}));assert scan(p)[0]=={}
 banks={key:{sid:rng.randbytes(2048) for sid in BANKS[key]} for key in TARGETS}
 p.write_bytes(b''.join(adat(w) for w in banks.values()))
 r=collect(p,Path(td)/'out.zip');assert len(r)==4
 print('PASS: verified alternate-bank identification, unrelated packet collision excluded, 4 reference banks collected.')
