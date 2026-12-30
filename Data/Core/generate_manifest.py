import sys,struct,collections,bisect,json,hashlib
from pathlib import Path
SHA='6ee6638ac7f5b1ad308a6f6971500434b1f03272a02cf14daa3efe2ebd236a7d'
def sha(x):return hashlib.sha256(x).hexdigest()
def read(b):
 u=lambda p:struct.unpack_from('<I',b,p)[0]
 assert u(0)==166
 p=8+u(4);p+=4+u(p);p+=4+u(p)
 n=u(p);p+=4;idx=dict(struct.iter_unpack('<II',b[p:p+n*8]));p+=8*n
 refs=[]
 for _ in range(3):
  n=u(p);p+=4;refs.append(set(struct.unpack_from('<'+'I'*n,b,p)));p+=4*n
 n=u(p);p+=4;ext=list(struct.iter_unpack('<II',b[p:p+8*n]));p+=8*n
 n=u(p);p+=4;eref=sorted(struct.unpack_from('<'+'I'*n,b,p));p+=4*n
 assert p==len(b)
 ends=sorted(set(idx.values())|{u(4)});lim=dict(zip(ends,ends[1:]))
 o={h:(s+8,lim[s]+8) for h,s in idx.items()}
 def children(a,z):
  for p in eref[bisect.bisect_left(eref,a):bisect.bisect_left(eref,z)]:
   r=u(p)
   if r<len(ext) and ext[r][1]==2 and ext[r][0] in o:yield p,ext[r][0]
 return o,refs,children
def build(b):
 assert sha(b)==SHA
 idx,refs,children=read(b)
 roots=set();parents={};uses=collections.defaultdict(set); all_refs=collections.defaultdict(set)
 for h,(a,z) in idx.items():
  if b[a]==21:
   for p,k in children(a,z):
    if p==z-4 and b[idx[k][0]]==67:roots.add(k)
  for p,k in children(a,z):
   if b[idx[k][0]]==69:all_refs[k].add(h)
 for root in roots:
  for p,k in children(*idx[root]):
   a,z=idx[k]
   if b[a]==68 and z-a>=27 and b[a+1:a+5]==b'\xaa'*4 and b[a+5]<=5 and z-a==19+8*b[a+18]:parents[k]=b[a+5]
 for h,l in parents.items():
  a,z=idx[h]
  for p,k in children(a,z):
   if p>=a+19 and (p-a-19)%8==0 and b[idx[k][0]]==69:uses[k].add(l)
 fields=[];counts=collections.Counter()
 for h,ls in uses.items():
  if not ls or not ls<={1,3,5}:continue
  if any(p not in parents or parents[p] not in (1,3,5) for p in all_refs[h]):continue
  a,z=idx[h]
  if z-a<43 or b[a+1:a+5]!=b'\xaa'*4 or a+5 not in refs[1]:continue
  v=struct.unpack_from('<h',b,a+40)[0]
  if not -1200<=v<=700:continue
  fields.append({'offset':a+40,'original':v,'layers':sorted(ls)})
  for l in ls:counts[l]+=1
 print('roots',len(roots),'parents',len(parents),'wave fields',len(fields),'layers',dict(counts))
 assert fields and all(x['offset']>=8 for x in fields)
 return sorted(fields,key=lambda x:x['offset'])
if __name__=='__main__':
 b=Path(sys.argv[1]).read_bytes();fields=build(b)
 prior=json.loads(Path(__file__).with_name('manifest.json').read_text())
 known=set(prior['known']);old_fields=prior['old_root_fields']
 assert not set(x['offset'] for x in fields)&set(x['offset'] for x in old_fields)
 # Preserve scope flags derived from the verified game-object graph in this
 # release. Refuse to silently discard them if the source field set differs.
 scope={f['offset']:f for f in prior['wave_fields']}
 if 'scope' in prior:
  assert set(scope)=={f['offset'] for f in fields}
  for f in fields:
   old=scope[f['offset']]
   assert f['original']==old['original'] and f['layers']==old['layers']
   f.update(keep_gain=old['keep_gain'],shared_boat=old['shared_boat'])
   if 'bus_shared' in old:f['bus_shared']=old['bus_shared']
   if 'bike_pcm' in old:f['bike_pcm']=old['bike_pcm']
   if 'bike_wave' in old:f['bike_wave']=old['bike_wave']
 manifest={'source':SHA,'size':len(b),'known':sorted(known),'wave_fields':fields,'old_root_fields':old_fields}
 if 'scope' in prior:manifest['scope']=prior['scope']
 if 'bus_scope' in prior:manifest['bus_scope']=prior['bus_scope']
 Path(__file__).with_name('manifest.json').write_text(json.dumps(manifest,separators=(',',':')))
