"""Measure actual game-provided mono XMA waves offline (FFmpeg required)."""
import sys,struct,math,subprocess,array,json
from pathlib import Path
from zipfile import ZipFile
from scan_catalog import layout
from build_granular_catalog import BANKS,all_mono_xma
def chunk(tag,data):
 return tag+struct.pack('<I',len(data))+data+(b'\0' if len(data)%2 else b'')
def decode(b,t,rate,ffmpeg='ffmpeg'):
 o,n=t[0x55];f,l=t[0x76]
 samples=struct.unpack_from('<I',b,f)[0]
 if not 0<samples<=32_000_000:raise ValueError('sample count invalid')
 fmt=struct.pack('<HHIIHHH',0x166,1,rate,rate//4,2048,16,34)+struct.pack('<HIIIIIIIBBH',1,4,samples,2048,0,samples,0,0,0,4,n//2048)
 payload=b'WAVE'+chunk(b'fmt ',fmt)+chunk(b'data',b[o:o+n])
 result=subprocess.run([ffmpeg,'-v','error','-i','pipe:0','-f','s16le','-'],input=b'RIFF'+struct.pack('<I',len(payload))+payload,capture_output=True,check=True)
 pcm=array.array('h');pcm.frombytes(result.stdout)
 if sys.byteorder!='little':pcm.byteswap()
 return pcm
def measure(pcm,rate):
 if not pcm:return {}
 # First-order bands are comparative indicators, not calibrated FFT bands.
 cuts=(100,350,1000,5000);a=[1-math.exp(-2*math.pi*f/rate) for f in cuts];z=[0.]*4;power=[0.]*5;total=0.;peak=0.
 for x in pcm:
  x=x/32768
  for i in range(4):z[i]+=a[i]*(x-z[i])
  vals=(z[0],z[1]-z[0],z[2]-z[1],z[3]-z[2],x-z[3])
  for i,v in enumerate(vals):power[i]+=v*v
  total+=x*x;peak=max(peak,abs(x))
 db=lambda v:round(10*math.log10(max(v,1e-15)),2)
 n=len(pcm)
 return {'rms_dbfs':db(total/n),'peak_dbfs':db(peak**2),'bands_dbfs':[db(v/n) for v in power],'samples':n}
def analyze_zip(path):
 report=[]
 with ZipFile(path) as z:
  m=json.loads(z.read('report.json'))
  for bank in m['banks']:
   b=z.read(bank['file']);streams,_=layout(b,0)
   for sid,o,n,rate in all_mono_xma(b,0,streams):
    kind=BANKS[int(bank['bank'],16)].get(sid)
    if kind not in ('a','i','d'):continue
    try:metrics=measure(decode(b,streams[sid],rate),rate)
    except (ValueError,subprocess.CalledProcessError) as e:metrics={'error':str(e)}
    report.append({'bank':bank['bank'],'file':bank['file'],'wave':f'{sid:08x}','kind':kind,'rate':rate,**metrics})
 return report
if __name__=='__main__':print(json.dumps(analyze_zip(Path(sys.argv[1])),indent=2))
