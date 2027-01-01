"""Qualy profile manager: preserves the first backup and the working plugin."""
import configparser,hashlib,json,os,re,shutil,subprocess,sys,tempfile,struct,mmap
from pathlib import Path
try:
 from ui import tr
except ImportError:
 def tr(s):return s
HERE=Path(__file__).resolve().parent
DEFAULT=''
def digest(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def prompt(label,default=''):return input(f'{label} [{default}]: ').strip().strip('"') or default
def atomic_write(p,b):
 p.parent.mkdir(parents=True,exist_ok=True)
 tmp=p.with_name(p.name+'.qualy-tmp')
 try:tmp.write_bytes(b);os.replace(tmp,p)
 finally:
  if tmp.exists():tmp.unlink()
def config(old,section,values):
 bom=b'\xef\xbb\xbf' if old.startswith(b'\xef\xbb\xbf') else b''
 text=old[len(bom):].decode('utf-8')
 nl='\r\n' if '\r\n' in text else '\n'
 pattern=re.compile(r'(?im)^\['+re.escape(section)+r'\][ \t]*\r?\n(?s:.*?)(?=^\[[^\r\n]+\][ \t]*\r?$|\Z)')
 matches=list(pattern.finditer(text))
 if len(matches)>1:raise ValueError(tr('Duplicate INI section: ')+section)
 block='['+section+']'+nl+''.join(f'{k}={v}'+nl for k,v in values.items())+nl
 if matches:
  match=matches[0];text=text[:match.start()]+block+text[match.end():]
 else:text=text+('' if not text or text.endswith('\n') else nl)+nl+block
 return bom+text.encode('utf-8')
def restore(root,backup,manifest,force=False):
 errors=[]
 for name,entry in manifest.items():
  path=root/name
  try:
   if not force and ((entry['prior'] is None and not path.exists()) or (path.is_file() and digest(path)==entry['prior'])):continue
   if not force and ((entry['installed'] is None and path.exists()) or (entry['installed'] is not None and (not path.is_file() or digest(path)!=entry['installed']))):
    errors.append(name+' changed after installation; preserved');continue
   if entry['prior'] is None:
    if path.exists():path.unlink()
   else:
    data=(backup/name).read_bytes()
    if hashlib.sha256(data).hexdigest()!=entry['prior']:raise ValueError('corrupt backup')
    atomic_write(path,data)
  except Exception as e:errors.append(name+': '+str(e))
 return errors
def install(root,backup,manifest,files):
 if backup.exists():raise ValueError('An installation backup already exists; restore it before reinstalling.')
 backup.mkdir(parents=True)
 written={}
 try:
  for name,b in files.items():
   p=root/name;old=digest(p) if p.exists() else None
   if old:
    dest=backup/name;dest.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(p,dest)
    if digest(dest)!=old:raise ValueError('backup mismatch: '+name)
   manifest[name]={'prior':old,'installed':hashlib.sha256(b).hexdigest() if b is not None else None}
  atomic_write(backup/'manifest.json',json.dumps(manifest,indent=2).encode())
  for name,b in files.items():
   written[name]=manifest[name]
   if b is None:
    if (root/name).exists():(root/name).unlink()
   else:
    atomic_write(root/name,b)
    if digest(root/name)!=manifest[name]['installed']:raise ValueError('verification failed: '+name)
 except Exception:
  failures=restore(root,backup,written,True)
  if not failures:shutil.rmtree(backup)
  else:print('Partial rollback:',failures)
  raise

REL='mods/audio/config/sounds_common.dat166.rel'
PLUGIN='plugins/ShiftPopBang.asi'
INI='plugins/ShiftPopBang.ini'
WAVE='plugins/QualyWaveGain.asi'
def patch_rel(data,gain,m,bike=()):
 if not 0<=gain<=8:raise ValueError(tr("Gain out of range: 0-8 dB."))
 if len(data)!=m['size'] or hashlib.sha256(data).hexdigest() not in m['known']:raise ValueError(tr('Unrecognized DAT166; no changes made.'))
 out=bytearray(data)
 for x in m['wave_fields']:
  off=x['offset'];v=x['original']
  if struct.unpack_from('<h',data,off)[0]!=v:raise ValueError(tr('Wave field mismatch.'))
  struct.pack_into('<h',out,off,min(v+gain*100,1800) if x.get('keep_gain',True) and not x.get('bus_shared',False) and x.get('bike_wave') not in bike else v)
 # Normalize the old, unproven root gain attempts; do not touch any other REL field.
 for x in m['old_root_fields']:
  struct.pack_into('<h',out,x['offset'],x['original'])
 return bytes(out)
PROFILES={'1':('Gentle',3),'2':('Sport',5),'3':('Strong',8)}
OUTPUT_TARGET_DB={3:3,5:5,8:9}
DSP_INI='plugins/QualyDSP/QualyDSP.ini'
DSP='plugins/QualyDSP.asi'
PAIR='plugins/QualyDSP/catalog.tsv'
GRAIN='plugins/QualyDSP/granular.tsv'
BIKE='plugins/QualyDSP/bike.tsv'
SUPER='plugins/QualyDSP/super.tsv'
BODY='plugins/QualyDSP/body.tsv'
BUS='plugins/QualyDSP/bus.tsv'
ROAD='plugins/QualyDSP/road.tsv'
POP='plugins/QualyDSP/pop.tsv'
TURBO='plugins/QualyDSP/turbo.tsv'
ALLOWED={REL,PLUGIN,INI,WAVE,DSP_INI,DSP,PAIR,GRAIN,BIKE,SUPER,BODY,BUS,ROAD,POP,TURBO}
def sha(data):return hashlib.sha256(data).hexdigest()
def manifest_path(backup):return backup/'manifest.json'
def read_manifest(backup):
 manifest=json.loads(manifest_path(backup).read_text(encoding='utf-8'))
 if not isinstance(manifest,dict) or REL not in manifest or not set(manifest)<=ALLOWED:raise ValueError('Invalid backup manifest; nothing changed.')
 for name,entry in manifest.items():
  if set(entry)!={'prior','installed'} or any(v is not None and (not isinstance(v,str) or not re.fullmatch('[0-9a-f]{64}',v)) for v in entry.values()):raise ValueError('Invalid backup entry.')
  if entry['prior'] is not None and (not (backup/name).is_file() or digest(backup/name)!=entry['prior']):raise ValueError('Missing or mismatched backup: '+name)
 return manifest
def read_gain(data,m):
 if len(data)!=m['size']:return None
 for x in m['old_root_fields']:
  if struct.unpack_from('<h',data,x['offset'])[0]!=x['original']:return None
 for gain in range(13):
  for scoped in (True,False):
   def field_ok(x):
    v=x['original'];cur=struct.unpack_from('<h',data,x['offset'])[0]
    target=min(v+gain*100,1800) if not scoped or x.get('keep_gain',True) else v
    return cur==target or (scoped and (x.get('bike_pcm',False) or x.get('bus_shared',False)) and cur==v)
   if all(field_ok(x) for x in m['wave_fields']):return gain
 return None
def wave_only(data,gain,m,bike=()):
 if not 0<=gain<=8:raise ValueError(tr('8 dB base profile limit.'))
 if read_gain(data,m) is None:raise ValueError(tr('Current gain does not match a known version.'))
 out=bytearray(data)
 for x in m['wave_fields']:struct.pack_into('<h',out,x['offset'],min(x['original']+gain*100,1800) if x.get('keep_gain',True) and not x.get('bus_shared',False) and x.get('bike_wave') not in bike else x['original'])
 return bytes(out)
def profile_status(root,backup,m):
 if not manifest_path(backup).is_file():return 'Not installed'
 target=root/REL
 if not target.is_file():return 'Override missing'
 try:
  manifest=read_manifest(backup)
  data=target.read_bytes()
  if sha(data)!=manifest[REL]['installed']:return 'File modified externally'
  gain=read_gain(data,m)
  if gain==0 and (root/DSP_INI).is_file():
   c=configparser.ConfigParser(interpolation=None);c.read_string((root/DSP_INI).read_text(encoding='utf-8-sig'))
   if c.getboolean('NativeInstance','Enabled',fallback=False):
    gain=c.getint('VehicleEQ','ProfileGainDb',fallback=0)
  return f'+{gain} dB' if gain is not None else 'Unknown profile'
 except (OSError,ValueError,KeyError,configparser.Error):return 'Backup error'
def recover_pending(root,backup):
 journal=backup/'profile-pending.json'
 if not journal.exists():return
 j=json.loads(journal.read_text())
 manifest=read_manifest(backup)
 target=root/REL
 old,new=j['old'],j['new']
 if not all(isinstance(x,str) and re.fullmatch('[0-9a-f]{64}',x) for x in (old,new)) or manifest[REL]['installed'] not in (old,new):raise ValueError('Previous transaction uncertain; backup preserved.')
 current=digest(target)
 if current not in (old,new):raise ValueError('Override changed during a transaction; backup preserved.')
 manifest[REL]['installed']=current
 atomic_write(manifest_path(backup),json.dumps(manifest,indent=2).encode())
 journal.unlink()
def switch_profile(root,backup,gain,m,bike=()):
 recover_pending(root,backup)
 manifest=read_manifest(backup)
 path=root/REL;old=path.read_bytes()
 if sha(old)!=manifest[REL]['installed']:raise ValueError('DAT166 modified externally; not overwritten.')
 data=wave_only(old,gain,m,bike)
 if data==old:return False
 j={'old':sha(old),'new':sha(data)}
 journal=backup/'profile-pending.json'
 atomic_write(journal,json.dumps(j).encode())
 try:
  atomic_write(path,data)
  if digest(path)!=j['new']:raise ValueError('New profile verification failed.')
  manifest[REL]['installed']=j['new']
  atomic_write(manifest_path(backup),json.dumps(manifest,indent=2).encode())
 except Exception:
  # Keep the journal: either hash is recoverable on the next operation.
  raise
 journal.unlink()
 return True
def recover_flame_pending(root,backup):
 journal=backup/'flames-pending.json'
 if not journal.exists():return
 j=json.loads(journal.read_text())
 manifest=read_manifest(backup)
 old,new=j['old'],j['new']
 if not all(isinstance(x,str) and re.fullmatch('[0-9a-f]{64}',x) for x in (old,new)) or manifest[PLUGIN]['installed'] not in (old,new):raise ValueError('Flame transaction uncertain; backup preserved.')
 current=digest(root/PLUGIN)
 if current not in (old,new):raise ValueError('ASI changed during update; preserved.')
 manifest[PLUGIN]['installed']=current
 atomic_write(manifest_path(backup),json.dumps(manifest,indent=2).encode())
 journal.unlink()
def replace_flame_plugin(root,backup,new):
 recover_flame_pending(root,backup)
 manifest=read_manifest(backup)
 path=root/PLUGIN
 old=path.read_bytes()
 if sha(old)!=manifest[PLUGIN]['installed']:raise ValueError('Current ShiftPopBang modified externally; preserved.')
 if sha(old)==sha(new):return False
 journal=backup/'flames-pending.json'
 atomic_write(journal,json.dumps({'old':sha(old),'new':sha(new)}).encode())
 atomic_write(path,new)
 if digest(path)!=sha(new):raise ValueError('ASI verification failed.')
 manifest[PLUGIN]['installed']=sha(new)
 atomic_write(manifest_path(backup),json.dumps(manifest,indent=2).encode())
 journal.unlink()
 return True
def granular_original(old):
 # Preserve every other INI section, including [DSP] legacy pop processing.
 bom=b'\xef\xbb\xbf' if old.startswith(b'\xef\xbb\xbf') else b''
 text=old[len(bom):].decode('utf-8')
 newline='\r\n' if '\r\n' in text else '\n'
 pattern=re.compile(r'(?im)^\[Granular\][ \t]*\r?\n(?s:.*?)(?=^\[[^\r\n]+\][ \t]*\r?$|\Z)')
 matches=list(pattern.finditer(text))
 if len(matches)>1:raise ValueError(tr('Duplicate Granular INI section; unchanged.'))
 if not matches:
  text=text.rstrip('\r\n')+newline+newline+'[Granular]'+newline+'Profile=Original'+newline
 else:
  match=matches[0];section=match.group()
  profile=re.compile(r'(?im)^([ \t]*Profile[ \t]*=)[^\r\n]*')
  if len(profile.findall(section))>1:raise ValueError(tr('Duplicate granular profile; unchanged.'))
  if profile.search(section):section=profile.sub(lambda m:m[1]+'Original',section,count=1)
  else:
   pos=section.find('\n')+1;section=section[:pos]+'Profile=Original'+newline+section[pos:]
  text=text[:match.start()]+section+text[match.end():]
 return bom+text.encode('utf-8')
def granular_exists(root):
 catalog=root/'plugins/QualyDSP/granular.tsv'
 if not (root/'plugins/QualyDSP.asi').is_file() or not catalog.is_file():return False
 with catalog.open('rb') as f:return f.readline().strip()==b'QUALY_GRANULAR_V1'
def neutralize_granular(root,backup):
 if not granular_exists(root):return False
 manifest=read_manifest(backup);path=root/DSP_INI
 old=path.read_bytes() if path.is_file() else b''
 new=granular_original(old)
 if new==old:return False
 # Back up the original DSP INI once, preserve prior profile history and do not alter other sections.
 prior=sha(old) if path.is_file() else None
 if DSP_INI not in manifest:
  if prior is not None:atomic_write(backup/DSP_INI,old)
  manifest[DSP_INI]={'prior':prior,'installed':prior}
  atomic_write(manifest_path(backup),json.dumps(manifest,indent=2).encode())
 else:
  if prior!=manifest[DSP_INI]['installed']:raise ValueError('DSP INI changed externally; manually set [Granular] Profile=Original to avoid double gain.')
 try:
  atomic_write(path,new)
  manifest[DSP_INI]['installed']=sha(new)
  atomic_write(manifest_path(backup),json.dumps(manifest,indent=2).encode())
 except Exception:
  if prior is None:
   if path.exists():path.unlink()
  else:atomic_write(path,old)
  raise
 return True
def find_original(root,m):
 # Try existing loose override, then exact raw header and SHA in local audio.rpf.
 # No game archive is ever written. Compressed entries require local extraction.
 target=root/REL
 if target.is_file() and digest(target) not in m['known']:raise ValueError(tr('Another audio mod is installed; its file was preserved.'))
 for path in (target,root.parent/REL,root/'sounds_common.dat166.rel',root.parent/'sounds_common.dat166.rel',HERE/'sounds_common.dat166.rel'):
  if path.is_file() and digest(path) in m['known']:return path.read_bytes()
 archive=next((p for p in (root/'audio.rpf',root.parent/'audio.rpf') if p.is_file()),None)
 if archive:
  print(tr('Locating original audio configuration...'))
  header=bytes.fromhex('a60000006f2e9200ea885a0431aaaaaaaa000031aaaaaaaa')
  with archive.open('rb') as f,mmap.mmap(f.fileno(),0,access=mmap.ACCESS_READ) as mm:
   pos=0
   while True:
    pos=mm.find(header,pos)
    if pos<0:break
    data=mm[pos:pos+m['size']]
    if sha(data)==m['source']:return data
    pos+=len(header)
 print(tr('Configuration could not be located automatically.'))
 while True:
  print(tr('Use OpenRage to extract the original DAT166 from audio.rpf (sounds_common.dat166.rel or hash_eea904bacae41bbe).'))
  candidate=prompt(tr('Extracted file path (0 to go back)'),'0')
  if candidate=='0':raise ValueError(tr('Installation canceled.'))
  source=Path(candidate)
  if source.is_file():
   data=source.read_bytes()
   if sha(data) in m['known']:return data
  print(tr('Invalid file or incompatible build. Try again.'))
def build_plugins(metal=False,dsp_only=False):
 print(tr('Building mod components...'))
 args=['cmd.exe','/d','/c','build.bat']
 if dsp_only:args.append('dsp-only')
 elif metal:args.append('metal')
 subprocess.run(args,cwd=HERE,check=True)
 plugin=None if dsp_only else (HERE/'build/ShiftPopBang.asi').read_bytes()
 if not dsp_only and (not plugin.startswith(b'MZ') or b'native tip offset | full rpm model telemetry | seat retention v4 | exhaust entity export | fleet audio scope | verified packet bridge | entity snapshot v15 verified workshop continuity | reduction FIFO v1' not in plugin):raise ValueError(tr('ASI build verification failed.'))
 dsp=None
 if metal:
  dsp=(HERE/'build/QualyDSP.asi').read_bytes()
  if not dsp.startswith(b'MZ') or b'individual model eq and rpm | native split owners v7 | clean headroom v1 | retained voice v2 | fleet audio scope | verified packet bridge | instance mix v36 physical source dispatch | native wave recovery v2' not in dsp:raise ValueError(tr('DSP build verification failed.'))
 return plugin,dsp
def metallic_available(root):
 if not granular_exists(root):return False
 pair=root/'plugins/QualyDSP/catalog.tsv'
 if not pair.is_file():return False
 with pair.open('rb') as f:return f.readline().strip()==b'QUALY_XMA_PAIRS_V1'
def archive_for(root):
 return next((p for p in (root/'audio.rpf',root.parent/'audio.rpf') if p.is_file()),None)
def can_create_catalog(root):
 return not any((root/x).exists() for x in (DSP,PAIR,GRAIN)) and archive_for(root) is not None
def create_catalog(root,archive=None):
 archive=archive if archive is not None else archive_for(root)
 if archive is None:return None
 print(tr('Preparing audio processing. The first scan may take a few minutes.'))
 try:
  with tempfile.TemporaryDirectory() as td:
   out=Path(td)/'granular.tsv'
   subprocess.run([sys.executable,str(HERE/'catalog/build_granular_catalog.py'),str(archive),str(out)],cwd=HERE/'catalog',check=True,stdout=subprocess.DEVNULL)
   data=out.read_bytes()
   if data.startswith(b'QUALY_GRANULAR_V1') and (len(data)>25 or out.with_name('bike.tsv').is_file() or out.with_name('road.tsv').is_file()):
    result={GRAIN:data,PAIR:b'QUALY_XMA_PAIRS_V1\n'}
    bike=out.with_name('bike.tsv')
    if bike.is_file() and valid_bike(bike.read_bytes()):result[BIKE]=bike.read_bytes()
    super_file=out.with_name('super.tsv')
    if super_file.is_file():result[SUPER]=filter_super(super_file.read_bytes(),data)
    body_file=out.with_name('body.tsv')
    if body_file.is_file():result[BODY]=filter_super(body_file.read_bytes(),data,b'QUALY_BODY_V1')
    bus_file=out.with_name('bus.tsv')
    if bus_file.is_file():result[BUS]=validate_bus(bus_file.read_bytes())
    road_file=out.with_name('road.tsv')
    if road_file.is_file():result[ROAD]=validate_road(road_file.read_bytes())
    return result
 except (OSError,ValueError,subprocess.CalledProcessError):pass
 print(tr('Audio processing data unavailable for this installation.'))
 return None
def create_pop_catalog(root,turbo=False,archive=None):
 archive=archive if archive is not None else archive_for(root)
 if archive is None:return None
 print(tr('Indexing turbo samples (one-time local scan)...') if turbo else tr('Indexing native pop samples (one-time local scan)...'))
 try:
  with tempfile.TemporaryDirectory() as td:
   path=Path(td)/('turbo.tsv' if turbo else 'pop.tsv')
   subprocess.run([sys.executable,str(HERE/'catalog'/('build_turbo_catalog.py' if turbo else 'build_pop_catalog.py')),str(archive),str(path)],cwd=HERE/'catalog',check=True,stdout=subprocess.DEVNULL)
   lines=path.read_bytes().splitlines()
   if not lines or lines[0]!=(b'QUALY_TURBO_V1' if turbo else b'QUALY_POP_V1'):return None
   keys=set()
   for line in lines[1:]:
    if not re.fullmatch(rb'[0-9a-f]{16} [0-9]{5}',line):return None
    key,rate=line.split()
    if key in keys or not 16000<=int(rate)<=48000:return None
    keys.add(key)
   print(f'{"Turbo" if turbo else "Pops"}: {len(keys)} native packets recognized.')
   return path.read_bytes()
 except (OSError,ValueError,subprocess.CalledProcessError):return None
def has_marker(path,marker):
 return path.is_file() and marker in path.read_bytes()
def instance_version(path):
 try:
  match=re.search(rb'instance mix v(\d+)(?!\d)',path.read_bytes())
  return int(match.group(1)) if match else None
 except OSError:return None

def bike_routes(raw):
 lines=raw.splitlines()
 if not lines or lines[0]!=b'QUALY_BIKE_V1':return set()
 keys=set();waves=set()
 for line in lines[1:]:
  if re.fullmatch(rb'wave (?:c4f59bea|4d234b95):[0-9a-f]{8}',line):
   waves.add(line.split()[1].decode());continue
  if not re.fullmatch(rb'[0-9a-f]{16} [adi] [0-9]{5}',line):return set()
  key,k,rate=line.split()
  if key in keys or not 16000<=int(rate)<=48000:return set()
  keys.add(key)
 return waves if keys else set()
def valid_bike(raw):return bool(bike_routes(raw))
def filter_super(raw,grain,header=b'QUALY_SUPER_V1'):
 lines=raw.splitlines()
 if not lines or lines[0]!=header:raise ValueError(tr('Invalid high-RPM catalog.'))
 keys=set()
 for line in lines[1:]:
  if not re.fullmatch(rb'[0-9a-f]{16}',line) or line in keys:raise ValueError(tr('Invalid high-RPM catalog.'))
  keys.add(line)
 accel={line.split()[0] for line in grain.splitlines()[1:] if re.fullmatch(rb'[0-9a-f]{16} a',line)}
 return header+b'\n'+b''.join(k+b'\n' for k in sorted(keys&accel))
def validate_bus(raw):
 lines=raw.splitlines()
 if not lines or lines[0]!=b'QUALY_BUS_V1' or any(not re.fullmatch(rb'[0-9a-f]{16}',l) for l in lines[1:]) or len(set(lines[1:]))!=len(lines[1:]):raise ValueError(tr('Invalid bus catalog.'))
 return raw
def validate_road(raw):
 lines=raw.splitlines()
 if not lines or lines[0]!=b'QUALY_ROAD_V1':raise ValueError(tr('Invalid road catalog.'))
 pairs=set();keys={};packet_pairs=set();banks=set()
 for l in lines[1:]:
  if re.fullmatch(rb'model [0-9a-f]{16} [0-9a-f]{8}',l):
   _,model,bank=l.split()
   if (model,bank) in pairs:raise ValueError(tr('Duplicate model'))
   pairs.add((model,bank));banks.add(bank)
  elif re.fullmatch(rb'[0-9a-f]{16} [0-9a-f]{8} [0-9]{5}',l):
   k,b,r=l.split()
   if (k,b) in packet_pairs or (k in keys and keys[k]!=r) or b not in banks or not 16000<=int(r)<=48000:raise ValueError(tr('Invalid road packet'))
   keys[k]=r;packet_pairs.add((k,b))
  else:raise ValueError(tr('Invalid road catalog'))
 return raw
def merge_road_catalog(previous,current,rejected=()):
 # New verified packet ownership supersedes stale aliases. Preserve prior
 # locally recognized packets only when the new scan did not observe a
 # contradiction. An explicit collision is never kept for compatibility.
 validate_road(previous);validate_road(current)
 rejected={x.encode('ascii') if isinstance(x,str) else x for x in rejected}
 if any(not re.fullmatch(rb'[0-9a-f]{16}',x) for x in rejected):raise ValueError('Invalid exclusion key')
 def split(raw):
  models=set();packets={}
  for row in raw.splitlines()[1:]:
   if row.startswith(b'model '):models.add(row)
   else:packets.setdefault(row.split()[0],set()).add(row)
  return models,packets
 models,new=split(current);_,old=split(previous)
 banks={row.split()[2] for row in models}
 for key,rows in old.items():
  if key not in rejected and key not in new:
   selected={row for row in rows if row.split()[1] in banks}
   if selected:new[key]=selected
 for key in rejected:new.pop(key,None)
 result=b'QUALY_ROAD_V1\n'+b''.join(row+b'\n' for row in sorted(models))+b''.join(row+b'\n' for key in sorted(new) for row in sorted(new[key]))
 return validate_road(result)
def refresh_catalog(root):
 archive=archive_for(root)
 if archive is None:return {}
 old=(root/GRAIN).read_bytes()
 def entries(raw):
  lines=raw.splitlines()
  if not lines or lines[0]!=b'QUALY_GRANULAR_V1':raise ValueError('Invalid catalog.')
  return dict(tuple(x.split()) for x in lines[1:])
 print('Expanding exhaust coverage (one-time local scan)...')
 try:
  with tempfile.TemporaryDirectory() as td:
   path=Path(td)/'granular.tsv'
   subprocess.run([sys.executable,str(HERE/'catalog/build_granular_catalog.py'),str(archive),str(path)],cwd=HERE/'catalog',check=True,stdout=subprocess.DEVNULL)
   new=path.read_bytes();prev,now=entries(old),entries(new)
   result={}
   bike=path.with_name('bike.tsv')
   if bike.is_file() and valid_bike(bike.read_bytes()):result[BIKE]=bike.read_bytes()
   # Keep previous unrelated packets, but never retain identities now
   # proven to overlap a non-exhaust wave.
   report=json.loads(path.with_suffix('.json').read_text())
   rejected={k.encode('ascii') for k in report.get('granular_rejected_keys',[])}
   if any(not re.fullmatch(rb'[0-9a-f]{16}',k) for k in rejected):raise ValueError('Invalid key')
   merged={**prev,**now}
   for k in rejected:merged.pop(k,None)
   new=b'QUALY_GRANULAR_V1\n'+b''.join(k+b' '+v+b'\n' for k,v in sorted(merged.items()))
   print(f'Coverage: {len(prev)} -> {len(merged)} packets identified.')
   print('Additional verified granular associations: '+str(report.get('local_granular_scope_packets',0)))
   if new!=old:result[GRAIN]=new
   super_file=path.with_name('super.tsv')
   if super_file.is_file():result[SUPER]=filter_super(super_file.read_bytes(),result.get(GRAIN,old))
   body_file=path.with_name('body.tsv')
   if body_file.is_file():result[BODY]=filter_super(body_file.read_bytes(),result.get(GRAIN,old),b'QUALY_BODY_V1')
   bus_file=path.with_name('bus.tsv')
   if bus_file.is_file():result[BUS]=validate_bus(bus_file.read_bytes())
   road_file=path.with_name('road.tsv')
   if road_file.is_file():
    current=validate_road(road_file.read_bytes())
    if (root/ROAD).is_file():
     report=json.loads(path.with_suffix('.json').read_text())
     current=merge_road_catalog((root/ROAD).read_bytes(),current,report.get('road_rejected_keys',[]))
    result[ROAD]=current
   return result
 except (OSError,ValueError,subprocess.CalledProcessError):pass
 print('Existing catalog preserved.')
 return {}
def vehicle_config(data,gain):
 c=configparser.ConfigParser(interpolation=None)
 try:
  c.read_string(data.decode('utf-8-sig'))
  enabled=int(c.getboolean('VehicleEQ','Enabled',fallback=True))
  if c.getint('VehicleEQ','ProfileGainDb',fallback=-1)==gain and c.has_option('VehicleEQ','Enabled'):return data
 except (ValueError,configparser.Error):enabled=1
 return config(data,'VehicleEQ',{'Enabled':enabled,'ProfileGainDb':gain})
def dsp_config(root,metal,bike_gain=0,profile_gain=8):
 p=root/DSP_INI
 old=p.read_bytes() if p.is_file() else b''
 # Preserve DSP legacy section; set only mod-owned Granular and Timbre.
 clean=1
 try:
  c=configparser.ConfigParser(interpolation=None);c.read_string(old.decode('utf-8-sig'))
  clean=int(c.getboolean('Timbre','CleanMix',fallback=True))
 except (ValueError,configparser.Error):pass
 result=vehicle_config(config(granular_original(old),'Timbre',{'Metallic':int(metal),'BikeGainDb':bike_gain,'CleanMix':clean}),profile_gain)
 result=config(result,'NativeInstance',{'Enabled':int(metal)})
 c=configparser.ConfigParser(interpolation=None);c.read_string(result.decode('utf-8-sig'))
 if not c.has_section('Turbo'):result=config(result,'Turbo',{'Enabled':1,'GainDb':6})
 elif not c.has_option('Turbo','GainDb'):
  result=config(result,'Turbo',{'Enabled':int(c.getboolean('Turbo','Enabled',fallback=True)),'GainDb':6})
 return result
def dsp_controls_match(data,metal,bike_gain):
 # An external edit to the DSP profile is allowed when the installer-owned
 # controls are already correct. Keep the entire edited INI byte-identical.
 c=configparser.ConfigParser(interpolation=None,strict=True)
 try:
  c.read_string(data.decode('utf-8-sig'))
  return (c.get('Granular','Profile').strip().lower()=='original'
          and c.getint('Timbre','Metallic')==int(metal)
          and c.getint('Timbre','BikeGainDb')==bike_gain
          and c.getboolean('NativeInstance','Enabled',fallback=False)==metal
          and c.has_option('Turbo','GainDb'))
 except (UnicodeError,ValueError,configparser.Error):return False
def recover_component(root,backup):
 journal=backup/'component-pending.json'
 if not journal.exists():return
 j=json.loads(journal.read_text())
 name=j['name'];old,new=j['old'],j['new']
 if name not in ALLOWED or name==REL or any(v is not None and not re.fullmatch('[0-9a-f]{64}',v) for v in (old,new)):raise ValueError('Previous update uncertain; backup preserved.')
 manifest=read_manifest(backup)
 if manifest[name]['installed'] not in (old,new):raise ValueError('Component record mismatch.')
 p=root/name;cur=digest(p) if p.is_file() else None
 if cur not in (old,new):raise ValueError('Component changed during update; preserved.')
 manifest[name]['installed']=cur
 atomic_write(manifest_path(backup),json.dumps(manifest,indent=2).encode());journal.unlink()
def update_component(root,backup,name,new,edited_ini_sha=None):
 recover_component(root,backup)
 manifest=read_manifest(backup)
 p=root/name;old=p.read_bytes() if p.is_file() else None
 cur=sha(old) if old is not None else None
 nxt=sha(new) if new is not None else None
 if cur==nxt:return False
 if name in manifest:
  if manifest[name]['installed']!=cur:
   # Only the explicitly inspected, user-editable DSP INI may be adopted.
   # Keep the original rollback backup and save the exact edited input once.
   if name!=DSP_INI or old is None or cur!=edited_ini_sha:
    raise ValueError('File modified outside installer: '+name+tr('; preserved.'))
   for i in range(1000):
    saved=root/('QualyDSP-user-settings.ini' if i==0 else f'QualyDSP-user-settings-{i}.ini')
    if saved.is_file() and digest(saved)==cur:break
    if not saved.exists():
     atomic_write(saved,old)
     if digest(saved)!=cur:raise ValueError('Failed to preserve edited INI.')
     break
   else:raise ValueError('No available filename for preserving the INI.')
   manifest[name]['installed']=cur
   atomic_write(manifest_path(backup),json.dumps(manifest,indent=2).encode())
   print('Edited settings preserved in',saved.name)
 else:
  if old is not None:atomic_write(backup/name,old)
  manifest[name]={'prior':cur,'installed':cur}
  atomic_write(manifest_path(backup),json.dumps(manifest,indent=2).encode())
 journal=backup/'component-pending.json'
 atomic_write(journal,json.dumps({'name':name,'old':cur,'new':nxt}).encode())
 if new is None:
  if p.exists():p.unlink()
 else:atomic_write(p,new)
 actual=digest(p) if p.is_file() else None
 if actual!=nxt:raise ValueError('Component verification failed.')
 manifest[name]['installed']=nxt
 atomic_write(manifest_path(backup),json.dumps(manifest,indent=2).encode());journal.unlink()
 return True
def install_release(root,backup,gain,m,metal):
 if (root/'plugins/BetterExhaustFlames.asi').is_file():raise ValueError('Remove BetterExhaustFlames first to prevent conflicts.')
 managed=manifest_path(backup).is_file()
 if managed:
  recover_pending(root,backup);recover_flame_pending(root,backup);recover_component(root,backup)
  manifest=read_manifest(backup)
  if PLUGIN not in manifest or not (root/PLUGIN).is_file() or digest(root/PLUGIN)!=manifest[PLUGIN]['installed']:raise ValueError('Previous ASI modified externally; preserved.')
  if digest(root/REL)!=manifest[REL]['installed']:raise ValueError('Another mod modified the audio configuration; preserved.')
  if read_gain((root/REL).read_bytes(),m) is None:raise ValueError('Unknown previous profile; preserved.')
 else:
  if backup.exists():raise ValueError('Incomplete backup; preserved.')
  rel=patch_rel(find_original(root,m),gain,m)
  old=(root/INI).read_bytes() if (root/INI).is_file() else (HERE/'pops/ShiftPopBang.ini').read_bytes()
  cfg=config(old,'QualyFlames',{'Enabled':1,'MinScalePercent':150,'MaxScalePercent':300,'StandingFlames':1,'Light':0})
 requested_instance=metal
 additional={}
 if metal and not metallic_available(root):
  if can_create_catalog(root):
   additional=create_catalog(root) or {}
   if not additional:metal=False
  else:metal=False
 if requested_instance and not metal:raise ValueError('Could not validate the exhaust catalog. No fallback installation was applied.')
 need_plugin=not managed or not has_marker(root/PLUGIN,b'native tip offset | full rpm model telemetry | seat retention v4 | exhaust entity export | fleet audio scope | verified packet bridge | entity snapshot v15 verified workshop continuity | reduction FIFO v1')
 need_dsp=metal and not has_marker(root/DSP,b'individual model eq and rpm | native split owners v7 | clean headroom v1 | retained voice v2 | fleet audio scope | verified packet bridge | instance mix v36 physical source dispatch | native wave recovery v2')
 plugin,dsp=(None,None)
 if need_dsp and not additional and metallic_available(root) and (not has_marker(root/DSP,b'native split owners v7') or (has_marker(root/DSP,b'fleet audio scope') and not has_marker(root/DSP,b'verified packet bridge'))):
  if not managed or GRAIN not in manifest or digest(root/GRAIN)==manifest[GRAIN]['installed']:
   refreshed=refresh_catalog(root)
   if (root/BIKE).is_file():refreshed.pop(BIKE,None)
   if (root/SUPER).is_file():refreshed.pop(SUPER,None)
   # refresh_catalog merges locally checked packets and explicit exclusions.
   # Never restore the stale owner rows discarded by the new scan.
   if has_marker(root/DSP,b'fleet audio scope'):
    # A focused migration: preserve approved granular, bike, body and
    # other tables; only expand locally verified model/packet associations.
    refreshed={k:v for k,v in refreshed.items() if k==ROAD}
   additional.update(refreshed)
 if metal and need_dsp and instance_version(root/DSP) is None and (not (root/POP).is_file() or (len((root/POP).read_bytes().splitlines())<=1 and not any(has_marker(root/DSP,x) for x in (b'double t and redline polish',b'persistent exhaust reentry',b'individual model eq and rpm')))):
  pop_data=create_pop_catalog(root)
  if pop_data is not None:additional[POP]=pop_data
 # Native Opus dumpvalve uses the compiled, verified event/root table.
 # Keep legacy sidecar ownership for safe restoration without rescanning XMA.
 if metal and not (root/TURBO).is_file():additional[TURBO]=b'QUALY_TURBO_V1\n'
 if need_plugin or need_dsp:plugin,dsp=build_plugins(need_dsp,dsp_only=need_dsp and not need_plugin)
 # Prepare the verified motorcycle EQ sidecar only if both
 # exclusive motorcycle banks have a complete collision-free catalog.
 bike_data=additional.get(BIKE)
 if bike_data is None and (root/BIKE).is_file():
  if managed and BIKE in manifest and digest(root/BIKE)==manifest[BIKE]['installed']:bike_data=(root/BIKE).read_bytes()
 bike=bike_routes(bike_data) if metal and bike_data else set()
 if not bike<={x['bike_wave'] for x in m['wave_fields'] if x.get('bike_pcm')}:raise ValueError('Motorcycle catalog contains unverified waves; preserved.')
 if bike:print('Dedicated motorcycle audio data available.')
 elif need_dsp:pass
 # New scope: remove the old static gain rather than double applying it.
 if not managed:rel=wave_only(rel,0 if metal else gain,m)
 if managed:
  # Preflight all files before changing the profile.
  edited_ini_sha=None
  if granular_exists(root) or additional:
   current=(root/DSP_INI).read_bytes() if (root/DSP_INI).is_file() else None
   if DSP_INI in manifest and (sha(current) if current is not None else None)!=manifest[DSP_INI]['installed']:
    if current is None:raise ValueError('DSP configuration missing; preserved.')
    try:
     parsed=configparser.ConfigParser(interpolation=None,strict=True)
     parsed.read_string(current.decode('utf-8-sig'))
    except (UnicodeError,configparser.Error) as e:
     raise ValueError('Invalid edited INI; preserved.') from e
    edited_ini_sha=sha(current)
   newcfg=dsp_config(root,metal,gain if bike else 0,gain)
   if current is not None and dsp_controls_match(current,metal,gain if bike else 0):
    newcfg=vehicle_config(current,gain)
   # The v1 pressure gate missed almost every observed release. Raise the
   # old default only on that specific migration, preserving custom values.
   if need_dsp and instance_version(root/DSP)==1:
    turbo_cfg=configparser.ConfigParser(interpolation=None)
    turbo_cfg.read_string(newcfg.decode('utf-8-sig'))
    if turbo_cfg.getint('Turbo','GainDb',fallback=4)==2:
     newcfg=config(newcfg,'Turbo',{'Enabled':int(turbo_cfg.getboolean('Turbo','Enabled',fallback=True)),'GainDb':4})
   if need_dsp and instance_version(root/DSP) in (2,3,4):
    turbo_cfg=configparser.ConfigParser(interpolation=None)
    turbo_cfg.read_string(newcfg.decode('utf-8-sig'))
    if turbo_cfg.getint('Turbo','GainDb',fallback=6)==4:
     newcfg=config(newcfg,'Turbo',{'Enabled':int(turbo_cfg.getboolean('Turbo','Enabled',fallback=True)),'GainDb':6})
   if need_dsp and DSP in manifest and ((not (root/DSP).is_file()) or digest(root/DSP)!=manifest[DSP]['installed']):
    raise ValueError('DSP ASI modified externally; preserved.')
  if metal:switch_profile(root,backup,0,m) # neutralize legacy gain before enabling the runtime fader
  if need_plugin:update_component(root,backup,PLUGIN,plugin)
  for name,data in additional.items():update_component(root,backup,name,data)
  if need_dsp:update_component(root,backup,DSP,dsp)
  if granular_exists(root) or additional:update_component(root,backup,DSP_INI,newcfg,edited_ini_sha=edited_ini_sha)
  if not metal:switch_profile(root,backup,gain,m)
 else:
  files={REL:rel,PLUGIN:plugin,INI:cfg}
  if (root/WAVE).exists():files[WAVE]=None
  if granular_exists(root) or additional:files[DSP_INI]=dsp_config(root,metal,gain if bike else 0,gain)
  if need_dsp:files[DSP]=dsp
  files.update(additional)
  install(root,backup,{},files)
 return metal
def leftover_qualy(root):
 # Do not delete unmanaged files or an older plugin restored from backup.
 # Report recognizable Qualy binaries that can still be loaded by VISE.
 found=[]
 for name in (PLUGIN,DSP,WAVE):
  path=root/name
  if not path.is_file():continue
  data=path.read_bytes()
  if name in (DSP,WAVE) or b'QualyExhaustBoost' in data or b'entity snapshot v' in data:
   found.append(name)
 return found
def uninstall(root,backup):
 recover_pending(root,backup)
 recover_flame_pending(root,backup)
 recover_component(root,backup)
 manifest=read_manifest(backup)
 # Complete preflight before writing settings or restoring any file.
 edits=[]
 for name,entry in manifest.items():
  p=root/name;cur=digest(p) if p.is_file() else None
  if cur in (entry['prior'],entry['installed']):continue
  if name not in (INI,DSP_INI) or cur is None:raise ValueError(tr('File modified externally: ')+name+'; restoration canceled.')
  edits.append((name,p,cur))
 for name,p,cur in edits:
  base='QualyExhaustBoost-user-settings' if name==INI else 'QualyDSP-user-settings'
  tmp=root/(base+'.ini')
  for i in range(1,1000):
   if not tmp.exists():break
   tmp=root/f'{base}-{i}.ini'
  else:raise ValueError('No available filename for preserving the INI.')
  atomic_write(tmp,p.read_bytes())
  if digest(tmp)!=cur:raise ValueError('Settings changed during uninstall; backup preserved.')
  print('Edited settings preserved in',tmp.name)
  manifest[name]['installed']=cur
 # Persist the accepted edits so a failed partial restore can be retried.
 if edits:atomic_write(manifest_path(backup),json.dumps(manifest,indent=2).encode())
 errors=restore(root,backup,manifest)
 if errors:raise ValueError('Backup retained: '+'; '.join(errors))
 for name,entry in manifest.items():
  p=root/name
  if entry['prior'] is None:
   if p.exists():raise ValueError('Removal verification failed: '+name)
  elif not p.is_file() or digest(p)!=entry['prior']:
   raise ValueError('Restoration verification failed: '+name)
 shutil.rmtree(backup)
 return leftover_qualy(root)
def valid_root(path):
 return all((path/x).is_file() for x in ('vise_core.dll','ViceHook.dll'))
def preferences_path():
 local=os.environ.get('LOCALAPPDATA')
 return Path(local)/'QualyExhaustBoost'/'installer.json' if local else None
def remember_root(path):
 f=preferences_path()
 if f is not None:
  try:atomic_write(f,json.dumps({'vise_folder':str(path)}).encode())
  except OSError:pass
def detected_root(current=None):
 f=preferences_path();saved=None
 if f is not None:
  try:saved=Path(json.loads(f.read_text())['vise_folder'])
  except (OSError,ValueError,KeyError,TypeError):pass
 candidates=[current,saved,Path.cwd(),HERE]
 for parent in list(HERE.parents)[:4]+list(Path.cwd().parents)[:4]:
  candidates.extend((parent,parent/'native'))
 return next((p for p in candidates if p is not None and valid_root(p)),None)
def choose_root(current=None):
 suggested=detected_root(current)
 print(tr('Select the folder containing vise_core.dll and ViceHook.dll.'))
 print(tr('You can also enter the game folder if VISE is in its native subfolder.'))
 while True:
  raw=prompt(tr('VISE folder (0 to go back)'),str(suggested or ''))
  if raw=='0':return None
  if not raw:print(tr('Enter a folder path.'));continue
  try:path=Path(raw).expanduser().resolve()
  except (OSError,ValueError):print(tr('Invalid folder path. Try again.'));continue
  for candidate in (path,path/'native'):
   if valid_root(candidate):remember_root(candidate);return candidate
  print(tr('VISE not found. Check the path and try again.'))
def menu():
 root=detected_root()
 m=json.loads((HERE/'manifest.json').read_text())
 while True:
  try:
   print('\n'+'='*52+'\n                 QualyExhaustBoost\n'+'='*52)
   if root:
    print('VISE folder:',root)
    backup=root/'QualyREL-ECS-backup'
    status=profile_status(root,backup,m)
    print('Current profile:',next((f'{label} (+{OUTPUT_TARGET_DB[gain]} dB target)' for label,gain in PROFILES.values() if status==f'+{gain} dB'),status))
   else:print('VISE folder: not selected')
   print('\n  1 - Install / update\n  2 - Uninstall\n  3 - Change VISE folder\n  0 - Exit\n')
   choice=prompt('Option','1')
   if choice=='0':return
   if choice not in ('1','2','3'):print('Invalid option.');continue
   if choice=='3' or root is None:
    selected=choose_root(root)
    if selected is None:continue
    root=selected
   if choice=='3':continue
   backup=root/'QualyREL-ECS-backup'
   if choice=='1':
    print('\n  1 - Gentle   +3 dB\n  2 - Sport    +5 dB (recommended)\n  3 - Strong   +9 dB\n  0 - Back\n')
    profile=prompt('Profile','2')
    if profile=='0':continue
    if profile not in PROFILES:print('Invalid profile.');continue
    label,gain=PROFILES[profile]
    metal=metallic_available(root) or can_create_catalog(root)
    if not metal:raise ValueError("Audio catalog unavailable. Select the VISE folder next to audio.rpf.")
   if prompt('Are the game and launcher fully closed? Y/N','N').upper() not in ('Y','YES','S'):continue
   if choice=='2':
    if not manifest_path(backup).is_file():
     left=leftover_qualy(root)
     print('No managed Qualy installation found.')
     if left:print('WARNING: unmanaged Qualy plugins remain: '+', '.join(left))
     continue
    left=uninstall(root,backup)
    print('Managed files verified: removed or restored byte-for-byte.')
    if left:print('WARNING: older or unmanaged Qualy plugins remain: '+', '.join(left))
    else:print('No recognizable Qualy ASI remains in the selected VISE folder.')
    continue
   metal=install_release(root,backup,gain,m,metal)
   print(f'\nInstallation complete. Profile {label} (native target +{OUTPUT_TARGET_DB[gain]} dB).')
   if metal:print('Per-vehicle exhaust gain configured.')
   else:print('Catalog unavailable; per-vehicle gain was not installed.')
   print('You can now start the game. Close it before changing your profile.')
  except (ValueError,OSError,KeyError,subprocess.CalledProcessError) as e:
   print('\nCould not complete:',e)
if __name__=='__main__':
 try:menu()
 except (KeyboardInterrupt,EOFError):print(tr('\nExiting.'))
