import json,struct,sys
from pathlib import Path
import install as q
m=json.loads((q.HERE/'manifest.json').read_text())
stock=Path(sys.argv[1]).read_bytes()
assert q.sha(stock)==m['source']
assert m['scope']=={'kept_fields':823,'shared_boat_fields':38,'boat_only_fields':21}
# Double T's exact verified native wave gain fields remain in all profiles.
double={7309203,7309246,7309289,7309461,7309504,7309547,7310106,7310149,7310192,7310235,7310278,7310321,7310364,7310407,7310450}
assert double <= {f['offset'] for f in m['wave_fields'] if f['keep_gain']}
for g in (3,5,8):
    b=q.patch_rel(stock,g,m)
    for f in m['wave_fields']:
        got=struct.unpack_from('<h',b,f['offset'])[0]
        assert got==(f['original']+g*100 if f['keep_gain'] and not f.get('bus_shared') else f['original'])
    assert q.read_gain(b,m)==g
print('PASS: 19 bus-shared gains restored, 21 boat-only gains removed, all 15 Double T fields preserved in all profiles.')
selected={next(f['bike_wave'] for f in m['wave_fields'] if f['bike_pcm'])}
for gain in (3,5,8):
    old=q.patch_rel(stock,gain,m)
    routed=q.wave_only(old,gain,m,selected)
    for f in m['wave_fields']:
        expected=f['original'] if f.get('bike_wave') in selected else struct.unpack_from('<h',old,f['offset'])[0]
        assert struct.unpack_from('<h',routed,f['offset'])[0]==expected
    assert q.read_gain(routed,m)==gain
    assert q.wave_only(routed,gain,m)==old
print('PASS: dedicated gain transfers only selected native waves, mixed route recognized, no double gain.')
