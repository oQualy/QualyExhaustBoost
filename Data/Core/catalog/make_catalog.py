"""Read an extracted vehicle AWC tree; produce a small fingerprint-only catalog."""
import argparse,struct
from pathlib import Path
from qualy_awc import parse, IDS, patch
P=2048
def h(b):
    v=0xcbf29ce484222325
    for x in b:v=((v^x)*0x100000001b3)&0xffffffffffffffff
    return v
def pairs(raw):
    if len(raw)%P:return
    hashes=[h(raw[i:i+P]) for i in range(0,len(raw),P)]
    yield from zip(hashes,hashes[1:])
def build(root):
    wanted={};excluded=set();n=0
    for p in sorted(root.rglob('*.awc')):
        if p.is_symlink() or p.stat().st_size>32*1024*1024:continue
        b=p.read_bytes()
        try:
            streams=parse(b)
            _,eligible=patch(b,0)
        except (ValueError,struct.error):continue
        if eligible:n+=1
        for sid,tags in streams.items():
            if 0x55 not in tags:continue
            off,size=tags[0x55]
            name=IDS.get(sid,'')
            k={'exhaust_accel':'a','exhaust_decel':'d','exhaust_idle':'i'}.get(name) if eligible else None
            # Only XMA2 format; other stream payloads are irrelevant to XMA queue.
            if 0x76 not in tags:continue
            o,l=tags[0x76]
            if l!=32 or b[o+28]!=5:continue
            for pair in pairs(b[off:off+size]):
                if k:
                    if pair in wanted and wanted[pair]!=k:excluded.add(pair)
                    else:wanted[pair]=k
                else:excluded.add(pair)
    return {p:k for p,k in wanted.items() if p not in excluded},n
if __name__=='__main__':
    ap=argparse.ArgumentParser();ap.add_argument('source',type=Path);ap.add_argument('output',type=Path);a=ap.parse_args()
    if not a.source.is_dir() or a.output.exists():ap.error('source must exist; output must not exist')
    catalog,n=build(a.source)
    if not catalog:ap.error('no matching exhaust packet pairs')
    a.output.write_text('QUALY_XMA_PAIRS_V1\n'+''.join(f'{x:016x} {y:016x} {k}\n' for (x,y),k in sorted(catalog.items())))
    print(n,'matching banks;',len(catalog),'unique pairs')
