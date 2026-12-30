"""Run on Linux or Windows: simulated compile/scan, real DAT166, real HQ bytes."""
import json, tempfile, zipfile, sys
from pathlib import Path
import installer as i
m=json.loads((i.core.HERE/'manifest.json').read_text())
real=zipfile.ZipFile(sys.argv[1]).read('1.bak')
hqdir=Path(sys.argv[2])
original_rel=(hqdir/'original.rel').read_bytes();original_nt=(hqdir/'original.nametable').read_bytes()
hq_rel,hq_nt=i.hq_patch.patch(original_rel,original_nt)
assert i.sha(hq_rel)==i.HQ_SHA and i.sha(hq_nt)==i.NT_SHA
neutral=i.core.wave_only(i.core.patch_rel(real,0,m),0,m)
assert i.sha(neutral)==m['source']
dsp=b'MZ '+i.DSP_MARK+b' '+i.MARK+b' HQ_LIFETIME_V1 QUALY_CLARITY_EQ_V1'
pop=b'MZ '+i.POP_MARK
old_dsp=b'MZ '+i.DSP_MARK+b' HQ_LIFETIME_V1 QUALY_CLARITY_EQ_V1'
i.closed=lambda:None
i.core.find_original=lambda root,m:real
i.core.build_plugins=lambda metal,dsp_only=False:(None if dsp_only else pop,dsp)
i.core.create_catalog=lambda r:{i.core.PAIR:b'QUALY_XMA_PAIRS_V1\n',i.core.GRAIN:b'QUALY_GRANULAR_V1\nfixture\n'}
i.core.create_pop_catalog=lambda r:b'QUALY_POP_V1\n'
with tempfile.TemporaryDirectory() as temp:
    t=Path(temp)
    def mk(n):
        root=t/n/'native';root.mkdir(parents=True);(root.parent/'audio.rpf').write_bytes(b'fixture' + original_rel + b'gap' + original_nt);return root
    root=mk('fresh')
    i.install(root,5)
    s=i.snapshot(root);assert s[i.core.DSP]==dsp and s[i.core.REL]==neutral
    assert i.sha(s[i.HQ])==i.HQ_SHA and i.sha(s[i.NT])==i.NT_SHA
    assert i.backup(root).parent.parent==t
    assert i.backup(root).is_relative_to(t/'QualyExhaustBoost-Backups')
    i.install(root,8)
    assert b'ProfileGainDb=8' in i.snapshot(root)[i.core.DSP_INI]
    i.uninstall(root);assert all(v is None for v in i.snapshot(root).values())
    print('PASS clean install / update / uninstall.')
    root=mk('upgrade')
    ini=b'[VehicleEQ]\nEnabled=1\nProfileGainDb=5\n[custom]\nSetting=keep me\n'
    prior={i.core.DSP:old_dsp,i.core.PLUGIN:pop,i.core.DSP_INI:ini,i.core.INI:b'[pops]\ncustom=1\n',i.core.REL:neutral,
        i.HQ:hq_rel,i.NT:hq_nt,
        i.core.PAIR:b'QUALY_XMA_PAIRS_V1\n',i.core.GRAIN:b'QUALY_GRANULAR_V1\nfixture\n',i.core.POP:b'QUALY_POP_V1\n',i.core.TURBO:b'QUALY_TURBO_V1\n'}
    for k,v in prior.items():i.write(root/k,v)
    old=i.snapshot(root)
    legacy=root.parent/('.QualyClarityEQ-'+i.key(root));legacy.mkdir();(legacy/'state.json').write_text('old backup')
    i.install(root,3);new=i.snapshot(root)
    for k in (i.core.PLUGIN,i.core.INI,i.core.REL,i.HQ,i.NT,i.core.GRAIN,i.core.POP):assert new[k]==old[k],k
    assert b'Setting=keep me' in new[i.core.DSP_INI] and b'ProfileGainDb=3' in new[i.core.DSP_INI]
    assert not legacy.exists() and (i.backup(root)/'legacy'/legacy.name/'state.json').read_text()=='old backup'
    i.uninstall(root,True);assert i.snapshot(root)==old
    print('PASS upgrade, protected files byte-identical, central legacy archive, exact rollback.')
    i.install(root,5);i.uninstall(root);assert all(v is None for v in i.snapshot(root).values())
    print('PASS migrated Qualy removal.')
    root=mk('conflict');i.write(root/i.HQ,b'unrelated audio mod');old=i.snapshot(root)
    try:i.install(root,5);raise AssertionError('unexpected install')
    except ValueError:pass
    assert i.snapshot(root)==old
    print('PASS unrelated override preserved.')
    root=mk('fault');old=i.snapshot(root);original=i.write;failed=False
    def fail_once(p,v):
        global failed
        if p==root/i.core.DSP and not failed:
            failed=True;raise OSError('simulated disk write failure')
        return original(p,v)
    i.write=fail_once
    try:i.install(root,5);raise AssertionError('unexpected install')
    except OSError:pass
    finally:i.write=original
    assert failed and i.snapshot(root)==old and not (i.backup(root)/'pending.json').exists()
    print('PASS injected mid-install failure restores all files.')
