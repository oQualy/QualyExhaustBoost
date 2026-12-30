"""Inspect turbo-related native waves without assuming their codec or semantic identity."""
import argparse,json
from pathlib import Path
import build_pop_catalog as scanner
from named_bank_index import query_offsets

def inspect(archive,cli=None):
 m=json.loads(Path(__file__).with_name('turbo_map.json').read_text())
 bank=int(m['bank'],16)
 offsets,index=query_offsets(archive,cli,{bank})
 if not offsets:return {},{**index,'candidate_formats':[],'status':'native_bank_not_resolved'}
 inventory=[]
 old=(scanner.SIGNATURE,scanner.EXCLUSIVE)
 try:
  scanner.SIGNATURE={int(s,16) for s in m['signature']}
  scanner.EXCLUSIVE={int(s,16) for s in m['waves']}
  d,stats=scanner.scan(archive,set(offsets),inventory)
 finally:scanner.SIGNATURE,scanner.EXCLUSIVE=old
 # Merely sharing the suspected turbo variable does not prove blowoff.
 # Do not activate these candidates as a volume patch before identification.
 return {},{**index,**stats,'candidate_formats':inventory,'xma_candidates':len(d),'status':'acoustic_identity_unverified'}

def main():
 a=argparse.ArgumentParser();a.add_argument('archive',type=Path);a.add_argument('out',type=Path);a.add_argument('--openrage',type=Path);v=a.parse_args()
 d,stats=inspect(v.archive,v.openrage)
 v.out.write_text('QUALY_TURBO_V1\n',encoding='ascii')
 v.out.with_suffix('.json').write_text(json.dumps(stats,indent=2),encoding='utf8')
 print(json.dumps({**stats,'packets':len(d)}))
if __name__=='__main__':main()
