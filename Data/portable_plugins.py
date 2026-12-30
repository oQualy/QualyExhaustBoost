"""Load exactly the Windows build shipped with a standalone distribution."""
import hashlib
import json
import struct
from ui import tr

def check_pe64(data):
    if len(data) < 256 or data[:2] != b'MZ':
        return False
    offset = struct.unpack_from('<I', data, 60)[0]
    return (offset <= len(data)-26 and data[offset:offset+4] == b'PE\0\0'
            and struct.unpack_from('<H',data,offset+4)[0] == 0x8664
            and struct.unpack_from('<H',data,offset+24)[0] == 0x20b
            and bool(struct.unpack_from('<H',data,offset+22)[0] & 0x2000))

def load_plugins(root, source_build, dsp_only=False):
    bundle = root/'Prebuilt'
    if not bundle.exists() and not (root/'Runtime').exists():
        # Developer source archive only; standalone packages never compile.
        return source_build(True, dsp_only=dsp_only)
    try:
        manifest = json.loads((bundle/'manifest.json').read_text(encoding='utf-8'))
        if set(manifest) != {'format','source_commit','files'} or manifest['format'] != 1:
            raise ValueError()
        if set(manifest['files']) != {'QualyDSP.asi','ShiftPopBang.asi'}:
            raise ValueError()
        plugins = {}
        for name, expected in manifest['files'].items():
            data = (bundle/name).read_bytes()
            if hashlib.sha256(data).hexdigest() != expected or not check_pe64(data):
                raise ValueError()
            plugins[name] = data
        return (None if dsp_only else plugins['ShiftPopBang.asi'], plugins['QualyDSP.asi'])
    except (OSError, ValueError, TypeError, KeyError, AttributeError, struct.error) as exc:
        raise ValueError(tr('Pacote de plugins invalido ou incompleto.')) from exc
