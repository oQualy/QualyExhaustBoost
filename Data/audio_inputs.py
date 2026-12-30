"""Find verified local audio configuration; never modify or distribute game assets."""
from pathlib import Path
import hashlib
import mmap
import subprocess
import tempfile
import json
from ui import LANG

CONFIG_ARCHIVE='224809cfb0444ed7' # confirmed by local RPF9 listing

SPECS = {
    'audioconfig.dat26.rel': ('b421088ddbc89176', 17964,
        '725398e5f5267e1da78a82b8582a68950d72c3dc8adb0d97b54eda40274c19f2',
        bytes.fromhex('1a0000008c3e0000ea885a0408000000')),
    'audioconfig.dat26.rel.nametable': ('c83c701d7d8580ca', 5242,
        'eb56162593f1cceb09dc3927738667eaf5b4c19c66e1d405f4a207499f6e1f2a',
        b'AMB_STREAM_ANIMAL_01\0'),
    'sounds_common.dat166.rel': ('eea904bacae41bbe', 15574463,
        '6ee6638ac7f5b1ad308a6f6971500434b1f03272a02cf14daa3efe2ebd236a7d',
        bytes.fromhex('a60000006f2e9200ea885a0431aaaaaaaa000031aaaaaaaa')),
}
def msg(pt,en):
    return pt if LANG == 'pt-BR' else en

def verified(data,name):
    _,size,digest,_=SPECS[name]
    return data is not None and len(data)==size and hashlib.sha256(data).hexdigest()==digest

def read_verified(path,name):
    if path.is_file() and path.stat().st_size == SPECS[name][1]:
        data=path.read_bytes()
        if verified(data,name):return data
    return None

def run_cli(exe,game,args):
    try:
        return subprocess.run([str(exe),'--game',str(game),*args],cwd=exe.parent,
            capture_output=True,encoding='utf-8',errors='replace',timeout=600)
    except subprocess.TimeoutExpired as e:
        raise ValueError(msg('Tempo limite da extracao de audio.','Audio extraction timed out.')) from e

def extract_legacy(archive,exe,names):
    # OpenRage 0.2.0's own embedded CLI help documents the 0x-hash
    # selector and rpf9 extract syntax. Use the local game executable.
    game=archive.parent.resolve()
    game_exe=next((p for base in (game,game/'native',game.parent)
                   for p in (base/'game_scarlett_master.exe',) if p.is_file()),None)
    if game_exe is None:
        raise ValueError(msg('Executavel original game_scarlett_master.exe nao encontrado.',
                             'Original game_scarlett_master.exe not found.'))
    result={}
    for name in names:
        with tempfile.TemporaryDirectory(prefix='qualy-audio-') as td:
            dest=Path(td)
            args=[str(exe.resolve()),'rpf9','extract',str(archive.resolve()),str(dest),'0x'+CONFIG_ARCHIVE,
                  '--entry','0x'+SPECS[name][0],'--decrypt','--exe',str(game_exe.resolve())]
            try:
                proc=subprocess.run(args,cwd=exe.parent,capture_output=True,encoding='utf-8',
                                    errors='replace',timeout=600)
            except subprocess.TimeoutExpired as e:
                raise ValueError(msg('Tempo limite da extracao.','Extraction timed out.')) from e
            if proc.returncode:
                raise ValueError(msg('Falha na extracao: ','Extraction failed: ')+name+
                                 ' | '+(proc.stderr or proc.stdout).strip()[-1000:])
            found=next((data for p in dest.rglob('*')
                        if (data:=read_verified(p,name)) is not None),None)
            if found is None:
                raise ValueError(msg('Arquivo extraido nao corresponde ao hash esperado: ',
                                     'Extracted file does not match expected hash: ')+name)
            result[name]=found
            print(name+': SHA-256 OK',flush=True)
    return result

def extract_archive(archive,exe,names):
    if not archive or not archive.is_file():
        raise ValueError(msg('audio.rpf nao encontrado.','audio.rpf not found.'))
    if not exe.is_file() and (exe.parent/'openrage-cli.exe').is_file():
        exe=exe.parent/'openrage-cli.exe'
    if not exe.is_file():
        raise ValueError(msg('Extrator incluido ausente. Extraia o ZIP completo.',
                             'Bundled extractor missing. Extract the full ZIP.'))
    game=archive.parent.resolve()
    exe=exe.resolve()
    print(msg('Extraindo automaticamente os dados locais do audio.rpf...',
              'Automatically extracting local audio.rpf configuration...'),flush=True)
    if exe.name.casefold()=='openrage-cli.exe':return extract_legacy(archive,exe,names)
    archive_name=archive.name
    listing=None
    result={}
    for name in names:
        hid=SPECS[name][0]
        paths=[f'hash_{CONFIG_ARCHIVE}/hash_{hid}',f'hash_{CONFIG_ARCHIVE}/config/{name}',f'hash_{CONFIG_ARCHIVE}/{name}',f'config/{name}',f'hash_{hid}',f'config/hash_{hid}']
        errors=[]
        with tempfile.TemporaryDirectory(prefix='qualy-audio-') as td:
            base=Path(td)
            tried=set()
            def try_paths(items):
                for item in items:
                    if item.casefold() in tried:continue
                    tried.add(item.casefold())
                    out=base/str(len(tried));out.mkdir()
                    p=run_cli(exe,game,['extract',archive_name+'/'+item,'--out',str(out)])
                    if p.returncode:
                        errors.append((p.stderr or p.stdout).strip()[-500:])
                        continue
                    for candidate in out.rglob('*'):
                        data=read_verified(candidate,name)
                        if data is not None:return data
                return None
            found=try_paths(paths)
            if found is None:
                if listing is None:
                    p=run_cli(exe,game,['--json','ls',archive_name,'--recursive'])
                    try:listing=json.loads(p.stdout) if p.returncode==0 else []
                    except ValueError:listing=[]
                    if not isinstance(listing,list):listing=[]
                candidates=[]
                for row in listing:
                    if not isinstance(row,dict) or row.get('folder'):continue
                    s=row.get('path')
                    if not isinstance(s,str):continue
                    s=s.replace('\\','/').strip('/')
                    if any(x in ('','.','..') for x in s.split('/')):continue
                    if s.casefold() in (f'config/{name}'.casefold(),name.casefold()) or s.split('/')[-1].casefold()=='hash_'+hid:
                        candidates.append(s)
                found=try_paths(candidates)
            if found is None:
                raise ValueError(msg('Nao foi possivel extrair/verificar: ','Could not extract/verify: ')+name+
                    (' | '+errors[-1] if errors and errors[-1] else ''))
            result[name]=found
            print(name+': SHA-256 OK',flush=True)
    return result

def resolve(root,here,archive,before,names):
    result={}
    for name in names:
        for data in (before.get(name),):
            if verified(data,name):result[name]=data
        if name in result:continue
        for p in (root/name, root.parent/name, here/name, here/'Core'/name,
                  root.parent/'mods/audio/config'/name):
            data=read_verified(p,name)
            if data is not None:
                result[name]=data;break
    missing=[n for n in names if n not in result]
    # Keep the original raw-search fast path, but never request manual extraction.
    if missing and archive and archive.stat().st_size:
        with archive.open('rb') as f, mmap.mmap(f.fileno(),0,access=mmap.ACCESS_READ) as mm:
            for n in missing:
                _,size,_,prefix=SPECS[n];pos=0
                while True:
                    pos=mm.find(prefix,pos)
                    if pos<0:break
                    data=mm[pos:pos+size]
                    if verified(data,n):
                        result[n]=data;break
                    pos+=len(prefix)
    missing=[n for n in names if n not in result]
    if missing:result.update(extract_archive(archive,here/'Extractor/openrage.exe',missing))
    return result
