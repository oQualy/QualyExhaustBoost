"""Emit only fingerprints of the 36 verified type-44 branches reached from
native turbo configurations. Membership does not prove audible blowoff role.
No audio, executable or REL contents are distributed.
"""
import argparse, bisect, hashlib, struct
from pathlib import Path
from rel_reader import parse
from derive_native_turbo_branch import analyze

def fnv(data):
    h=0xcbf29ce484222325
    for v in data:h=((h^v)*0x100000001b3)&0xffffffffffffffff
    return h

def generate(config,sounds):
    report=analyze(config,sounds)
    c,ci,_,ce,_=parse(config)
    s,si,_,se,refs=parse(sounds)
    assert hashlib.sha256(c).hexdigest()=='4be33648f35b01a16078319e5d39a129c1c868fe2d95bed22282d814a250b143'
    roots={ce[struct.unpack_from('<I',c,a+16)[0]][0] for a,z in ci.values() if c[a]==90}
    def children(h):
        a,z=si[h]
        for p in refs[bisect.bisect_left(refs,a):bisect.bisect_left(refs,z)]:
            i=struct.unpack_from('<I',s,p)[0]
            if i<len(se) and se[i][1]==2 and se[i][0] in si:yield se[i][0]
    seen=set();todo=list(roots)
    while todo:
        h=todo.pop()
        if h not in seen:seen.add(h);todo.extend(children(h))
    branches={h for h in seen if s[si[h][0]]==44}
    keys=set()
    for h in branches:
        a,z=si[h];d=s[a:z];n=len(d)
        assert (n==135 and d[:2]==b'\x2c\x00') or (n==139 and d[:4]==b'\x2c\x09\x00\x08')
        keys.add((n,fnv(d)))
    assert len(keys)==len(branches)==report['type44_branches']==36
    for h,(a,z) in si.items():
        if h not in branches and s[a]==44:
            assert (z-a,fnv(s[a:z])) not in keys
    return sorted(keys)

def header(keys):
    return ('#pragma once\n#include <array>\n#include <cstdint>\n'
            '// Exact original metadata identities, NOT proof of sound role.\n'
            'namespace NativeBranch {\nstruct Key{unsigned length;uint64_t fingerprint;};\n'
            f'inline constexpr std::array<Key,{len(keys)}> keys={{{{\n'+
            ''.join(f' {{{n},0x{h:016x}ull}},\n' for n,h in keys)+'}};\n}\n')

if __name__=='__main__':
    p=argparse.ArgumentParser()
    p.add_argument('config',type=Path);p.add_argument('sounds',type=Path);p.add_argument('output',type=Path)
    a=p.parse_args();keys=generate(a.config,a.sounds);a.output.write_text(header(keys))
    print(f'PASS: {len(keys)} exact native branch identities, no collision with any other type-44 record')
