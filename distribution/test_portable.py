"""Test actual packaged ASIs and isolated Python on Windows, with synthetic game data."""
import sys, tempfile, subprocess, json, hashlib, shutil
from pathlib import Path
data = Path(__file__).resolve().parents[1]/'portable-stage'/'Data'
sys.path.insert(0,str(data))
import installer as i
from portable_plugins import load_plugins
def fail(*a,**kw): raise AssertionError('Attempted to compile on end-user computer')
i.core.build_plugins=fail
pop,dsp=load_plugins(data,fail)
assert i.known_pop(pop) and i.known_dsp(dsp)
assert all(m in dsp for m in (i.MARK,b'HQ_LIFETIME_V1',b'QUALY_CLARITY_EQ_V1'))
assert load_plugins(data,fail,True)==(None,dsp)
# Actual embedded interpreter can run both scanner entrypoints with its isolated path.
for name in ('build_granular_catalog.py','build_pop_catalog.py'):
    subprocess.run([sys.executable,str(data/'Core'/'catalog'/name),'--help'],check=True)
# Verify incomplete/corrupted bundles fail closed rather than compiling.
with tempfile.TemporaryDirectory() as td:
    missing=Path(td); (missing/'Runtime').mkdir()
    try:load_plugins(missing,fail)
    except ValueError:pass
    else:raise AssertionError('Missing prebuilt bundle accepted')
    bad=missing/'Prebuilt';shutil.copytree(data/'Prebuilt',bad)
    (bad/'QualyDSP.asi').write_bytes(b'MZ damaged')
    try:load_plugins(missing,fail)
    except ValueError:pass
    else:raise AssertionError('Corrupt prebuilt ASI accepted')
# Full install/update/uninstall against fixture directories. Only game data
# extraction/scan, not packaged plugin loading or transactional writes, is simulated.
with tempfile.TemporaryDirectory() as td:
    t=Path(td); root=t/'Game'/'native';root.mkdir(parents=True)
    rel=b'synthetic neutral data';hq=b'synthetic HQ';nt=b'synthetic names'
    i.HQ_SHA=i.sha(hq);i.NT_SHA=i.sha(nt);i.HQ_OLD={i.HQ_SHA};i.NT_OLD={i.NT_SHA}
    core=t/'CoreFixture';core.mkdir()
    m=json.loads((i.core.HERE/'manifest.json').read_text())
    m['known'].append(i.sha(rel));m['source']=i.sha(rel)
    (core/'manifest.json').write_text(json.dumps(m))
    (core/'pops').mkdir();shutil.copy2(data/'Core/pops/ShiftPopBang.ini',core/'pops/ShiftPopBang.ini')
    i.core.HERE=core
    i.prepare_hq=lambda *a:{i.HQ:hq,i.NT:nt}
    i.core.find_original=lambda *a:rel
    i.core.patch_rel=lambda *a:rel
    i.core.wave_only=lambda *a:rel
    i.core.read_gain=lambda *a:0
    i.core.create_catalog=lambda *a:{i.core.PAIR:b'QUALY_XMA_PAIRS_V1\n',i.core.GRAIN:b'QUALY_GRANULAR_V1\nfixture\n'}
    i.core.create_pop_catalog=lambda *a:b'QUALY_POP_V1\n'
    i.install(root,5);s=i.snapshot(root)
    assert s[i.core.DSP]==dsp and s[i.core.PLUGIN]==pop
    i.install(root,8);s=i.snapshot(root)
    assert s[i.core.DSP]==dsp and b'ProfileGainDb=8' in s[i.core.DSP_INI]
    i.uninstall(root);assert all(v is None for v in i.snapshot(root).values())
print('PASS portable runtime, ASI integrity, scanner imports and transaction without compilation')
