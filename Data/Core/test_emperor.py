"""Audit the stock G9->G168->G139->sound graph using the previously supplied RELs."""
import bisect,struct,json,sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).parent/'catalog'))
from rel_reader import parse,j
g=parse(Path(sys.argv[1]));s=parse(Path(sys.argv[2]))
fields={f['offset']:f for f in json.loads(Path(__file__).with_name('manifest.json').read_text())['wave_fields']}
def children(db,h):
 b,o,r,e,er=db;a,z=o[h]
 for p in er[bisect.bisect_left(er,a):bisect.bisect_left(er,z)]:
  i=struct.unpack_from('<I',b,p)[0]
  if i<len(e):yield p-a,*e[i]
def typ(db,h):return db[0][db[1][h][0]]
def visit(h):
 seen=set();q=[h]
 while q:
  k=q.pop()
  if k in seen or k not in s[1]:continue
  seen.add(k);q.extend(k for _,k,t in children(s,k) if t==2)
 return seen
for model,expected in [('emperor',13),('elegy',12),('double',15),('tempesta',13)]:
 h=j(model);assert typ(g,h)==9
 root=next(k for p,k,t in children(g,h) if p==12 and t==1);assert typ(g,root)==168
 rg=next(k for p,k,t in children(g,root) if t==1 and k in g[1] and typ(g,k)==139)
 got=set()
 for _,k,t in children(g,rg):
  if t==2 and k in s[1]:
   got.update(s[1][w][0]+40 for w in visit(k) if typ(s,w)==69)
 keep={o for o in got if o in fields and fields[o]['keep_gain']}
 assert len(keep)==expected,(model,keep)
 print(f'PASS: {model} ({h:08X}): {len(keep)} native gain fields reachable, {len(got)} total wave records.')
