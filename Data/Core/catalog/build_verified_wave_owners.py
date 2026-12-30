"""Exact wave identities from the user-extracted native engine RPF.
Output is metadata and hashes only, never encoded audio.
"""
import argparse,collections,hashlib,json,zipfile
from pathlib import Path
from rpf9_names import hash64
from build_granular_catalog import BANKS,ROAD_BANKS,all_mono_xma
from scan_catalog import layout
def wave_digest(buf,o,n):return hashlib.sha256(buf[o:o+n]).hexdigest()
def build(path):
    names=json.loads(Path(__file__).with_name('engine_bank_names.json').read_text())
    byname={hash64(v.replace('\\','/').split('/')[-1]+'.awc'):int(k,16) for k,v in names.items()}
    assert len(byname)==len(names)
    owners=collections.defaultdict(set);identities=collections.defaultdict(set);blocked=set();matched=set();unknown=0;count=0
    with zipfile.ZipFile(path) as z:
        for i in z.infolist():
            if i.is_dir():continue
            name=Path(i.filename).name
            key=int(name[5:],16) if name.startswith('hash_') else hash64(name)
            bank=byname.get(key)
            data=z.read(i)
            info=layout(data,0)
            if not info:raise ValueError(f'invalid extracted bank: {name}')
            streams,end=info
            if bank is not None:
                if bank not in BANKS or not set(BANKS[bank])<=streams.keys():raise ValueError('bank graph mismatch '+name)
                matched.add(bank)
            else:unknown+=1
            for sid,o,n,rate in all_mono_xma(data,0,streams):
                # Digest describes the identical full compressed wave, independent
                # of whether its raw ADAT is split from the native named AWC.
                k=(sid,rate,wave_digest(data,o,n));count+=1
                identities[k].add((bank if bank is not None else -1, BANKS.get(bank,{}).get(sid,'?')))
                if bank in ROAD_BANKS and BANKS[bank].get(sid)=='a':owners[k].add(bank)
                else:blocked.add(k)
    if matched!=BANKS.keys():raise ValueError(f'not a complete native engine extraction: {len(matched)} / {len(BANKS)}')
    verified={k:v for k,v in owners.items() if k not in blocked}
    return {'source_sha256':hashlib.sha256(path.read_bytes()).hexdigest(),'named_banks':len(matched),'unknown_banks':unknown,'mono_xma_waves':count,
            'waves':[{'id':f'{k[0]:08x}','rate':k[1],'sha256':k[2],'owners':[f'{v:08x}' for v in sorted(verified.get(k,()))], 'identities':[[f'{b:08x}' if b>=0 else None,c] for b,c in sorted(identities[k])]} for k in sorted(verified.keys()|blocked)]}
if __name__=='__main__':
    a=argparse.ArgumentParser();a.add_argument('archive',type=Path);a.add_argument('out',type=Path);x=a.parse_args()
    r=build(x.archive);x.out.write_text(json.dumps(r,separators=(',',':')))
    print('Named banks',r['named_banks'],'unknown',r['unknown_banks'],'mono waves',r['mono_xma_waves'],'verified road acceleration',sum(bool(w['owners']) for w in r['waves']))
