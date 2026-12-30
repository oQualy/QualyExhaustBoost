"""Check every new native signature against the original supplied PE."""
import struct,sys,re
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
def call(r,t):
 x=rva(r,5);assert x[0]==0xe8 and r+5+struct.unpack_from('<i',x,1)[0]==t,(hex(r),hex(t))
s=Path('dsp/instance_hooks.hpp').read_text()
installer=s.split('inline bool install_physical_output(uintptr_t base){')[1].split('extern "C" void QualyRenderVolumeBridge();')[0]
sigs={k:bytes(int(x,0) for x in v.split(',')) for k,v in re.findall(r'constexpr uint8_t (\w+)\[\]=\{([^}]+)\}',installer)}
for r,n in re.findall(r'verify\(base,(0x[0-9a-f]+),(\w+),sizeof\(\w+\)\)',installer):
 assert rva(int(r,16),len(sigs[n]))==sigs[n],(r,n)
for r,t,n in re.findall(r'prepare_call\(base\+(0x[0-9a-f]+),.*?,base\+(0x[0-9a-f]+),(\w+)\)',installer):
 assert rva(int(r,16),len(sigs[n]))==sigs[n],r
 call(int(r,16),int(t,16))
# Both scheduling branches use exact physical slot as sole argument.
assert rva(0x43a72eb,2)==bytes.fromhex('89 f1')
assert rva(0x43a7361,2)==bytes.fromhex('89 f9')
call(0x43a72ed,0x4e37e50);call(0x43a7363,0x4e37e50)
call(0x4e37e5c,0x4da9610);call(0x4e37e86,0x34eb0)
call(0x1481c81,0x4da95f0)
call(0x3565b,0x4d9f6a0);call(0x54cedab,0x4d9f6a0)
for v,f in ((0x65f4e20,0x34eb0),(0x65f4ad0,0x4f2a520),(0x65f49e0,0x54ceb60)):
 assert struct.unpack('<Q',rva(v,8))[0]==0x140000000+f
assert rva(0x4d9f6a8,7)==bytes.fromhex('c1 e2 08 48 8d 04 91')
assert rva(0x4eef4d5,4)==bytes.fromhex('40 88 7e 36') # native producer type
assert 'observe_physical(voice,record,now);' in s
assert 'observe_physical(child,{},GetTickCount64());' in s
assert 'physical_claim_live(candidate)' in s
assert 'physical_wave_owner(parent).same(src)' in s
assert '(ordinary||dedicatedGrain)&&enabled' in s and '(owned.type==0||owned.type==5)&&owned.source.role>0' in s
assert 'if(!owned.present()&&!cp){physicalRenderNative(channel);return;}' in s
assert s.split('inline void physical_render(uint32_t channel) noexcept {')[1].split('inline bool install_physical_output')[0].count('physicalRenderNative(channel);')==2
assert 'commit_hooks(physicalHooks,2)' in installer
print('PASS: native physical scheduling calls, channel field, logical generation tables, both ordinary synthesis output buffers, dispatcher and runtime guards.')
