"""Validate native ITEM ambiguity and actual source integration against supplied PE."""
import struct,sys
from pathlib import Path
b=Path(sys.argv[1]).read_bytes()
pe=struct.unpack_from('<I',b,0x3c)[0]
ns=struct.unpack_from('<H',b,pe+6)[0]; opt=struct.unpack_from('<H',b,pe+20)[0]
secs=[]
for i in range(ns):
 o=pe+24+opt+i*40;_,v,n,f=struct.unpack_from('<IIII',b,o+8);secs.append((v,n,f))
def rva(r,n):
 for v,size,f in secs:
  if v<=r and r+n<=v+size:return b[f+r-v:f+r-v+n]
 raise AssertionError(hex(r))
# Same native caller, component resolver failure and empty list both
# jump to the single zero return, as does a missing physical slot.
for r,x in {
 0x4ab361e:'e8 9d 17 79 fc',
 0x1244dd7:'e8 f4 33 c2 03',
 0x1244ddc:'31 c9 48 85 c0 74 49',
 0x1244de3:'44 8b b0 04 03 00 00 4d 85 f6 74 3d',
 0x1244e24:'31 c9 eb 04',
 0x1244e28:'41 8b 4d 20',
 0x1244e2c:'89 0e',
}.items():
 data=bytes.fromhex(x);assert rva(r,len(data))==data,hex(r)
s=Path('pops/ShiftPopBang.cpp').read_text()
api=s.split('bool QualyExhaustVoiceAuthorized(uint64_t id) noexcept {')[1].split('}\n')[0]
assert 'registry.authorized(id,now)' in api and 'workshopSeat.read' not in api
assert s.count('registry.observe_native(driveId')==2
assert 'g_fn_get_attr(attr_idx, kHashAttr9D36, 0.0f)' in s
r=Path('pops/ExhaustScopeRuntime.h').read_text()
assert 'workshopSeat.read(id,now)==1' in r and 'Inspection::absent' in r
print('PASS: native ITEM returns the same zero for unavailable component / empty or absent slot; sole per-ECS permission export uses physical proof plus the actual pop attribute.')
