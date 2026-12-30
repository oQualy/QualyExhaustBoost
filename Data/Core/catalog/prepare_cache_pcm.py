"""Local offline test only; extracts authorized mono PCM into a private output directory."""
from pathlib import Path
import zipfile,hashlib,sys
from concurrent.futures import ThreadPoolExecutor
from scan_catalog import layout
from build_granular_catalog import all_mono_xma,load_verified_waves,MODEL_BANKS,BUS_BANKS
from analyze_reference import decode
if len(sys.argv)<3:raise SystemExit('usage: prepare_quality_pcm.py OUTPUT_DIR ORIGINAL_ZIP [ORIGINAL_ZIP ...]')
out=Path(sys.argv[1]);out.mkdir(parents=True,exist_ok=True);verified=load_verified_waves();jobs={};models={}
for model,v in MODEL_BANKS.items():
 for b in v['banks']:models.setdefault(int(b,16),[]).append(int(model,16))
for f in sys.argv[2:]:
 with zipfile.ZipFile(f) as z:
  for name in z.namelist():
   if not name.endswith('.awc'):continue
   b=z.read(name)
   try:streams,_=layout(b,0)
   except Exception:continue
   for sid,o,n,rate in all_mono_xma(b,0,streams):
    key=(sid,rate,hashlib.sha256(b[o:o+n]).hexdigest())
    owners,identities=verified.get(key,(set(),set()))
    if identities and all(k=='a' and bank is not None and bank not in BUS_BANKS for bank,k in identities):
     owners={bank for bank,k in identities}
    if owners and key not in jobs:jobs[key]=(b,streams[sid],owners)
def one(pair):
 (sid,rate,digest),(b,t,owners)=pair
 f=out/(digest+'.pcm')
 try:
  if not f.is_file():f.write_bytes(decode(b,t,rate).tobytes())
  if f.stat().st_size==0:return []
  return [(m,bank,rate,f) for bank in owners for m in (models.get(bank) or [0])]
 except Exception:return []
rows=[]
with ThreadPoolExecutor(max_workers=4) as e:
 for v in e.map(one,jobs.items()):rows.extend(v)
(out/'index.txt').write_text(''.join(f'{m:x} {b:x} {rate} {f}\n' for m,b,rate,f in rows))
print(len(jobs),'verified waves;',len(rows),'model-wave associations;',len({b for m,b,r,f in rows}),'banks;',len({m for m,b,r,f in rows}),'models')
