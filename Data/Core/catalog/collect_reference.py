"""Read only the four source banks necessary for an actual EQ comparison."""
import argparse,mmap,zipfile,json,sys
from pathlib import Path
from scan_catalog import layout
from build_granular_catalog import BANKS,identify_bank
TARGETS={0xd17325ba:'Elegy_Cypher',0xfec58583:'Elegy_Cypher',0x2383a45d:'Tempesta',0x8c49833a:'Tempesta'}
def collect(archive,out):
 found={};report=[]
 with archive.open('rb') as f,mmap.mmap(f.fileno(),0,access=mmap.ACCESS_READ) as mm:
  pos=0
  while True:
   pos=mm.find(b'ADAT',pos)
   if pos<0:break
   info=layout(mm,pos)
   if info is None:pos+=4;continue
   streams,end=info
   hits=[b for b in TARGETS if set(BANKS[b])<=streams.keys()]
   if len(hits)==1 and end<=32*1024*1024:
    bank=hits[0];actual=identify_bank(set(streams))
    if actual==bank or actual is None:
     exact=[b for b,v in BANKS.items() if set(v)==set(BANKS[bank])]
     ambiguous=actual is None and len(exact)>1
     if actual==bank or ambiguous:
      rank=(len(set(BANKS[bank])&streams.keys()),sum(1 for x in streams.values() if 0x55 in x),end)
      found.setdefault(bank,[]).append((rank,pos,end,ambiguous))
   pos+=max(end,4)
  if not found:raise ValueError('Nenhum dos quatro bancos foi localizado na leitura direta.')
  if out.exists():raise FileExistsError('O ZIP ja existe; escolha outro nome.')
  with zipfile.ZipFile(out,'x',zipfile.ZIP_DEFLATED,compresslevel=5) as z:
   for bank,items in sorted(found.items()):
    # Two bank names share the Tempesta signature; retain up to four candidates.
    items=sorted(items,reverse=True)[:4 if any(x[3] for x in items) else 1]
    for i,(_,pos,end,ambiguous) in enumerate(items):
     name=f'{TARGETS[bank]}_{bank:08x}'+(f'_candidate{i+1}' if ambiguous else '')+'.awc'
     z.writestr(name,mm[pos:pos+end])
     report.append({'bank':f'{bank:08x}','file':name,'bytes':end,'offset':pos,'ambiguous':ambiguous})
   z.writestr('report.json',json.dumps({'banks':report,'missing':[f'{b:08x}' for b in TARGETS if b not in found]},indent=2))
 return report
def main():
 p=argparse.ArgumentParser();p.add_argument('archive',type=Path,nargs='?');p.add_argument('out',type=Path,nargs='?',default=Path('Qualy-audio-referencia.zip'));a=p.parse_args()
 archive=a.archive
 if archive is None:
  value=input('Pasta do jogo ou caminho do audio.rpf: ').strip().strip('"')
  archive=Path(value)
  if archive.is_dir():archive=archive/'audio.rpf'
  if not archive.is_file() and archive.parent.parent.joinpath('audio.rpf').is_file():archive=archive.parent.parent/'audio.rpf'
 try:
  print('Lendo audio local (nenhum arquivo do jogo sera alterado)...')
  r=collect(archive,a.out)
  print(f'{len({x["bank"] for x in r})}/4 bancos; ZIP: {a.out.resolve()}')
 except (OSError,ValueError) as e:print('Nao foi possivel coletar:',e);return 1
 return 0
if __name__=='__main__':sys.exit(main())
