"""Validate the new hooks against the supplied original executable."""
import sys,struct,re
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
s=Path('dsp/instance_hooks.hpp').read_text()
part=s.split('inline bool install_wave_recovery(uintptr_t base){')[1].split('// Read both generation arrays')[0]
sigs={k:bytes(int(x,0) for x in v.split(',')) for k,v in re.findall(r'constexpr uint8_t (\w+)\[\]=\{([^}]+)\}',part)}
for r,n in re.findall(r'verify\(base,(0x[0-9a-f]+),(\w+),sizeof',part):
 assert rva(int(r,16),len(sigs[n]))==sigs[n],(r,n)
for r,t,op in [(0x4eedb8f,0x4ef0010,0xe9),(0x4ef252c,0x7bc50,0xe8),(0x878a5d,0x878ae0,0xe8)]:
 x=rva(r,5);assert x[0]==op and r+5+struct.unpack_from('<i',x,1)[0]==t
assert rva(0x7bc66,7)==bytes.fromhex('f681a701000040') # initialized flag
assert rva(0x969ed2,7)==bytes.fromhex('80a6a70100007f') # release clears request
assert rva(0x878af1,8)==bytes.fromhex('0c808881a7010000') # request normal
assert rva(0x16bb56,7)==bytes.fromhex('80a6a7010000bf') # destroyed clears initialized
print('PASS: native initialization, request/release, queue consumer, and allocator signatures verified.')
