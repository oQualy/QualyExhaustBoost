"""Choose bounded profiles from measured original PCM and exact C++ DSP output."""
import json,sys,collections,math,statistics
from pathlib import Path
PROFILES=[(5,6,-10,.52,2.6),(7,6,-10,.54,2.8),(9,7,-12,.56,3.0),(6,8,-10,.55,2.9),(6,6,-7,.54,2.8),(4,5,-6,.52,2.6),(8,5,-7,.55,2.8),(5,8,-13,.55,2.9),(7,7,-9,.60,3.0),(5,6,-10,.60,3.0),(3,4,-6,.52,2.6),(6,9,-8,.57,3.0),(12,8,-12,.58,3.0),(10,9,-9,.58,3.0),(10,7,-15,.56,3.0),(8,10,-10,.58,3.0)]
PROTECTED={'d17325ba','fec58583','2383a45d','8c49833a'}
def sumdb(a,b):return 10*math.log10(10**(a/10)+10**(b/10))
def features(v):
 r=v[0];return (r,sumdb(v[3],v[4])-r,sumdb(v[7],v[8])-r,v[6]-r,sumdb(v[3],v[4]))
def rank(m):
 base=features(m[0]);r,b,h,p,absb=base
 # Improve weak body toward the approved reference without flattening
 # different vehicles into a common timbre. Do not boost already loud waves.
 target_r=r+min(1.4,max(0.,-6.8-r))
 target_b=b+min(3.0,max(0.,-2.4-b))
 target_h=h- min(1.3,max(0.,h+23.0))
 if h< -29:target_h=h+min(1.2,-29-h)
 target_p=p+min(.7,max(0.,-17-p))
 out=[]
 for k,v in m.items():
  if k<0:continue
  rr,bb,hh,pp,aa=features(v)
  if v[2] or v[1]>-1.0 or rr<r-.45 or rr>r+1.7 or bb<b-.65 or hh<h-2.7 or hh>h+2.1:
   out.append((1000.,k));continue
  # Body has priority, with bounded high-frequency clarity and peak control.
  # Penalize changing the approved reference curve when improvement is tiny.
  score=.65*(rr-target_r)**2+1.25*(bb-target_b)**2+.27*(hh-target_h)**2+.12*(pp-target_p)**2
  score+=.055*(abs(PROFILES[k][0]-5)+abs(PROFILES[k][1]-6)+abs(PROFILES[k][2]+10))
  out.append((score,k))
 return sorted(out)
def main(index,measurements,out):
 d=json.load(open(index));m=collections.defaultdict(dict)
 for l in open(measurements):
  k,i,*v=l.split();m[k][int(i)]=list(map(float,v))
 bank_scores=collections.defaultdict(list);waves=[]
 for row in d['rows']:
  if row['kind']!='a':continue
  a=m[row['key']];assert len(a)==len(PROFILES)+1
  r=rank(a);scores={k:s for s,k in r}
  protected=bool(PROTECTED&set(row['owners']))
  choice=0 if protected or scores[0]-r[0][0]<.12 else r[0][1]
  for bank in row['owners']:bank_scores[bank].append(scores)
  waves.append({**row,'profile':choice,'before':a[0],'after':a[choice],'original':a[-1]})
 banks={b:(0 if b in PROTECTED else min(range(len(PROFILES)),key=lambda k:statistics.mean(x[k] for x in scores))) for b,scores in bank_scores.items()}
 result={'profiles':PROFILES,'bank_profiles':banks,'waves':waves,'metrics':'RMS dBFS, peak dBFS, fullscale count, comparative first-order bands 20-100~ / 100-350 / 350-1000 / 1000-3000 / 3000-6000 / 6000+; not exact FFT band isolation.','source':'two user-provided collection ZIPs; 1024-sample DSP simulation; not in-game loudness'}
 Path(out).write_text(json.dumps(result,indent=2))
 print('waves',len(waves),'banks',len(banks),'profiles',collections.Counter(x['profile'] for x in waves))
 for b in ('48f18e30','63dda26d','85298ef1','e41199d1','fec58583'):
  w=[x for x in waves if b in x['owners']];print(b,banks[b],[(x['sid'],x['profile'],round(x['after'][0]-x['before'][0],2),round(features(x['after'])[4]-features(x['before'])[4],2)) for x in w])
if __name__=='__main__':main(*sys.argv[1:])
