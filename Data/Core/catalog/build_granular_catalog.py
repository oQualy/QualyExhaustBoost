"""Identify native continuous granular exhaust packets, not pop events.
Output contains only packet hashes. No original archive gets written."""
import argparse,collections,hashlib,json,mmap,struct,subprocess,tempfile,time
from pathlib import Path
from scan_catalog import layout,xma
from make_catalog import h,P
from rel_reader import j
from named_bank_index import query_offsets

MAP=json.loads(Path(__file__).with_name('layer_map.json').read_text())['banks']
BANKS={int(b,16):{int(w,16):k for w,k in v.items()} for b,v in MAP.items()}
OCC=collections.Counter(w for v in BANKS.values() for w in v)
CLASSES=collections.defaultdict(set)
for v in BANKS.values():
    for w,k in v.items():CLASSES[w].add(k)
def identify_bank(ids):
    # A complete, uniquely identifying combination can be valid even when
    # no individual wave ID is exclusive. Double T's two banks are examples.
    # Require all known IDs to agree and both engine and exhaust signatures.
    # Keep previously accepted bank signatures stable across upgrades.
    old=[b for b,v in BANKS.items() if len(v)>=3 and set(v)<=ids and any(OCC[x]==1 for x in v)]
    if len(old)==1:return old[0]
    if old:return None
    known=ids & OCC.keys()
    if len(known)<3:return None
    complete=[]
    for b,v in BANKS.items():
        if set(v)==known and len(v)>=3 and 'e' in v.values() and any(k in ('a','d','i') for k in v.values()):
            if all(CLASSES[w]=={k} for w,k in v.items()):complete.append(b)
    if len(complete)==1:return complete[0]
    if complete:return None
    # For incomplete signatures, require a unique candidate with at least
    # three known IDs, unanimous classification and both layer types.
    candidates=[]
    for b,v in BANKS.items():
        if not known<=v.keys():continue
        if not all(CLASSES[w]=={v[w]} for w in known):continue
        if not any(v[w]=='e' for w in known) or not any(v[w] in ('a','d','i') for w in known):continue
        candidates.append(b)
    return candidates[0] if len(candidates)==1 else None
def bank_from_path(path):
    p=path.lower().replace('\\','/').removesuffix('.awc')
    if 'sfx/' in p:p=p.split('sfx/',1)[1]
    p=p.removeprefix('/')
    possible={j(p)}
    if p.count('/')>1:possible.add(j('/'.join(p.split('/')[-2:])))
    hits=possible&BANKS.keys()
    return next(iter(hits)) if len(hits)==1 else None
def wave_ranges(buf,pos,streams):
    for sid,t in streams.items():
        if not xma(buf,pos,t):continue
        o,n=t[0x55]
        if n and not n%P:yield sid,pos+o,n
SUPER_BANKS={0xeb376b59,0xbfc35d96,0x8c6318d9,0x518d4bdc,0xe41199d1,0x85298ef1,0x8c49833a,0x2383a45d} # six supercars and verified shared engines
BUS_BANKS={0x0b1bf6eb,0x189b5b1e,0x978b230d,0xa4b838e5,0xa4bb98cf}
REFERENCE_BANKS={0x8c49833a,0x2383a45d} # Tempesta/Toros reference
BIKE_BANKS={0xc4f59bea,0x4d234b95} # Double T/FCR: exclusive owner graph
MODEL_BANKS=json.loads(Path(__file__).with_name('model_banks.json').read_text())
ROAD_BANKS={int(b,16) for m in MODEL_BANKS.values() for b in m['banks']}-BUS_BANKS-REFERENCE_BANKS-BIKE_BANKS
def road_signature(bank,streams):
    if bank not in ROAD_BANKS:return False
    ids=set(streams)
    if set(BANKS[bank])<=ids:return True
    known=ids & OCC.keys()
    # Missing optional streams are acceptable only if the observed IDs are
    # a unique graph match, all classifications unanimous, and both motor
    # and acceleration exhaust are present. Cross-stream collision pass remains.
    return (len(known)>=3 and identify_bank(ids)==bank
            and known<=BANKS[bank].keys()
            and all(CLASSES[w]=={BANKS[bank][w]} for w in known)
            and {'e','a'}<={BANKS[bank][w] for w in known})
def native_graph_matches(bank,streams):
    if bank not in BANKS:return False
    ids=set(streams);expected=set(BANKS[bank]);known=ids & OCC.keys()
    if expected<=ids:return True
    # Identity comes from a verified native archive entry, not an ID guess.
    # Raw ADATs can contain only exhaust a/d/i or another subset of a
    # complete REL graph. Require at least two corroborating known waves;
    # reject any known contradictory stream. No alias from another bank.
    return len(known)>=2 and known<=expected and bool(known)

def road_wave_owners(bank,streams,sid,native_bound=False):
    if native_bound and bank in ROAD_BANKS and native_graph_matches(bank,streams) and BANKS[bank].get(sid)=='a':
        return {bank}
    if road_signature(bank,streams) and BANKS[bank].get(sid)=='a':
        return {bank}
    # A bank may be identifiable only as a set of shared road signatures.
    # Require a complete matching graph, or unique acceleration wave plus
    # corroborating motor wave. No other usage classification is permitted.
    known=set(streams)&OCC.keys()
    if bank is not None or CLASSES[sid]!={'a'} or len(known)<2:return set()
    owners={b for b,v in BANKS.items() if sid in v}
    if not owners or not owners<=ROAD_BANKS:return set()
    matches={b for b in owners if known<=BANKS[b].keys()
             and any(BANKS[b][w]=='e' for w in known)
             and all(CLASSES[w]=={BANKS[b][w]} for w in known)}
    return matches
def all_mono_xma(buf,pos,streams):
    for sid,t in streams.items():
        if not {0x55,0x76}<=t.keys():continue
        o,n=t[0x76];o+=pos
        if n!=32 or buf[o+28]!=5 or buf[o+29]!=1:continue
        rate=struct.unpack_from('<H',buf,o+8)[0]
        if not 16000<=rate<=48000:continue
        start,size=t[0x55]
        if size and not size%P:yield sid,pos+start,size,rate
def measured_aliases():
    # Fingerprints from the supplied full extraction, verified by SHA-256.
    # Alias only an already independently identified, collision-free local
    # road packet; the table cannot introduce new PCM or override exclusions.
    path=Path(__file__).with_name('measured_owners.tsv')
    result={}
    if not path.is_file():return result
    with path.open(encoding='ascii') as f:
        if f.readline().strip()!='QUALY_MEASURED_OWNERS_V1':raise ValueError('invalid measured ownership table')
        for row in f:
            a,b,r=row.split();key,bank,rate=int(a,16),int(b,16),int(r)
            if bank not in ROAD_BANKS or not 16000<=rate<=48000:raise ValueError('invalid measured owner')
            prior,prate=result.setdefault(key,(set(),rate))
            if rate!=prate:raise ValueError('inconsistent measured packet rate')
            prior.add(bank)
    return result
def extend_road_owners(road,measured,native_keys=()):
    for key,(owners,rate) in road.items():
        if key in native_keys:continue
        candidate=measured.get(key)
        if candidate and candidate[1]==rate and owners & candidate[0]:
            road[key]=(owners|candidate[0],rate)
    return road
def measured_wave_owners(buf,o,n,rate,sid,measured):
    # Require unanimous REL acceleration classification, plus the complete
    # measured packet sequence (not an isolated fingerprint). Local full
    # archive collision checks still run against every non-eligible stream.
    if CLASSES[sid]!={'a'}:return set()
    allowed={b for b in ROAD_BANKS if BANKS[b].get(sid)=='a'}
    if not allowed:return set()
    count=0
    for q in range(o,o+n,P):
        packet=buf[q:q+P]
        if len(set(packet))<16:continue
        hit=measured.get(h(packet))
        if not hit or hit[1]!=rate:return set()
        allowed.intersection_update(hit[0])
        if not allowed:return set()
        count+=1
    return allowed if count>=2 else set()
def load_verified_waves():
    path=Path(__file__).with_name('verified_wave_owners.json')
    if not path.is_file():return {}
    report=json.loads(path.read_text())
    if report['named_banks']!=len(BANKS):raise ValueError('incomplete verified wave identity')
    result={}
    for row in report['waves']:
        sid,rate,digest=int(row['id'],16),row['rate'],row['sha256']
        owner={int(x,16) for x in row['owners']}
        if len(digest)!=64 or not 16000<=rate<=48000 or not owner<=ROAD_BANKS or any(BANKS[b].get(sid)!='a' for b in owner):raise ValueError('invalid verified wave')
        key=(sid,rate,digest)
        if key in result:raise ValueError('duplicate verified wave')
        identities={(int(b,16) if b is not None else None,c) for b,c in row['identities']}
        if any(b is not None and (b not in BANKS or BANKS[b].get(sid,'?')!=c) for b,c in identities):raise ValueError('invalid verified classes')
        result[key]=(owner,identities)
    return result
def add_granular_scope(road,data,per_bank,blocked):
    """Use locally collision-checked 32k granular acceleration bank ownership.
    A model association is added only for a packet with known road-only
    owners; reject unknown/boat/bus/reference or contradicting ownership.
    Existing native associations and explicit road exclusions win.
    """
    all_owners=collections.defaultdict(set)
    for b,kinds in per_bank.items():
        for key in kinds.get('a',()):
            if data.get(key)=='a':all_owners[key].add(b)
    added={}
    for key,owners in all_owners.items():
        if key not in road and key not in blocked and owners and owners<=ROAD_BANKS:
            added[key]=(owners,32000)
    road.update(added)
    return added

def scan(archive,extracted=None,cli=None):
    measured=measured_aliases()
    verified=load_verified_waves()
    verified_ids={(sid,rate) for sid,rate,_ in verified}
    def verified_hit(buf,sid,o,n,rate):
        return verified.get((sid,rate,hashlib.sha256(buf[o:o+n]).hexdigest())) if (sid,rate) in verified_ids else None
    def classified(buf,bank,streams,sid,o,n,rate,native_bound=False):
        hit=verified_hit(buf,sid,o,n,rate)
        if hit is None:return bank,BANKS.get(bank,{}).get(sid)
        identities=hit[1]
        if native_bound and not any(b==bank for b,c in identities):return None,None
        kinds={c for b,c in identities}
        if len(kinds)!=1 or '?' in kinds:return None,None
        banks={b for b,c in identities}
        return next(iter(banks)) if len(banks)==1 else (bank if native_bound else None),next(iter(kinds))
    def owners_for(buf,bank,streams,sid,o,n,rate,native_bound=False):
        hit=verified_hit(buf,sid,o,n,rate)
        if hit is not None:
                # Exact named native wave overrides the guessed raw-bank
                # association. The TOC (if verified) must still agree.
                return (hit[0] & {bank} if native_bound else set(hit[0])),True
        if bank is not None and (bank not in ROAD_BANKS or BANKS[bank].get(sid)!='a'):return set(),False
        primary=road_wave_owners(bank,streams,sid,native_bound)
        return primary or measured_wave_owners(buf,o,n,rate,sid,measured),native_bound
    desired={}; ambiguous=set(); exact_nonexhaust=set(); prefixes=set(); other=[]; stats=collections.Counter(); found=set(); exact=set(); per_bank=collections.defaultdict(lambda:collections.defaultdict(set))
    bike={}; bike_bad=set(); bike_prefixes=set(); bike_other=[]; bike_waves=collections.defaultdict(set); super_candidates=set(); nonsuper_packets=set(); body_candidates=set(); reference_or_unknown=set(); bus_keys=set(); road={}; road_bad=set(); road_prefixes=set(); road_other=[]; native_keys=set(); native_owners=collections.defaultdict(set)
    def register(buf,pos,streams,bank,source,native_bound=False):
        if bank in BANKS:
            found.add(bank)
            if source=='named':exact.add(bank)
        classes=BANKS.get(bank,{})
        # Two bus signatures are not globally unique. Only exact known
        # signature matches can be blocked without guessing individual wave IDs.
        exact_bus=[b for b in BUS_BANKS if bank is None and set(BANKS[b])==(set(streams)&OCC.keys())]
        bus_classes=BANKS[bank] if bank in BUS_BANKS else {w:k for b in exact_bus for w,k in BANKS[b].items()}
        if bus_classes:
            stats['bus_banks_seen']+=1
            for sid,o,n,rate in all_mono_xma(buf,pos,streams):
                if bus_classes.get(sid) not in ('a','d','i'):continue
                for q in range(o,o+n,P):
                    packet=buf[q:q+P]
                    if len(set(packet))>=16:bus_keys.add(h(packet))
        # For the two proven motorcycle-exclusive banks, the REL graph
        # establishes the exhaust layer even when the 0x5a granular tag
        # is absent or the native mono XMA rate is not 32 kHz.
        exact_bike=bank in BIKE_BANKS and set(BANKS[bank])<=streams.keys()
        for sid,o,n,rate in all_mono_xma(buf,pos,streams):
            wave_bank,k=classified(buf,bank,streams,sid,o,n,rate,native_bound)
            # New scoped road route: complete bank signature, proven acceleration
            # wave, actual mono XMA sample rate. No need for tag 0x5A.
            owners,exact_wave=owners_for(buf,bank,streams,sid,o,n,rate,native_bound)
            if wave_bank in BUS_BANKS and k in ('a','d','i'):
                for q in range(o,o+n,P):
                    packet=buf[q:q+P]
                    if len(set(packet))>=16:bus_keys.add(h(packet))
            if verified_hit(buf,sid,o,n,rate) is not None and k not in ('a','d','i') and CLASSES[sid]&{'a','d','i'}:
                for q in range(o,o+n,P):
                    packet=buf[q:q+P]
                    if len(set(packet))>=16:exact_nonexhaust.add(h(packet))
            if owners:
                for p in range(o,o+n,P):
                    packet=buf[p:p+P]
                    if len(set(packet))<16:continue
                    key=h(packet)
                    if exact_wave:
                        native_keys.add(key);native_owners[key].update(owners)
                    if key in road:
                        prior,prate=road[key]
                        if prate!=rate:road_bad.add(key)
                        owners_for_packet=prior|owners
                    else:owners_for_packet=set(owners)
                    road[key]=(owners_for_packet,rate);road_prefixes.add(packet[16:32])
            elif source=='raw':
                road_other.append((o,n))
                if exact_wave and 'a' in CLASSES[sid]:
                    for q in range(o,o+n,P):
                        packet=buf[q:q+P]
                        if len(set(packet))>=16:road_bad.add(h(packet))
            if not ((wave_bank in BIKE_BANKS and (exact_wave or exact_bike)) and k in ('a','d','i')):
                if source=='raw':bike_other.append((o,n))
                continue
            for p in range(o,o+n,P):
                packet=buf[p:p+P]
                if len(set(packet))<16:continue
                key=h(packet);value=(k,rate)
                if key in bike and bike[key]!=value:bike_bad.add(key)
                bike[key]=value;bike_prefixes.add(packet[16:32]);bike_waves[(wave_bank,sid)].add(key)
        for sid,o,n in wave_ranges(buf,pos,streams):
            rate=next((r for w,_,_,r in all_mono_xma(buf,pos,streams) if w==sid),0)
            wave_bank,k=classified(buf,bank,streams,sid,o,n,rate,native_bound)
            if k not in ('a','d','i') or not xma(buf,pos,streams[sid],True):
                # For archive, save ranges for collision pass. For extracted, handle later.
                if source=='raw':other.append((o,n))
                continue
            stats['waves_'+k]+=1
            for p in range(o,o+n,P):
                packet=buf[p:p+P]
                # No repeated padding/silence-only packets.
                if len(set(packet))<16:continue
                key=h(packet)
                if key in desired and desired[key]!=k:ambiguous.add(key)
                desired[key]=k;prefixes.add(packet[16:32]);per_bank[wave_bank if wave_bank is not None else bank if bank is not None else 0][k].add(key)
                if wave_bank in SUPER_BANKS and k=='a' and (verified_hit(buf,sid,o,n,rate) is not None or set(BANKS[wave_bank])<=streams.keys()):super_candidates.add(key)
                else:nonsuper_packets.add(key)
                if wave_bank in BANKS and wave_bank not in REFERENCE_BANKS|BIKE_BANKS|BUS_BANKS and k=='a' and (verified_hit(buf,sid,o,n,rate) is not None or set(BANKS[wave_bank])<=streams.keys()):body_candidates.add(key)
                else:reference_or_unknown.add(key)
    def read_named(root):
        files=[]
        for p in root.rglob('*.awc'):
            if p.is_symlink() or p.stat().st_size>32*1024*1024:continue
            b=p.read_bytes()
            if not b.startswith(b'ADAT'):continue
            info=layout(b,0)
            if not info:continue
            streams,_=info
            bank=bank_from_path(str(p.relative_to(root)))
            if bank is not None and not set(BANKS[bank])<=set(streams):bank=-1
            if bank is None:bank=identify_bank(set(streams))
            register(b,0,streams,bank,'named' if bank_from_path(str(p.relative_to(root)))==bank and bank is not None else 'extracted')
            files.append((p,bank))
        return files
    with tempfile.TemporaryDirectory(prefix='qualy-awc-') as td:
        root=Path(td)
        named_offsets,index_report=query_offsets(archive,cli,BANKS.keys())
        stats.update({k:v for k,v in index_report.items() if isinstance(v,int)})
        sources=[]
        if extracted:sources+=read_named(extracted)
        sources+=read_named(root)
        with archive.open('rb') as f,mmap.mmap(f.fileno(),0,access=mmap.ACCESS_READ) as mm:
            pos=0;gb=-1
            while True:
                pos=mm.find(b'ADAT',pos)
                if pos<0:break
                if pos//(1<<30)!=gb:
                    gb=pos//(1<<30);print(f'{gb} GiB | bancos continuos {len(found)}',flush=True)
                info=layout(mm,pos)
                if not info:pos+=4;continue
                streams,end=info;stats['parsed_banks']+=1
                named=named_offsets.get(pos)
                # Native TOC path identity plus corroborating complete REL graph.
                # Never infer the identity of a raw bank merely because a
                # manually named file has the same stream IDs.
                if native_graph_matches(named,streams):
                    bank=named;exact.add(bank);stats['native_named_banks']+=1
                else:
                    bank=identify_bank(set(streams)) if named is None else -1
                    if named is not None:stats['native_graph_mismatch']+=1
                register(mm,pos,streams,bank,'raw',native_bound=named is not None and bank==named)
                pos+=max(end,4)
            # Exclude motorcycle packets shared with any other mono XMA wave,
            # including other vehicle banks and the engine layer.
            if bike_prefixes:
                for o,n in bike_other:
                    for p in range(o,o+n,P):
                        if mm[p+16:p+32] in bike_prefixes:
                            key=h(mm[p:p+P])
                            if key in bike:bike_bad.add(key)
            if road_prefixes:
                for o,n in road_other:
                    for p in range(o,o+n,P):
                        if mm[p+16:p+32] in road_prefixes:
                            key=h(mm[p:p+P])
                            if key in road:road_bad.add(key)
            # Exclude packets shared with engine, pop or unrelated waves.
            for o,n in other:
                for p in range(o,o+n,P):
                    if mm[p+16:p+32] in prefixes:
                        key=h(mm[p:p+P])
                        if key in desired:ambiguous.add(key)
        for p,bank in sources:
            b=p.read_bytes();streams,_=layout(b,0);classes=BANKS.get(bank,{})
            if road_prefixes:
                for sid,o,n,rate in all_mono_xma(b,0,streams):
                    if owners_for(b,bank,streams,sid,o,n,rate)[0]:continue
                    for q in range(o,o+n,P):
                        if b[q+16:q+32] in road_prefixes:
                            key=h(b[q:q+P])
                            if key in road:road_bad.add(key)
            if bike_prefixes:
                for sid,o,n,rate in all_mono_xma(b,0,streams):
                    wave_bank,k=classified(b,bank,streams,sid,o,n,rate)
                    if wave_bank in BIKE_BANKS and k in ('a','d','i') and (verified_hit(b,sid,o,n,rate) is not None or set(BANKS[wave_bank])<=streams.keys()):continue
                    for q in range(o,o+n,P):
                        if b[q+16:q+32] in bike_prefixes:
                            key=h(b[q:q+P])
                            if key in bike:bike_bad.add(key)
            for sid,o,n in wave_ranges(b,0,streams):
                rate=next((r for w,_,_,r in all_mono_xma(b,0,streams) if w==sid),0)
                if classified(b,bank,streams,sid,o,n,rate)[1] in ('a','d','i') and xma(b,0,streams[sid],True):continue
                for q in range(o,o+n,P):
                    if b[q+16:q+32] in prefixes:
                        key=h(b[q:q+P])
                        if key in desired:ambiguous.add(key)
    data={key:k for key,k in desired.items() if key not in ambiguous and key not in bus_keys and key not in exact_nonexhaust}
    usable={f'{b:08x}':{k:len(keys & data.keys()) for k,keys in kinds.items()} for b,kinds in per_bank.items()}
    report={**stats,**index_report,'usable_packets_per_bank':usable,'banks':len(found),'named_banks':len(exact),'bank_ids':[f'{x:08x}' for x in sorted(found)],'packets':len(data),'excluded':len(ambiguous),'other_streams':len(other)}
    expected={(b,w) for b in BIKE_BANKS for w,k in BANKS[b].items() if k in ('a','d','i')}
    selected={w for w in expected if bike_waves.get(w) and not (bike_waves[w]&bike_bad)}
    # If a wave contains any ambiguous packet, leave its native gain intact.
    # Do not move a packet shared with a wave still using native gain.
    while selected:
        excluded=set().union(*(bike_waves[w] for w in expected-selected))
        remaining={w for w in selected if not (bike_waves[w]&excluded)}
        if remaining==selected:break
        selected=remaining
    keys=set().union(*(bike_waves[w] for w in selected))
    report['bike_waves_found']=sum(bool(bike_waves.get(w)) for w in expected)
    report['bike_waves_expected']=len(expected)
    report['bike_waves_routed']=len(selected)
    report['bike_packets']=len(keys)
    super_keys={key for key in super_candidates-nonsuper_packets if data.get(key)=='a'}
    report['super_packets']=len(super_keys)
    body_keys={key for key in body_candidates-reference_or_unknown if data.get(key)=='a'}
    report['body_packets']=len(body_keys)
    report['bus_packets']=len(bus_keys)
    road={k:v for k,v in road.items() if k not in road_bad and k not in bus_keys}
    for key in native_keys & road.keys():
        road[key]=(native_owners[key],road[key][1])
    road=extend_road_owners(road,measured,native_keys)
    bridged=add_granular_scope(road,data,per_bank,road_bad|bus_keys|exact_nonexhaust|ambiguous)
    report['local_granular_scope_packets']=len(bridged)
    report['granular_rejected_keys']=[f'{k:016x}' for k in sorted(ambiguous|bus_keys|exact_nonexhaust)]
    report['road_rejected_keys']=[f'{k:016x}' for k in sorted(road_bad|bus_keys)]
    report['road_packets']=len(road)
    report['road_banks']={f'{b:08x}':n for b,n in collections.Counter(b for owners,rate in road.values() for b in owners).items()}
    report['road_shared_packets']=sum(len(owners)>1 for owners,rate in road.values())
    road={k:(next(iter(owners)) if len(owners)==1 else tuple(sorted(owners)),rate) for k,(owners,rate) in road.items()}
    return data,report,{key:bike[key] for key in keys},selected,super_keys,body_keys,bus_keys,road
def main():
    ap=argparse.ArgumentParser();ap.add_argument('archive',type=Path);ap.add_argument('out',type=Path);ap.add_argument('--extracted',type=Path);ap.add_argument('--openrage',type=Path);a=ap.parse_args()
    if a.out.exists():ap.error('output exists')
    data,report,bike,selected,super_keys,body_keys,bus_keys,road=scan(a.archive,a.extracted,a.openrage)
    print(json.dumps(report,indent=2))
    if not data and not bike and not road:
        ap.error('No compatible exhaust bank confirmed.')
    a.out.write_text('QUALY_GRANULAR_V1\n'+''.join(f'{x:016x} {k}\n' for x,k in sorted(data.items())),encoding='ascii')
    if bike:
        a.out.with_name('bike.tsv').write_text('QUALY_BIKE_V1\n'+''.join(f'wave {b:08x}:{w:08x}\n' for b,w in sorted(selected))+''.join(f'{key:016x} {kind} {rate}\n' for key,(kind,rate) in sorted(bike.items())),encoding='ascii')
    a.out.with_name('super.tsv').write_text('QUALY_SUPER_V1\n'+''.join(f'{key:016x}\n' for key in sorted(super_keys)),encoding='ascii')
    a.out.with_name('body.tsv').write_text('QUALY_BODY_V1\n'+''.join(f'{key:016x}\n' for key in sorted(body_keys)),encoding='ascii')
    a.out.with_name('bus.tsv').write_text('QUALY_BUS_V1\n'+''.join(f'{key:016x}\n' for key in sorted(bus_keys)),encoding='ascii')
    a.out.with_name('road.tsv').write_text('QUALY_ROAD_V1\n'+''.join(f'model {m} {b}\n' for m,v in sorted(MODEL_BANKS.items()) for b in v['banks'] if int(b,16) in ROAD_BANKS)+''.join(f'{key:016x} {bank:08x} {rate}\n' for key,(owners,rate) in sorted(road.items()) for bank in ((owners,) if isinstance(owners,int) else owners)),encoding='ascii')
    a.out.with_suffix('.json').write_text(json.dumps(report,indent=2),encoding='ascii')
if __name__=='__main__':main()
