import tempfile,sys,json
from pathlib import Path
import install as q
m=json.loads((q.HERE/'manifest.json').read_text())
stock=Path(sys.argv[1]).read_bytes()
assert q.sha(stock)==m['source']
new_plugin=b'MZ native tip offset | full rpm model telemetry | seat retention v4 | exhaust entity export | fleet audio scope | verified packet bridge | entity snapshot v15 verified workshop continuity | reduction FIFO v1'
new_dsp=b'MZ individual model eq and rpm | native split owners v7 | clean headroom v1 | retained voice v2 | fleet audio scope | verified packet bridge | instance mix v36 physical source dispatch | native wave recovery v2'
q.build_plugins=lambda metal=False,dsp_only=False:(None if dsp_only else new_plugin,new_dsp if metal else None)
def setup(root):
 (root/'vise_core.dll').write_bytes(b'x')
 (root/'ViceHook.dll').write_bytes(b'x')
with tempfile.TemporaryDirectory() as t:
 root=Path(t);setup(root)
 (root/'sounds_common.dat166.rel').write_bytes(stock)
 backup=root/'QualyREL-ECS-backup'
 assert q.install_release(root,backup,8,m,False)==False
 assert q.read_gain((root/q.REL).read_bytes(),m)==8
 assert (root/q.PLUGIN).read_bytes()==new_plugin
 assert b'Enabled=1' in (root/q.INI).read_bytes()
 assert q.install_release(root,backup,3,m,False)==False
 assert q.read_gain((root/q.REL).read_bytes(),m)==3
 q.uninstall(root,backup)
 assert not (root/q.REL).exists() and not (root/q.PLUGIN).exists()
 assert (root/'sounds_common.dat166.rel').read_bytes()==stock
with tempfile.TemporaryDirectory() as t:
 root=Path(t);setup(root)
 backup=root/'QualyREL-ECS-backup'
 (root/q.REL).parent.mkdir(parents=True)
 (root/q.REL).write_bytes(stock)
 q.install(root,backup,{}, {q.REL:q.patch_rel(stock,8,m),q.PLUGIN:b'MZ old',q.INI:b'[ShiftPopBang]\nIntensity=2\n'})
 (root/q.DSP).write_bytes(b'MZ old granular')
 (root/q.PAIR).parent.mkdir(parents=True)
 (root/q.PAIR).write_bytes(b'QUALY_XMA_PAIRS_V1\n')
 (root/q.GRAIN).write_bytes(b'QUALY_GRANULAR_V1\n0000000000000001 a\n')
 (root/q.DSP_INI).write_bytes(b'[DSP]\r\nProfile=Forte\r\n[Granular]\r\nProfile=Original\r\n[Other]\r\nX=1\r\n')
 assert q.install_release(root,backup,8,m,True)
 assert q.read_gain((root/q.REL).read_bytes(),m)==0
 assert q.profile_status(root,backup,m)=="+8 dB"
 assert (root/q.PLUGIN).read_bytes()==new_plugin
 assert (root/q.DSP).read_bytes()==new_dsp
 assert b'[DSP]\r\nProfile=Forte\r\n' in (root/q.DSP_INI).read_bytes()
 assert b'[Other]\r\nX=1\r\n' in (root/q.DSP_INI).read_bytes()
 assert b'Intensity=2' in (root/q.INI).read_bytes()
 assert q.install_release(root,backup,5,m,False)==False
 assert b'Metallic=0' in (root/q.DSP_INI).read_bytes()
 q.uninstall(root,backup)
 assert (root/q.DSP).read_bytes()==b'MZ old granular'
 assert (root/q.REL).read_bytes()==stock
 assert b'[Timbre]' not in (root/q.DSP_INI).read_bytes()
print('PASS: fresh install, upgrade, profile change, metal on/off, legacy setting and uninstall.')
# Simulate the upgrade with a verified dedicated wave catalog. The stock
# gain of that one wave is restored; all other native gains remain.
import struct
wave=next(x for x in m['wave_fields'] if x['bike_pcm'])
bike=b'QUALY_BIKE_V1\nwave '+wave['bike_wave'].encode()+b'\n0000000000000002 a 48000\n'
assert q.valid_bike(bike)
with tempfile.TemporaryDirectory() as t:
 root=Path(t);setup(root)
 backup=root/'QualyREL-ECS-backup'
 (root/q.REL).parent.mkdir(parents=True)
 (root/q.REL).write_bytes(stock)
 q.install(root,backup,{}, {q.REL:q.patch_rel(stock,8,m),q.PLUGIN:b'MZ prior',q.INI:b'[ShiftPopBang]\nIntensity=2\n'})
 (root/q.DSP).write_bytes(b'MZ old granular')
 (root/q.PAIR).parent.mkdir(parents=True)
 (root/q.PAIR).write_bytes(b'QUALY_XMA_PAIRS_V1\n')
 (root/q.GRAIN).write_bytes(b'QUALY_GRANULAR_V1\n0000000000000001 a\n')
 old_refresh=q.refresh_catalog
 q.refresh_catalog=lambda _: {q.BIKE:bike}
 assert q.install_release(root,backup,8,m,True)
 assert q.read_gain((root/q.REL).read_bytes(),m)==0
 assert q.profile_status(root,backup,m)=="+8 dB"
 assert (root/q.BIKE).read_bytes()==bike
 assert b'BikeGainDb=8' in (root/q.DSP_INI).read_bytes()
 # Same profile update must preserve the user's manually edited DSP/Pop INIs.
 original_dsp_ini=(root/q.DSP_INI).read_bytes()
 edited_dsp_ini=original_dsp_ini.replace(b'Profile=Sport',b'Profile=Forte')
 if edited_dsp_ini==original_dsp_ini:edited_dsp_ini=b'[DSP]\nProfile=Forte\n'+original_dsp_ini
 (root/q.DSP_INI).write_bytes(edited_dsp_ini)
 (root/q.INI).write_bytes(b'[ShiftPopBang]\nIntensity=2.0\nMode=custom\n')
 assert q.install_release(root,backup,8,m,True)
 assert q.read_gain((root/q.REL).read_bytes(),m)==0
 assert q.profile_status(root,backup,m)=="+8 dB"
 assert (root/q.DSP_INI).read_bytes()==edited_dsp_ini
 assert (root/q.INI).read_bytes()==b'[ShiftPopBang]\nIntensity=2.0\nMode=custom\n'
 (root/q.DSP_INI).write_bytes(original_dsp_ini)
 assert struct.unpack_from('<h',(root/q.REL).read_bytes(),wave['offset'])[0]==wave['original']
 assert q.install_release(root,backup,5,m,True)
 assert q.read_gain((root/q.REL).read_bytes(),m)==0
 assert q.profile_status(root,backup,m)=="+5 dB"
 assert b'BikeGainDb=5' in (root/q.DSP_INI).read_bytes()
 assert q.install_release(root,backup,3,m,False)==False
 assert b'BikeGainDb=0' in (root/q.DSP_INI).read_bytes()
 assert struct.unpack_from('<h',(root/q.REL).read_bytes(),wave['offset'])[0]==wave['original']+300
 q.uninstall(root,backup)
 assert not (root/q.BIKE).exists()
 assert (root/q.REL).read_bytes()==stock
 q.refresh_catalog=old_refresh
print('PASS: dedicated motorcycle catalog migration, change profiles, bypass/restore, uninstall.')
# New high-RPM sidecar is filtered against actual acceleration entries and
# installed without changing an already working motorcycle catalog.
assert q.filter_super(b'QUALY_SUPER_V1\n0000000000000001\n0000000000000002\n',b'QUALY_GRANULAR_V1\n0000000000000001 a\n0000000000000002 d\n')==b'QUALY_SUPER_V1\n0000000000000001\n'
with tempfile.TemporaryDirectory() as t:
 root=Path(t);setup(root);backup=root/'QualyREL-ECS-backup'
 prior_dsp=b'MZ bass balance and legacy pop dynamics'
 prior_plugin=b'MZ tuned-only pops and native bone directions'
 root.joinpath(q.REL).parent.mkdir(parents=True)
 root.joinpath(q.REL).write_bytes(stock)
 old_ini=b'[DSP]\nProfile=Forte\n[Granular]\nProfile=Original\n[Timbre]\nMetallic=1\nBikeGainDb=8\n'
 grain=b'QUALY_GRANULAR_V1\n0000000000000001 a\n'
 q.install(root,backup,{}, {q.REL:q.patch_rel(stock,8,m,{wave['bike_wave']}),q.PLUGIN:prior_plugin,q.INI:b'[ShiftPopBang]\nIntensity=2\n',q.DSP:prior_dsp,q.DSP_INI:old_ini,q.PAIR:b'QUALY_XMA_PAIRS_V1\n',q.GRAIN:grain,q.BIKE:bike})
 q.refresh_catalog=lambda _: {q.SUPER:b'QUALY_SUPER_V1\n0000000000000001\n',q.BODY:b'QUALY_BODY_V1\n0000000000000001\n',q.BUS:b'QUALY_BUS_V1\n0000000000000001\n',q.BIKE:b'replacement must not overwrite existing'}
 assert q.install_release(root,backup,8,m,True)
 assert q.read_gain((root/q.REL).read_bytes(),m)==0
 assert q.profile_status(root,backup,m)=="+8 dB"
 assert (root/q.BIKE).read_bytes()==bike
 assert (root/q.SUPER).read_bytes()==b'QUALY_SUPER_V1\n0000000000000001\n'
 assert (root/q.BODY).read_bytes()==b'QUALY_BODY_V1\n0000000000000001\n'
 assert (root/q.BUS).read_bytes()==b'QUALY_BUS_V1\n0000000000000001\n'
 assert (root/q.PLUGIN).read_bytes()==new_plugin and (root/q.DSP).read_bytes()==new_dsp
 q.uninstall(root,backup)
 assert not (root/q.SUPER).exists() and not (root/q.BODY).exists() and not (root/q.BUS).exists()
 print('PASS: high-RPM sidecar update, existing motorcycle catalog retained, uninstall.')
with tempfile.TemporaryDirectory() as t:
 root=Path(t);setup(root);backup=root/'QualyREL-ECS-backup'
 root.joinpath(q.REL).parent.mkdir(parents=True)
 root.joinpath(q.REL).write_bytes(stock)
 grain=b'QUALY_GRANULAR_V1\n0000000000000001 a\n'
 old_ini=b'[DSP]\nProfile=Forte\n[Granular]\nProfile=Original\n[Timbre]\nMetallic=1\nBikeGainDb=0\n'
 q.install(root,backup,{}, {q.REL:q.patch_rel(stock,8,m),q.PLUGIN:b'MZ native bone directions and wider flame lengths | tuned body telemetry',q.INI:b'[ShiftPopBang]\nIntensity=2\n',q.DSP:b'MZ adaptive exhaust weight and headroom',q.DSP_INI:old_ini,q.PAIR:b'QUALY_XMA_PAIRS_V1\n',q.GRAIN:grain,q.BIKE:None,q.SUPER:b'QUALY_SUPER_V1\n',q.BODY:b'QUALY_BODY_V1\n',q.BUS:b'QUALY_BUS_V1\n',q.ROAD:b'QUALY_ROAD_V1\n'})
 old_pop=q.create_pop_catalog
 q.create_pop_catalog=lambda _,turbo=False: b'QUALY_TURBO_V1\n0000000000000003 32000\n' if turbo else b'QUALY_POP_V1\n0000000000000002 32000\n'
 assert q.install_release(root,backup,8,m,True)
 assert q.read_gain((root/q.REL).read_bytes(),m)==0
 assert q.profile_status(root,backup,m)=="+8 dB"
 assert (root/q.POP).read_bytes()==b'QUALY_POP_V1\n0000000000000002 32000\n'
 assert (root/q.TURBO).read_bytes()==b'QUALY_TURBO_V1\n'
 assert (root/q.INI).read_bytes()==b'[ShiftPopBang]\nIntensity=2\n'
 assert q.install_release(root,backup,8,m,True)
 assert q.read_gain((root/q.REL).read_bytes(),m)==0
 assert q.profile_status(root,backup,m)=="+8 dB"
 q.uninstall(root,backup)
 assert not (root/q.POP).exists() and not (root/q.TURBO).exists()
 q.create_pop_catalog=old_pop
 print('PASS: pop catalog update, existing INI preserved, removal.')
with tempfile.TemporaryDirectory() as t:
 root=Path(t);setup(root);backup=root/'QualyREL-ECS-backup'
 root.joinpath(q.REL).parent.mkdir(parents=True)
 root.joinpath(q.REL).write_bytes(stock)
 grain=b'QUALY_GRANULAR_V1\n0000000000000001 a\n'
 ini=b'[DSP]\nProfile=Forte\n[Granular]\nProfile=Original\n[Timbre]\nMetallic=1\nBikeGainDb=0\n'
 orig={q.REL:q.patch_rel(stock,8,m),q.PLUGIN:b'MZ native tip offset | full rpm model telemetry',q.INI:b'[ShiftPopBang]\nIntensity=2\n',q.DSP:b'MZ individual model eq and rpm',q.DSP_INI:ini,q.PAIR:b'QUALY_XMA_PAIRS_V1\n',q.GRAIN:grain,q.BIKE:None,q.SUPER:b'QUALY_SUPER_V1\n',q.BODY:b'QUALY_BODY_V1\n',q.BUS:b'QUALY_BUS_V1\n',q.ROAD:b'QUALY_ROAD_V1\n',q.POP:b'QUALY_POP_V1\n',q.TURBO:b'QUALY_TURBO_V1\n'}
 q.install(root,backup,{},orig)
 def forbidden(*a,**k):raise AssertionError('unnecessary rescan')
 q.create_catalog=forbidden
 retries=[]
 def retry_empty_turbo(root,turbo=False):
  assert turbo
  retries.append(root)
  return b'QUALY_TURBO_V1\n'
 q.create_pop_catalog=retry_empty_turbo
 scans=[]
 def refresh_once(root):
  scans.append(root)
  return {q.ROAD:b'QUALY_ROAD_V1\n'}
 q.refresh_catalog=refresh_once
 assert q.install_release(root,backup,8,m,True)
 assert q.read_gain((root/q.REL).read_bytes(),m)==0
 assert q.profile_status(root,backup,m)=="+8 dB"
 assert len(scans)==1 and len(retries)==0
 q.create_pop_catalog=forbidden
 q.refresh_catalog=forbidden
 assert q.install_release(root,backup,8,m,True)
 assert q.read_gain((root/q.REL).read_bytes(),m)==0
 assert q.profile_status(root,backup,m)=="+8 dB"
 for name in (q.GRAIN,q.POP,q.ROAD,q.INI):assert (root/name).read_bytes()==orig[name]
 assert (root/q.DSP).read_bytes()==new_dsp and (root/q.PLUGIN).read_bytes()==new_plugin
 q.uninstall(root,backup)
 print('PASS: measured owners update refreshes once, neutralizes REL gain, preserves settings and empty pop table; subsequent update does not rescan.')
# Exactly the installed v7 path: update DSP only, do not rescan audio.rpf.
with tempfile.TemporaryDirectory() as t:
 root=Path(t);setup(root);backup=root/'QualyREL-ECS-backup'
 (root/q.REL).parent.mkdir(parents=True);(root/q.REL).write_bytes(stock)
 ini=b'[DSP]\nProfile=Forte\n[Granular]\nProfile=Original\n[Timbre]\nMetallic=1\nBikeGainDb=8\nCleanMix=1\n[Turbo]\nEnabled=1\n'
 old_dsp=b'MZ individual model eq and rpm | native split owners v7'
 q.install(root,backup,{}, {q.REL:q.patch_rel(stock,8,m,{wave['bike_wave']}),q.PLUGIN:new_plugin,q.INI:b'[ShiftPopBang]\nIntensity=2\n',q.DSP:old_dsp,q.DSP_INI:ini,q.PAIR:b'QUALY_XMA_PAIRS_V1\n',q.GRAIN:b'QUALY_GRANULAR_V1\n0000000000000001 a\n',q.BIKE:bike,q.ROAD:b'QUALY_ROAD_V1\n',q.POP:b'QUALY_POP_V1\n',q.TURBO:b'QUALY_TURBO_V1\n'})
 user=ini.replace(b'Enabled=1',b'Enabled=0')
 (root/q.DSP_INI).write_bytes(user)
 q.create_catalog=q.refresh_catalog=q.create_pop_catalog=forbidden
 def dsp_only(metal=False,dsp_only=False):
  assert metal and dsp_only
  return None,new_dsp
 q.build_plugins=dsp_only
 assert q.install_release(root,backup,8,m,True)
 assert q.read_gain((root/q.REL).read_bytes(),m)==0
 assert q.profile_status(root,backup,m)=="+8 dB"
 assert (root/q.DSP).read_bytes()==new_dsp
 assert b'Enabled=0' in (root/q.DSP_INI).read_bytes()
 assert (root/'QualyDSP-user-settings.ini').read_bytes()==user
 assert (root/q.PLUGIN).read_bytes()==new_plugin
 q.build_plugins=forbidden
 assert q.install_release(root,backup,5,m,True)
 assert q.read_gain((root/q.REL).read_bytes(),m)==0
 assert q.profile_status(root,backup,m)=="+5 dB"
 assert b'BikeGainDb=5' in (root/q.DSP_INI).read_bytes()
 q.uninstall(root,backup)
 assert (root/q.REL).read_bytes()==stock
print('PASS: v7 -> quality update, DSP-only build, no scan, edited INI preserved, profile switch and rollback.')

# Upgrade the latest headroom release; only its two ASIs must be rebuilt.
with tempfile.TemporaryDirectory() as t:
 root=Path(t);setup(root);backup=root/'QualyREL-ECS-backup'
 (root/q.REL).parent.mkdir(parents=True);(root/q.REL).write_bytes(stock)
 old_plugin=b'MZ native tip offset | full rpm model telemetry | seat retention v4'
 old_dsp=b'MZ individual model eq and rpm | native split owners v7 | clean headroom v1'
 ini=b'[ShiftPopBang]\nIntensity=2.5\n[QualyFlames]\nMaxScalePercent=290\n'
 files={q.REL:q.patch_rel(stock,8,m,{wave['bike_wave']}),q.PLUGIN:old_plugin,q.INI:ini,q.DSP:old_dsp,q.DSP_INI:b'[DSP]\nProfile=Forte\n[Granular]\nProfile=Original\n[Timbre]\nMetallic=1\nBikeGainDb=8\nCleanMix=1\n[Turbo]\nEnabled=1\n',q.PAIR:b'QUALY_XMA_PAIRS_V1\n',q.GRAIN:b'QUALY_GRANULAR_V1\n0000000000000001 a\n',q.BIKE:bike,q.ROAD:b'QUALY_ROAD_V1\n',q.POP:b'QUALY_POP_V1\n',q.TURBO:b'QUALY_TURBO_V1\n'}
 q.install(root,backup,{},files)
 def both(metal=False,dsp_only=False):
  assert metal and not dsp_only
  return new_plugin,new_dsp
 q.build_plugins=both
 assert q.install_release(root,backup,8,m,True)
 assert q.read_gain((root/q.REL).read_bytes(),m)==0
 assert q.profile_status(root,backup,m)=="+8 dB"
 for name in (q.INI,q.PAIR,q.GRAIN,q.BIKE,q.ROAD,q.POP,q.TURBO):assert (root/name).read_bytes()==files[name],name
 assert (root/q.PLUGIN).read_bytes()==new_plugin and (root/q.DSP).read_bytes()==new_dsp
 q.uninstall(root,backup)
 assert (root/q.REL).read_bytes()==stock
 print('PASS: current headroom release -> retained voice; both ASIs, no scan, original INI and catalogs preserved, REL gain neutralized.')

# Fleet release -> bridge: one focused model-map migration; do not replace other tables.
with tempfile.TemporaryDirectory() as t:
 root=Path(t);setup(root);backup=root/'QualyREL-ECS-backup'
 (root/q.REL).parent.mkdir(parents=True);(root/q.REL).write_bytes(stock)
 old_plugin=new_plugin.split(b' | verified packet bridge')[0]
 old_dsp=new_dsp.split(b' | verified packet bridge')[0]
 ini=b'[ShiftPopBang]\nIntensity=2.5\n[QualyFlames]\nMaxScalePercent=290\n'
 files={q.REL:q.patch_rel(stock,8,m,{wave['bike_wave']}),q.PLUGIN:old_plugin,q.INI:ini,q.DSP:old_dsp,q.DSP_INI:b'[DSP]\nProfile=Forte\n[Granular]\nProfile=Original\n[Timbre]\nMetallic=1\nBikeGainDb=8\nCleanMix=1\n[Turbo]\nEnabled=1\n',q.PAIR:b'QUALY_XMA_PAIRS_V1\n',q.GRAIN:b'QUALY_GRANULAR_V1\n0000000000000001 a\n',q.BIKE:bike,q.ROAD:b'QUALY_ROAD_V1\n',q.POP:b'QUALY_POP_V1\n',q.TURBO:b'QUALY_TURBO_V1\n'}
 q.install(root,backup,{},files)
 calls=[]
 updated=b'QUALY_ROAD_V1\nmodel 0000000000000001 00000001\n0000000000000001 00000001 32000\n'
 def scan_once(_):
  calls.append(1);return {q.ROAD:updated,q.GRAIN:b'not replacing previous eq'}
 q.refresh_catalog=scan_once;q.build_plugins=both
 assert q.install_release(root,backup,8,m,True)
 assert q.read_gain((root/q.REL).read_bytes(),m)==0
 assert q.profile_status(root,backup,m)=="+8 dB"
 assert len(calls)==1 and (root/q.ROAD).read_bytes()==updated
 for name in (q.INI,q.PAIR,q.GRAIN,q.BIKE,q.POP,q.TURBO):assert (root/name).read_bytes()==files[name],name
 q.refresh_catalog=q.build_plugins=forbidden
 assert q.install_release(root,backup,8,m,True)
 assert q.read_gain((root/q.REL).read_bytes(),m)==0
 assert q.profile_status(root,backup,m)=="+8 dB"
 q.uninstall(root,backup);assert (root/q.REL).read_bytes()==stock
 print('PASS: fleet migration refreshes only road ownership once; approved catalog preserved, scoped gain configured, rollback preserved.')
with tempfile.TemporaryDirectory() as t:
 root=Path(t);setup(root);backup=root/'QualyREL-ECS-backup'
 (root/'sounds_common.dat166.rel').write_bytes(stock)
 grain=b'QUALY_GRANULAR_V1\n0000000000000001 a\n'
 ini=b'[DSP]\nProfile=Forte\n[Granular]\nProfile=Original\n[Timbre]\nMetallic=1\nBikeGainDb=0\nCleanMix=1\n[NativeInstance]\nEnabled=1\n[VehicleEQ]\nEnabled=1\nProfileGainDb=8\n[Turbo]\nEnabled=1\nGainDb=2\n'
 old_dsp=new_dsp.replace(b'instance mix v36 physical source dispatch | native wave recovery v2',b'instance mix v1')
 q.install(root,backup,{}, {q.REL:stock,q.PLUGIN:new_plugin,q.INI:b'[ShiftPopBang]\nIntensity=2\n',q.DSP:old_dsp,q.DSP_INI:ini,q.PAIR:b'QUALY_XMA_PAIRS_V1\n',q.GRAIN:grain})
 old_refresh=q.refresh_catalog
 q.refresh_catalog=lambda _: (_ for _ in ()).throw(AssertionError('Unexpected scan'))
 q.build_plugins=lambda metal=False,dsp_only=False:(None if dsp_only else new_plugin,new_dsp if metal else None)
 assert q.install_release(root,backup,8,m,True)
 assert (root/q.DSP).read_bytes()==new_dsp
 assert b'GainDb=4' in (root/q.DSP_INI).read_bytes()
 assert (root/q.GRAIN).read_bytes()==grain and (root/q.REL).read_bytes()==stock
 assert (root/q.INI).read_bytes()==b'[ShiftPopBang]\nIntensity=2\n'
 q.uninstall(root,backup)
 q.refresh_catalog=old_refresh
 print('PASS: exact instance v1 migration, turbo default 2->4, no scan, pops unchanged, rollback.')
# v2 -> presence and sync update: do not rebuild any catalogs or reset turbo.
with tempfile.TemporaryDirectory() as t:
 root=Path(t);setup(root);backup=root/'QualyREL-ECS-backup'
 (root/'sounds_common.dat166.rel').write_bytes(stock)
 grain=b'QUALY_GRANULAR_V1\n0000000000000001 a\n'
 old_plugin=new_plugin.replace(b'entity snapshot v15 verified workshop continuity | reduction FIFO v1',b'entity snapshot v1')
 old_dsp=new_dsp.replace(b'instance mix v36 physical source dispatch | native wave recovery v2',b'instance mix v2 cache-independent')
 ini=b'[ShiftPopBang]\nMode=custom\nIntensity=2.5\nDownshiftMinRpm=0.55\n'
 dsp_ini=b'[DSP]\nProfile=Forte\n[Granular]\nProfile=Original\n[Timbre]\nMetallic=1\nBikeGainDb=0\nCleanMix=1\n[NativeInstance]\nEnabled=1\n[VehicleEQ]\nEnabled=1\nProfileGainDb=8\n[Turbo]\nEnabled=1\nGainDb=5\n'
 q.install(root,backup,{}, {q.REL:stock,q.PLUGIN:old_plugin,q.INI:ini,q.DSP:old_dsp,q.DSP_INI:dsp_ini,q.PAIR:b'QUALY_XMA_PAIRS_V1\n',q.GRAIN:grain})
 q.refresh_catalog=q.create_pop_catalog=forbidden;q.build_plugins=both
 assert q.install_release(root,backup,8,m,True)
 assert (root/q.DSP).read_bytes()==new_dsp and (root/q.PLUGIN).read_bytes()==new_plugin
 assert b'GainDb=5' in (root/q.DSP_INI).read_bytes() and (root/q.INI).read_bytes()==ini
 assert (root/q.GRAIN).read_bytes()==grain and (root/q.REL).read_bytes()==stock
 q.uninstall(root,backup)
 print('PASS: exact v2 migration, both ASIs, no scan or turbo reset, existing INI preserved.')
with tempfile.TemporaryDirectory() as t:
 root=Path(t);setup(root)
 backup=root/'QualyREL-ECS-backup'
 old_plugin=new_plugin.replace(b'entity snapshot v15 verified workshop continuity | reduction FIFO v1',b'entity snapshot v2 packet bridge')
 old_dsp=new_dsp.replace(b'instance mix v36 physical source dispatch | native wave recovery v2',b'instance mix v3 cache-independent')
 ini=b'[ShiftPopBang]\nEnabled=1\nIntensity=2.5\n[QualyFlames]\nEnabled=1\n'
 dsp_ini=b'[DSP]\nProfile=Forte\n[Granular]\nProfile=Original\n[Timbre]\nMetallic=1\nBikeGainDb=0\nCleanMix=1\n[NativeInstance]\nEnabled=1\n[VehicleEQ]\nEnabled=1\nProfileGainDb=8\n[Turbo]\nEnabled=1\nGainDb=4\n'
 files={q.REL:stock,q.PLUGIN:old_plugin,q.INI:ini,q.DSP:old_dsp,q.DSP_INI:dsp_ini,q.PAIR:b'QUALY_XMA_PAIRS_V1\n',q.GRAIN:b'QUALY_GRANULAR_V1\n0000000000000001 a\n',q.ROAD:b'QUALY_ROAD_V1\n',q.POP:b'QUALY_POP_V1\n',q.TURBO:b'QUALY_TURBO_V1\n'}
 q.install(root,backup,{},files)
 assert q.install_release(root,backup,8,m,True)
 assert (root/q.INI).read_bytes()==ini
 assert b'GainDb=6' in (root/q.DSP_INI).read_bytes()
 assert (root/q.PLUGIN).read_bytes()==new_plugin and (root/q.DSP).read_bytes()==new_dsp
 assert q.read_gain((root/q.REL).read_bytes(),m)==0
 q.uninstall(root,backup)
print('PASS: v3 -> native base, new turbo default, unchanged pops/flames, neutral REL, uninstall.')

# Previous shipped build must update both ASIs without rebuilding any catalog.
with tempfile.TemporaryDirectory() as t:
 root=Path(t);setup(root);backup=root/'QualyREL-ECS-backup'
 (root/'sounds_common.dat166.rel').write_bytes(stock)
 old_plugin=new_plugin.replace(b'entity snapshot v15 verified workshop continuity | reduction FIFO v1',b'entity snapshot v6 linked workshop')
 old_dsp=new_dsp.replace(b'instance mix v36 physical source dispatch | native wave recovery v2',b'instance mix v8 strict workshop cabin routes')
 ini=b'[ShiftPopBang]\nMode=custom\nIntensity=2.5\n[QualyFlames]\nEnabled=1\n'
 dsp_ini=b'[DSP]\nProfile=Forte\n[Granular]\nProfile=Original\n[Timbre]\nMetallic=1\nBikeGainDb=0\nCleanMix=1\n[NativeInstance]\nEnabled=1\n[VehicleEQ]\nEnabled=1\nProfileGainDb=8\n[Turbo]\nEnabled=1\nGainDb=6\n'
 files={q.REL:stock,q.PLUGIN:old_plugin,q.INI:ini,q.DSP:old_dsp,q.DSP_INI:dsp_ini,q.PAIR:b'QUALY_XMA_PAIRS_V1\n',q.GRAIN:b'QUALY_GRANULAR_V1\n0000000000000001 a\n',q.POP:b'QUALY_POP_V1\n',q.TURBO:b'QUALY_TURBO_V1\n'}
 q.install(root,backup,{},files)
 q.refresh_catalog=q.create_pop_catalog=forbidden;q.build_plugins=both
 assert q.install_release(root,backup,8,m,True)
 assert (root/q.PLUGIN).read_bytes()==new_plugin and (root/q.DSP).read_bytes()==new_dsp
 assert (root/q.INI).read_bytes()==ini
 for k in (q.REL,q.PAIR,q.GRAIN,q.POP,q.TURBO):assert (root/k).read_bytes()==files[k]
 assert b'GainDb=6' in (root/q.DSP_INI).read_bytes()
 q.build_plugins=forbidden
 assert q.install_release(root,backup,3,m,True)
 q.uninstall(root,backup)
 assert not (root/q.PLUGIN).exists()
 print('PASS: v8 -> drive presence, both ASIs rebuilt, no rescans, settings and pop catalog preserved, profile switch and removal.')

with tempfile.TemporaryDirectory() as t:
 root=Path(t);setup(root);backup=root/'QualyREL-ECS-backup'
 (root/'sounds_common.dat166.rel').write_bytes(stock)
 old_plugin=new_plugin.replace(b'entity snapshot v15 verified workshop continuity | reduction FIFO v1',b'entity snapshot v7 drive telemetry')
 old_dsp=new_dsp.replace(b'instance mix v36 physical source dispatch | native wave recovery v2',b'instance mix v9 drive presence')
 ini=b'[ShiftPopBang]\nMode=custom\nIntensity=2.5\n[QualyFlames]\nEnabled=1\n'
 dsp_ini=b'[DSP]\nProfile=Forte\n[Granular]\nProfile=Original\n[Timbre]\nMetallic=1\nBikeGainDb=0\nCleanMix=1\n[NativeInstance]\nEnabled=1\n[VehicleEQ]\nEnabled=1\nProfileGainDb=8\n[Turbo]\nEnabled=1\nGainDb=6\n'
 files={q.REL:stock,q.PLUGIN:old_plugin,q.INI:ini,q.DSP:old_dsp,q.DSP_INI:dsp_ini,q.PAIR:b'QUALY_XMA_PAIRS_V1\n',q.GRAIN:b'QUALY_GRANULAR_V1\n0000000000000001 a\n',q.POP:b'QUALY_POP_V1\n',q.TURBO:b'QUALY_TURBO_V1\n'}
 q.install(root,backup,{},files)
 q.refresh_catalog=q.create_pop_catalog=forbidden;q.build_plugins=both
 assert q.install_release(root,backup,8,m,True)
 assert (root/q.PLUGIN).read_bytes()==new_plugin and (root/q.DSP).read_bytes()==new_dsp
 assert (root/q.INI).read_bytes()==ini
 for k in (q.REL,q.PAIR,q.GRAIN,q.POP,q.TURBO):assert (root/k).read_bytes()==files[k]
 assert b'GainDb=6' in (root/q.DSP_INI).read_bytes()
 q.build_plugins=forbidden
 assert q.install_release(root,backup,3,m,True)
 q.uninstall(root,backup)
 assert not (root/q.PLUGIN).exists()
 print('PASS: v9 -> load presence and reliable downshifts, both ASIs rebuilt, no rescans, settings and pop catalog preserved, profile switch and removal.')
# Preserve approved v12 gain, pops, flames, and turbo on the focused v15 update.
with tempfile.TemporaryDirectory() as t:
 root=Path(t);setup(root);backup=root/'QualyREL-ECS-backup'
 (root/'sounds_common.dat166.rel').write_bytes(stock)
 grain=b'QUALY_GRANULAR_V1\n0000000000000001 a\n'
 old_dsp=new_dsp.replace(b'instance mix v36 physical source dispatch | native wave recovery v2',b'instance mix v12 reflection envelope')
 ini=b'[ShiftPopBang]\nMode=custom\nIntensity=2.5\n'
 dsp_ini=b'[DSP]\nProfile=Forte\n[Granular]\nProfile=Original\n[Timbre]\nMetallic=1\nBikeGainDb=0\nCleanMix=1\n[NativeInstance]\nEnabled=1\n[VehicleEQ]\nEnabled=1\nProfileGainDb=8\n[Turbo]\nEnabled=1\nGainDb=2\n'
 q.install(root,backup,{}, {q.REL:stock,q.PLUGIN:new_plugin,q.INI:ini,q.DSP:old_dsp,q.DSP_INI:dsp_ini,q.PAIR:b'QUALY_XMA_PAIRS_V1\n',q.GRAIN:grain})
 q.refresh_catalog=q.create_pop_catalog=forbidden
 calls=[]
 def focused(metal=False,dsp_only=False):
  calls.append((metal,dsp_only))
  return (None if dsp_only else new_plugin,new_dsp if metal else None)
 q.build_plugins=focused
 assert q.instance_version(root/q.DSP)==12
 assert q.install_release(root,backup,8,m,True)
 assert q.instance_version(root/q.DSP)==36
 assert calls==[(True,True)] and (root/q.PLUGIN).read_bytes()==new_plugin
 assert b'GainDb=2' in (root/q.DSP_INI).read_bytes()
 assert (root/q.INI).read_bytes()==ini and (root/q.GRAIN).read_bytes()==grain
 q.uninstall(root,backup)
 print('PASS: v12 -> v36 exact migration, custom turbo value and approved pops settings preserved.')

# Preserve approved v13 gain, pops, flames, and turbo on the focused v15 update.
with tempfile.TemporaryDirectory() as t:
 root=Path(t);setup(root);backup=root/'QualyREL-ECS-backup'
 (root/'sounds_common.dat166.rel').write_bytes(stock)
 grain=b'QUALY_GRANULAR_V1\n0000000000000001 a\n'
 old_dsp=new_dsp.replace(b'instance mix v36 physical source dispatch | native wave recovery v2',b'instance mix v13 source lifetime cabin publication')
 ini=b'[ShiftPopBang]\nMode=custom\nIntensity=2.5\n'
 dsp_ini=b'[DSP]\nProfile=Forte\n[Granular]\nProfile=Original\n[Timbre]\nMetallic=1\nBikeGainDb=0\nCleanMix=1\n[NativeInstance]\nEnabled=1\n[VehicleEQ]\nEnabled=1\nProfileGainDb=8\n[Turbo]\nEnabled=1\nGainDb=2\n'
 q.install(root,backup,{}, {q.REL:stock,q.PLUGIN:new_plugin.replace(b'entity snapshot v15 verified workshop continuity | reduction FIFO v1',b'entity snapshot v9 prioritized scope pop receipt'),q.INI:ini,q.DSP:old_dsp,q.DSP_INI:dsp_ini,q.PAIR:b'QUALY_XMA_PAIRS_V1\n',q.GRAIN:grain})
 q.refresh_catalog=q.create_pop_catalog=forbidden
 calls=[]
 def focused(metal=False,dsp_only=False):
  calls.append((metal,dsp_only))
  return (None if dsp_only else new_plugin,new_dsp if metal else None)
 q.build_plugins=focused
 assert q.instance_version(root/q.DSP)==13
 assert q.install_release(root,backup,8,m,True)
 assert q.instance_version(root/q.DSP)==36
 assert calls==[(True,False)] and (root/q.PLUGIN).read_bytes()==new_plugin
 assert b'GainDb=2' in (root/q.DSP_INI).read_bytes()
 assert (root/q.INI).read_bytes()==ini and (root/q.GRAIN).read_bytes()==grain
 q.uninstall(root,backup)
 print('PASS: v13 -> v36 exact migration, custom turbo value and approved pops settings preserved.')

# Preserve previous v15 gain, pops, flames, and turbo on the focused v15 update.
with tempfile.TemporaryDirectory() as t:
 root=Path(t);setup(root);backup=root/'QualyREL-ECS-backup'
 (root/'sounds_common.dat166.rel').write_bytes(stock)
 grain=b'QUALY_GRANULAR_V1\n0000000000000001 a\n'
 old_dsp=new_dsp.replace(b'instance mix v36 physical source dispatch | native wave recovery v2',b'instance mix v15 dual route cabin headroom')
 ini=b'[ShiftPopBang]\nMode=custom\nIntensity=2.5\n'
 dsp_ini=b'[DSP]\nProfile=Forte\n[Granular]\nProfile=Original\n[Timbre]\nMetallic=1\nBikeGainDb=0\nCleanMix=1\n[NativeInstance]\nEnabled=1\n[VehicleEQ]\nEnabled=1\nProfileGainDb=8\n[Turbo]\nEnabled=1\nGainDb=2\n'
 q.install(root,backup,{}, {q.REL:stock,q.PLUGIN:new_plugin.replace(b'entity snapshot v15 verified workshop continuity | reduction FIFO v1',b'entity snapshot v10 neutral shift continuity'),q.INI:ini,q.DSP:old_dsp,q.DSP_INI:dsp_ini,q.PAIR:b'QUALY_XMA_PAIRS_V1\n',q.GRAIN:grain})
 q.refresh_catalog=q.create_pop_catalog=forbidden
 calls=[]
 def focused(metal=False,dsp_only=False):
  calls.append((metal,dsp_only))
  return (None if dsp_only else new_plugin,new_dsp if metal else None)
 q.build_plugins=focused
 assert q.instance_version(root/q.DSP)==15
 assert q.install_release(root,backup,8,m,True)
 assert q.instance_version(root/q.DSP)==36
 assert calls==[(True,False)] and (root/q.PLUGIN).read_bytes()==new_plugin
 assert b'GainDb=2' in (root/q.DSP_INI).read_bytes()
 assert (root/q.INI).read_bytes()==ini and (root/q.GRAIN).read_bytes()==grain
 q.uninstall(root,backup)
 print('PASS: v15 -> v36 exact migration, custom turbo value and approved pops settings preserved.')

# Preserve previous v16 gain, pops, flames, and turbo on the focused v15 update.
with tempfile.TemporaryDirectory() as t:
 root=Path(t);setup(root);backup=root/'QualyREL-ECS-backup'
 (root/'sounds_common.dat166.rel').write_bytes(stock)
 grain=b'QUALY_GRANULAR_V1\n0000000000000001 a\n'
 old_dsp=new_dsp.replace(b'instance mix v36 physical source dispatch | native wave recovery v2',b'instance mix v16 verified map publication')
 ini=b'[ShiftPopBang]\nMode=custom\nIntensity=2.5\n'
 dsp_ini=b'[DSP]\nProfile=Forte\n[Granular]\nProfile=Original\n[Timbre]\nMetallic=1\nBikeGainDb=0\nCleanMix=1\n[NativeInstance]\nEnabled=1\n[VehicleEQ]\nEnabled=1\nProfileGainDb=8\n[Turbo]\nEnabled=1\nGainDb=2\n'
 q.install(root,backup,{}, {q.REL:stock,q.PLUGIN:new_plugin,q.INI:ini,q.DSP:old_dsp,q.DSP_INI:dsp_ini,q.PAIR:b'QUALY_XMA_PAIRS_V1\n',q.GRAIN:grain})
 q.refresh_catalog=q.create_pop_catalog=forbidden
 calls=[]
 def focused(metal=False,dsp_only=False):
  calls.append((metal,dsp_only))
  return (None if dsp_only else new_plugin,new_dsp if metal else None)
 q.build_plugins=focused
 assert q.instance_version(root/q.DSP)==16
 assert q.install_release(root,backup,8,m,True)
 assert q.instance_version(root/q.DSP)==36
 assert calls==[(True,True)] and (root/q.PLUGIN).read_bytes()==new_plugin
 assert b'GainDb=2' in (root/q.DSP_INI).read_bytes()
 assert (root/q.INI).read_bytes()==ini and (root/q.GRAIN).read_bytes()==grain
 q.uninstall(root,backup)
 print('PASS: v16 -> v36 exact migration, custom turbo value and approved pops settings preserved.')

with tempfile.TemporaryDirectory() as t:
 root=Path(t);setup(root);backup=root/'QualyREL-ECS-backup'
 (root/'sounds_common.dat166.rel').write_bytes(stock)
 grain=b'QUALY_GRANULAR_V1\n0000000000000001 a\n'
 old_dsp=new_dsp.replace(b'instance mix v36 physical source dispatch | native wave recovery v2',b'instance mix v17 full native voice identity')
 ini=b'[ShiftPopBang]\nMode=custom\nIntensity=2.5\n'
 dsp_ini=b'[DSP]\nProfile=Forte\n[Granular]\nProfile=Original\n[Timbre]\nMetallic=1\nBikeGainDb=0\nCleanMix=1\n[NativeInstance]\nEnabled=1\n[VehicleEQ]\nEnabled=1\nProfileGainDb=8\n[Turbo]\nEnabled=1\nGainDb=2\n'
 q.install(root,backup,{}, {q.REL:stock,q.PLUGIN:new_plugin.replace(b'entity snapshot v15 verified workshop continuity | reduction FIFO v1',b'entity snapshot v11 independent workshop observation'),q.INI:ini,q.DSP:old_dsp,q.DSP_INI:dsp_ini,q.PAIR:b'QUALY_XMA_PAIRS_V1\n',q.GRAIN:grain})
 q.refresh_catalog=q.create_pop_catalog=forbidden
 calls=[]
 def focused(metal=False,dsp_only=False):
  calls.append((metal,dsp_only))
  return (None if dsp_only else new_plugin,new_dsp if metal else None)
 q.build_plugins=focused
 assert q.instance_version(root/q.DSP)==17
 assert q.install_release(root,backup,8,m,True)
 assert q.instance_version(root/q.DSP)==36
 assert calls==[(True,False)] and (root/q.PLUGIN).read_bytes()==new_plugin
 assert b'GainDb=2' in (root/q.DSP_INI).read_bytes()
 assert (root/q.INI).read_bytes()==ini and (root/q.GRAIN).read_bytes()==grain
 q.uninstall(root,backup)
 print('PASS: v17 -> v36 exact migration, custom turbo value and approved pops settings preserved.')

with tempfile.TemporaryDirectory() as t:
 root=Path(t);setup(root);backup=root/'QualyREL-ECS-backup'
 (root/'sounds_common.dat166.rel').write_bytes(stock)
 grain=b'QUALY_GRANULAR_V1\n0000000000000001 a\n'
 old_dsp=new_dsp.replace(b'instance mix v36 physical source dispatch | native wave recovery v2',b'instance mix v18 overrun and rev match')
 ini=b'[ShiftPopBang]\nMode=custom\nIntensity=2.5\n'
 dsp_ini=b'[DSP]\nProfile=Forte\n[Granular]\nProfile=Original\n[Timbre]\nMetallic=1\nBikeGainDb=0\nCleanMix=1\n[NativeInstance]\nEnabled=1\n[VehicleEQ]\nEnabled=1\nProfileGainDb=8\n[Turbo]\nEnabled=1\nGainDb=2\n'
 q.install(root,backup,{}, {q.REL:stock,q.PLUGIN:new_plugin.replace(b'entity snapshot v15 verified workshop continuity | reduction FIFO v1',b'entity snapshot v12 downshift telemetry'),q.INI:ini,q.DSP:old_dsp,q.DSP_INI:dsp_ini,q.PAIR:b'QUALY_XMA_PAIRS_V1\n',q.GRAIN:grain})
 q.refresh_catalog=q.create_pop_catalog=forbidden
 calls=[]
 def focused(metal=False,dsp_only=False):
  calls.append((metal,dsp_only))
  return (None if dsp_only else new_plugin,new_dsp if metal else None)
 q.build_plugins=focused
 assert q.instance_version(root/q.DSP)==18
 assert q.install_release(root,backup,8,m,True)
 assert q.instance_version(root/q.DSP)==36
 assert calls==[(True,False)] and (root/q.PLUGIN).read_bytes()==new_plugin
 assert b'GainDb=2' in (root/q.DSP_INI).read_bytes()
 assert (root/q.INI).read_bytes()==ini and (root/q.GRAIN).read_bytes()==grain
 q.uninstall(root,backup)
 print('PASS: v18 -> v36 exact migration, custom turbo value and approved pops settings preserved.')

with tempfile.TemporaryDirectory() as t:
 root=Path(t);setup(root);backup=root/'QualyREL-ECS-backup'
 (root/'sounds_common.dat166.rel').write_bytes(stock)
 grain=b'QUALY_GRANULAR_V1\n0000000000000001 a\n'
 old_dsp=new_dsp.replace(b'instance mix v36 physical source dispatch | native wave recovery v2',b'instance mix v19 component read')
 ini=b'[ShiftPopBang]\nMode=custom\nIntensity=2.5\n'
 dsp_ini=b'[DSP]\nProfile=Forte\n[Granular]\nProfile=Original\n[Timbre]\nMetallic=1\nBikeGainDb=0\nCleanMix=1\n[NativeInstance]\nEnabled=1\n[VehicleEQ]\nEnabled=1\nProfileGainDb=8\n[Turbo]\nEnabled=1\nGainDb=2\n'
 q.install(root,backup,{}, {q.REL:stock,q.PLUGIN:new_plugin,q.INI:ini,q.DSP:old_dsp,q.DSP_INI:dsp_ini,q.PAIR:b'QUALY_XMA_PAIRS_V1\n',q.GRAIN:grain})
 q.refresh_catalog=q.create_pop_catalog=forbidden
 calls=[]
 def focused(metal=False,dsp_only=False):
  calls.append((metal,dsp_only))
  return (None if dsp_only else new_plugin,new_dsp if metal else None)
 q.build_plugins=focused
 assert q.instance_version(root/q.DSP)==19
 assert q.install_release(root,backup,8,m,True)
 assert q.instance_version(root/q.DSP)==36
 assert calls==[(True,True)] and (root/q.PLUGIN).read_bytes()==new_plugin
 assert b'GainDb=2' in (root/q.DSP_INI).read_bytes()
 assert (root/q.INI).read_bytes()==ini and (root/q.GRAIN).read_bytes()==grain
 q.uninstall(root,backup)
 print('PASS: v19 -> v36 exact migration, custom turbo value and approved pops settings preserved.')

with tempfile.TemporaryDirectory() as t:
 root=Path(t);setup(root);backup=root/'QualyREL-ECS-backup'
 (root/'sounds_common.dat166.rel').write_bytes(stock)
 grain=b'QUALY_GRANULAR_V1\n0000000000000001 a\n'
 old_dsp=new_dsp.replace(b'instance mix v36 physical source dispatch | native wave recovery v2',b'instance mix v20 independent graph read')
 old_plugin=new_plugin.replace(b'entity snapshot v15 verified workshop continuity | reduction FIFO v1',b'entity snapshot v13 rev match latch')
 ini=b'[ShiftPopBang]\nMode=custom\nIntensity=2.5\n'
 dsp_ini=b'[DSP]\nProfile=Forte\n[Granular]\nProfile=Original\n[Timbre]\nMetallic=1\nBikeGainDb=0\nCleanMix=1\n[NativeInstance]\nEnabled=1\n[VehicleEQ]\nEnabled=1\nProfileGainDb=8\n[Turbo]\nEnabled=1\nGainDb=2\n'
 q.install(root,backup,{}, {q.REL:stock,q.PLUGIN:old_plugin,q.INI:ini,q.DSP:old_dsp,q.DSP_INI:dsp_ini,q.PAIR:b'QUALY_XMA_PAIRS_V1\n',q.GRAIN:grain})
 calls.clear()
 assert q.install_release(root,backup,8,m,True)
 assert q.instance_version(root/q.DSP)==36 and calls==[(True,False)]
 assert (root/q.PLUGIN).read_bytes()==new_plugin and (root/q.INI).read_bytes()==ini
 assert b'GainDb=2' in (root/q.DSP_INI).read_bytes()
 assert q.uninstall(root,backup)==[]
 print('PASS: v20/v13 -> v36/v15 paired upgrade, custom INI retained, clean uninstall.')

with tempfile.TemporaryDirectory() as t:
 root=Path(t);setup(root);backup=root/'QualyREL-ECS-backup'
 (root/'sounds_common.dat166.rel').write_bytes(stock)
 grain=b'QUALY_GRANULAR_V1\n0000000000000001 a\n'
 old_dsp=new_dsp.replace(b'instance mix v36 physical source dispatch | native wave recovery v2',b'instance mix v21 seat continuity')
 ini=b'[ShiftPopBang]\nMode=custom\nIntensity=2.5\n'
 dsp_ini=b'[DSP]\nProfile=Forte\n[Granular]\nProfile=Original\n[Timbre]\nMetallic=1\nBikeGainDb=0\nCleanMix=1\n[NativeInstance]\nEnabled=1\n[VehicleEQ]\nEnabled=1\nProfileGainDb=8\n[Turbo]\nEnabled=1\nGainDb=2\n'
 q.install(root,backup,{}, {q.REL:stock,q.PLUGIN:new_plugin,q.INI:ini,q.DSP:old_dsp,q.DSP_INI:dsp_ini,q.PAIR:b'QUALY_XMA_PAIRS_V1\n',q.GRAIN:grain})
 calls.clear()
 assert q.install_release(root,backup,8,m,True)
 assert q.instance_version(root/q.DSP)==36 and calls==[(True,True)]
 assert (root/q.PLUGIN).read_bytes()==new_plugin and (root/q.INI).read_bytes()==ini
 assert b'GainDb=2' in (root/q.DSP_INI).read_bytes()
 assert q.uninstall(root,backup)==[]
 print('PASS: v21 -> v36 DSP-only upgrade, custom INI retained, clean uninstall.')

with tempfile.TemporaryDirectory() as t:
 root=Path(t);setup(root);backup=root/'QualyREL-ECS-backup'
 (root/'sounds_common.dat166.rel').write_bytes(stock)
 grain=b'QUALY_GRANULAR_V1\n0000000000000001 a\n'
 old_dsp=new_dsp.replace(b'instance mix v36 physical source dispatch | native wave recovery v2',b'instance mix v22 live voice rebind')
 ini=b'[ShiftPopBang]\nMode=custom\nIntensity=2.5\n'
 dsp_ini=b'[DSP]\nProfile=Forte\n[Granular]\nProfile=Original\n[Timbre]\nMetallic=1\nBikeGainDb=0\nCleanMix=1\n[NativeInstance]\nEnabled=1\n[VehicleEQ]\nEnabled=1\nProfileGainDb=8\n[Turbo]\nEnabled=1\nGainDb=2\n'
 q.install(root,backup,{}, {q.REL:stock,q.PLUGIN:new_plugin,q.INI:ini,q.DSP:old_dsp,q.DSP_INI:dsp_ini,q.PAIR:b'QUALY_XMA_PAIRS_V1\n',q.GRAIN:grain})
 calls.clear()
 assert q.install_release(root,backup,8,m,True)
 assert q.instance_version(root/q.DSP)==36 and calls==[(True,True)]
 assert (root/q.PLUGIN).read_bytes()==new_plugin and (root/q.INI).read_bytes()==ini
 assert b'GainDb=2' in (root/q.DSP_INI).read_bytes()
 assert q.uninstall(root,backup)==[]
 print('PASS: v22 -> v36 DSP-only upgrade, custom INI retained, clean uninstall.')

with tempfile.TemporaryDirectory() as t:
 root=Path(t);setup(root);backup=root/'QualyREL-ECS-backup'
 (root/'sounds_common.dat166.rel').write_bytes(stock)
 grain=b'QUALY_GRANULAR_V1\n0000000000000001 a\n'
 old_dsp=new_dsp.replace(b'instance mix v36 physical source dispatch | native wave recovery v2',b'instance mix v23 per-voice mixer readback')
 ini=b'[ShiftPopBang]\nMode=custom\nIntensity=2.5\n'
 dsp_ini=b'[DSP]\nProfile=Forte\n[Granular]\nProfile=Original\n[Timbre]\nMetallic=1\nBikeGainDb=0\nCleanMix=1\n[NativeInstance]\nEnabled=1\n[VehicleEQ]\nEnabled=1\nProfileGainDb=8\n[Turbo]\nEnabled=1\nGainDb=2\n'
 q.install(root,backup,{}, {q.REL:stock,q.PLUGIN:new_plugin,q.INI:ini,q.DSP:old_dsp,q.DSP_INI:dsp_ini,q.PAIR:b'QUALY_XMA_PAIRS_V1\n',q.GRAIN:grain})
 calls.clear()
 assert q.install_release(root,backup,8,m,True)
 assert q.instance_version(root/q.DSP)==36 and calls==[(True,True)]
 assert (root/q.PLUGIN).read_bytes()==new_plugin and (root/q.INI).read_bytes()==ini
 assert b'GainDb=2' in (root/q.DSP_INI).read_bytes()
 assert q.uninstall(root,backup)==[]
 print('PASS: v23 -> v36 DSP-only upgrade, custom INI retained, clean uninstall.')

with tempfile.TemporaryDirectory() as t:
 root=Path(t);setup(root);backup=root/'QualyREL-ECS-backup'
 (root/'sounds_common.dat166.rel').write_bytes(stock)
 grain=b'QUALY_GRANULAR_V1\n0000000000000001 a\n'
 old_dsp=new_dsp.replace(b'instance mix v36 physical source dispatch | native wave recovery v2',b'instance mix v24 final exhaust matrix')
 ini=b'[ShiftPopBang]\nMode=custom\nIntensity=2.5\n'
 dsp_ini=b'[DSP]\nProfile=Forte\n[Granular]\nProfile=Original\n[Timbre]\nMetallic=1\nBikeGainDb=0\nCleanMix=1\n[NativeInstance]\nEnabled=1\n[VehicleEQ]\nEnabled=1\nProfileGainDb=8\n[Turbo]\nEnabled=1\nGainDb=2\n'
 q.install(root,backup,{}, {q.REL:stock,q.PLUGIN:new_plugin,q.INI:ini,q.DSP:old_dsp,q.DSP_INI:dsp_ini,q.PAIR:b'QUALY_XMA_PAIRS_V1\n',q.GRAIN:grain})
 calls.clear()
 assert q.install_release(root,backup,8,m,True)
 assert q.instance_version(root/q.DSP)==36 and calls==[(True,True)]
 assert (root/q.PLUGIN).read_bytes()==new_plugin and (root/q.INI).read_bytes()==ini
 assert b'GainDb=2' in (root/q.DSP_INI).read_bytes()
 assert q.uninstall(root,backup)==[]
 print('PASS: v24 -> v36 DSP-only upgrade, custom INI retained, clean uninstall.')

with tempfile.TemporaryDirectory() as t:
 root=Path(t);setup(root);backup=root/'QualyREL-ECS-backup'
 (root/'sounds_common.dat166.rel').write_bytes(stock)
 grain=b'QUALY_GRANULAR_V1\n0000000000000001 a\n'
 old_dsp=new_dsp.replace(b'instance mix v36 physical source dispatch | native wave recovery v2',b'instance mix v25 native granular dispatch')
 ini=b'[ShiftPopBang]\nMode=custom\nIntensity=2.5\n'
 dsp_ini=b'[DSP]\nProfile=Forte\n[Granular]\nProfile=Original\n[Timbre]\nMetallic=1\nBikeGainDb=0\nCleanMix=1\n[NativeInstance]\nEnabled=1\n[VehicleEQ]\nEnabled=1\nProfileGainDb=8\n[Turbo]\nEnabled=1\nGainDb=2\n'
 q.install(root,backup,{}, {q.REL:stock,q.PLUGIN:new_plugin,q.INI:ini,q.DSP:old_dsp,q.DSP_INI:dsp_ini,q.PAIR:b'QUALY_XMA_PAIRS_V1\n',q.GRAIN:grain})
 calls.clear()
 assert q.install_release(root,backup,8,m,True)
 assert q.instance_version(root/q.DSP)==36 and calls==[(True,True)]
 assert (root/q.PLUGIN).read_bytes()==new_plugin and (root/q.INI).read_bytes()==ini
 assert b'GainDb=2' in (root/q.DSP_INI).read_bytes()
 assert q.uninstall(root,backup)==[]
 print('PASS: v25 -> v36 DSP-only upgrade, custom INI retained, clean uninstall.')

with tempfile.TemporaryDirectory() as t:
 root=Path(t);setup(root);backup=root/'QualyREL-ECS-backup'
 (root/'sounds_common.dat166.rel').write_bytes(stock)
 grain=b'QUALY_GRANULAR_V1\n0000000000000001 a\n'
 old_dsp=new_dsp.replace(b'instance mix v36 physical source dispatch | native wave recovery v2',b'instance mix v26 per-vehicle direct setter')
 ini=b'[ShiftPopBang]\nMode=custom\nIntensity=2.5\n'
 dsp_ini=b'[DSP]\nProfile=Forte\n[Granular]\nProfile=Original\n[Timbre]\nMetallic=1\nBikeGainDb=0\nCleanMix=1\n[NativeInstance]\nEnabled=1\n[VehicleEQ]\nEnabled=1\nProfileGainDb=8\n[Turbo]\nEnabled=1\nGainDb=2\n'
 q.install(root,backup,{}, {q.REL:stock,q.PLUGIN:new_plugin,q.INI:ini,q.DSP:old_dsp,q.DSP_INI:dsp_ini,q.PAIR:b'QUALY_XMA_PAIRS_V1\n',q.GRAIN:grain})
 calls.clear()
 assert q.install_release(root,backup,8,m,True)
 assert q.instance_version(root/q.DSP)==36 and calls==[(True,True)]
 assert (root/q.PLUGIN).read_bytes()==new_plugin and (root/q.INI).read_bytes()==ini
 assert b'GainDb=2' in (root/q.DSP_INI).read_bytes()
 assert q.uninstall(root,backup)==[]
 print('PASS: v26 -> v36 DSP-only upgrade, custom INI retained, clean uninstall.')

with tempfile.TemporaryDirectory() as t:
 root=Path(t);setup(root);backup=root/'QualyREL-ECS-backup'
 (root/'sounds_common.dat166.rel').write_bytes(stock)
 grain=b'QUALY_GRANULAR_V1\n0000000000000001 a\n'
 old_dsp=new_dsp.replace(b'instance mix v36 physical source dispatch | native wave recovery v2',b'instance mix v27 independent exhaust emitters')
 ini=b'[ShiftPopBang]\nMode=custom\nIntensity=2.5\n'
 dsp_ini=b'[DSP]\nProfile=Forte\n[Granular]\nProfile=Original\n[Timbre]\nMetallic=1\nBikeGainDb=0\nCleanMix=1\n[NativeInstance]\nEnabled=1\n[VehicleEQ]\nEnabled=1\nProfileGainDb=8\n[Turbo]\nEnabled=1\nGainDb=2\n'
 q.install(root,backup,{}, {q.REL:stock,q.PLUGIN:new_plugin,q.INI:ini,q.DSP:old_dsp,q.DSP_INI:dsp_ini,q.PAIR:b'QUALY_XMA_PAIRS_V1\n',q.GRAIN:grain})
 calls.clear()
 assert q.install_release(root,backup,8,m,True)
 assert q.instance_version(root/q.DSP)==36 and calls==[(True,True)]
 assert (root/q.PLUGIN).read_bytes()==new_plugin and (root/q.INI).read_bytes()==ini
 assert b'GainDb=2' in (root/q.DSP_INI).read_bytes()
 assert q.uninstall(root,backup)==[]
 print('PASS: v27 -> v36 DSP-only upgrade, custom INI retained, clean uninstall.')

with tempfile.TemporaryDirectory() as t:
 root=Path(t);setup(root);backup=root/'QualyREL-ECS-backup'
 (root/'sounds_common.dat166.rel').write_bytes(stock)
 grain=b'QUALY_GRANULAR_V1\n0000000000000001 a\n'
 old_dsp=new_dsp.replace(b'instance mix v36 physical source dispatch | native wave recovery v2',b'instance mix v28 primary per-emitter volume')
 ini=b'[ShiftPopBang]\nMode=custom\nIntensity=2.5\n'
 dsp_ini=b'[DSP]\nProfile=Forte\n[Granular]\nProfile=Original\n[Timbre]\nMetallic=1\nBikeGainDb=0\nCleanMix=1\n[NativeInstance]\nEnabled=1\n[VehicleEQ]\nEnabled=1\nProfileGainDb=8\n[Turbo]\nEnabled=1\nGainDb=2\n'
 q.install(root,backup,{}, {q.REL:stock,q.PLUGIN:new_plugin,q.INI:ini,q.DSP:old_dsp,q.DSP_INI:dsp_ini,q.PAIR:b'QUALY_XMA_PAIRS_V1\n',q.GRAIN:grain})
 calls.clear()
 assert q.install_release(root,backup,8,m,True)
 assert q.instance_version(root/q.DSP)==36 and calls==[(True,True)]
 assert (root/q.PLUGIN).read_bytes()==new_plugin and (root/q.INI).read_bytes()==ini
 assert b'GainDb=2' in (root/q.DSP_INI).read_bytes()
 assert q.uninstall(root,backup)==[]
 print('PASS: v28 -> v36 DSP-only upgrade, custom INI retained, clean uninstall.')

with tempfile.TemporaryDirectory() as t:
 root=Path(t);setup(root);backup=root/'QualyREL-ECS-backup'
 (root/'sounds_common.dat166.rel').write_bytes(stock)
 grain=b'QUALY_GRANULAR_V1\n0000000000000001 a\n'
 old_dsp=new_dsp.replace(b'instance mix v36 physical source dispatch | native wave recovery v2',b'instance mix v29 post-normalization voice headroom')
 ini=b'[ShiftPopBang]\nMode=custom\nIntensity=2.5\n'
 dsp_ini=b'[DSP]\nProfile=Forte\n[Granular]\nProfile=Original\n[Timbre]\nMetallic=1\nBikeGainDb=0\nCleanMix=1\n[NativeInstance]\nEnabled=1\n[VehicleEQ]\nEnabled=1\nProfileGainDb=8\n[Turbo]\nEnabled=1\nGainDb=2\n'
 q.install(root,backup,{}, {q.REL:stock,q.PLUGIN:new_plugin,q.INI:ini,q.DSP:old_dsp,q.DSP_INI:dsp_ini,q.PAIR:b'QUALY_XMA_PAIRS_V1\n',q.GRAIN:grain})
 calls.clear()
 assert q.install_release(root,backup,8,m,True)
 assert q.instance_version(root/q.DSP)==36 and calls==[(True,True)]
 assert (root/q.PLUGIN).read_bytes()==new_plugin and (root/q.INI).read_bytes()==ini
 assert b'GainDb=2' in (root/q.DSP_INI).read_bytes()
 assert q.uninstall(root,backup)==[]
 print('PASS: v29 -> v36 DSP-only upgrade, custom INI retained, clean uninstall.')

with tempfile.TemporaryDirectory() as t:
 root=Path(t);setup(root);backup=root/'QualyREL-ECS-backup'
 (root/'sounds_common.dat166.rel').write_bytes(stock)
 grain=b'QUALY_GRANULAR_V1\n0000000000000001 a\n'
 old_dsp=new_dsp.replace(b'instance mix v36 physical source dispatch | native wave recovery v2',b'instance mix v30 independent combined exhaust')
 ini=b'[ShiftPopBang]\nMode=custom\nIntensity=2.5\n'
 dsp_ini=b'[DSP]\nProfile=Forte\n[Granular]\nProfile=Original\n[Timbre]\nMetallic=1\nBikeGainDb=0\nCleanMix=1\n[NativeInstance]\nEnabled=1\n[VehicleEQ]\nEnabled=1\nProfileGainDb=8\n[Turbo]\nEnabled=1\nGainDb=2\n'
 q.install(root,backup,{}, {q.REL:stock,q.PLUGIN:new_plugin,q.INI:ini,q.DSP:old_dsp,q.DSP_INI:dsp_ini,q.PAIR:b'QUALY_XMA_PAIRS_V1\n',q.GRAIN:grain})
 calls.clear()
 assert q.install_release(root,backup,8,m,True)
 assert q.instance_version(root/q.DSP)==36 and calls==[(True,True)]
 assert (root/q.PLUGIN).read_bytes()==new_plugin and (root/q.INI).read_bytes()==ini
 assert b'GainDb=2' in (root/q.DSP_INI).read_bytes()
 assert q.uninstall(root,backup)==[]
 print('PASS: v30 -> v36 DSP-only upgrade, custom INI retained, clean uninstall.')

with tempfile.TemporaryDirectory() as t:
 root=Path(t);setup(root);backup=root/'QualyREL-ECS-backup'
 (root/'sounds_common.dat166.rel').write_bytes(stock)
 grain=b'QUALY_GRANULAR_V1\n0000000000000001 a\n'
 old_dsp=new_dsp.replace(b'instance mix v36 physical source dispatch | native wave recovery v2',b'instance mix v31 per-decoder PCM output')
 ini=b'[ShiftPopBang]\nMode=custom\nIntensity=2.5\n'
 dsp_ini=b'[DSP]\nProfile=Forte\n[Granular]\nProfile=Original\n[Timbre]\nMetallic=1\nBikeGainDb=0\nCleanMix=1\n[NativeInstance]\nEnabled=1\n[VehicleEQ]\nEnabled=1\nProfileGainDb=8\n[Turbo]\nEnabled=1\nGainDb=2\n'
 q.install(root,backup,{}, {q.REL:stock,q.PLUGIN:new_plugin,q.INI:ini,q.DSP:old_dsp,q.DSP_INI:dsp_ini,q.PAIR:b'QUALY_XMA_PAIRS_V1\n',q.GRAIN:grain})
 calls.clear()
 assert q.install_release(root,backup,8,m,True)
 assert q.instance_version(root/q.DSP)==36 and calls==[(True,True)]
 assert (root/q.PLUGIN).read_bytes()==new_plugin and (root/q.INI).read_bytes()==ini
 assert b'GainDb=2' in (root/q.DSP_INI).read_bytes()
 assert q.uninstall(root,backup)==[]
 print('PASS: v31 -> v36 DSP-only upgrade, custom INI retained, clean uninstall.')

# Both components must update from current RC29/RC30; preserve edited INIs.
with tempfile.TemporaryDirectory() as t:
 root=Path(t);setup(root);backup=root/'QualyREL-ECS-backup'
 (root/'sounds_common.dat166.rel').write_bytes(stock)
 old_plugin=new_plugin.replace(b' | reduction FIFO v1',b'')
 old_dsp=new_dsp.replace(b'instance mix v36 physical source dispatch | native wave recovery v2',b'instance mix v30 independent combined exhaust')
 ini=b'[ShiftPopBang]\nMode=custom\nIntensity=2.5\n'
 dsp_ini=b'[DSP]\nProfile=Forte\n[Granular]\nProfile=Original\n[Timbre]\nMetallic=1\nBikeGainDb=0\nCleanMix=1\n[NativeInstance]\nEnabled=1\n[VehicleEQ]\nEnabled=1\nProfileGainDb=8\n[Turbo]\nEnabled=1\nGainDb=2\n'
 q.install(root,backup,{}, {q.REL:stock,q.PLUGIN:old_plugin,q.INI:ini,q.DSP:old_dsp,q.DSP_INI:dsp_ini,q.PAIR:b'QUALY_XMA_PAIRS_V1\n',q.GRAIN:b'QUALY_GRANULAR_V1\n0000000000000001 a\n'})
 calls.clear()
 assert q.install_release(root,backup,8,m,True)
 assert calls==[(True,False)] and (root/q.PLUGIN).read_bytes()==new_plugin
 assert (root/q.DSP).read_bytes()==new_dsp and (root/q.INI).read_bytes()==ini
 assert q.uninstall(root,backup)==[]
 print('PASS: actual RC30 upgrade rebuilds both ASIs, preserving INIs.')

with tempfile.TemporaryDirectory() as t:
 root=Path(t);setup(root);backup=root/'QualyREL-ECS-backup'
 (root/'sounds_common.dat166.rel').write_bytes(stock)
 old_dsp=new_dsp.replace(b'instance mix v36 physical source dispatch | native wave recovery v2',b'instance mix v32 physical-channel PCM routing')
 ini=b'[ShiftPopBang]\nMode=custom\nIntensity=2.5\n'
 dsp_ini=b'[DSP]\nProfile=Forte\n[Granular]\nProfile=Original\n[Timbre]\nMetallic=1\nBikeGainDb=0\nCleanMix=1\n[NativeInstance]\nEnabled=1\n[VehicleEQ]\nEnabled=1\nProfileGainDb=8\n[Turbo]\nEnabled=1\nGainDb=2\n'
 q.install(root,backup,{}, {q.REL:stock,q.PLUGIN:new_plugin,q.INI:ini,q.DSP:old_dsp,q.DSP_INI:dsp_ini,q.PAIR:b'QUALY_XMA_PAIRS_V1\n',q.GRAIN:b'QUALY_GRANULAR_V1\n0000000000000001 a\n'})
 calls.clear()
 assert q.install_release(root,backup,8,m,True)
 assert calls==[(True,True)] and (root/q.PLUGIN).read_bytes()==new_plugin
 assert (root/q.DSP).read_bytes()==new_dsp and (root/q.INI).read_bytes()==ini
 assert q.uninstall(root,backup)==[]
 print('PASS: RC32 -> RC36 DSP-only upgrade; reduction FIFO remains installed.')

with tempfile.TemporaryDirectory() as t:
 root=Path(t);setup(root);backup=root/'QualyREL-ECS-backup'
 (root/'sounds_common.dat166.rel').write_bytes(stock)
 old_dsp=new_dsp.replace(b'instance mix v36 physical source dispatch | native wave recovery v2',b'instance mix v33 native-command PCM ownership')
 ini=b'[ShiftPopBang]\nMode=custom\nIntensity=2.5\n'
 dsp_ini=b'[DSP]\nProfile=Forte\n[Granular]\nProfile=Original\n[Timbre]\nMetallic=1\nBikeGainDb=0\nCleanMix=1\n[NativeInstance]\nEnabled=1\n[VehicleEQ]\nEnabled=1\nProfileGainDb=8\n[Turbo]\nEnabled=1\nGainDb=2\n'
 q.install(root,backup,{}, {q.REL:stock,q.PLUGIN:new_plugin,q.INI:ini,q.DSP:old_dsp,q.DSP_INI:dsp_ini,q.PAIR:b'QUALY_XMA_PAIRS_V1\n',q.GRAIN:b'QUALY_GRANULAR_V1\n0000000000000001 a\n'})
 calls.clear()
 assert q.install_release(root,backup,8,m,True)
 assert calls==[(True,True)] and (root/q.PLUGIN).read_bytes()==new_plugin
 assert (root/q.DSP).read_bytes()==new_dsp and (root/q.INI).read_bytes()==ini
 assert q.uninstall(root,backup)==[]
 print('PASS: RC33 -> RC36 DSP-only upgrade; reduction FIFO remains installed.')

with tempfile.TemporaryDirectory() as t:
 root=Path(t);setup(root);backup=root/'QualyREL-ECS-backup'
 (root/'sounds_common.dat166.rel').write_bytes(stock)
 old_plugin=new_plugin.replace(b'entity snapshot v15 verified workshop continuity',b'entity snapshot v14 shared seat evidence')
 ini=b'[ShiftPopBang]\nMode=custom\nIntensity=2.5\n'
 dsp_ini=b'[DSP]\nProfile=Forte\n[Granular]\nProfile=Original\n[Timbre]\nMetallic=1\nBikeGainDb=0\nCleanMix=1\n[NativeInstance]\nEnabled=1\n[VehicleEQ]\nEnabled=1\nProfileGainDb=8\n[Turbo]\nEnabled=1\nGainDb=2\n'
 q.install(root,backup,{}, {q.REL:stock,q.PLUGIN:old_plugin,q.INI:ini,q.DSP:new_dsp,q.DSP_INI:dsp_ini,q.PAIR:b'QUALY_XMA_PAIRS_V1\n',q.GRAIN:b'QUALY_GRANULAR_V1\n0000000000000001 a\n'})
 calls.clear()
 assert q.install_release(root,backup,8,m,True)
 assert calls==[(False,False)] and (root/q.PLUGIN).read_bytes()==new_plugin
 assert (root/q.DSP).read_bytes()==new_dsp and (root/q.INI).read_bytes()==ini
 assert (root/q.DSP_INI).read_bytes()==dsp_ini
 assert q.uninstall(root,backup)==[]
 print('PASS: existing v36 DSP retained when only workshop plugin needs replacement.')

with tempfile.TemporaryDirectory() as t:
 root=Path(t);setup(root);backup=root/'QualyREL-ECS-backup'
 (root/'sounds_common.dat166.rel').write_bytes(stock)
 old_dsp=new_dsp.replace(b'instance mix v36 physical source dispatch | native wave recovery v2',b'instance mix v34 post-synthesis wave output')
 ini=b'[ShiftPopBang]\nMode=custom\nIntensity=2.5\n'
 dsp_ini=b'[DSP]\nProfile=Forte\n[Granular]\nProfile=Original\n[Timbre]\nMetallic=1\nBikeGainDb=0\nCleanMix=1\n[NativeInstance]\nEnabled=1\n[VehicleEQ]\nEnabled=1\nProfileGainDb=8\n[Turbo]\nEnabled=1\nGainDb=2\n'
 q.install(root,backup,{}, {q.REL:stock,q.PLUGIN:new_plugin,q.INI:ini,q.DSP:old_dsp,q.DSP_INI:dsp_ini,q.PAIR:b'QUALY_XMA_PAIRS_V1\n',q.GRAIN:b'QUALY_GRANULAR_V1\n0000000000000001 a\n'})
 calls.clear()
 assert q.install_release(root,backup,8,m,True)
 assert calls==[(True,True)] and (root/q.PLUGIN).read_bytes()==new_plugin
 assert (root/q.DSP).read_bytes()==new_dsp and (root/q.INI).read_bytes()==ini
 assert (root/q.DSP_INI).read_bytes()==dsp_ini
 assert q.uninstall(root,backup)==[]
 print('PASS: RC35 -> RC36 DSP-only; pops/flames plugin and both INIs untouched.')

with tempfile.TemporaryDirectory() as t:
 root=Path(t);setup(root);backup=root/'QualyREL-ECS-backup'
 (root/'sounds_common.dat166.rel').write_bytes(stock)
 old_dsp=new_dsp.replace(b' | native wave recovery v2',b'')
 ini=b'[ShiftPopBang]\nMode=custom\nIntensity=2.5\n'
 dsp_ini=b'[DSP]\nProfile=Forte\n[Granular]\nProfile=Original\n[Timbre]\nMetallic=1\nBikeGainDb=0\nCleanMix=1\n[NativeInstance]\nEnabled=1\n[VehicleEQ]\nEnabled=1\nProfileGainDb=8\n[Turbo]\nEnabled=1\nGainDb=2\n'
 q.install(root,backup,{}, {q.REL:stock,q.PLUGIN:new_plugin,q.INI:ini,q.DSP:old_dsp,q.DSP_INI:dsp_ini,q.PAIR:b'QUALY_XMA_PAIRS_V1\n',q.GRAIN:b'QUALY_GRANULAR_V1\n0000000000000001 a\n'})
 calls.clear()
 assert q.install_release(root,backup,8,m,True)
 assert calls==[(True,True)] and (root/q.PLUGIN).read_bytes()==new_plugin
 assert (root/q.DSP).read_bytes()==new_dsp and (root/q.INI).read_bytes()==ini
 assert (root/q.DSP_INI).read_bytes()==dsp_ini
 assert q.uninstall(root,backup)==[]
 print('PASS: RC36 FIX/DIAG -> recovery DSP only; existing pops/flames binary and INIs preserved.')

with tempfile.TemporaryDirectory() as t:
 root=Path(t);setup(root);backup=root/'QualyREL-ECS-backup'
 (root/'sounds_common.dat166.rel').write_bytes(stock)
 old_dsp=new_dsp.replace(b'native wave recovery v2',b'native wave recovery v1')
 ini=b'[ShiftPopBang]\nMode=custom\nIntensity=2.5\n'
 dsp_ini=b'[DSP]\nProfile=Forte\n[Granular]\nProfile=Original\n[Timbre]\nMetallic=1\nBikeGainDb=0\nCleanMix=1\n[NativeInstance]\nEnabled=1\n[VehicleEQ]\nEnabled=1\nProfileGainDb=8\n[Turbo]\nEnabled=1\nGainDb=2\n'
 q.install(root,backup,{}, {q.REL:stock,q.PLUGIN:new_plugin,q.INI:ini,q.DSP:old_dsp,q.DSP_INI:dsp_ini,q.PAIR:b'QUALY_XMA_PAIRS_V1\n',q.GRAIN:b'QUALY_GRANULAR_V1\n0000000000000001 a\n'})
 calls.clear()
 assert q.install_release(root,backup,8,m,True)
 assert calls==[(True,True)] and (root/q.PLUGIN).read_bytes()==new_plugin
 assert (root/q.DSP).read_bytes()==new_dsp and (root/q.INI).read_bytes()==ini
 assert (root/q.DSP_INI).read_bytes()==dsp_ini
 assert q.uninstall(root,backup)==[]
 print('PASS: RECOVERY v1 -> v2 DSP only; existing pops/flames binary and INIs preserved.')
