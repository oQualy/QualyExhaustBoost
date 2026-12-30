"""Generate numeric packet ownership from the already supplied AWC collection.
The deployed loader must independently require matching locally collision-checked
road or granular packets before admitting any of these associations.
"""
import argparse,collections,hashlib,json,zipfile
from pathlib import Path
from scan_catalog import layout
from build_granular_catalog import BANKS,ROAD_BANKS,all_mono_xma
from make_catalog import h,P
def build(paths,summary):
 report={r['file']:r for r in summary['banks'] if r['kind']=='exhaust'}
 wanted=collections.defaultdict(set);bad=set();rates={}
 for fn in paths:
  with zipfile.ZipFile(fn) as z:
   for name in sorted(set(z.namelist())&report.keys()):
    row=report[name];b=z.read(name)
    assert hashlib.sha256(b).hexdigest()==row['sha256']
    info=layout(b,0);assert info
    streams,_=info
    candidate={int(x,16) for x in row['candidate_banks']}
    for sid,o,n,rate in all_mono_xma(b,0,streams):
     classes={BANKS[k][sid] for k in candidate if sid in BANKS[k]}
     # Entire known graph set must agree on acceleration classification.
     matching={k for k in candidate if BANKS[k].get(sid)=='a'}
     okay=classes=={'a'} and matching and matching<=ROAD_BANKS
     for q in range(o,o+n,P):
      pkt=b[q:q+P]
      if len(set(pkt))<16:continue
      key=h(pkt)
      if not okay:bad.add(key);continue
      if key in rates and rates[key]!=rate:bad.add(key)
      rates[key]=rate;wanted[key].update(matching)
 return {k:(rates[k],v) for k,v in wanted.items() if k not in bad}
def main():
 a=argparse.ArgumentParser();a.add_argument('summary',type=Path);a.add_argument('output',type=Path);a.add_argument('zip',nargs='+',type=Path);x=a.parse_args()
 d=build(x.zip,json.loads(x.summary.read_text()))
 x.output.write_text('QUALY_MEASURED_OWNERS_V1\n'+''.join(f'{k:016x} {bank:08x} {rate}\n' for k,(rate,owners) in sorted(d.items()) for bank in sorted(owners)),encoding='ascii')
 print('packets',len(d),'bank owners',len(set().union(*(v[1] for v in d.values()))),'Drafter packets',sum(0x20a94e6c in v[1] for v in d.values()))
if __name__=='__main__':main()
