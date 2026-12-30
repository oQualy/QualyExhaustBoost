"""Verify native signatures against the user's own original PE. No executable included."""
import struct,sys
from pathlib import Path
b=Path(sys.argv[1]).read_bytes()
pe=struct.unpack_from('<I',b,0x3c)[0]
assert b[pe:pe+4]==b'PE\0\0'
machine,nsec,stamp,_,_,opts,_=struct.unpack_from('<HHIIIHH',b,pe+4)
assert machine==0x8664 and stamp==0x6af783d4
sections=[]
for i in range(nsec):
 o=pe+24+opts+40*i
 name=b[o:o+8].rstrip(b'\0')
 size,va,raw,off=struct.unpack_from('<IIII',b,o+8)
 sections.append((name,va,raw,off))
def read(rva,n):
 for _,va,raw,off in sections:
  if va<=rva and rva+n<=va+raw:return b[off+rva-va:off+rva-va+n]
 raise ValueError(hex(rva))
for rva,sig in [
 (0x4f20ad0,'56 57 53 48 83 ec 60'),
 (0x4eaa840,'41 56 56 57 53 48 83 ec 78'),
 (0xa9f509,'41 8b 4e 10 e8 5e 6d 3c 04 3d 16 cf 8f e3'),
 (0xa9f5e6,'e8 d5 7c a0 ff'),
 (0xa9f62e,'48 8b 46 48 4c 8b 78 10'),
 (0xa9f6e5,'41 8b 4f 34 e8 82 6b 3c 04 3d 16 cf 8f e3'),
 (0xa9f7a0,'e8 1b 7b a0 ff'),
 (0x4a72c0,'41 56 56 57 53 48 83 ec 28'),
 (0x4e66270,'48 83 ec 38 48 8d 54 24 2c'),
 (0x4da326b,'48 8b 81 b0 00 00 00'),
 ]:assert read(rva,len(bytes.fromhex(sig)))==bytes.fromhex(sig),hex(rva)
assert 0xa9f5eb+struct.unpack('<i',read(0xa9f5e7,4))[0]==0x4a72c0
assert 0xa9f512+struct.unpack('<i',read(0xa9f50e,4))[0]==0x4e66270
assert 0xa9f7a5+struct.unpack('<i',read(0xa9f7a1,4))[0]==0x4a72c0
assert 0xa9f6ee+struct.unpack('<i',read(0xa9f6ea,4))[0]==0x4e66270
print('PASS: original PE build, decoder/results, dumpvalve call target, dispatcher/resolver, verified vehicle accessor.')

# Native type/header parser, caller, gain field reader and range validation.
for rva,sig in [
 (0x4ed7230,'41 57 41 56 41 54 56 57 55 53 48 83 ec 20'),
 (0x4ed69ab,'e8 80 08 00 00'),
 (0x4ed7251,'0f b7 48 01 f6 c1 01'),
 (0x4ed74b6,'48 83 c0 02'),
 (0x4ed757d,'44 0f b7 20 48 83 c0 02 66 44 89 62 1a'),
 (0x4ed6d56,'e8 b5 01 00 00'),
 (0x4ed6f3b,'0f bf 46 1a c5 f2 2a c8'),
 (0x4ed6f4c,'c5 fa 11 81 88 00 00 00'),
 ]:assert read(rva,len(bytes.fromhex(sig)))==bytes.fromhex(sig),hex(rva)
assert abs(struct.unpack('<f',read(0x6159ef4,4))[0]-.01)<1e-8
assert 0x4ed69b0+struct.unpack('<i',read(0x4ed69ac,4))[0]==0x4ed7230
assert 0x4ed6d5b+struct.unpack('<i',read(0x4ed6d57,4))[0]==0x4ed6f10
print('PASS: signed centidecibel header -> native sound gain, original PE.')

# Full call context: the odd layer and slot 0 are supplied immediately
# before the verified setter; RSI holds the actual vehicle component.
for site,layer in [(0x8439ec,1),(0x843ab9,3),(0x843b6b,5),(0x83b07c,1),(0x83b0f0,3),(0x83b161,5)]:
 assert read(site,1)==b'\xe8'
 assert site+5+struct.unpack('<i',read(site+1,4))[0]==0x53f6190
 context=read(site-70,70)
 assert bytes([0xba,layer,0,0,0,0x45,0x31,0xc0]) in context,hex(site)
for rva,sig in [(0x53f6190,'c4 e3 79 1d d8 03 89 d0 44 8a 4c 24 38'),
 (0x83abcd,'48 89 ce 48 8b 49 10'),(0x84378f,'48 89 ce 48 8b 48 40'),
 (0xa9f429,'48 89 ce 48 8b 49 40'),(0x4e63040,'c5 f9 7e c8 25 ff ff ff 7f'),
 (0xa9f3c8,'c5 fa 10 96 58 01 00 00'),(0xa9f6ab,'c5 fa 10 8e 58 01 00 00'),
 (0xa9f5a1,'e8 9a 3a 3c 04')]:
 assert read(rva,len(bytes.fromhex(sig)))==bytes.fromhex(sig),hex(rva)
assert struct.unpack('<f',read(0x615f380,4))[0]==-300.
assert struct.unpack('<f',read(0x615aec0,4))[0]==24.
print('PASS: six native per-layer fader calls, ECS accessor, release-gated main turbo gain call and native range.')
import math
assert abs(struct.unpack('<f',read(0x615b6c0,4))[0]-math.log2(10)/20)<1e-6
assert abs(struct.unpack('<f',read(0x615b6c4,4))[0]-math.log2(10)/2000)<1e-7
assert read(0x4da3240,8)==bytes.fromhex('e9 0b 00 00 00 cc cc cc')
print('PASS: native dB-to-linear constants and actual ECS getter thunk.')

# The actual per-layer base command: original config (signed centidB),
# conversion constants, 0x80|layer selector and final direct subvoice field.
for rva,sig in [
 (0xf049da,'48 8b 59 18'),
 (0xf04a67,'42 0f bf 44 33 75'),
 (0xf04a91,'c5 fa 11 47 08'),
 (0xf04a96,'c6 47 15 81'),
 (0xf04b25,'c5 fa 11 47 08'),
 (0xf04b2a,'c6 47 15 83'),
 (0xf04bb9,'c5 fa 11 47 08'),
 (0xf04bbe,'c6 47 15 85'),
 (0x507b4fd,'48 89 cb'),
 (0x507b67e,'c4 a2 79 13 84 e3 20 01 00 00'),
 (0x507b6b6,'e8 75 04 00 00'),
 (0x4ef0b81,'0f b6 4e 15'),
 (0x4ef0b97,'84 c9 78 39'),
 (0x4ef0bd4,'c5 fa 10 46 08 c5 fa 11 87 58 01 00 00'),
 ]:assert read(rva,len(bytes.fromhex(sig)))==bytes.fromhex(sig),hex(rva)
assert 0x507b6bb+struct.unpack('<i', read(0x507b6b7,4))[0]==0x507bb30
assert struct.unpack('<f',read(0x615b6b8,4))[0]==99.
assert struct.unpack('<f',read(0x5fc6ed8,4))[0]==1.
print('PASS: native base command signed root centidecibels, selectors 0x81/83/85, actual subvoice +158 receiver and command site.')
for rva,sig in [
 (0x4beab43,'4c 8d 2d 76 3c fd 05'),
 (0x4beab78,'c4 c2 38 f7 fb 39 cf 75 14 41 8b 4a 30'),
 (0x4beabd2,'45 0f af 4a 08 4c 01 c9'),
 (0x1244dc0,'41 57 41 56 41 55 41 54 56 57 53 48 83 ec 30'),
 (0x4ab361e,'e8 9d 17 79 fc'),
 (0xc51662,'8b 48 5c e8 66 13 24 04'),
 (0x4e929d0,'81 e1 ff ff 3f 00 81 f9 ff ff 3f 00'),
 ]:assert read(rva,len(bytes.fromhex(sig)))==bytes.fromhex(sig),hex(rva)
assert 0x4beab4a+struct.unpack('<i',read(0x4beab46,4))[0]==0xabbe7c0
assert 0x4ab3623+struct.unpack('<i',read(0x4ab361f,4))[0]==0x1244dc0
print('PASS: original vehicle pool, generation validation, native workshop slot query and model resolver.')
for rva,sig in [
 (0x4a8278f,'48 8d 3d 4a 1d 05 06'),
 (0x4b40,'41 57 41 56 56 57 55 53 48 83 ec 28'),
 (0x4d9dab0,'48 8b 01 ff 49 10 75 2a'),
 (0x3cd438e,'48 b9 f5 54 a1 a2 f6 5e a5 6b'),
 ]:assert read(rva,len(bytes.fromhex(sig)))==bytes.fromhex(sig),hex(rva)
assert 0x4a82796+struct.unpack('<i',read(0x4a82792,4))[0]==0xaad44e0
print('PASS: same native recursive guard as ITEM and first-person camera handler.')
assert read(0x53f6276,6)==bytes.fromhex('09 81 e4 01 00 00')
print('PASS: native active layer setter queues the dirty parameter for refresh.')
# Native normalization: uniform weights divide out; real signed per-wave gain
# is read AFTER division, and sent from the consumer to the native graph.
for rva,sig in [(0x507bb40,'b8 f8 07 c0 ff 41 23 00 81 e1 ff 07 00 00'),
 (0x4ef0010,'41 57 41 56 41 55 41 54 56 57'),
 (0x4ee7a8d,'48 89 fa 45 31 c9 49 89 d8'),
 (0x4ee7a96,'e8 55 12 00 00'),
 (0x4ee8e31,'0f bf 40 23 c5 6a 2a e8'),
 (0x4ee8e2d,'c5 72 5e e0'),
 (0x7bfd8,'c4 c1 78 11 4e 0d c4 c1 78 11 06'),
 (0x7b4dd,'8a 42 77 48 89 cf 8a 89 a7 01 00 00'),
 (0x7b4fa,'8a 42 75 88 87 a6 01 00 00'),
 (0x4ee7a9f,'0f b7 4e 28 ba c1 41 a2 bf'),
 (0x4ee7ab2,'0f b7 4e 28 ba 4a e5 66 d1')]:
 assert read(rva,len(bytes.fromhex(sig)))==bytes.fromhex(sig),hex(rva)
assert 0x4ee7a9b+struct.unpack('<i',read(0x4ee7a97,4))[0]==0x4ee8cf0
print('PASS: live wave destination, normalization, producer/consumer packed voice, and downstream group parameters.')
assert read(0x8438c7,10)==bytes.fromhex('48 b8 00 01 00 01 00 01 00 00')
assert read(0x8438d9,7)==bytes.fromhex('48 89 87 d0 01 00 00')
assert read(0xf0446e,8)==bytes.fromhex('42 8a 8c 26 d0 01 00 00')
assert read(0xf04480,4)==bytes.fromhex('41 88 4f 05')
print('PASS: exact native group assignment 0/1/0/1/0/1 and creation payload.')

# Exact native dispatch pool and exhaust spatial selector.
for rva,sig in [
 (0x4da9610,'89 c8 0f af 05 eb 93 d4 04 48 03 05 d8 93 d4 04 c3'),
 (0x4da9630,'0f bf c1 39 05 c7 93 d4 04 76 16 89 c1 48 8d 15 ec 1f d4 04'),
 (0x4eedaf5,'89 f9 e8 14 bb eb ff'),
 (0x502120d,'41 8b 80 e8 05 00 00 ff c8 83 f8 07'),
 (0x50215a1,'c4 e2 79 18 81 4c 01 00 00 c4 e2 79 18 89 50 01 00 00 c4 e2 79 18 91 54 01 00 00'),
 (0x50214ce,'48 8d 54 24 20 48 89 f1 41 b0 01 c5 f8 29 02'),
 (0x50214dd,'e8 2e ec ff ff'),
 (0x5020110,'c5 f8 28 02 c4 e2 79 18'),
 (0x4ec37c0,'56 57 48 83 ec 58 c5 f8 29 74 24 40'),
 ]:assert read(rva,len(bytes.fromhex(sig)))==bytes.fromhex(sig),hex(rva)
assert 0x6768fbc+struct.unpack('<i',read(0x6768fbc+4*4,4))[0]==0x5021594
assert 0x50214e2+struct.unpack('<i',read(0x50214de,4))[0]==0x5020110
print('PASS: original native pool resolver/occupancy and selector 5 exhaust position, listener getter and callsite.')
for rva,sig in [
 (0x502151d,'c4 e2 79 18 81 28 01 00 00 c4 e2 79 18 89 2c 01 00 00'),
 (0x83a217,'c4 e2 79 18 81 28 01 00 00 c4 e2 79 18 89 2c 01 00 00'),
 (0x83a2ad,'c4 e2 79 18 81 4c 01 00 00 c4 e2 79 18 89 50 01 00 00 c4 e2 79 18 91 54 01 00 00'),
 (0x83a36c,'c5 c0 59 c0 c5 f8 29 02'),
 (0x83a326,'c5 b0 58 f9'),
 (0x838e58,'e8 83 12 00 00'),
 (0x83a374,'e8 97 5d 7e 04'),
 (0x501ffaa,'e8 61 01 00 00'),
 (0x501ffa0,'48 89 f1 45 31 c0 c5 f8 29 02'),
 (0x501fda9,'48 89 d6 48 89 cb'),
 (0x83a14f,'48 89 ce'),
 (0x838e7e,'e8 dd 1c 00 00')]:
 assert read(rva,len(bytes.fromhex(sig)))==bytes.fromhex(sig),hex(rva)
assert 0x6768fbc+struct.unpack('<i',read(0x6768fbc,4))[0]==0x5021510
for site in (0x83a374,0x501ffaa):
 assert site+5+struct.unpack('<i',read(site+1,4))[0]==0x5020110
assert struct.unpack('<f',read(0x5fc6edc,4))[0]==.5
print('PASS: engine selector, combined position midpoint, generic position writer and exact caller context.')
# Native pose matrix (right/forward/up/decoded origin), same packed origin
# as the primary position getter used by the previous native sound listener.
for rva,sig in [
 (0x520bd90,'c5 f9 6f 15 d8 11 e2 04 c5 fc 10 05 b0 11 e2 04 c5 fc 10 1d 98 11 e2 04'),
 (0x520bdac,'c5 fc 11 41 10 c5 fc 11 19'),
 (0x520bdcc,'c5 f8 29 49 30'),
 (0x4f2b0e0,'c5 f9 6f 05 88 1e 10 05'),
 (0x7ce5c0,'c5 f8 28 05 78 e9 85 09'),
 (0x51fccf0,'c5 f8 28 05 58 02 e3 04'),
 (0x4ec37d4,'e8 07 79 06 00')]:
 assert read(rva,len(bytes.fromhex(sig)))==bytes.fromhex(sig),hex(rva)
assert 0x520bd98+struct.unpack('<i',read(0x520bd94,4))[0]==0xa02cf70
assert 0x4f2b0e8+struct.unpack('<i',read(0x4f2b0e4,4))[0]==0xa02cf70
assert 0x520bda0+struct.unpack('<i',read(0x520bd9c,4))[0]==0xa02cf50
assert 0x520bda8+struct.unpack('<i',read(0x520bda4,4))[0]==0xa02cf40
print('PASS: full native pose basis and same packed listener-origin backing store.')

# The actual component sound handle is resolved before the odd-fader
# branch (83B005), so a skipped exhaust call cannot suppress observation.
for rva,sig in [
 (0x83ad81,'48 8d 8c de 20 05 00 00'),
 (0x83ad89,'e8 22 84 56 04'),
 (0x4da31b0,'44 0f b6 41 06 44 89 c2 83 e2 0f'),
 (0x83b005,'40 f6 c5 01 0f 84 a2 01 00 00'),
 ]:assert read(rva,len(bytes.fromhex(sig)))==bytes.fromhex(sig),hex(rva)
assert 0x83ad8e+struct.unpack('<i',read(0x83ad8a,4))[0]==0x4da31b0
print('PASS: vehicle-scoped sound resolver occurs before conditional exhaust fader updates.')

for rva,sig in [
 (0x8409f8,'8b 86 f4 01 00 00 3b 86 f0 01 00 00'),
 (0x840a12,'89 96 f4 01 00 00 48 8b 54 24 28 48 89 14 c1'),
 (0x840a27,'89 86 10 02 00 00'),
 ]:assert read(rva,len(bytes.fromhex(sig)))==bytes.fromhex(sig),hex(rva)
print('PASS: native pop handle append count and subsequent timestamp.')

# Independent root and granular observation, even when the native
# outer-state gate bypasses the layer update or the parent is not allocated.
for rva,sig in [
 (0x83ad4e,'48 89 d8 48 c1 e0 04'),
 (0x83ad71,'8a 80 fe 00 00 00 24 03 3c 02'),
 (0x83a14c,'48 89 f8 48 89 ce 48 c1 e0 04'),
 (0x83a174,'48 8d 8c fe 20 05 00 00'),
 (0x8438ae,'48 8d 8c fe 20 05 00 00'),
 (0x83a1b2,'48 8d be 30 05 00 00 48 89 f9'),
 (0x843898,'48 8d 8c 06 00 05 00 00'),
 (0x83ad63,'e8 48 84 56 04'),
 (0x83a17c,'e8 2f 90 56 04'),
 (0x8438b6,'e8 f5 f8 55 04'),
 (0x83a166,'e8 45 90 56 04'),
 (0x8438a0,'e8 0b f9 55 04'),
 (0x83a1c4,'e8 e7 8f 56 04'),
 ]: assert read(rva,len(bytes.fromhex(sig)))==bytes.fromhex(sig),hex(rva)
for rva in (0x83ad63,0x83a17c,0x8438b6,0x83a166,0x8438a0,0x83a1c4):
 assert rva+5+struct.unpack('<i',read(rva+1,4))[0]==0x4da31b0
print('PASS: separate root/granular native generation resolution, including before outer state gate.')
# Final callback precedes publication of the exact staged position.
for rva,sig in [
 (0x501fbdd,'89 d6 48 89 cf'),
 (0x501fc5b,'4c 8d 0d a6 8d e4 04 48 89 d9 89 f2 c5 f8 28 d6'),
 (0x501fc6b,'e8 a0 52 14 fb'),
 (0x164f24,'4d 63 31 4d 63 79 04 4d 63 61 08'),
 (0x164fc7,'c5 fa 10 84 0e 98 03 00 00'),
 (0x5020139,'8b 05 ed e6 62 02'),
 (0x1650af,'c5 fc 10 47 40 c5 fc 11 46 40'),
 ]: assert read(rva,len(bytes.fromhex(sig)))==bytes.fromhex(sig),hex(rva)
assert 0x501fc6b+5+struct.unpack('<i',read(0x501fc6c,4))[0]==0x164f10
assert 0x501fc62+struct.unpack('<i',read(0x501fc5e,4))[0]==0x9e68a08
assert 0x502013f+struct.unpack('<i',read(0x502013b,4))[0]==0x764e82c
print('PASS: final spatial publication call, native sound RDI, stage indices, exact XYZ and position copy.')
# The downstream native sound computation reads the published XYZ and
# accesses the live sound-manager listeners (not just the camera matrix).
for rva,sig in [
 (0x507a374,'c5 fb 10 84 01 9c 03 00 00 c5 fa 10 8c 01 98 03 00 00'),
 (0x507a5cf,'4c 8b 35 7a 60 dd 04'),
 (0x507a5de,'4d 8d be 50 4c 00 00 4c 89 f9'),
 (0x507a5ed,'c5 fa 10 b0 80 10 00 00'),
 (0x4daf0b0,'83 b9 50 01 00 00 00 74 0a c5 f8 28 41 50'),
 (0x4db2b70,'56 57 48 83 ec 28 89 d6 48 89 cf'),
 ]: assert read(rva,len(bytes.fromhex(sig)))==bytes.fromhex(sig),hex(rva)
assert 0x507a5d6+struct.unpack('<i',read(0x507a5d2,4))[0]==0x9e50650
assert 0x507a5ed+struct.unpack('<i',read(0x507a5e9,4))[0]==0x4db2b70
assert 0x507a63e+struct.unpack('<i',read(0x507a63a,4))[0]==0x4daf0b0
print('PASS: published XYZ consumer and actual sound-manager listener selection/position/weight.')
# Independent normalization routes publish the same group-1 parameter.
for rva,sig in [
 (0x20cdc68,'4c 8d 74 24 38 48 89 ce'),
 (0x20cdc7b,'e8 70 b0 e1 02'),
 (0x20cdc8a,'41 b1 01 4d 89 f8'),
 (0x20cdc90,'e8 5b b0 e1 02'),
 (0x20cdcb3,'0f b7 4e 28 ba 4a e5 66 d1 c4 c1 7a 5f 57 04'),
 (0x20cdccd,'e9 7e a2 e1 02'),
 (0x1481910,'4c 8b a5 a8 0a 00 00'),
 (0x147eb9b,'48 89 9d a8 0a 00 00'),
 (0x147e86d,'44 0f b7 8b e0 00 00 00'),
 (0x147e882,'4e 8b 84 00 b8 8a 00 00'),
 (0x147e893,'44 8b 1d ee 51 6f 09'),
 (0x1481936,'e8 75 bb 92 03'),
 (0x4dad5b0,'e8 0b 0d 00 00'),
 (0x4dad656,'e8 65 0c 00 00'),
 (0x4dae34b,'c5 78 28 67 10'),
 (0x4dae737,'c4 c1 78 28 45 40'),
 (0x4dae947,'4c 89 e9 44 89 fa 49 89 f8 4c 8d 8c 24 50 01 00 00'),
 (0x4dae97b,'e8 50 24 00 00'),
 ]: assert read(rva,len(bytes.fromhex(sig)))==bytes.fromhex(sig),hex(rva)
for site,target in [(0x20cdc7b,0x4ee8cf0),(0x20cdc90,0x4ee8cf0),(0x20cdccd,0x4ee7f50),(0x1481936,0x4dad4b0),(0x4dad5b0,0x4dae2c0),(0x4dad656,0x4dae2c0),(0x4dae97b,0x4db0dd0)]:
 assert site+5+struct.unpack('<i',read(site+1,4))[0]==target
print('PASS: alternate group publication and actual renderer / listener / panner callsites.')
for rva,sig in [(0x4ee8d79,'41 c1 e6 05 48 c1 e3 03 49 81 ce 54 01 00 00'),
 (0x4ee8da1,'c5 fa 10 82 58 01 00 00'),
 (0x4e52f74,'0f b7 81 18 01 00 00 48 89 ce'),
 (0x4e52f90,'66 42 39 44 33 10'),
 (0x4e52fee,'42 8b 4c 33 04 4a 8b 54 33 08 49 89 f9 45 8b 47 f8'),
 (0x4e52fff,'e8 3c 00 00 00'),
 (0x4e5301c,'e8 3f f0 01 00')]:
 assert read(rva,len(bytes.fromhex(sig)))==bytes.fromhex(sig),hex(rva)
for site,target in [(0x4e52fff,0x4e53040),(0x4e5301c,0x4e72060)]:
 assert site+5+struct.unpack('<i',read(site+1,4))[0]==target
print('PASS: same group map reader and native graph write; common weight for both modes.')
for rva,sig in [(0x4dae628,'49 8d 4c 24 10'),(0x4dae6ce,'41 c1 e5 05 4c 03 ac 24 b8 00 00 00')]:
 assert read(rva,len(bytes.fromhex(sig)))==bytes.fromhex(sig),hex(rva)
print('PASS: listener +0x10 sub-listener base and 0xA0 stride.')

# Both actual write routes, including the alternate tail jump.
for site,opcode in [(0x4ee7abb,0xe8),(0x20cdccd,0xe9)]:
 assert read(site,1)==bytes([opcode])
 assert site+5+struct.unpack('<i',read(site+1,4))[0]==0x4ee7f50
for rva,sig in [
 (0x4ee7ab2,'0f b7 4e 28 ba 4a e5 66 d1'),
 (0x20cdcb3,'0f b7 4e 28 ba 4a e5 66 d1 c4 c1 7a 5f 57 04'),
 (0x4ee7f50,'66 85 c9 78 1a 0f b7 c1'),
 (0x4ee7f70,'44 8b 51 04 4d 85 d2 74 1a 48 8b 41 08'),
 (0x4ee7fb4,'c4 a1 7a 11 54 00 04'),
 ]:assert read(rva,len(bytes.fromhex(sig)))==bytes.fromhex(sig),hex(rva)
print('PASS: exhaust publication CALL and tail JMP; exact map key and actual float setter.')

# Unmasked native map identity and component's active root/child pair.
for rva,sig in [
 (0x53f6071,'e8 4a 00 00 00'),
 (0x53f60c0,'56 57 48 83 ec 28 48 63 b9 38 05 00 00'),
 (0x53f60dd,'48 8b 84 01 00 05 00 00'),
 (0x53f60f7,'48 8d 8c fe 20 05 00 00'),
 (0x53f6109,'0f b7 90 00 02 00 00'),
 (0x53f6120,'66 39 54 01 10'),
 ]:assert read(rva,len(bytes.fromhex(sig)))==bytes.fromhex(sig),hex(rva)
assert 0x53f6076+struct.unpack('<i',read(0x53f6072,4))[0]==0x53f60c0
print('PASS: full 16-bit map identity, independent active component root/child lookup.')

# Native local directions -> speaker-coefficient converter (not world position).
for rva,sig in [
 (0x7f90,'41 57 41 56 56 57 55 53 48 81 ec 98 00 00 00'),
 (0x7ff7,'c5 c1 db 03'),(0x8010,'c5 c1 db 4b 10'),
 (0x4daea23,'48 8b 97 48 05 00 00 4a 8d 94 3a 20 05 00 00'),
 (0x4daec45,'48 8d 94 08 20 05 00 00'),
 (0x4daea32,'e8 59 95 25 fb'),(0x4daec52,'e8 39 93 25 fb'),
 ]:assert read(rva,len(bytes.fromhex(sig)))==bytes.fromhex(sig),hex(rva)
for site in (0x4daea32,0x4daec52):
 assert site+5+struct.unpack('<i',read(site+1,4))[0]==0x7f90
assert struct.unpack('<4f',read(0x6159bc0,16))==(0.,1.,0.,0.)
assert struct.unpack('<4f',read(0x614f7f0,16))==(0.,0.,1.,0.)
print('PASS: native local direction pair to speaker coefficients, both callsites and axis constants.')

# The actual vehicle graph has independent engine/exhaust scalar getters.
# When its map resolution returns null, the getter returns the supplied neutral.
for rva,sig in [
 (0x83b705,'e8 c6 13 00 00'),(0x83cb55,'48 89 cf'),
 (0x83cf32,'c5 fa 10 35 9e 9f 78 05'),
 (0x83cfd9,'ba c1 41 a2 bf'),(0x83cff5,'e8 66 90 bb 04'),
 (0x83cffd,'ba 4a e5 66 d1 c5 f8 28 d6 c5 f8 28 f8'),
 (0x83d00a,'e8 51 90 bb 04'),(0x83d013,'c5 fa 11 44 24 28'),
 (0x83d0ce,'c5 8a 59 cf'),(0x83d175,'c5 9a 59 4c 24 28'),
 (0x83d213,'c4 c1 7a 11 06'),(0x83b9a2,'c5 fa 10 44 24 2c'),
 (0x53f6060,'56 48 83 ec 40 c5 f8 29 74 24 30'),
 (0x53f607e,'48 85 c0 74 1e'),(0x53f60a1,'c5 f8 28 c6')
 ]:assert read(rva,len(bytes.fromhex(sig)))==bytes.fromhex(sig),hex(rva)
assert struct.unpack('<f',read(0x5fc6ed8,4))[0]==1.
assert 0x83d00f+struct.unpack('<i',read(0x83d00b,4))[0]==0x53f6060
print('PASS: separate exhaust fallback scalar, native neutral and downstream vehicle output.')
# Individual vehicle component owner and exhaust gain's actual downstream write.
for rva,sig in [
 (0x83cb34,'48 8b 41 10'), (0x83cb55,'48 89 cf'), (0x83cb70,'4c 8b 60 40'),
 (0x83b9af,'c5 7a 58 15 0d e9 91 05'),
 (0x83bb76,'c4 c1 22 58 c2'),(0x83bb91,'e8 ea a6 bb 04'),
 (0x53f6280,'c4 e3 79 1d c8 03'),
 (0x83bd58,'c5 7a 11 50 0c'),
 ]:assert read(rva,len(bytes.fromhex(sig)))==bytes.fromhex(sig),hex(rva)
assert 0x83bb96+struct.unpack('<i',read(0x83bb92,4))[0]==0x53f6280
print('PASS: component owner, separate exhaust scalar forwarded to the native voice-volume setter.')

for rva,sig in [(0x83b98a,'48 8d 9e e0 01 00 00'),(0x83b994,'e8 17 78 56 04'),
 (0x83b999,'48 85 c0 0f 84 47 03 00 00'),(0x4e72060,'48 81 f9 00 04 00 00 72 0a 41 83 f8 04 75 05 c5 fa 11 09')]:
 assert read(rva,len(bytes.fromhex(sig)))==bytes.fromhex(sig),hex(rva)
assert 0x83b999+struct.unpack('<i',read(0x83b995,4))[0]==0x4da31b0
print('PASS: separate graph consumer and exact dedicated exhaust handle gate; native graph setter is a float assignment.')

for rva,sig in [
 (0x83ad71,'8a 80 fe 00 00 00 24 03 3c 02'),
 (0x83ad81,'48 8d 8c de 20 05 00 00'),
 (0x84378b,'48 8b 41 10 48 89 ce 48 8b 48 40'),
 (0x843898,'48 8d 8c 06 00 05 00 00'),
 (0x8438ae,'48 8d 8c fe 20 05 00 00'),
 (0x53f61a9,'c4 c3 79 15 84 c2 20 01 00 00 00'),
 (0x53f624d,'f6 81 14 02 00 00 01 74 26 44 8a 81 fe 00 00 00 41 80 e0 03 41 80 f8 02')
]: assert read(rva,len(bytes.fromhex(sig)))==bytes.fromhex(sig),hex(rva)
print('PASS: live root/child generation fields, native active-state gate and exact layer dirty write.')
for rva,sig in [
 (0x83bb5e,'0f b7 88 d4 00 00 00 0f b6 40 7e'),
 (0x83bb7f,'48 69 c0 d0 8a 00 00 0f af cd 49 03 8c 06 c0 8a 00 00')
]: assert read(rva,len(bytes.fromhex(sig)))==bytes.fromhex(sig),hex(rva)
print('PASS: direct final target fields, physical bank address calculation and volume call.')

# The same native dB field written by the component is read in the final
# sound accumulator. Verify the distinct read index and the exact dB lane.
for rva,sig in [
 (0x4ddb920,'41 57 41 56 41 55 41 54 56 57 55 53'),
 (0x4ddb93c,'0f b7 91 d4 00 00 00'),
 (0x4ddbe0d,'44 8b 05 b8 40 05 05'),
 (0x4ddbe26,'4f 8d 1c 80 49 c1 e3 05'),
 (0x4ddbebb,'45 0f b7 94 13 ac 03 00 00'),
 (0x4ddbee2,'c4 e2 79 13 c0'),
 (0x4ddba0a,'c5 fa 58 46 04 c5 fa 11 46 04')]:
 assert read(rva,len(bytes.fromhex(sig)))==bytes.fromhex(sig),hex(rva)
assert 0x4ddbe14+struct.unpack('<i',read(0x4ddbe10,4))[0]==0x9e2fecc
print('PASS: dedicated native output consumer, exact same target/half-float dB field and accumulation lane.')

# Native final per-voice matrix: exact unique caller, renderer slot/owner,
# original generated 0x3C0 coefficient block and active routing descriptors.
for rva,sig in [
 (0x14819fe,'e8 0d 4a 96 03'),
 (0x1481910,'4c 8b a5 a8 0a 00 00'),
 (0x148143c,'41 0f b7 84 24 2e 02 00 00'),
 (0x1481451,'4c 8b 3d 08 fd 85 08'),
 (0x1481461,'48 69 c0 c0 05 00 00 49 01 c7'),
 (0x14814ba,'49 8b 84 24 f0 01 00 00 49 89 87 a0 05 00 00'),
 (0x4de6410,'41 56 56 57 55 53'),
 (0x4de6809,'41 b8 c0 03 00 00 31 d2'),
 (0x4de6991,'c4 a1 7c 11 4c 07 20 c4 a1 7c 11 04 07'),
 (0x4de6ad4,'c4 c1 78 59 4d 30'),
 (0x4de693b,'41 81 e2 ff 7f 00 00'),
 (0x147e86d,'44 0f b7 8b e0 00 00 00'),
 (0x83b702,'48 89 f1 e8 c6 13 00 00'),
 (0x83cffa,'48 89 f9 ba 4a e5 66 d1')]:
 assert read(rva,len(bytes.fromhex(sig)))==bytes.fromhex(sig),hex(rva)
assert 0x1481a03+struct.unpack('<i',read(0x14819ff,4))[0]==0x4de6410
assert 0x1481458+struct.unpack('<i',read(0x1481454,4))[0]==0x9ce1160
print('PASS: final channel coefficient matrices, physical sound index/owner, exact native exhaust-scalar caller.')

# RC25: queued layer gain command with parent handle encoded in header.
for rva,sig in [
 (0x4eedb82,'48 89 c1 48 89 f2'),(0x4eedb8f,'e9 7c 24 00 00'),
 (0x4ef0010,'41 57 41 56 41 55 41 54'),(0x4ef0142,'3d ec f9 f9 28'),
 (0x4ef0b85,'0f b6 87 a7 01 00 00'),(0x7ac0d,'44 39 40 24 75 06 f6 40 28 01'),
 (0x4ef0cb0,'c5 fa 11 52 20'),(0x507bb40,'b8 f8 07 c0 ff 41 23 00 81 e1 ff 07 00 00'),
 (0x507bb55,'8d 44 01 02'),(0x65f4bb8,'22 f4 f1 70')]:
 assert read(rva,len(bytes.fromhex(sig)))==bytes.fromhex(sig),hex(rva)
assert 0x4eedb94+struct.unpack('<i',read(0x4eedb90,4))[0]==0x4ef0010
print('PASS: native queued per-parent layer command, encoded owner and exact gain param.')

# RC27 independent exhaust roots. The component loop, alternate root
# allocation, exhaust spatial class, distinct config and accumulator are
# verified directly against the original executable provided by the user.
for rva,sig in [
 (0x8357e8,'4a 8b 5c 3e 68 48 89 d9 e8 ab 0a 00 00'),
 (0x8362a0,'56 57 53 48 83 ec 70'),
 (0x8362c2,'48 8b 46 10 48 8b 40 40'),
 (0x840334,'48 63 96 38 05 00 00 48 8d 86 00 05 00 00'),
 (0x84034e,'48 8d 7c 10 08'),(0x84035e,'e8 4d 2e 56 04'),
 (0x8403b9,'c7 83 00 03 00 00 08 00 00 00'),
 (0x840423,'48 8b 90 8c 01 00 00 e8 01 30 00 00'),
 (0x4f1e2f8,'e8 23 d6 eb ff'),
 (0x4ddb920,'41 57 41 56 41 55 41 54 56 57 55 53'),
 (0x4ddba0a,'c5 fa 58 46 04 c5 fa 11 46 04')]:
 assert read(rva,len(bytes.fromhex(sig)))==bytes.fromhex(sig),hex(rva)
assert 0x8357f5+struct.unpack('<i',read(0x8357f1,4))[0]==0x8362a0
assert 0x84042f+struct.unpack('<i',read(0x84042b,4))[0]==0x843430
assert 0x4f1e2fd+struct.unpack('<i',read(0x4f1e2f9,4))[0]==0x4ddb920
print('PASS: independent alternate exhaust roots and native accumulator signatures.')

# RC28: native volume lane 0 reaches current voice volume and is passed
# to children; the native fade adds its delta to lane 0, and to +38 when
# the native flag == 1. No gain is added to the old +4 secondary lane.
for rva,sig in [
 (0x4ddb9e8,'c5 ea 58 16 c5 fa 11 16'),
 (0x4ddac49,'c5 fa 10 07 c4 e3 79 1d c0 03 c4 e3 79 15 86 98 00 00 00 00'),
 (0x4ddb64c,'c5 fa 58 0f c5 fa 11 0f 80 7f 50 01'),
 (0x4ddb65e,'c5 fa 58 47 38 c5 fa 11 47 38'),
 (0x4f1e1f1,'c5 fc 10 06 c5 fc 10 4e 20 c5 fc 10 56 34'),
 (0x4f1e2fd,'c5 fa 10 07 48 89 f1 c4 e3 79 1d c0 03 c4 e3 79 15 86 98 00 00 00 00'),
 (0x4ddc82e,'c5 fa 10 32')]:
 assert read(rva,len(bytes.fromhex(sig)))==bytes.fromhex(sig),hex(rva)
print('PASS: primary volume accumulation, cached current voice volume, child inheritance and native conditional parallel fade.')

# RC29: the actual render gain lane after native parent subtraction.
# The replacement is exactly one 5-byte instruction, with native
# continuation, conversion and mix-pair publication all verified.
for rva,sig in [
 (0x147e780,'55 41 57 41 56 41 55 41 54 56 57 53'),
 (0x147ebbf,'48 8b b5 a8 0a 00 00 c5 fa 10 3a'),
 (0x147ebd1,'f6 86 3e 02 00 00 02 74 2b'),
 (0x147ebe1,'e8 fa 7f bc 03'),
 (0x147ebf1,'0f b7 80 98 00 00 00'),
 (0x147ec01,'c5 c2 5c f8'),
 (0x147ec05,'c5 7a 10 42 04'),
 (0x147ec0a,'c5 79 6e 62 38'),
 (0x5046be0,'44 0f b7 89 e0 00 00 00 48 89 c8'),
 (0x147ed4d,'c5 b8 59 f8'),
 (0x147ed9f,'c5 f8 13 87 30 05 00 00')]:
 assert read(rva,len(bytes.fromhex(sig)))==bytes.fromhex(sig),hex(rva)
assert 0x147ebe6+struct.unpack('<i',read(0x147ebe2,4))[0]==0x5046be0
assert 0x147ebda+struct.unpack('<b',read(0x147ebd9,1))[0]==0x147ec05
print('PASS: post-parent-subtraction renderer, precise five-byte replacement, downstream gain conversion.')
