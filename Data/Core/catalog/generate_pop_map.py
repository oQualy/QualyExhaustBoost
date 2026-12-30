"""Derive the native alternate-branch wave sets from supplied stock DAT166."""
import sys,json,struct,bisect,hashlib,collections
from pathlib import Path
from rel_reader import parse
def derive(path):
 b,idx,refs,ext,eref=parse(path)
 assert hashlib.sha256(b).hexdigest()=='6ee6638ac7f5b1ad308a6f6971500434b1f03272a02cf14daa3efe2ebd236a7d'
 def children(h):
  a,z=idx[h]
  for p in eref[bisect.bisect_left(eref,a):bisect.bisect_left(eref,z)]:
   i=struct.unpack_from('<I',b,p)[0]
   if i<len(ext) and ext[i][1]==2 and ext[i][0] in idx:yield p-a,ext[i][0]
 def waves(root,expanded=False):
  q=[root];seen=set();out=set()
  while q:
   h=q.pop()
   if h in seen:continue
   seen.add(h);a,z=idx[h]
   if b[a]==12 and z-a==13:out.add(struct.unpack_from('<II',b,a+2))
   elif expanded and b[a]==12 and z-a in (17,22) and b[z-3:z]==b'\0'*3:out.add(struct.unpack_from('<II',b,z-11))
   q.extend(k for _,k in children(h))
  return out
 t=set();f=set();expanded=set();n=0
 for h,(a,z) in idx.items():
  if b[a]!=28 or z-a!=37 or struct.unpack_from('<I',b,a+29)[0]!=0x56048c52 or struct.unpack_from('<I',b,a+20)[0]!=0xe326fbea:continue
  c=list(children(h))
  if len(c)!=2 or [p for p,k in c]!=[12,16]:continue
  tw,fw=waves(c[0][1]),waves(c[1][1])
  assert fw<=tw
  if fw:n+=1;t|=tw;f|=fw;expanded|=waves(c[0][1],True)|waves(c[1][1],True)
 assert n==88 and len(t)==113 and len(f)==104 and len(t-f)==9,(n,len(t),len(f))
 assert {a for a,w in t}=={0xfcde8b62}
 allwaves={struct.unpack_from('<II',b,a+2) for a,z in idx.values() if b[a]==12 and z-a==13 and struct.unpack_from('<I',b,a+2)[0]==0xfcde8b62}
 mask=lambda pairs:sorted({f'{w&0x1fffffff:08x}' for a,w in pairs})
 all_expanded=set()
 for a,z in idx.values():
  if b[a]==12 and z-a in (13,17,22) and b[z-3:z]==b'\0'*3:all_expanded.add(struct.unpack_from('<II',b,z-11))
 bank=0xfcde8b62
 signature={w&0x1fffffff for k,w in all_expanded|allwaves if k==bank}
 target={w&0x1fffffff for k,w in expanded if k==bank}
 excluded={w&0x1fffffff for k,w in all_expanded if k!=bank}
 layers=json.loads(Path(__file__).with_name('layer_map.json').read_text())['banks']
 excluded|={int(w,16) for entries in layers.values() for w in entries}
 fmt=lambda ids:sorted(f'{w:08x}' for w in ids)
 return {'all_candidates':fmt(target), 'expanded_signature':fmt(signature), 'exclusive_ids':fmt(target-excluded), 'bank':'fcde8b62','branches':n,'dry_candidates':mask(f),'extra_branch_only':mask(t-f),'bank_signature':mask(allwaves)}
if __name__=='__main__':
 print(json.dumps(derive(Path(sys.argv[1])),indent=2))
