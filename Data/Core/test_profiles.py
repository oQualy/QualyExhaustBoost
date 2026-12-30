"""Run with the original user-provided DAT166; no copyrighted bytes distributed."""
import json,struct,tempfile,sys
from pathlib import Path
import install as q
m=json.loads((q.HERE/'manifest.json').read_text())
stock=Path(sys.argv[1]).read_bytes()
assert q.sha(stock)==m['source']
allowed={x['offset']+i for x in m['wave_fields'] for i in (0,1)}
def legacy(g,scoped=False):
 x=bytearray(stock)
 for f in m['wave_fields']:struct.pack_into('<h',x,f['offset'],min(f['original']+g*100,1800) if not scoped or f.get('keep_gain',True) else f['original'])
 return bytes(x)
def test_migration(g):
 with tempfile.TemporaryDirectory() as t:
  root=Path(t); (root/'plugins').mkdir();(root/q.REL).parent.mkdir(parents=True)
  (root/q.REL).write_bytes(stock);(root/q.PLUGIN).write_bytes(b'old-pops')
  (root/q.INI).write_bytes(b'old-ini');(root/q.WAVE).write_bytes(b'old-wave')
  backup=root/'QualyREL-ECS-backup'
  q.install(root,backup,{}, {q.REL:legacy(g),q.PLUGIN:b'working-pops',q.INI:b'working-ini',q.WAVE:None})
  (root/q.INI).write_bytes(b'user-adjusted')
  original_backup=(backup/q.REL).read_bytes()
  for next_gain in [3,5,8,0,8,3]:
   q.switch_profile(root,backup,next_gain,m)
   data=(root/q.REL).read_bytes()
   assert q.read_gain(data,m)==next_gain
   assert data==q.patch_rel(stock,next_gain,m)
   assert q.digest(root/q.REL)==q.read_manifest(backup)[q.REL]['installed']
   assert (root/q.PLUGIN).read_bytes()==b'working-pops'
   assert (root/q.INI).read_bytes()==b'user-adjusted'
   assert (backup/q.REL).read_bytes()==original_backup
   assert not (root/q.WAVE).exists()
  q.uninstall(root,backup)
  assert (root/q.REL).read_bytes()==stock
  assert (root/q.PLUGIN).read_bytes()==b'old-pops'
  assert (root/q.INI).read_bytes()==b'old-ini'
  assert (root/'QualyExhaustBoost-user-settings.ini').read_bytes()==b'user-adjusted'
  assert (root/q.WAVE).read_bytes()==b'old-wave'
  assert not backup.exists()
for g in (0,6,10,12):test_migration(g)
for g in (3,5,8):
 data=q.patch_rel(stock,g,m)
 assert all(a==b or i in allowed for i,(a,b) in enumerate(zip(data,stock)))
try:q.patch_rel(stock,9,m);raise AssertionError('limit')
except ValueError:pass
# Recover interrupted atomic profile write in both directions.
for changed in (False,True):
 with tempfile.TemporaryDirectory() as t:
  root=Path(t);backup=root/'QualyREL-ECS-backup'
  q.install(root,backup,{}, {q.REL:legacy(8)})
  q.atomic_write(backup/'profile-pending.json',json.dumps({'old':q.sha(legacy(8)),'new':q.sha(legacy(3))}).encode())
  if changed:q.atomic_write(root/q.REL,legacy(3))
  q.recover_pending(root,backup)
  assert q.read_manifest(backup)[q.REL]['installed']==q.digest(root/q.REL)
  assert not (backup/'profile-pending.json').exists()
print('PASS: migration from 4 legacy profiles, 24 profile switches, no ASI/INI modifications, cap 8 dB, rollback, interrupted transaction recovery.')
with tempfile.TemporaryDirectory() as t:
 root=Path(t);backup=root/'QualyREL-ECS-backup'
 dsp=root/q.DSP_INI
 dsp.parent.mkdir(parents=True)
 (root/'plugins/QualyDSP.asi').write_bytes(b'old-dsp')
 (dsp.parent/'granular.tsv').write_bytes(b'QUALY_GRANULAR_V1\n')
 before=b'[DSP]\r\nGainDb=4\r\nBassDb=2\r\n\r\n[Granular]\r\nProfile=Diretao\r\nGainDb=14\r\n'
 dsp.write_bytes(before)
 q.install(root,backup,{}, {q.REL:legacy(8)})
 assert q.neutralize_granular(root,backup)
 assert dsp.read_bytes()==before.replace(b'Profile=Diretao',b'Profile=Original')
 assert not q.neutralize_granular(root,backup)
 q.uninstall(root,backup)
 assert dsp.read_bytes()==before
print('PASS: granular-only bypass, legacy DSP settings byte-identical, original INI restored.')
with tempfile.TemporaryDirectory() as t:
 root=Path(t);backup=root/'QualyREL-ECS-backup'
 q.install(root,backup,{}, {q.REL:legacy(8),q.PLUGIN:b'MZ-old',q.INI:b'old-ini'})
 old=(root/q.PLUGIN).read_bytes();new=b'MZ-new'
 original=q.digest(root/q.REL)
 assert q.replace_flame_plugin(root,backup,new)
 assert (root/q.PLUGIN).read_bytes()==new
 assert q.digest(root/q.REL)==original
 assert (root/q.INI).read_bytes()==b'old-ini'
 assert q.replace_flame_plugin(root,backup,old)
 for changed in (False,True):
  q.atomic_write(backup/'flames-pending.json',json.dumps({'old':q.sha(old),'new':q.sha(new)}).encode())
  if changed:q.atomic_write(root/q.PLUGIN,new)
  q.recover_flame_pending(root,backup)
  assert q.read_manifest(backup)[q.PLUGIN]['installed']==q.digest(root/q.PLUGIN)
 q.uninstall(root,backup)
print('PASS: ASI-only update, revert, interrupted transaction recovery; REL and INI unchanged.')
