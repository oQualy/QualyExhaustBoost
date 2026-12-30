"""Trace stock DAT166 turbo-variable paths, excluding known pop/continuous waves."""
import sys,json,struct,bisect,hashlib
from pathlib import Path
from rel_reader import parse
def derive(path):
 b,idx,_,ext,eref=parse(path)
 assert hashlib.sha256(b).hexdigest()=='6ee6638ac7f5b1ad308a6f6971500434b1f03272a02cf14daa3efe2ebd236a7d'
 def kids(h):
  a,z=idx[h]
  for p in eref[bisect.bisect_left(eref,a):bisect.bisect_left(eref,z)]:
   i=struct.unpack_from('<I',b,p)[0]
   if i<len(ext) and ext[i][1]==2 and ext[i][0] in idx:yield ext[i][0]
 def typ(h):return b[idx[h][0]]
 paths={}
 for h,(a,z) in idx.items():
  if typ(h)!=30 or struct.pack('<I',0x2e053e74) not in b[a:z] or struct.pack('<I',0x5ecf02f8) in b[a:z]:continue
  for q in kids(h):
   if typ(q)!=31:continue
   for r in kids(q):
    if typ(r)!=6:continue
    for s in kids(r):
     if typ(s)!=12:continue
     x,y=idx[s]
     if y-x!=13:continue
     bank,w=struct.unpack_from('<II',b,x+2)
     if bank==0xfcde8b62:paths.setdefault(w&0x1fffffff,[]).append([f'{k:08x}' for k in [h,q,r,s]])
 p=json.loads(Path(__file__).with_name('pop_map.json').read_text())
 blocked={int(x,16) for x in p['all_candidates']}
 layers=json.loads(Path(__file__).with_name('layer_map.json').read_text())['banks']
 blocked|={int(w,16) for entries in layers.values() for w in entries}
 for a,z in idx.values():
  if b[a]==12 and z-a in (13,17,22) and b[z-3:z]==b'\0'*3:
   bank,w=struct.unpack_from('<II',b,z-11)
   if bank!=0xfcde8b62:blocked.add(w&0x1fffffff)
 out={f'{w:08x}':x for w,x in paths.items() if w not in blocked}
 return {'bank':'fcde8b62','variable':'2e053e74','signature':p['expanded_signature'],'waves':sorted(out),'paths':out,'note':'Turbo-variable related candidates; blowoff identity not acoustically verified.'}
if __name__=='__main__':print(json.dumps(derive(Path(sys.argv[1])),indent=2))
