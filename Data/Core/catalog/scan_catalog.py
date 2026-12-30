"""Read-only local archive scan. Output only packet fingerprints + numeric report."""
import argparse, collections, json, mmap, struct, time
from pathlib import Path
from qualy_awc import IDS, MASK
from make_catalog import pairs, h, P
KINDS={'exhaust_accel':'a','exhaust_decel':'d','exhaust_idle':'i'}
def load_map():
    m=json.loads(Path(__file__).with_name('layer_map.json').read_text())
    return {bank:{int(sid,16):k for sid,k in waves.items()} for bank,waves in m['banks'].items()}
BANKS=load_map()
BY_ID=collections.defaultdict(list)
for bank,waves in BANKS.items():
    for sid in waves:BY_ID[sid].append(bank)
def graph_layers(mm,pos,streams):
    # A single hash match is insufficient to establish a bank association.
    scores=collections.Counter(bank for sid in streams for bank in BY_ID.get(sid,()))
    candidates=[bank for bank,score in scores.items() if score>=2]
    if not candidates:return {}
    # All candidate graphs must agree on the class for any shared wave.
    classes=collections.defaultdict(set)
    for bank in candidates:
        for sid,k in BANKS[bank].items():
            if sid in streams:classes[sid].add(k)
    return {sid:next(iter(ks)) for sid,ks in classes.items()
            if len(ks)==1 and 'e' not in ks and xma(mm,pos,streams[sid],True)}

REV={v:k for k,v in IDS.items()}
def layout(mm, pos):
    if pos+16>len(mm): return
    flags,n,header=struct.unpack_from('<III',mm,pos+4)
    if flags&0xffff!=1 or not 1<=n<=4096 or not 16<=header<=1024*1024 or pos+header>len(mm):return
    p=pos+16+(4 if flags&0x400000 else 0)+(2*n if flags&0x10000 else 0)+(4*(n+1) if flags&0x200000 else 0)
    if p+4*n>pos+header:return
    ids=struct.unpack_from('<'+'I'*n,mm,p);p+=4*n
    if p+8*sum(x>>29 for x in ids)!=pos+header:return
    streams={}; intervals=[]; end=header
    for sid in ids:
        k=sid&MASK
        if k in streams:return
        tags={}
        for _ in range(sid>>29):
            x=struct.unpack_from('<Q',mm,p)[0];p+=8
            tag=x>>56;size=(x>>28)&0xfffffff;off=x&0xfffffff
            if tag in tags or off<header or pos+off+size>len(mm):return
            tags[tag]=(off,size)
            if size:intervals.append((off,off+size))
            end=max(end,off+size)
        streams[k]=tags
    intervals.sort()
    if any(e>s for (_,e),(s,_) in zip(intervals,intervals[1:])):return
    return streams,end
def xma(mm,pos,t,granular=False):
    if not {0x55,0x76}<=t.keys() or granular and 0x5a not in t:return False
    o,n=t[0x76];o+=pos
    return n==32 and mm[o+28]==5 and mm[o+29]==1 and struct.unpack_from('<H',mm,o+8)[0]==32000
def scan(path):
    wanted={}; excluded=set(); counts=collections.Counter(); offsets=[]; other=[]; signatures=set()
    with path.open('rb') as f,mmap.mmap(f.fileno(),0,access=mmap.ACCESS_READ) as mm:
        pos=0; last=-1; start=time.monotonic()
        while True:
            pos=mm.find(b'ADAT',pos)
            if pos<0:break
            gb=pos//(1024**3)
            if gb!=last:
                print(f'Leitura: {gb} / {len(mm)/(1024**3):.1f} GiB | bancos reconhecidos: {counts["eligible_banks"]}',flush=True);last=gb
            info=layout(mm,pos)
            if info is None:pos+=4;continue
            streams,end=info;counts['parsed_banks']+=1
            supported=graph_layers(mm,pos,streams)
            # Class map comes from original REL, including sport variants.
            if supported:
                counts['eligible_banks']+=1;offsets.append(pos)
            for sid,tags in streams.items():
                if not xma(mm,pos,tags):continue
                off,size=tags[0x55]; off+=pos
                if size<2*P or size%P:continue
                k=supported.get(sid)
                if not k:
                    other.append((off,size));continue
                if size>32*1024*1024:continue
                counts['layers_'+k]+=1
                raw=mm[off:off+size]
                for i,pair in enumerate(pairs(raw)):
                    if pair in wanted and wanted[pair]!=k:excluded.add(pair)
                    elif pair not in wanted:wanted[pair]=k
                    j=i*P
                    signatures.add((raw[j+16:j+32],raw[j+P+16:j+P+32]))
            # Do not mistake ADAT bytes in validated audio payloads for bank headers.
            pos+=max(end,4)
        print(f'Conferindo compartilhamento com {len(other)} streams XMA2 nao classificados como escape...',flush=True)
        # Cheap prefix filter before full FNV; exact same packet pair necessarily
        # shares these bytes. Excludes identical pairs found in other streams.
        for start_off,size in other:
            for off in range(start_off,start_off+size-P,P):
                if (mm[off+16:off+32],mm[off+P+16:off+P+32]) in signatures:
                    pair=(h(mm[off:off+P]),h(mm[off+P:off+2*P]))
                    if pair in wanted:excluded.add(pair)
    counts['other_xma_streams_checked']=len(other)
    counts['ambiguous_pairs_excluded']=len(excluded)
    catalog={p:k for p,k in wanted.items() if p not in excluded}
    return catalog,dict(counts),offsets,round(time.monotonic()-start,2)
def main():
    ap=argparse.ArgumentParser();ap.add_argument('archive',type=Path);ap.add_argument('output',type=Path);ap.add_argument('--min-banks',type=int,default=2);a=ap.parse_args()
    if not a.archive.is_file() or a.output.exists():ap.error('missing archive or output exists')
    cat,counts,offsets,seconds=scan(a.archive)
    if counts.get('eligible_banks',0)<a.min_banks or not cat:ap.error(f'insufficient coverage: {counts}, {len(cat)} pairs')
    a.output.write_text('QUALY_XMA_PAIRS_V1\n'+''.join(f'{x:016x} {y:016x} {k}\n' for (x,y),k in sorted(cat.items())),encoding='ascii')
    report={**counts,'pairs':len(cat),'elapsed_sec':seconds,'bank_offsets':offsets,'bytes':a.archive.stat().st_size,'mtime_ns':a.archive.stat().st_mtime_ns}
    a.output.with_suffix('.json').write_text(json.dumps(report,indent=2),encoding='utf8')
    print('Catalogo:',len(cat),'pares;',counts,'; segundos:',seconds,flush=True)
if __name__=='__main__':main()
