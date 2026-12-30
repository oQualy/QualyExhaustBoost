"""A codec inventory is not evidence of the event's acoustic identity."""
import json,random,struct,sys,tempfile
from pathlib import Path
sys.path.insert(0,'catalog')
import build_turbo_catalog as turbo
from test_named_index import adat
sid=int(json.loads(Path('catalog/turbo_map.json').read_text())['waves'][0],16)
rng=random.Random(123)
native=adat({sid:rng.randbytes(4096)})
# The fixture has one 32-byte format tag. Set it to the documented Opus ID.
native[-4]=0x0b
unrelated=adat({sid:rng.randbytes(4096)})
with tempfile.TemporaryDirectory() as td:
 p=Path(td)/'audio.rpf';p.write_bytes(unrelated+native)
 old=turbo.query_offsets
 try:
  turbo.query_offsets=lambda *a,**k:({len(unrelated):0xfcde8b62},{'named_index':'native'})
  table,report=turbo.inspect(p)
  assert not table
  assert report['candidate_formats']==[{'wave':f'{sid:08x}','tags':['55','76'],'codec':11,'channels':1,'rate':32000}]
  assert report['xma_candidates']==0
  turbo.query_offsets=lambda *a,**k:({}, {'named_index':'unavailable'})
  table,report=turbo.inspect(p)
  assert not table and report['status']=='native_bank_not_resolved'
 finally:turbo.query_offsets=old
print('PASS: native target codec inventory; unrelated XMA ignored; no unverified turbo gain.')
