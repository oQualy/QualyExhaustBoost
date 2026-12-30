"""Numeric-only analysis of user-provided vehicles.extras bank. No audio is distributed."""
import argparse,collections,ctypes as c,hashlib,json,math,struct
from pathlib import Path
from scan_catalog import layout
def packets(data):
    if len(data)%2048:raise ValueError('misaligned Opus units')
    for off in range(0,len(data),2048):
        unit=data[off:off+2048];i=0
        while i+2<=len(unit):
            n=struct.unpack_from('<H',unit,i)[0];i+=2
            if not n:break
            if i+n>len(unit):raise ValueError('truncated Opus packet')
            yield unit[i:i+n];i+=n
def hash_packet(p):return hashlib.sha256(p).hexdigest()
def db(values):
    return round(10*math.log10(max(1e-20,sum(x*x for x in values)/max(1,len(values)))),2)
def decode(pk,channels,count):
    lib=c.CDLL('libopus.so.0')
    lib.opus_decoder_create.argtypes=[c.c_int,c.c_int,c.POINTER(c.c_int)];lib.opus_decoder_create.restype=c.c_void_p
    lib.opus_decode_float.argtypes=[c.c_void_p,c.c_char_p,c.c_int,c.POINTER(c.c_float),c.c_int,c.c_int];lib.opus_decode_float.restype=c.c_int
    lib.opus_decoder_destroy.argtypes=[c.c_void_p]
    err=c.c_int();dec=lib.opus_decoder_create(48000,channels,c.byref(err))
    if not dec or err.value:raise ValueError('decoder')
    pcm=[];out=(c.c_float*(5760*channels))()
    try:
        for p in pk:
            n=lib.opus_decode_float(dec,p,len(p),out,5760,0)
            if n<0:raise ValueError('invalid Opus')
            pcm.extend(out[:n*channels])
    finally:lib.opus_decoder_destroy(dec)
    pcm=pcm[312*channels:312*channels+count]
    if len(pcm)!=count:raise ValueError('sample count mismatch')
    return pcm
def inspect(path):
    b=path.read_bytes();streams,end=layout(b,0)
    if end!=len(b):raise ValueError('unexpected AWC size')
    m=json.loads(Path(__file__).with_name('turbo_map.json').read_text());p=json.loads(Path(__file__).with_name('pop_map.json').read_text())
    turbo={int(x,16) for x in m['waves']};pop={int(x,16) for x in set(p['dry_candidates'])&set(p['exclusive_ids'])}
    data={};owners=collections.defaultdict(set);formats=collections.Counter()
    for sid,t in streams.items():
        if not {0x55,0x76}<=t.keys():continue
        o,n=t[0x55];f,l=t[0x76];fmt=b[f:f+l]
        if len(fmt)!=32:continue
        codec,channels=fmt[28:30];formats[codec]+=1
        if codec!=11 or channels not in (1,2):continue
        pk=list(packets(b[o:o+n]));data[sid]=(pk,channels,struct.unpack_from('<I',fmt)[0])
        for packet in pk:owners[hash_packet(packet)].add(sid)
    result={}
    for name,candidates in [('turbo_variable',turbo),('dry_pop_graph',pop)]:
        rows=[]
        for sid in sorted(candidates&data.keys()):
            pk,ch,n=data[sid];pcm=decode(pk,ch,n);span=4800*ch
            env=[db(pcm[i:i+span]) for i in range(0,len(pcm),span) if len(pcm[i:i+span])>=span//2]
            rows.append({'wave':f'{sid:08x}','channels':ch,'samples':n,'packets':len(pk),'max_packet_bytes':max(map(len,pk)),'rms_dbfs':db(pcm),'peak':round(max(map(abs,pcm)),6),'envelope_dbfs':env,'exclusive_packets_in_this_bank':sum(owners[hash_packet(x)]<={sid} for x in pk),'cross_effect_packets':sum(not owners[hash_packet(x)]<=candidates for x in pk)})
        result[name]=rows
    return {'sha256':hashlib.sha256(b).hexdigest(),'streams':len(streams),'codecs':dict(formats),'scope':'bank-local collision checks and offline decode; no acoustic classification or in-game gain proof',**result}
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('bank',type=Path);p.add_argument('report',type=Path);a=p.parse_args();r=inspect(a.bank);a.report.write_text(json.dumps(r,indent=2));print(r['streams'],r['codecs'], 'turbo variable',len(r['turbo_variable']),'dry pop graph',len(r['dry_pop_graph']))
