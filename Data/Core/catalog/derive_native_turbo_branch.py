"""Trace actual turbo component configurations to their separate graph branches.
Read-only. Outputs metadata, not audio. Does not declare a gain-field offset.
"""
import argparse,bisect,collections,hashlib,json,struct
from pathlib import Path
from rel_reader import parse

def analyze(config,sounds):
    b,idx,_,ext,refs=parse(config)
    s,si,_,se,srefs=parse(sounds)
    if struct.unpack_from('<I',b)[0]!=581 or hashlib.sha256(s).hexdigest()!='6ee6638ac7f5b1ad308a6f6971500434b1f03272a02cf14daa3efe2ebd236a7d':
        raise ValueError('Unexpected REL edition')
    def edges(h):
        a,z=si[h]
        for q in srefs[bisect.bisect_left(srefs,a):bisect.bisect_left(srefs,z)]:
            i=struct.unpack_from('<I',s,q)[0]
            if i<len(se) and se[i][1]==2 and se[i][0] in si:
                yield se[i][0]
    def closure(roots):
        seen=set();todo=list(roots)
        while todo:
            h=todo.pop()
            if h in seen:continue
            seen.add(h);todo.extend(edges(h))
        return seen
    # Type 168 component table, turbo=JOAAT("turbo"), verified type 90 config.
    # Type 90 records have two sound refs, one null in this particular build.
    selected=set()
    for h,(a,z) in idx.items():
        if b[a]!=168:continue
        for q in refs[bisect.bisect_left(refs,a):bisect.bisect_left(refs,z)]:
            if q>=a+4 and struct.unpack_from('<I',b,q-4)[0]==0x63cb9f3e:
                i=struct.unpack_from('<I',b,q)[0]
                if i<len(ext) and ext[i][1]==1:selected.add(ext[i][0])
    turbo={h for h in selected if h in idx and b[idx[h][0]]==90}
    # Include all same-layout type-90 configurations, even those referenced via arrays.
    all_turbo={h for h,(a,z) in idx.items() if b[a]==90}
    if not turbo or len(all_turbo)!=40:raise ValueError('Unexpected turbo component layout')
    roots=set();null=0
    for h in all_turbo:
        a,z=idx[h];links={}
        for q in refs[bisect.bisect_left(refs,a):bisect.bisect_left(refs,z)]:
            i=struct.unpack_from('<I',b,q)[0]
            if i<len(ext) and ext[i][1]==2:links[q-a]=ext[i][0]
        if set(links)!={16,52} or not set(links.values())<=si.keys():raise ValueError('Unknown turbo record')
        roots.add(links[16]);null+=links[52]==0xe38fcf16
    graph=closure(roots)
    branches={h for h in graph if s[si[h][0]]==44}
    triggered=closure(branches)
    def wave(h):
        a,z=si[h]
        if s[a]==12 and z-a in (13,17,22) and s[z-3:z]==b'\0'*3:
            bank,w=struct.unpack_from('<II',s,z-11);return bank,w&0x1fffffff
    all_waves=collections.defaultdict(set)
    for h in si:
        k=wave(h)
        if k:all_waves[k].add(h)
    rows=[]
    for (bank,w),nodes in sorted(all_waves.items()):
        selected_nodes=nodes&triggered
        if selected_nodes:rows.append({'bank':f'{bank:08x}','wave':f'{w:08x}','branch_nodes':[f'{h:08x}' for h in sorted(selected_nodes)],'other_leaf_nodes':len(nodes-triggered)})
    return {'config_sha256':hashlib.sha256(b).hexdigest(),'sound_sha256':hashlib.sha256(s).hexdigest(),
            'turbo_configurations':len(all_turbo),'direct_component_configs':len(turbo),'null_secondary_sound_refs':null,
            'main_roots':len(roots),'type44_branches':len(branches),'branch_waves':rows,
            'qualification':'Graph membership only. Exact audible role and gain field still require verification.'}
if __name__=='__main__':
    a=argparse.ArgumentParser();a.add_argument('config',type=Path);a.add_argument('sounds',type=Path);a.add_argument('output',type=Path);x=a.parse_args()
    r=analyze(x.config,x.sounds);x.output.write_text(json.dumps(r,indent=2)+'\n')
    print(r['turbo_configurations'],r['null_secondary_sound_refs'],r['type44_branches'],len(r['branch_waves']))
