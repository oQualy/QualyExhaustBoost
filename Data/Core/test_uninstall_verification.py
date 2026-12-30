import tempfile
from pathlib import Path
import install as q
with tempfile.TemporaryDirectory() as t:
 root=Path(t); backup=root/'backup'
 previous=b'MZ prior ShiftPopBang'
 (root/q.PLUGIN).parent.mkdir(parents=True);(root/q.PLUGIN).write_bytes(previous)
 files={q.REL:b'rel',q.PLUGIN:b'MZ QualyExhaustBoost',q.DSP:b'MZ QualyExhaustBoost',q.INI:b'[pops]\nIntensity=2\n'}
 q.install(root,backup,{},files)
 (root/q.INI).write_bytes(b'[pops]\nIntensity=3\n')
 (root/q.DSP).write_bytes(b'MZ other mod')
 try:q.uninstall(root,backup);raise AssertionError('must refuse modified ASI')
 except ValueError:pass
 assert not list(root.glob('*user-settings*')) and (root/q.REL).exists()
 (root/q.DSP).write_bytes(files[q.DSP])
 assert q.uninstall(root,backup)==[]
 assert not backup.exists() and not (root/q.REL).exists() and not (root/q.DSP).exists()
 assert (root/q.PLUGIN).read_bytes()==previous
 assert (root/'QualyExhaustBoost-user-settings.ini').read_bytes()==b'[pops]\nIntensity=3\n'
 (root/q.DSP).write_bytes(b'MZ unmanaged')
 assert q.leftover_qualy(root)==[q.DSP]
print('PASS: preflight, edited settings backup, bytewise restoration and remaining ASI report')
