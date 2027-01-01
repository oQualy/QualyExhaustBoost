"""Resolve the read-only game archive independently from the VISE install."""
import json
import os
import tempfile
from pathlib import Path
from ui import tr

def candidate(value):
    try:
        p = Path(value).expanduser().resolve()
        if p.is_dir():
            p = p / 'audio.rpf'
        if p.name.casefold() == 'audio.rpf' and p.is_file() and p.stat().st_size > 0:
            return p.resolve()
    except (OSError, ValueError, RuntimeError):
        pass
    return None

def prefs_path():
    base = os.environ.get('LOCALAPPDATA')
    return Path(base) / 'QualyExhaustBoost' / 'audio_paths.json' if base else None

def load():
    p = prefs_path()
    try:
        data = json.loads(p.read_text(encoding='utf-8')) if p else {}
        return data if isinstance(data, dict) else {}
    except (OSError, ValueError):
        return {}

def root_key(root):
    return os.path.normcase(str(root.resolve()))

def remember(root, archive):
    p = prefs_path()
    if p is None:
        return
    tmp = None
    try:
        data = load()
        data[root_key(root)] = str(archive)
        p.parent.mkdir(parents=True, exist_ok=True)
        fd, tmp = tempfile.mkstemp(prefix='.audio-', dir=p.parent)
        with os.fdopen(fd, 'w', encoding='utf-8') as f:
            json.dump(data, f, indent=2)
        os.replace(tmp, p)
    except OSError:
        print(tr('Nao foi possivel salvar o caminho do audio.rpf.'))
    finally:
        if tmp and os.path.exists(tmp):
            os.unlink(tmp)

def detect(root, installer_folder):
    saved = load().get(root_key(root))
    if isinstance(saved, str):
        p = candidate(saved)
        if p:
            return p
    # Preserve legacy root/parent precedence, then try bounded ancestors.
    for folder in (root, *list(root.parents)[:4], installer_folder):
        # Do not accidentally accept an archive at the drive root.
        if folder == Path(folder.anchor):
            continue
        p = candidate(folder / 'audio.rpf')
        if p:
            return p
    return None

def choose(root, installer_folder, force=False, ask=input):
    found = detect(root, installer_folder)
    if found and not force:
        return found
    if not found:
        print(tr('audio.rpf nao localizado automaticamente.'))
    print(tr('Informe o caminho do audio.rpf original ou da pasta do jogo.'))
    while True:
        suffix = f' [{found}]' if found else ''
        value = ask(tr('Caminho do audio.rpf (0 para voltar)') + suffix + ': ').strip().strip('"')
        if value == '0':
            return None
        chosen = candidate(value) if value else found
        if chosen:
            return chosen
        print(tr('audio.rpf invalido ou inexistente. Tente novamente.'))
