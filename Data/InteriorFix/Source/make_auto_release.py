"""Reproduce the automatic-mode release from the exact v0.2 test binary.
Usage: python make_auto_release.py original.asi output.asi
No game executable or asset is used or edited.
"""
import hashlib,struct,sys
from pathlib import Path
def convert(data):
    assert hashlib.sha256(data).hexdigest()=="b6ebc8c2920b67970e69c520dd1e015b450f3fcafa9b62532161f6c793b4e2c2"
    b=bytearray(data)
    def change(rva,old,new):
        off=rva-0x1000+0x400
        assert len(old)==len(new) and b[off:off+len(old)]==old
        b[off:off+len(old)]=new
    # Worker after successful hook; RAX still contains initial tick count.
    # Replace now-unused toggle-only register setup with enabled=1.
    start=0x2cbd
    change(start,bytes.fromhex("4c8d3d1099010041be84030000"),
           bytes.fromhex("c605")+struct.pack("<i",0x28b18-(start+7))+b"\x01"+b"\x90"*6)
    # Loop entry: jump over foreground/keyboard/beep logic into timing code.
    change(0x2cd0,bytes.fromhex("4489642420"),b"\xe9"+struct.pack("<i",0x2d78-(0x2cd0+5)))
    # Keep the original log format and fixed string slots, update labels.
    for old,new in (
        (b"InteriorAudio A/B v0.2; initial=OFF",b"QualyInteriorAudioFix v1.0; AUTO"),
        (b"HOOK OK base=%p site=%p; Ctrl+I",b"HOOK OK base=%p site=%p; AUTO")):
        assert len(new)<=len(old) and b.count(old)==1
        b=b.replace(old,new.ljust(len(old),b" "))
    return bytes(b)
if __name__=="__main__":
    Path(sys.argv[2]).write_bytes(convert(Path(sys.argv[1]).read_bytes()))
