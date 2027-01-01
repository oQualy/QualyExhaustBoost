"""Offline fixture tests; no game files or Windows runtime needed."""
import json,tempfile
from pathlib import Path
import installer as i

hq=b'fixture HQ';nt=b'fixture NT';rel=b'fixture neutral REL'
i.HQ_SHA=i.sha(hq);i.NT_SHA=i.sha(nt);i.HQ_OLD={i.HQ_SHA};i.NT_OLD={i.NT_SHA}
i.closed=lambda:None
i.archive_paths.choose=lambda *args,**kwargs:Path("fixture/audio.rpf")
i.audio_inputs.resolve=lambda *args,**kwargs:{Path(i.core.REL).name:rel}
i.hq_patch.patch=lambda *args:(hq,nt)
# Simulate original extraction with harmless data; retain real installer,
# prebuilt validation, backup storage and transaction handling.
def resolve(*args,**kwargs):
    return {Path(i.HQ).name:hq,Path(i.NT).name:nt,Path(i.core.REL).name:rel}
i.audio_inputs.resolve=resolve
i.core.read_gain=lambda data,m:0
i.core.patch_rel=lambda data,*args:data
i.core.wave_only=lambda data,*args:data
i.core.create_catalog=lambda r,**kwargs:{i.core.PAIR:b'QUALY_XMA_PAIRS_V1\n',i.core.GRAIN:b'QUALY_GRANULAR_V1\nfixture\n'}
i.core.create_pop_catalog=lambda r,**kwargs:b'QUALY_POP_V1\n'
p=i.core.HERE/'manifest.json'
# Stub fixture REL validation only; use actual prebuilt DSP and pops ASIs.
orig_safe=i.require_safe
def safe(before,m):
    m=dict(m);m['known']=[i.sha(rel)];orig_safe(before,m)
i.require_safe=safe
auto=(i.HERE/'InteriorFix/QualyInteriorAudioFix.asi').read_bytes()
ab=b'fixture original standalone A/B';i.INTERIOR_AB_SHA=i.sha(ab)
assert i.sha(auto)==i.INTERIOR_SHA

with tempfile.TemporaryDirectory() as td:
    t=Path(td)
    def mk(name):
        root=t/name/'native';root.mkdir(parents=True);return root
    def legacy(root):
        # Produce a real v1.1-format snapshot using old keys.
        i.install(root,5)
        i.write(root/i.INTERIOR,None)
        b=i.backup(root);st=json.loads((b/'state.json').read_text())
        st['format']=1
        for k in ('original','installed','initial'):st[k].pop(i.INTERIOR)
        i.jsonwrite(b/'state.json',st)
        return b,st
    r=mk('fresh');i.install(r,5)
    actual=i.snapshot(r)
    assert actual[i.INTERIOR]==auto
    assert actual[i.core.DSP]==(i.HERE/'Prebuilt/QualyDSP.asi').read_bytes()
    assert actual[i.core.PLUGIN]==(i.HERE/'Prebuilt/ShiftPopBang.asi').read_bytes()
    i.install(r,5);assert i.snapshot(r)==actual
    i.uninstall(r);assert all(v is None for v in i.snapshot(r).values())
    print('PASS clean install, re-install, uninstall; exact boost binaries.')
    r=mk('legacy');b,st=legacy(r)
    before=i.snapshot(r)
    i.install(r,5)
    assert all(i.snapshot(r)[k]==before[k] for k in i.LEGACY_FILES)
    assert i.snapshot(r)[i.INTERIOR]==auto
    i.uninstall(r);assert all(v is None for v in i.snapshot(r).values())
    print('PASS v1.1 migration, existing boost payload unchanged, uninstall.')
    r=mk('standalone');b,st=legacy(r);i.write(r/i.INTERIOR,ab)
    i.install(r,5);assert i.snapshot(r)[i.INTERIOR]==auto
    i.uninstall(r);assert i.snapshot(r)[i.INTERIOR]==ab
    print('PASS preexisting standalone plugin preserved on uninstall.')
    r=mk('unknown');b,st=legacy(r);i.write(r/i.INTERIOR,b'unknown plugin')
    before=i.snapshot(r)
    try:i.install(r,5);raise AssertionError('install should refuse')
    except ValueError:pass
    assert i.snapshot(r)==before
    assert json.loads((b/'state.json').read_text())==st
    print('PASS unknown file preserved without changing live files.')
    r=mk('fault');b,st=legacy(r);before=i.snapshot(r)
    write=i.write
    def fail_once(p,v):
        if p==r/i.INTERIOR and v==auto:
            raise OSError('simulated write failure')
        write(p,v)
    i.write=fail_once
    try:i.install(r,5);raise AssertionError('install should fail')
    except OSError:pass
    finally:i.write=write
    assert i.snapshot(r)==before and not (b/'pending.json').exists()
    i.install(r,5);assert i.snapshot(r)[i.INTERIOR]==auto
    print('PASS rollback and retry after failure.')
    r=mk('oldjournal');b,st=legacy(r)
    i.write(r/i.INTERIOR,ab)
    before=i.snapshot(r,i.LEGACY_FILES);after=dict(before)
    after[i.core.DSP_INI]=i.preserve_profile(before[i.core.DSP_INI],8)
    i.jsonwrite(b/'pending.json',{'before':i.save_blobs(b,before),'after':i.save_blobs(b,after),'old_state':st})
    i.write(r/i.core.DSP_INI,after[i.core.DSP_INI])
    i.restore_transaction(r,b)
    assert i.snapshot(r,i.LEGACY_FILES)==before and i.snapshot(r)[i.INTERIOR]==ab
    print('PASS recovery of a pending v1.1 transaction preserves standalone.')
