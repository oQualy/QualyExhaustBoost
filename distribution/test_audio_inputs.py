"""Offline integration test using synthetic inputs; no proprietary assets."""
import hashlib
import os
from pathlib import Path
import subprocess
import sys
import tempfile
from unittest.mock import patch
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'Data'))
import audio_inputs as ai

def test():
    names=list(ai.SPECS)
    content={n:('synthetic '+n).encode() for n in names}
    specs={n:(ai.SPECS[n][0],len(data),hashlib.sha256(data).hexdigest(),data[:9]) for n,data in content.items()}
    with tempfile.TemporaryDirectory() as td, patch.dict(ai.SPECS,specs):
        root=Path(td)/'game/native';root.mkdir(parents=True)
        here=Path(td)/'Data';exe=here/'Extractor/openrage.exe';exe.parent.mkdir(parents=True);exe.touch()
        archive=root.parent/'audio.rpf';archive.write_bytes(b'compressed-placeholder')
        calls=[]
        def fake_cli(exe,game,args):
            calls.append(args)
            assert game==archive.parent
            assert args[0]=='extract'
            name=next((n for n in names if args[1].endswith('/hash_'+specs[n][0])),None)
            if name is None:return subprocess.CompletedProcess(args,1,'','name unavailable')
            (Path(args[-1])/('hash_'+specs[name][0])).write_bytes(content[name])
            return subprocess.CompletedProcess(args,0,'','')
        with patch.object(ai,'run_cli',fake_cli):
            assert ai.resolve(root,here,archive,{},names)==content
            assert len(calls)==6
            assert archive.read_bytes()==b'compressed-placeholder'
        # Raw local originals must work without a separate extractor.
        archive.write_bytes(b''.join(content.values()))
        with patch.object(ai,'run_cli',side_effect=AssertionError('Unexpected extractor call')):
            assert ai.resolve(root,here,archive,{},names)==content
        archive.write_bytes(b'compressed-placeholder')
        def broken_cli(exe,game,args):
            if args[0]=='extract':
                (Path(args[-1])/'wrong').write_bytes(b'wrong data')
            return subprocess.CompletedProcess(args,0,'[]','')
        with patch.object(ai,'run_cli',broken_cli):
            try:ai.resolve(root,here,archive,{},names)
            except ValueError:pass
            else:raise AssertionError('Accepted wrong bytes')
        assert list(root.iterdir())==[]
    print('Audio input tests passed: compressed fallback, raw fast path, rejected invalid hashes, no game writes.')

if __name__=='__main__':test()
