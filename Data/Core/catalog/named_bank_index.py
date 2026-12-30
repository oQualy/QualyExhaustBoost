"""Optional read-only native RPF9 lookup using the installed OpenRAGE CLI.

Based on Two-Play/openRAGE source e6e2ffdd93729bfca010ea6b750b7091104ab224,
crates/openrage-cli/src/{cli.rs,cmd/archive.rs,cmd/archive/info.rs}.
No archive writing, executable modification, bundled keys or downloads.
The recovery/carving mode cannot establish file identities and is rejected.
"""
import json,os,re,shutil,subprocess
from pathlib import Path
from rel_reader import j
SOURCE=Path(__file__).with_name('engine_bank_names.json')
NAMES={int(k,16):'sfx/'+v.lower().replace('\\','/')+'.awc' for k,v in json.loads(SOURCE.read_text()).items()}
NAMES[0xfcde8b62]='sfx/core.resident/vehicles.extras.awc'
def find_cli(archive,explicit=None):
    if explicit is not None:return Path(explicit)
    env=os.environ.get('OPENRAGE_CLI')
    paths=[Path(env)] if env else []
    paths += [Path(x) for n in ('openrage.exe','openrage') if (x:=shutil.which(n))]
    for root in (archive.parent,Path(__file__).resolve().parent.parent):
        paths.extend(root/d/name for d in ('','tools','OpenRAGE','tools/OpenRAGE') for name in ('openrage.exe','openrage'))
    return next((p for p in paths if p.is_file()),None)
def safe_virtual_path(path):
    p=path.replace('\\','/').lower()
    return p if re.fullmatch(r'[a-z0-9_. /-]+',p) and not any(x in ('','.','..') for x in p.split('/')) else None
def query_offsets(archive,cli=None,bank_ids=None,runner=subprocess.run):
    cli=find_cli(archive,cli)
    if cli is None:return {},{'named_index':'unavailable'}
    prefix=[str(cli),'--game',str(archive.parent)]
    def run(args,timeout=180):
        return runner(prefix+args,capture_output=True,text=True,check=True,timeout=timeout).stdout
    try:
        info=run(['info',archive.name])
        if not re.search(r'^Table:\s+read with the game.s executable\s*$',info,re.M):
            return {},{'named_index':'recovery_rejected'}
        rows=json.loads(run(['--json','ls',archive.name,'--recursive']))
        if not isinstance(rows,list):raise ValueError('not a listing')
        paths={p for row in rows if isinstance(row,dict) and isinstance(row.get('path'),str) and not row.get('folder') and (p:=safe_virtual_path(row['path']))}
        offsets={};conflicts=set();missing=0;failed=0
        for bank in sorted(set(NAMES) if bank_ids is None else set(bank_ids)):
            path=NAMES.get(bank)
            if path not in paths:missing+=1;continue
            try:info=run(['info',archive.name+'/'+path])
            except (OSError,subprocess.SubprocessError):failed+=1;continue
            off=re.search(r'^Offset:\s+(0x[0-9a-fA-F]+)\s*$',info,re.M)
            slot=re.search(r'^Slot:\s+\d+\s*$',info,re.M)
            entry=re.search(r'^Path:\s+(.+)$',info,re.M)
            if not off or not slot or not entry or not entry.group(1).strip().replace('\\','/').lower().endswith('/'+path):
                missing+=1;continue
            start=int(off.group(1),16)
            if not 0<=start<archive.stat().st_size:missing+=1;continue
            if start in offsets and offsets[start]!=bank:conflicts.add(start)
            else:offsets[start]=bank
        for o in conflicts:offsets.pop(o,None)
        return offsets,{'named_index':'native','named_offsets':len(offsets),'named_missing':missing,'named_conflicts':len(conflicts),'named_failed':failed}
    except (OSError,ValueError,subprocess.SubprocessError):
        return {},{'named_index':'error'}
