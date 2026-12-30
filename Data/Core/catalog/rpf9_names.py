"""Normalized RPF9 filename hash (MurmurHash3 x64/128 low half).
Format reference: Two-Play/openRAGE, crates/rage-rpf/src/rpf9/names.rs
85e5ebc2c3d642d0eebc99dc9b6434bdaabd5084.
Only short names are used; no archive access or game keys.
"""
MASK=(1<<64)-1
C1=0x87c37b91114253d5
C2=0x4cf5ad432745937f
def rol(x,n):return ((x<<n)|(x>>(64-n)))&MASK
def mix(x,c,d,n):return (rol(x*c&MASK,n)*d)&MASK
def fm(x):
    x^=x>>33;x=x*0xff51afd7ed558ccd&MASK
    x^=x>>33;x=x*0xc4ceb9fe1a85ec53&MASK
    return x^(x>>33)
def hash64(name):
    b=name.encode('ascii').lower().replace(b'\\',b'/').split(b'\0',1)[0]
    h1=h2=0
    for i in range(0,len(b)//16*16,16):
        x=int.from_bytes(b[i:i+8],'little');y=int.from_bytes(b[i+8:i+16],'little')
        h1^=mix(x,C1,C2,31);h1=((rol(h1,27)+h2)*5+0x52dce729)&MASK
        h2^=mix(y,C2,C1,33);h2=((rol(h2,31)+h1)*5+0x38495ab5)&MASK
    t=b[len(b)//16*16:]
    if len(t)>8:h2^=mix(int.from_bytes(t[8:],'little'),C2,C1,33)
    if t:h1^=mix(int.from_bytes(t[:8],'little'),C1,C2,31)
    n=len(b)&255;h1^=n;h2^=n;h1=(h1+h2)&MASK;h2=(h2+h1)&MASK
    return (fm(h1)+fm(h2))&MASK
if __name__=='__main__':
    assert hash64('a')==0x85555565f6597889
    assert hash64('sfx/core.resident')==0x9baeb739d689922e
    assert hash64('sfx/core.vehicles.engines')==0xc77eec9f45a6040c
    assert hash64('vehicles.extras.awc')==0x971d857f44febc1b
