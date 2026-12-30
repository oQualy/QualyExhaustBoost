"""Local test only: create a temporary fixture from an authorized original bank.
Do not distribute the fixture, which includes original Opus packet bytes."""
import argparse,struct
from pathlib import Path
from build_opus_pop_pairs import build,fingerprint
from build_dumpvalve_catalog import build as build_dump
from inspect_effects_opus import packets
from scan_catalog import layout

def main():
    cli=argparse.ArgumentParser()
    cli.add_argument('bank',type=Path)
    cli.add_argument('rel',type=Path)
    cli.add_argument('out',type=Path)
    a=cli.parse_args()
    p,_,_=build(a.bank)
    d,r,_,_=build_dump(a.rel,a.bank)
    p=set(p);d={(x,y):w for x,y,w in d};r={w:h for h,w in r}
    b=a.bank.read_bytes();streams,_=layout(b,0)
    pp=dd=None;root=0
    for tags in streams.values():
        if not {0x55,0x76}<=tags.keys():continue
        f,l=tags[0x76];fmt=b[f:f+l]
        if len(fmt)!=32 or fmt[28]!=11 or fmt[29]!=1:continue
        o,n=tags[0x55];pk=list(packets(b[o:o+n]))
        for x,y in zip(pk,pk[1:]):
            k=fingerprint(x),fingerprint(y)
            if pp is None and k in p:pp=(x,y)
            if dd is None and k in d:dd=(x,y);root=r[d[k]]
        if pp and dd:break
    if not pp or not dd:raise ValueError('Known packet pairs not found')
    a.out.write_bytes(struct.pack('<I',root)+b''.join(struct.pack('<H',len(x))+x for x in (*pp,*dd)))

if __name__=='__main__':main()
