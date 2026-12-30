"""Qualy AWC experimental headroom changer. No game files bundled or fetched."""
import argparse, hashlib, json, struct
from pathlib import Path
MASK=(1<<29)-1
IDS={0xdf7402aa:'engine_accel',0x23ab9171:'exhaust_accel',0x98648298:'engine_decel',0x2e804842:'exhaust_decel',0x3d18b9a1:'engine_idle',0x179ddcaa:'exhaust_idle'}
IDS={k&MASK:v for k,v in IDS.items()}
def parse(b):
    if len(b)<16 or b[:4]!=b'ADAT':raise ValueError('not ADAT')
    flags,n,header=struct.unpack_from('<III',b,4)
    if flags&0xffff!=1 or n not in range(1,4096) or header>len(b):raise ValueError('unsupported header')
    pos=16+ (4 if flags&0x400000 else 0)+(2*n if flags&0x10000 else 0)+(4*(n+1) if flags&0x200000 else 0)
    if pos+4*n>header:raise ValueError('invalid stream table')
    ids=struct.unpack_from('<'+'I'*n,b,pos);pos+=4*n
    streams={}
    all_intervals=[]
    for sid in ids:
        k=sid&MASK
        if k in streams:raise ValueError('duplicate stream')
        tags={}
        for _ in range(sid>>29):
            if pos+8>header:raise ValueError('invalid tag table')
            x=struct.unpack_from('<Q',b,pos)[0];pos+=8
            tag=x>>56;size=(x>>28)&0xfffffff;off=x&0xfffffff
            if off<header or off+size>len(b) or tag in tags:raise ValueError('invalid chunk')
            tags[tag]=(off,size)
            if size:all_intervals.append((off,off+size))
        streams[k]=tags
    if pos!=header:raise ValueError('unexpected header size')
    all_intervals.sort()
    if any(e>s for (_,e),(s,_) in zip(all_intervals,all_intervals[1:])):raise ValueError('overlap')
    return streams
def patch(b,delta):
    streams=parse(b)
    # Require recognizable six-layer engine/exhaust bank, never music or arbitrary same-name sounds.
    if not set(IDS)<=set(streams):return b,[]
    for sid in IDS:
        tags=streams[sid]
        if not {0x55,0x76,0x5a}<=set(tags):return b,[]
        o,n=tags[0x76]
        if n!=32 or b[o+28]!=5 or b[o+29]!=1:return b,[]
        if struct.unpack_from('<H',b,o+8)[0]!=32000:return b,[]
    c=bytearray(b);edits=[]
    for sid,name in IDS.items():
        if not name.startswith('exhaust_'):continue
        off=streams[sid][0x76][0]+10
        orig=struct.unpack_from('<h',b,off)[0]
        # Bounded experimental change. Never reinterpret unrelated metadata.
        if not -4000<=orig<=4000:raise ValueError('headroom outside supported interval')
        target=orig+delta
        if not -4000<=target<=4000:raise ValueError('target headroom outside supported interval')
        struct.pack_into('<h',c,off,target)
        edits.append({'stream':name,'id':f'{sid:08x}','offset':off,'old':orig,'new':target})
    assert parse(c)==streams
    assert len(c)==len(b)
    # All other bytes and all compressed wave pages must stay byte-identical.
    for e in edits:struct.pack_into('<h',c,e['offset'],e['old'])
    assert bytes(c)==b
    for e in edits:struct.pack_into('<h',c,e['offset'],e['new'])
    return bytes(c),edits
def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('source',type=Path,help='original extracted AWC directory')
    ap.add_argument('out',type=Path,help='new separate output directory')
    ap.add_argument('--delta',type=int,choices=(-600,-1000,-1500,600),default=-1000)
    args=ap.parse_args()
    src=args.source.resolve();out=args.out.resolve()
    if not src.is_dir() or src==out or src in out.parents or out in src.parents:ap.error('use separate, non-nested directories')
    if out.exists():ap.error('output directory must not exist (prevent overwrite)')
    report=[];skipped=0
    out.mkdir(parents=True)
    for p in sorted(src.rglob('*')):
        if not p.is_file() or p.suffix.lower()!='.awc' or p.is_symlink():continue
        rel=p.relative_to(src)
        if src not in p.resolve().parents:continue
        # avoid large unrelated banks (known granular banks much smaller)
        if p.stat().st_size>32*1024*1024:skipped+=1;continue
        b=p.read_bytes()
        try:c,e=patch(b,args.delta)
        except (ValueError,struct.error) as err:
            skipped+=1;print('SKIP',rel,str(err));continue
        if not e:skipped+=1;continue
        q=out/rel;q.parent.mkdir(parents=True,exist_ok=True);q.write_bytes(c)
        report.append({'path':str(rel),'source_sha256':hashlib.sha256(b).hexdigest(),'patched_sha256':hashlib.sha256(c).hexdigest(),'edits':e})
        print('PATCH',rel,len(e),'exhaust streams')
    (out/'qualy_report.json').write_text(json.dumps({'delta':args.delta,'banks':report,'skipped':skipped},indent=2),encoding='utf-8')
    print(len(report),'banks patched;',skipped,'skipped. No original modified. No automatic VFS install.')
if __name__=='__main__':main()
