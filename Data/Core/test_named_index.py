import json,random,struct,sys,tempfile
from pathlib import Path
from types import SimpleNamespace
sys.path.insert(0,'catalog')
import build_granular_catalog as g
from named_bank_index import NAMES,query_offsets
from make_catalog import h
def adat(waves):
 n=len(waves);header=16+20*n;out=bytearray(header);out[:4]=b'ADAT'
 struct.pack_into('<III',out,4,1,n,header);tags=16+4*n
 for i,(sid,data) in enumerate(waves.items()):
  struct.pack_into('<I',out,16+4*i,(2<<29)|sid)
  off=len(out);out.extend(data);struct.pack_into('<Q',out,tags,(0x55<<56)|(len(data)<<28)|off);tags+=8
  fmt=bytearray(32);struct.pack_into('<H',fmt,8,32000);fmt[28]=5;fmt[29]=1
  off=len(out);out.extend(fmt);struct.pack_into('<Q',out,tags,(0x76<<56)|(32<<28)|off);tags+=8
 return out
a,b=0x2f71c261,0x84c98d6
assert set(g.BANKS[a])==set(g.BANKS[b])
sid=0x03ab9171
assert g.BANKS[a][sid]=='a' and g.BANKS[b][sid]=='e'
assert g.identify_bank(set(g.BANKS[a])) is None
rng=random.Random(42)
waves1={sid:rng.randbytes(4096) for sid in g.BANKS[a]}
waves2={sid:rng.randbytes(4096) for sid in g.BANKS[b]}
raw1=adat(waves1);raw2=adat(waves2)
with tempfile.TemporaryDirectory() as d:
 p=Path(d)/'audio.rpf';p.write_bytes(raw1+raw2)
 def mock(args,**kwargs):
  path=args[-1]
  if path=='audio.rpf':out="Table:       read with the game's executable\n"
  elif path=='--recursive':out=json.dumps([{'path':NAMES[bank],'kind':'file','folder':False} for bank in (a,b)])
  elif path=='audio.rpf/'+NAMES[a]:out=f'Path:        audio.rpf/{NAMES[a]}\nOffset:      0x0\nSlot:        1\n'
  elif path=='audio.rpf/'+NAMES[b]:out=f'Path:        audio.rpf/{NAMES[b]}\nOffset:      {len(raw1):#x}\nSlot:        2\n'
  else:raise AssertionError(args)
  return SimpleNamespace(stdout=out)
 offsets,report=query_offsets(p,Path('openrage.exe'),{a,b},runner=mock)
 assert offsets=={0:a,len(raw1):b}
 old=g.query_offsets;g.query_offsets=lambda *a,**k:(offsets,report)
 try:
  road=g.scan(p)[-1];assert h(waves1[sid][:2048]) in road
  assert h(waves2[sid][:2048]) not in road
  waves2[sid]=waves1[sid];p.write_bytes(raw1+adat(waves2))
  road=g.scan(p)[-1];assert h(waves1[sid][:2048]) not in road
 finally:g.query_offsets=old
 def recovery(*a,**k):return SimpleNamespace(stdout='Table:       encrypted, not read (file names and folders are unknown)\n')
 assert query_offsets(p,Path('openrage.exe'),{a,b},runner=recovery)==({}, {'named_index':'recovery_rejected'})
print('PASS: same stream IDs distinguish engine/exhaust from native index; actual shared packet excluded; recovery index rejected.')
with tempfile.TemporaryDirectory() as d:
 p=Path(d)/'audio.rpf'
 partial={sid:payload for sid,payload in waves1.items() if g.BANKS[a][sid] in ('a','d','i')}
 assert len(partial)==3
 engine_partial={sid:rng.randbytes(4096) for sid in partial}
 raw1=adat(partial);raw2=adat(engine_partial);p.write_bytes(raw1+raw2)
 old=g.query_offsets
 g.query_offsets=lambda *args,**kwargs:({0:a,len(raw1):b},{'named_index':'native'})
 try:
  result=g.scan(p)[-1]
  assert h(partial[sid][:2048]) in result
  assert h(engine_partial[sid][:2048]) not in result
  # A contradictory known wave invalidates incomplete graph verification.
  other=next(w for w in g.OCC if w not in g.BANKS[a])
  assert not g.native_graph_matches(a,{**partial,other:{}})
  engine_partial[sid]=partial[sid];p.write_bytes(raw1+adat(engine_partial))
  assert h(partial[sid][:2048]) not in g.scan(p)[-1]
 finally:g.query_offsets=old
print('PASS: partial native AWC graph, exact identity and collision rejection.')
