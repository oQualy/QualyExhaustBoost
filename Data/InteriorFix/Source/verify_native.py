"""Optional offline source verification; requires user-provided original executable."""
import sys,struct
from pathlib import Path
b=Path(sys.argv[1]).read_bytes()
# PE section-relative translation for the verified executable's .text.
pe=struct.unpack_from('<I',b,0x3c)[0]
n=struct.unpack_from('<H',b,pe+6)[0]
opt=struct.unpack_from('<H',b,pe+20)[0]
sections=pe+24+opt
def read(rva,nbytes):
 for i in range(n):
  o=sections+40*i
  vsize,va,size,raw=struct.unpack_from('<IIII',b,o+8)
  if va<=rva and rva+nbytes<=va+size:return b[raw+rva-va:raw+rva-va+nbytes]
 raise ValueError('RVA unavailable')
signatures={
 0x934bf5:"c5 f8 28 40 70 48 8d 5c 24 50",
 0xc49b5d:"c5 f8 28 70 50 c5 c0 57 ff",
 0xb428a0:'89 44 24 20 c5 f8 77 e8 94 09 00 00 8b 15 f6 34',
 0xb43240:'56 57 53 48 81 ec 80 00 00 00 48 8b 9c 24 c0 00 00 00 48 89 d6 85 c9 75 69',
 0x520bd90:'c5 f9 6f 15 d8 11 e2 04 c5 fc 10 05 b0 11 e2 04',
 0x4daf0b0:'83 b9 50 01 00 00 00 74 0a c5 f8 28 41 50 c5 f8 29 02 c3',
 0x4dd7510:'48 83 ec 28 e8 27 00 00 00 48 85 c0 74 0f f6 40 10 20 74 09 48 8b 80 98 08 00 00'}
for rva,h in signatures.items():
 expected=bytes.fromhex(h)
 assert read(rva,len(expected))==expected,hex(rva)
site=0xb428a7
assert site+5+struct.unpack('<i',read(site+1,4))[0]==0xb43240
print('PASS: seven checked native signatures and original CALL target.')
