import sys
sys.path.insert(0,'catalog')
from build_granular_catalog import BANKS,OCC,identify_bank
# Actual DAT166-derived Double T bank definitions. The former rule rejected
# both because all constituent wave IDs occur in other banks.
for b in (0xc4f59bea,0x4d234b95):
    v=BANKS[b]
    assert not any(OCC[k]==1 for k in v)
    assert identify_bank(set(v))==b
    for k in v:assert identify_bank({k}) is None
    print(f'PASS: Double T {b:08x}, {len(v)} identified wave IDs.')
assert identify_bank(set()) is None
# No ambiguous combinations or sets containing only engine IDs.
for b,v in BANKS.items():
    engine={w for w,k in v.items() if k=='e'}
    assert identify_bank(engine) is None
print('PASS: no engine-only or single-wave bank recognition.')
# Synthetic ADAT fixtures (no game audio): alternate sample rate, absent
# granular tag, and a packet deliberately shared with the engine.
import struct,random,tempfile
from pathlib import Path
from build_granular_catalog import scan
def adat(waves,rate=48000):
    n=len(waves);header=16+20*n;out=bytearray(header);out[:4]=b'ADAT'
    struct.pack_into('<III',out,4,1,n,header)
    tags=16+4*n
    for i,(sid,data) in enumerate(waves.items()):
        struct.pack_into('<I',out,16+4*i,(2<<29)|sid)
        off=len(out);out.extend(data)
        struct.pack_into('<Q',out,tags,(0x55<<56)|(len(data)<<28)|off);tags+=8
        fmt=bytearray(32);struct.pack_into('<H',fmt,8,rate);fmt[28]=5;fmt[29]=1
        off=len(out);out.extend(fmt)
        struct.pack_into('<Q',out,tags,(0x76<<56)|(32<<28)|off);tags+=8
    return out
rng=random.Random(25)
b=0xc4f59bea;v=BANKS[b]
waves={sid:rng.randbytes(2048) for sid in v}
engine=next(sid for sid,k in v.items() if k=='e')
accel=next(sid for sid,k in v.items() if k=='a')
waves[engine]=waves[accel]
with tempfile.TemporaryDirectory() as td:
    p=Path(td)/'synthetic.rpf';p.write_bytes(adat(waves))
    data,report,bike,selected,super_keys,body_keys,bus_keys,road=scan(p)
    assert not data
    assert (b,accel) not in selected
    assert selected=={(b,sid) for sid,k in v.items() if k in ('d','i')}
    assert len(bike)==2 and all(rate==48000 for _,rate in bike.values())
    print('PASS: 48 kHz motorcycle waves without granular tag; shared engine packet rejected; safe waves routed.')
# Complete ADAT signatures with 0x5a granular tag at 32 kHz. The
# selected performance bank must never claim a shared packet in a
# non-selected bank or a non-acceleration stream.
from build_granular_catalog import SUPER_BANKS
def granular_adat(waves):
    n=len(waves);header=16+28*n;out=bytearray(header);out[:4]=b'ADAT'
    struct.pack_into('<III',out,4,1,n,header);tags=16+4*n
    for i,(sid,data) in enumerate(waves.items()):
        struct.pack_into('<I',out,16+4*i,(3<<29)|sid)
        fmt=bytearray(32);struct.pack_into('<H',fmt,8,32000);fmt[28]=5;fmt[29]=1
        for tag,content in [(0x55,data),(0x76,fmt),(0x5a,b'\x00'*8)]:
            off=len(out);out.extend(content)
            struct.pack_into('<Q',out,tags,(tag<<56)|(len(content)<<28)|off);tags+=8
    return out
from make_catalog import h
b=next(b for b in sorted(SUPER_BANKS) if identify_bank(set(BANKS[b]))==b)
normal=next(b for b in BANKS if b not in SUPER_BANKS and b not in (0xc4f59bea,0x4d234b95) and identify_bank(set(BANKS[b]))==b and 'a' in BANKS[b].values())
a={sid:rng.randbytes(2048) for sid in BANKS[b]}
c={sid:rng.randbytes(2048) for sid in BANKS[normal]}
asid=next(sid for sid,k in BANKS[b].items() if k=='a')
csid=next(sid for sid,k in BANKS[normal].items() if k=='a')
c[csid]=a[asid]
with tempfile.TemporaryDirectory() as td:
    p=Path(td)/'synthetic.rpf';p.write_bytes(granular_adat(a)+granular_adat(c))
    data,report,bike,selected,super_keys,body_keys,bus_keys,road=scan(p)
    assert h(a[asid]) in data and h(a[asid]) not in super_keys
    assert super_keys=={h(a[sid]) for sid,k in BANKS[b].items() if k=='a' and sid!=asid}
    print('PASS: shared/non-selected and non-acceleration packets excluded from high-RPM profile.')

# Reference banks (and packets shared with them) must never get the new EQ.
from build_granular_catalog import REFERENCE_BANKS
ref=next(b for b in sorted(REFERENCE_BANKS) if identify_bank(set(BANKS[b]))==b)
normal=next(b for b in BANKS if b not in REFERENCE_BANKS|SUPER_BANKS|{0xc4f59bea,0x4d234b95} and identify_bank(set(BANKS[b]))==b and 'a' in BANKS[b].values())
a={sid:rng.randbytes(2048) for sid in BANKS[ref]}
c={sid:rng.randbytes(2048) for sid in BANKS[normal]}
with tempfile.TemporaryDirectory() as td:
 p=Path(td)/'synthetic.rpf';p.write_bytes(granular_adat(a)+granular_adat(c))
 data,report,bike,selected,super_keys,body_keys,bus_keys,road=scan(p)
 assert body_keys=={h(c[sid]) for sid,k in BANKS[normal].items() if k=='a'}
 assert not body_keys.intersection(h(v) for v in a.values())
 asid=next(sid for sid,k in BANKS[ref].items() if k=='a')
 csid=next(sid for sid,k in BANKS[normal].items() if k=='a')
 c[csid]=a[asid]
 p.write_bytes(granular_adat(a)+granular_adat(c))
 data,report,bike,selected,super_keys,body_keys,bus_keys,road=scan(p)
 assert h(a[asid]) not in body_keys
 print('PASS: reference and shared packets excluded from wider body EQ.')

from build_granular_catalog import BUS_BANKS
bus=next(b for b in BUS_BANKS if identify_bank(set(BANKS[b]))==b and 'a' in BANKS[b].values())
a={sid:rng.randbytes(2048) for sid in BANKS[bus]}
with tempfile.TemporaryDirectory() as td:
 p=Path(td)/'synthetic.rpf';p.write_bytes(granular_adat(a))
 data,report,bike,selected,super_keys,body_keys,bus_keys,road=scan(p)
 assert bus_keys=={h(a[sid]) for sid,k in BANKS[bus].items() if k in ('a','i','d')}
 assert not bus_keys.intersection(data) and not body_keys
 print('PASS: bus-bank exhaust packets excluded from continuous catalog.')

from build_granular_catalog import ROAD_BANKS
# Check newly allowed non-granular rates and bank identity.
bank=next(b for b in ROAD_BANKS if identify_bank(set(BANKS[b]))==b and 'a' in BANKS[b].values() and 'e' in BANKS[b].values())
a={sid:rng.randbytes(2048) for sid in BANKS[bank]}
with tempfile.TemporaryDirectory() as td:
 p=Path(td)/'synthetic.rpf';p.write_bytes(adat(a))
 data,report,bike,selected,super_keys,body_keys,bus_keys,road=scan(p)
 assert road=={h(a[sid]):(bank,48000) for sid,k in BANKS[bank].items() if k=='a'}
 asid=next(sid for sid,k in BANKS[bank].items() if k=='a')
 esid=next(sid for sid,k in BANKS[bank].items() if k=='e')
 a[esid]=a[asid];p.write_bytes(adat(a))
 data,report,bike,selected,super_keys,body_keys,bus_keys,road=scan(p)
 assert h(a[asid]) not in road
 print('PASS: scoped mono 48kHz acceleration without 0x5a, identical motor packets rejected.')

# Find a real graph with a uniquely identified partial signature.
from build_granular_catalog import road_signature
partial=None
for b in ROAD_BANKS:
 for sid in BANKS[b]:
  ids=set(BANKS[b])-{sid}
  if road_signature(b,ids):
   partial=(b,ids);break
 if partial:break
assert partial
b,ids=partial
a={sid:rng.randbytes(2048) for sid in ids}
with tempfile.TemporaryDirectory() as td:
 p=Path(td)/'partial.rpf';p.write_bytes(adat(a))
 data,report,bike,selected,super_keys,body_keys,bus_keys,road=scan(p)
 assert road=={h(a[sid]):(b,48000) for sid in ids if BANKS[b][sid]=='a'}
 assert not road_signature(b,{sid for sid in ids if BANKS[b][sid]=='e'})
 print('PASS: partial unique exhaust graph, collision-free acceleration, engine only rejected.')
# Real graph: Coquette4/Furia share acceleration wave IDs with another
# road bank. Distinct banks may legitimately contain identical packets.
a,b=0xe41199d1,0x518d4bdc
assert a in ROAD_BANKS and b in ROAD_BANKS
wa={sid:rng.randbytes(2048) for sid in BANKS[a]}
wb={sid:rng.randbytes(2048) for sid in BANKS[b]}
shared={sid for sid in wa.keys()&wb.keys() if BANKS[a][sid]==BANKS[b][sid]=='a'}
assert shared
for sid in shared:wb[sid]=wa[sid]
with tempfile.TemporaryDirectory() as td:
 p=Path(td)/'shared.rpf';p.write_bytes(adat(wa)+adat(wb))
 *_,road=scan(p)
 for sid in shared:assert road[h(wa[sid])]==(tuple(sorted((a,b))),48000)
 e=next(sid for sid in wa if BANKS[a][sid]=='e')
 wa[e]=wa[next(iter(shared))]
 p.write_bytes(adat(wa)+adat(wb))
 *_,road=scan(p)
 assert h(wa[e]) not in road
 print('PASS: shared Coquette4/Furia acceleration packet retained with both bank owners; engine collision still rejected.')
# Incomplete raw bank: unique accel wave and agreeing motor wave, no
# complete bank identification, route only proven owner.
from build_granular_catalog import road_wave_owners
b=0x85298ef1
a=next(s for s,k in BANKS[b].items() if k=='a')
e=next(s for s,k in BANKS[b].items() if k=='e')
assert road_wave_owners(None,{a,e},a)=={b}
assert not road_wave_owners(None,{a},a)
# The installer accepts repeated packet IDs only with distinct valid owners
# and an identical sample rate. Existing V1 rows remain compatible.
from install import validate_road
good=(b'QUALY_ROAD_V1\nmodel 0000000000000001 518d4bdc\nmodel 0000000000000002 e41199d1\n'
      b'000000000000abcd 518d4bdc 32000\n000000000000abcd e41199d1 32000\n')
assert validate_road(good)==good
for bad in (good.replace(b'e41199d1 32000',b'e41199d1 48000'),
            good+good.splitlines()[-1]+b'\n'):
 try:validate_road(bad)
 except ValueError:pass
 else:raise AssertionError('conflicting/duplicate row accepted')
print('PASS: installer validates shared owners and rejects ambiguous rates and duplicates.')
