"""Verify deployed RC34 native route against the user-supplied PE, not redistributed."""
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
def call(r,t):
 x=rva(r,5);assert x[0]==0xe8 and r+5+struct.unpack_from('<i',x,1)[0]==t,(hex(r),hex(t))
s=Path('dsp/instance_hooks.hpp').read_text()
installer=s.split('inline bool install_grain_output(uintptr_t base){')[1].split('inline bool primary_component_route')[0]
sigs={k:bytes(int(x,0) for x in v.split(',')) for k,v in re.findall(r'constexpr uint8_t (\w+)\[\]=\{([^}]+)\}',installer)}
for r,n in re.findall(r'verify\(base,(0x[0-9a-f]+),(\w+),sizeof\(\w+\)\)',installer):
 assert rva(int(r,16),len(sigs[n]))==sigs[n],r
for r,t,n in re.findall(r'prepare_call\(base\+(0x[0-9a-f]+),.*?,base\+(0x[0-9a-f]+),(\w+)\)',installer):
 assert rva(int(r,16),len(sigs[n]))==sigs[n],r
 call(int(r,16),int(t,16))
# Actual native parent -> per-group render -> every subvoice -> either
# decoder path or raw synth. Buffer addressing is 256 float samples.
call(0x4eedaf7,0x4da9610)
call(0x4f2a685,0x4d9f6a0);call(0x4f2a6fa,0x4d9f6a0)
call(0x4f2a690,0x96370);call(0x4f2a705,0x96370)
call(0x963f2,0x4f4f9c0);call(0x964c7,0x4f4f9c0)
call(0x4f4fa89,0x524a00);call(0x4f4fad6,0x43aba50)
assert struct.unpack('<Q',rva(0x65f4ad0,8))[0]==0x144f2a520
assert struct.unpack('<Q',rva(0x65f4b08,8))[0]==0x144ee79d0
assert rva(0x4d9f6a8,7)==bytes.fromhex('c1 e2 08 48 8d 04 91')
assert rva(0x43acbb4,9)==bytes.fromhex('c4 e2 7d a8 ca c5 fc 29 08') # raw FMA onto group
assert rva(0x525701,6)==bytes.fromhex('c4 82 55 2e 14 a7') # masked decoded output store
assert abs(struct.unpack('<f',rva(0x615a2ac,4))[0]-1/32767)<1e-10
assert 'pcm_parent_source(parent)' in s and 'pcm_source_live(src)' in s
assert 'start+uintptr_t(slot)*0x400!=reinterpret_cast<uintptr_t>(output)' in s
assert 'wave_output_snapshot(before,output)' in s and 'wave_output_add(before,output,emitter_gain(src.entity,now))' in s
assert '0x55945db' not in installer and 'pcmReadNative' not in s
assert '0x4f2a690' in installer and '0x4f2a705' in installer
assert 'commit_hooks(pcmHooks,3)' in installer
asm=Path('dsp/instance_bridge.asm').read_text()
assert 'QualyWaveOutputBridge PROC\n    mov r8, rsi\n    jmp QualyWaveOutputCall' in asm
assert 'QualyPCMCommandBridge PROC\n    mov r9, rbx\n    jmp QualyPCMCommandCall' in asm
print('PASS: signatures, real command owner, actual per-wave 256-float accumulation, both raw and compressed branches, no decoder hook.')
