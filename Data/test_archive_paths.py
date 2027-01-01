"""Offline fixtures for separate VISE/game paths and local manual export."""
import json
import os
import tempfile
from pathlib import Path
from unittest.mock import patch
import archive_paths as a
import installer as i

with tempfile.TemporaryDirectory() as td:
    t=Path(td)
    with patch.dict(os.environ,{'LOCALAPPDATA':str(t/'appdata')}):
        def file(p,data=b'fixture'):
            p.parent.mkdir(parents=True,exist_ok=True)
            p.write_bytes(data)
            return p.resolve()
        root=t/'launchers'/'Jaxe'/'plugins-host'
        root.mkdir(parents=True)
        pack=t/'downloads'/'Qualy'
        pack.mkdir(parents=True)
        game=file(t/'separate game'/'audio.rpf')
        assert a.detect(root,pack) is None
        answers=iter(['bad path',f'"{game.parent}"'])
        assert a.choose(root,pack,ask=lambda prompt:next(answers))==game
        assert a.choose(root,pack,ask=lambda prompt:'0') is None
        a.remember(root,game)
        assert a.detect(root,pack)==game
        standard=t/'normal'/'native'
        standard.mkdir(parents=True)
        local=file(standard.parent/'audio.rpf')
        assert a.detect(standard,pack)==local
        deep=t/'nested'/'launcher'/'runtime'/'native'
        deep.mkdir(parents=True)
        nested=file(t/'nested'/'audio.rpf')
        assert a.detect(deep,pack)==nested
        pack_archive=file(pack/'audio.rpf')
        other=t/'other'/'vise'
        other.mkdir(parents=True)
        assert a.detect(other,pack)==pack_archive
        assert a.choose(root,pack,force=True,ask=lambda prompt:str(local))==local
        assert a.detect(root,pack)==game # only explicitly saved on success
        assert a.candidate(file(t/'bad'/'audio.rpf',b'')) is None
        assert a.candidate(file(t/'bad'/'not_audio.rpf')) is None
        game.unlink()
        assert a.detect(root,pack)==pack_archive # stale preference falls back
        game=file(game)
        a.remember(root,game)
        print('PASS detached paths, quoted folder/file, nested path, installer path, per-root saved choice, cancellation, stale preference.')
        # Use harmless fixture payloads and the real prebuilt plugins and transactional code.
        hq,nt,rel=b'fixture HQ',b'fixture NT',b'fixture REL'
        i.HQ_SHA=i.sha(hq);i.NT_SHA=i.sha(nt)
        i.HQ_OLD={i.HQ_SHA};i.NT_OLD={i.NT_SHA}
        i.closed=lambda:None
        calls=[]
        def resolve(root,here,archive,before,names):
            if names: assert archive==game
            calls.append(('resolve',archive))
            return {Path(i.HQ).name:hq,Path(i.NT).name:nt,Path(i.core.REL).name:rel}
        def catalog(root,archive=None):
            assert archive==game
            calls.append(('catalog',archive))
            return {i.core.PAIR:b'QUALY_XMA_PAIRS_V1\n',i.core.GRAIN:b'QUALY_GRANULAR_V1\nfixture\n'}
        def pop(root,turbo=False,archive=None):
            assert archive==game
            calls.append(('pop',archive))
            return b'QUALY_POP_V1\n'
        i.audio_inputs.resolve=resolve
        i.hq_patch.patch=lambda *args:(hq,nt)
        i.core.read_gain=lambda *args:0
        i.core.patch_rel=lambda data,*args:data
        i.core.wave_only=lambda data,*args:data
        i.core.create_catalog=catalog
        i.core.create_pop_catalog=pop
        old=i.require_safe
        def safe(before,m):
            old(before,{**m,'known':[i.sha(rel)]})
        i.require_safe=safe
        input_file_hash=i.sha(game.read_bytes())
        i.install(root,5)
        assert {k for k,v in calls}=={'resolve','catalog','pop'}
        assert i.sha(game.read_bytes())==input_file_hash
        before=i.snapshot(root)
        calls.clear()
        # Managed v1.2 -> v1.3 uses same payload and no new read requirement.
        with patch.object(a,'choose',side_effect=AssertionError('unexpected archive prompt')):
            i.install(root,5)
        assert i.snapshot(root)==before
        assert calls==[('resolve',None)]
        export_parent=t/'exports';export_parent.mkdir()
        out=i.export_manual(root,5,export_parent,archive=game)
        assert out and i.snapshot(root)==before
        manifest=json.loads((out/'manifest.json').read_text())
        assert manifest['version']=='1.3' and manifest['profile']=='SPORT'
        for k,h in manifest['files'].items():assert i.sha((out/'Files'/k).read_bytes())==h
        assert (out/'Files'/i.core.DSP).read_bytes()==(i.HERE/'Prebuilt/QualyDSP.asi').read_bytes()
        assert (out/'Files'/i.core.PLUGIN).read_bytes()==(i.HERE/'Prebuilt/ShiftPopBang.asi').read_bytes()
        assert (out/'Files'/i.INTERIOR).read_bytes()==(i.HERE/'InteriorFix/QualyInteriorAudioFix.asi').read_bytes()
        assert i.sha(game.read_bytes())==input_file_hash
        assert len(a.load())==1
        try:i.export_manual(root,5,root,archive=game);raise AssertionError('accepted game target')
        except ValueError:pass
        i.uninstall(root)
        assert all(v is None for v in i.snapshot(root).values())
        # Missing archive + cancellation cannot write live files.
        empty=t/'cancel'/'vise';empty.mkdir(parents=True)
        with patch.object(a,'choose',return_value=None):
            try:i.install(empty,5);raise AssertionError('expected cancellation')
            except ValueError:pass
        assert all(v is None for v in i.snapshot(empty).values())
        print('PASS detached install, same-byte update, independent manual export, hashes, unchanged game archive, uninstall and canceled install.')
