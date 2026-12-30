"""Repackage the existing gameplay-tested release, changing installer files only."""
import hashlib
import json
from pathlib import Path
import zipfile
import sys

ROOT=Path(__file__).resolve().parents[1]
OLD_HASH='c2a7663cd1db168d3b741e708f18a8b5984ab370da7ed8b4e33db4851212c532'
EXPECTED={'QualyDSP.asi':'48d90a092942943859e919b963ddd5bd698a791837adee2c9ab9b55f130ac402',
          'ShiftPopBang.asi':'8e5c7d0d96af684954ef6a85b95d531e31a4db81235e2172b07bbf444e109488'}
CHANGED=('Data/installer.py','Data/audio_inputs.py','Data/LEIA-ME.txt','Instalar.bat','README.md')
def digest(b):return hashlib.sha256(b).hexdigest()
def package(old,upstream,output):
    assert digest(old.read_bytes())==OLD_HASH, 'Existing release asset changed; inspect before replacing'
    bundle={}
    with zipfile.ZipFile(upstream) as z:
        assert z.testzip() is None
        for name in ('openrage.exe','LICENSE','NOTICE.md','THIRD_PARTY_LICENSES.md','LICENSE-AGPL-3.0'):
            matches=[n for n in z.namelist() if n.rsplit('/',1)[-1]==name and n.startswith('openrage-v0.9.0-windows-x86_64/')]
            assert len(matches)==1,(name,matches)
            bundle['Data/Extractor/'+name]=z.read(matches[0])
    assert bundle['Data/Extractor/openrage.exe'][:2]==b'MZ'
    bundle['Data/Extractor/SOURCE.txt']=(
        'Unmodified OpenRage v0.9.0 CLI, distributed under its upstream license.\n'
        'Source and build instructions: https://github.com/Two-Play/openRAGE/tree/v0.9.0\n'
        'Corresponding source: https://github.com/Two-Play/openRAGE/archive/refs/tags/v0.9.0.zip\n'
        'Release: https://github.com/Two-Play/openRAGE/releases/tag/v0.9.0\n'
        'Upstream ZIP SHA-256: '+digest(upstream.read_bytes())+'\n').encode()
    with zipfile.ZipFile(old) as a,zipfile.ZipFile(output,'w',zipfile.ZIP_DEFLATED,compresslevel=6) as b:
        assert a.testzip() is None
        assert a.read('Data/Runtime/python.exe')[:2]==b'MZ'
        assert json.loads(a.read('Data/Prebuilt/manifest.json'))['files']==EXPECTED
        for name,h in EXPECTED.items():assert digest(a.read('Data/Prebuilt/'+name))==h
        for entry in a.infolist():
            if entry.filename not in CHANGED:
                assert not entry.filename.startswith('Data/Extractor/')
                b.writestr(entry,a.read(entry))
        for name in CHANGED:b.writestr(name,(ROOT/name).read_bytes())
        for name,data in bundle.items():b.writestr(name,data)
    with zipfile.ZipFile(old) as a,zipfile.ZipFile(output) as b:
        assert b.testzip() is None
        for name in a.namelist():
            if name not in CHANGED:assert a.read(name)==b.read(name),name
        for n in b.namelist():
            assert not n.lower().endswith(('.rel','.nametable','.awc','.rpf')),'Unexpected game asset: '+n
    print(output,digest(output.read_bytes()),output.stat().st_size)

if __name__=='__main__':package(*map(Path,sys.argv[1:]))
