"""Qualy Exhaust Boost: full local installer, clean or previous Qualy install.
Only named mod-owned files are touched. The game RPF and other mods are never edited.
"""
from pathlib import Path
import csv, hashlib, json, os, shutil, subprocess, sys, tempfile
import Core.install as core
from ui import LANG, tr, yes, profile_help
import hq_patch
import audio_inputs
import archive_paths
from portable_plugins import load_plugins
os.environ["QUALY_LANG"]=LANG

HERE=Path(__file__).resolve().parent
HQ='mods/audio/config/audioconfig.dat26.rel'
NT=HQ+'.nametable'
HQ_SHA='f01400a65a6899eee3df2e67b0e92f5312efb2cdd88766b7df6a383ae91ae096'
NT_SHA='c369401da54a602a973f113111d459e8015642192efcee2ac492076080cadf09'
HQ_OLD={'725398e5f5267e1da78a82b8582a68950d72c3dc8adb0d97b54eda40274c19f2','3d4e0b128fedb8feccf47a9bfc80edb6b65c40632296c719411ed26cfae03356',HQ_SHA}
NT_OLD={'eb56162593f1cceb09dc3927738667eaf5b4c19c66e1d405f4a207499f6e1f2a',NT_SHA}
MARK=b'QUALY_UNIFIED_RENDER_V1'
DSP_MARK=b'QualyExhaustBoost 1.0:'
POP_MARK=b'entity snapshot v15 verified workshop continuity'
CATALOGS={core.PAIR:b'QUALY_XMA_PAIRS_V1',core.GRAIN:b'QUALY_GRANULAR_V1',core.BIKE:b'QUALY_BIKE_V1',core.SUPER:b'QUALY_SUPER_V1',core.BODY:b'QUALY_BODY_V1',core.BUS:b'QUALY_BUS_V1',core.ROAD:b'QUALY_ROAD_V1',core.POP:b'QUALY_POP_V1',core.TURBO:b'QUALY_TURBO_V1'}
INTERIOR='plugins/QualyInteriorAudioFix.asi'
INTERIOR_SHA='962d9bfc63a2fbc51a6bb312d181db10e53ac6c030ef6a949219e0e6cf5b622a'
INTERIOR_AB_SHA='b6ebc8c2920b67970e69c520dd1e015b450f3fcafa9b62532161f6c793b4e2c2'
LEGACY_FILES={HQ,NT,core.REL,core.DSP,core.DSP_INI,core.PLUGIN,core.INI,*CATALOGS}
FILES=LEGACY_FILES|{INTERIOR}
CONFIGS={core.INI,core.DSP_INI}
PROFILE={3:'CUTE',5:'SPORT',8:'FULL POWER'}
LEGACY=('HQFix','HQNames','RC31Quality','LiveTuning','PopTuning','ClarityEQ')
def sha(b):return hashlib.sha256(b).hexdigest() if b is not None else None
def get(p):return p.read_bytes() if p.is_file() else None
def checked_path(root,k):
    if k not in FILES:raise ValueError(tr('Caminho inesperado: ')+k)
    p=root/k
    if not p.resolve().is_relative_to(root.resolve()) or p.is_symlink():
        raise ValueError(tr('Caminho redirecionado: ')+k)
    return p
def snapshot(root,keys=FILES):
    return {k:get(checked_path(root,k)) for k in sorted(keys)}
def write(p,b):
    if b is None:
        if p.is_file():p.unlink()
        elif p.exists():raise ValueError(tr('Arquivo esperado: ')+str(p))
        return
    p.parent.mkdir(parents=True,exist_ok=True)
    fd,tmp=tempfile.mkstemp(prefix='.qualy-',dir=p.parent)
    try:
        with os.fdopen(fd,'wb') as f:
            f.write(b);f.flush();os.fsync(f.fileno())
        os.replace(tmp,p)
        if sha(get(p))!=sha(b):raise ValueError(tr('Falha de verificacao: ')+str(p))
    finally:
        if os.path.exists(tmp):os.unlink(tmp)
def jsonwrite(p,obj):write(p,json.dumps(obj,indent=2,sort_keys=True).encode())
def key(root):return sha(str(root.resolve()).lower().encode())[:12]
def backup(root):return root.parent.parent/'QualyExhaustBoost-Backups'/key(root)
def closed():
    out=subprocess.check_output(['tasklist','/FO','CSV','/NH'],text=True,errors='replace')
    processes={r[0].lower() for r in csv.reader(out.splitlines()) if r}
    if processes&{'darner.exe','game_scarlett_master.exe','gta6.exe'}:
        raise ValueError(tr('Feche o GTA VI e o launcher.'))
def validate_snapshot(d,keys=FILES):
    if set(d)!=keys:raise ValueError(tr('Manifesto invalido.'))
    if any(v is not None and (not isinstance(v,str) or len(v)!=64 or any(c not in '0123456789abcdef' for c in v)) for v in d.values()):
        raise ValueError(tr('Hash invalido.'))
def save_blobs(b,values):
    result={}
    for k,v in values.items():
        h=sha(v);result[k]=h
        if h is not None:
            p=b/'blobs'/h
            if not p.is_file():write(p,v)
            if sha(get(p))!=h:raise ValueError(tr('Backup corrompido: ')+k)
    return result
def load_blobs(b,values,keys=FILES):
    validate_snapshot(values,keys)
    out={}
    for k,h in values.items():
        data=get(b/'blobs'/h) if h is not None else None
        if sha(data)!=h:raise ValueError(tr('Backup corrompido: ')+k)
        out[k]=data
    return out
def hashes(data):return {k:sha(v) for k,v in data.items()}
def read_state(b,root):
    p=b/'state.json'
    if not p.is_file():return None
    st=json.loads(p.read_text())
    fields=('original','installed','initial')
    if st.get('format')==1:
        for k in fields:validate_snapshot(st[k],LEGACY_FILES)
        # A v1.1 installation never owned the standalone interior plugin.
        # Save any existing copy as the baseline; preserve it on uninstall.
        previous=get(checked_path(root,INTERIOR))
        prior=save_blobs(b,{INTERIOR:previous})[INTERIOR]
        for k in fields:st[k][INTERIOR]=prior
        st['format']=2
    elif st.get('format')!=2:
        raise ValueError(tr('Backup de formato desconhecido.'))
    for k in fields:validate_snapshot(st[k])
    return st
def restore_transaction(root,b):
    f=b/'pending.json'
    if not f.is_file():return
    j=json.loads(f.read_text())
    keys=set(j['before'])
    if keys not in (LEGACY_FILES,FILES):raise ValueError(tr('Manifesto invalido.'))
    before=load_blobs(b,j['before'],keys);after=load_blobs(b,j['after'],keys)
    # Every file must match one side of the transaction, never overwrite external changes.
    current=snapshot(root,keys)
    for k in keys:
        if current[k] not in (before[k],after[k]):raise ValueError(tr('Alteracao externa durante transacao: ')+k)
    for k in sorted(keys):
        if current[k]!=before[k]:write(checked_path(root,k),before[k])
    if j['old_state'] is None:
        p=b/'state.json'
        if p.exists():p.unlink()
    else:jsonwrite(b/'state.json',j['old_state'])
    f.unlink()
def commit(root,b,before,after,newstate):
    if snapshot(root)!=before:raise ValueError(tr('Arquivos mudaram durante a preparacao. Nada instalado.'))
    old=read_state(b,root)
    journal={'before':save_blobs(b,before),'after':save_blobs(b,after),'old_state':old}
    jsonwrite(b/'pending.json',journal)
    try:
        # REL/nametable first, then catalogs/configuration, plugins last.
        order=sorted(FILES,key=lambda k:(k in (core.DSP,core.PLUGIN,INTERIOR),k==HQ,k))
        for k in order:
            if before[k]!=after[k]:write(checked_path(root,k),after[k])
        if snapshot(root)!=after:raise ValueError(tr('Verificacao final falhou.'))
        if newstate is None:
            p=b/'state.json'
            if p.exists():p.unlink()
        else:jsonwrite(b/'state.json',newstate)
        (b/'pending.json').unlink()
    except BaseException:
        restore_transaction(root,b)
        raise
def known_dsp(data):return bool(data and data.startswith(b'MZ') and DSP_MARK in data)
def known_pop(data):return bool(data and data.startswith(b'MZ') and POP_MARK in data)
def require_safe(before,m):
    for k,allowed in ((HQ,HQ_OLD),(NT,NT_OLD)):
        if before[k] is not None and sha(before[k]) not in allowed:raise ValueError(tr('Outro mod usa ')+k+tr('; preservado.'))
    if before[core.REL] is not None and sha(before[core.REL]) not in m['known']:
        raise ValueError(tr('DAT166 desconhecido; preservado.'))
    if before[core.DSP] is not None and not known_dsp(before[core.DSP]):raise ValueError(tr('QualyDSP desconhecido; preservado.'))
    if before[core.PLUGIN] is not None and not known_pop(before[core.PLUGIN]):raise ValueError(tr('ShiftPopBang de outra versao/mod; preservado.'))
    for k,magic in CATALOGS.items():
        if before[k] is not None and not before[k].startswith(magic+b'\n') and not before[k].startswith(magic+b'\r\n'):
            raise ValueError(tr('Catalogo desconhecido: ')+k)
def preserve_profile(data,gain):
    # Edit only one key, without rewriting other sections or their comments.
    import re
    lines=data.splitlines(keepends=True);section=b'';found=[]
    for i,line in enumerate(lines):
        raw=line.lstrip(b'\xef\xbb\xbf') if i==0 else line
        x=re.match(rb'^\s*\[([^\]]+)\]',raw)
        if x:section=x[1].strip().lower();continue
        if section==b'vehicleeq':
            x=re.match(rb'^(\s*ProfileGainDb\s*=\s*)([0-9]+)([ \t]*(?:[;#][^\r\n]*)?\r?\n?)$',line,re.I)
            if x:found.append((i,x))
    if len(found)!=1:raise ValueError(tr('INI sem ProfileGainDb unico; preservado.'))
    i,x=found[0];lines[i]=x[1]+str(gain).encode()+x[3]
    return b''.join(lines)
def prepare_hq(root,before,inputs):
    if sha(before[HQ])==HQ_SHA and sha(before[NT])==NT_SHA:
        return {HQ:before[HQ],NT:before[NT]}
    print(tr('Preparando a configuracao HQ a partir dos arquivos locais do jogo...'))
    r,n=hq_patch.patch(inputs[Path(HQ).name],inputs[Path(NT).name])
    if sha(r)!=HQ_SHA or sha(n)!=NT_SHA:raise ValueError(tr('Pacote HQ corrompido.'))
    return {HQ:r,NT:n}
def load_interior(previous):
    if previous is not None and sha(previous) not in (INTERIOR_SHA,INTERIOR_AB_SHA):
        raise ValueError(tr('QualyInteriorAudioFix desconhecido; preservado.'))
    data=(HERE/'InteriorFix/QualyInteriorAudioFix.asi').read_bytes()
    if sha(data)!=INTERIOR_SHA:
        raise ValueError(tr('Pacote de plugins invalido ou incompleto.'))
    return data
def prepare(root,before,gain,m,archive=None,remember_archive=True):
    require_safe(before,m)
    interior=load_interior(before[INTERIOR])
    stale=root/'mods/audio/config/audioconfig_common.dat26.rel'
    if stale.is_file():raise ValueError(tr('Existe outro override DAT26 (audioconfig_common.dat26.rel); preservado.'))
    # Never silently combine separate boost/mod variants.
    if (root/'plugins/QualyWaveGain.asi').is_file() or (root/'plugins/BetterExhaustFlames.asi').is_file():
        raise ValueError(tr('Outro plugin de boost/flames ativo; preservado.'))
    result=dict(before)
    names=[]
    if sha(before[HQ])!=HQ_SHA or sha(before[NT])!=NT_SHA:
        names.extend((Path(HQ).name,Path(NT).name))
    if before[core.REL] is None or core.read_gain(before[core.REL],m)!=0:
        names.append(Path(core.REL).name)
    needs_archive=bool(names or not (before[core.PAIR] and before[core.GRAIN]) or before[core.POP] is None)
    if needs_archive and archive is None:
        archive=archive_paths.choose(root,HERE.parent)
        if archive is None:raise ValueError(tr('Instalacao cancelada.'))
    if archive is not None:
        print('audio.rpf:',archive,flush=True)
    inputs=audio_inputs.resolve(root,HERE,archive,
        {Path(k).name:before[k] for k in (HQ,NT,core.REL)},names)
    result.update(prepare_hq(root,before,inputs))
    if before[core.REL] is not None and core.read_gain(before[core.REL],m)==0:
        result[core.REL]=before[core.REL]
    else:
        source=inputs[Path(core.REL).name]
        result[core.REL]=core.wave_only(core.patch_rel(source,0,m),0,m)
    if core.read_gain(result[core.REL],m)!=0:raise ValueError(tr('DAT166 precisa estar neutro.'))
    # Reuse the local approved catalogs if present, otherwise scan the local RPF.
    if not (before[core.PAIR] and before[core.GRAIN]):
        more=core.create_catalog(root,archive=archive)
        if not more:raise ValueError(tr('Nao foi possivel preparar os catalogos do audio.rpf.'))
        result.update(more)
    if result[core.POP] is None:
        pop=core.create_pop_catalog(root,archive=archive)
        if pop is not None:result[core.POP]=pop
    if result[core.TURBO] is None:result[core.TURBO]=b'QUALY_TURBO_V1\n'
    if before[core.DSP_INI] is not None and known_dsp(before[core.DSP]):
        result[core.DSP_INI]=preserve_profile(before[core.DSP_INI],gain)
    else:
        bike=bool(result[core.BIKE] and core.valid_bike(result[core.BIKE]))
        result[core.DSP_INI]=core.dsp_config(root,True,gain if bike else 0,gain)
    # Keep the approved ShiftPopBang binary/INI; a clean install compiles the same source.
    if before[core.INI] is None:
        result[core.INI]=core.config((core.HERE/'pops/ShiftPopBang.ini').read_bytes(),'QualyFlames',{'Enabled':1,'MinScalePercent':150,'MaxScalePercent':300,'StandingFlames':1,'Light':0})
    if known_pop(before[core.PLUGIN]):
        _,dsp=load_plugins(HERE,core.build_plugins,dsp_only=True)
    else:
        plugin,dsp=load_plugins(HERE,core.build_plugins)
        if not known_pop(plugin):raise ValueError(tr('Build de pops nao reconhecido.'))
        result[core.PLUGIN]=plugin
    if not known_dsp(dsp) or MARK not in dsp or b'HQ_LIFETIME_V1' not in dsp or b'QUALY_CLARITY_EQ_V1' not in dsp:
        raise ValueError(tr('Build DSP nao corresponde a rota unificada.'))
    result[core.DSP]=dsp
    result[INTERIOR]=interior
    require_safe(result,m)
    if remember_archive and archive is not None and needs_archive and archive_paths.candidate(archive):
        archive_paths.remember(root,archive)
    return result
def legacy_manifest(root):
    # Used only to find a verified pre-Qualy baseline, not to run old installers.
    paths=(root/'QualyREL-ECS-backup', root.parent.parent/'Qualy-Quarentena'/'QualyREL-ECS-backup',root.anchor and Path(root.anchor)/'Qualy-Quarentena'/'QualyREL-ECS-backup')
    for p in paths:
        if not p or not (p/'manifest.json').is_file():continue
        try:return p,core.read_manifest(p)
        except (OSError,ValueError,KeyError):continue
    return None,None
def uninstall_baseline(root,before,m):
    # Fresh install: restore exactly what was there. Existing Qualy install:
    # remove the recognized Qualy components; retain a verified non-Qualy
    # predecessor where available. All pre-upgrade bytes remain archived.
    if not known_dsp(before[core.DSP]):return dict(before)
    result={k:None for k in FILES}
    result[INTERIOR]=before[INTERIOR]
    p,manifest=legacy_manifest(root)
    if manifest:
        for k,e in manifest.items():
            if k not in FILES or not e['prior']:continue
            v=get(p/k)
            if sha(v)!=e['prior']:continue
            if k==core.PLUGIN and not known_pop(v) and b'QualyExhaustBoost' not in v:result[k]=v
            elif k==core.REL and sha(v)==m['source']:result[k]=v
        if result[core.PLUGIN] is not None and core.INI in manifest:
            entry=manifest[core.INI]
            v=get(p/core.INI)
            if entry['prior'] is not None and sha(v)==entry['prior']:result[core.INI]=v
    return result
def archive_legacy(root,b):
    # Move, never delete. Only explicitly known backup directories belonging
    # to this VISE root; no arbitrary glob or other mods.
    candidates=[root.parent/('.Qualy'+n+'-'+key(root)) for n in LEGACY]
    candidates += [root/n for n in ('QualyREL-ECS-backup','QualyNativeMix-backup','QualyWaveGain-backup','QualyExhaustBoost2-backup','.QualyExhaustBoost2')]
    candidates += [root/'plugins/QualyDSP/rollback-granular']
    archive=b/'legacy'
    moved=0
    for src in candidates:
        if not src.is_dir() or src.is_symlink():continue
        dest=archive/src.name
        if dest.exists():continue
        archive.mkdir(parents=True,exist_ok=True)
        try:shutil.move(str(src),str(dest));moved+=1
        except OSError as e:print(tr('Backup antigo preservado no local:'),src.name,e)
    return moved
def install(root,gain):
    b=backup(root);restore_transaction(root,b)
    m=json.loads((core.HERE/'manifest.json').read_text())
    before=snapshot(root);state=read_state(b,root)
    if state:
        load_blobs(b,state['original']);load_blobs(b,state['initial'])
        for k in FILES-CONFIGS:
            if sha(before[k])!=state['installed'][k]:raise ValueError(tr('Arquivo modificado externamente: ')+k)
    print(tr('Preparando componentes... (Pode levar alguns minutos. Aguarde.)'),flush=True)
    # Build, validate, and perform no live writes until all inputs are ready.
    after=prepare(root,before,gain,m)
    closed()
    orig=state['original'] if state else save_blobs(b,uninstall_baseline(root,before,m))
    initial=state['initial'] if state else save_blobs(b,before)
    new={'format':2,'original':orig,'initial':initial,'installed':save_blobs(b,after)}
    commit(root,b,before,after,new)
    moved=archive_legacy(root,b)
    print(tr('Instalado e verificado. Perfil:'),PROFILE[gain])
    print('Ctrl+B: CUTE / SPORT / FULL POWER / OFF')
    print(profile_help())
    print(tr('Correcao de audio em primeira pessoa: automatica.'))
    print('Backups:',b,tr('| pastas antigas arquivadas:'),moved)
def uninstall(root,rollback=False):
    b=backup(root);restore_transaction(root,b);st=read_state(b,root)
    if not st:raise ValueError(tr('Nenhuma instalacao gerenciada por este instalador.'))
    before=snapshot(root)
    for k in FILES-CONFIGS:
        if sha(before[k])!=st['installed'][k]:raise ValueError(tr('Arquivo modificado externamente: ')+k)
    # Save settings edited by the game/user, without leaving loose files in GTA.
    for k in CONFIGS:
        if before[k] is not None:write(b/'settings'/Path(k).name,before[k])
    after=load_blobs(b,st['initial' if rollback else 'original'])
    closed();commit(root,b,before,after,None)
    print(tr('Estado anterior restaurado.') if rollback else tr('Mod removido / arquivos anteriores restaurados.'))
    print(tr('Backups e configuracoes preservados em'),b)
def export_manual(root,gain,output_parent=None,archive=None):
    if archive is None:
        archive=archive_paths.choose(root,HERE.parent)
    if archive is None:return None
    if output_parent is None:
        default=Path.home()/'Downloads'
        if not default.is_dir():default=Path.home()
        raw=input(tr('Pasta de destino da exportacao (0 para voltar)')+f' [{default}]: ').strip().strip('"')
        if raw=='0':return None
        output_parent=Path(raw).expanduser() if raw else default
    output_parent=output_parent.resolve()
    if not output_parent.is_dir():raise ValueError(tr('Pasta de destino inexistente.'))
    if output_parent.is_relative_to(root.resolve()) or output_parent.is_relative_to(archive.parent.resolve()):
        raise ValueError(tr('Escolha uma pasta fora do jogo e do VISE.'))
    m=json.loads((core.HERE/'manifest.json').read_text())
    print(tr('Preparando componentes... (Pode levar alguns minutos. Aguarde.)'),flush=True)
    with tempfile.TemporaryDirectory(prefix='qualy-manual-') as td:
        clean=Path(td)
        after=prepare(clean,{k:None for k in FILES},gain,m,archive=archive,remember_archive=False)
    files={k:v for k,v in after.items() if v is not None}
    closed()
    out=Path(tempfile.mkdtemp(prefix='QualyExhaustBoost_v1.3_Manual_',dir=output_parent))
    try:
        for k,data in files.items():
            write(out/'Files'/k,data)
        jsonwrite(out/'manifest.json',{'version':'1.3','profile':PROFILE[gain],'files':hashes(files)})
        write(out/'README.txt',(HERE/'ManualInstall.txt').read_bytes())
    except BaseException:
        shutil.rmtree(out)
        raise
    archive_paths.remember(root,archive)
    print(tr('Arquivos preparados. Nenhum arquivo do jogo ou VISE foi alterado:'),out)
    return out

def check_audio(root):
    archive=archive_paths.choose(root,HERE.parent)
    if archive is None:raise ValueError(tr('Instalacao cancelada.'))
    inputs=audio_inputs.extract_archive(archive,HERE/'Extractor/openrage.exe',list(audio_inputs.SPECS))
    r,n=hq_patch.patch(inputs[Path(HQ).name],inputs[Path(NT).name])
    if sha(r)!=HQ_SHA or sha(n)!=NT_SHA:raise ValueError('HQ verification failed')
    print('AUDIO CHECK OK / VERIFICACAO DE AUDIO OK')
def main():
    root=core.detected_root()
    while True:
        print('\n========================================\n        QUALY EXHAUST BOOST 1.3\n========================================')
        if root:
            print('VISE:',root)
            archive=archive_paths.detect(root,HERE.parent)
            if archive:print('audio.rpf:',archive)
        print(profile_help())
        print('CUTE / SPORT / FULL POWER / OFF')
        print(tr('1 - Instalar / Atualizar\n2 - Desinstalar\n3 - Alterar pasta VISE\n4 - Alterar caminho do audio.rpf\n0 - Sair'))
        try:
            op=input(tr('Opcao [1]: ')).strip() or '1'
            if op=='0':return
            if op not in ('1','2','3','4'):continue
            if op=='3' or root is None:
                chosen=core.choose_root(root)
                if not chosen:continue
                root=chosen
                if op=='3':continue
            if op=='4':
                archive=archive_paths.choose(root,HERE.parent,force=True)
                if archive:archive_paths.remember(root,archive)
                continue
            if op=='1':
                print(tr('1 - CUTE\n2 - SPORT (recomendado)\n3 - FULL POWER\n0 - Voltar'))
                pr=input(tr('Perfil [2]: ')).strip() or '2'
                if pr not in ('1','2','3'):continue
                if not yes(input(tr('Jogo e launcher fechados? S/N [N]: '))):continue
                closed()
                gain={'1':3,'2':5,'3':8}[pr]
                install(root,gain)
            else:
                print(tr('1 - Remover o mod\n2 - Restaurar estado anterior a esta instalacao\n0 - Voltar'))
                sub=input(tr('Opcao [1]: ')).strip() or '1'
                if sub not in ('1','2'):continue
                if not yes(input(tr('Jogo e launcher fechados? S/N [N]: '))):continue
                closed();uninstall(root,sub=='2')
        except (OSError,ValueError,KeyError,subprocess.CalledProcessError) as e:print(tr('Nao concluido:'),e)
def manual_main():
    root=core.detected_root()
    while True:
        print('\n========================================\n        QUALY EXHAUST BOOST 1.3\n        '+tr('INSTALACAO MANUAL')+'\n========================================')
        if root:
            print('VISE:',root)
            archive=archive_paths.detect(root,HERE.parent)
            if archive:print('audio.rpf:',archive)
        print(tr('Prepara arquivos locais sem instalar no jogo.'))
        print(tr('1 - Preparar arquivos\n2 - Alterar pasta VISE\n3 - Alterar caminho do audio.rpf\n0 - Sair'))
        try:
            op=input(tr('Opcao [1]: ')).strip() or '1'
            if op=='0':return
            if op not in ('1','2','3'):continue
            if root is None or op=='2':
                chosen=core.choose_root(root)
                if not chosen:continue
                root=chosen
                if op=='2':continue
            if op=='3':
                archive=archive_paths.choose(root,HERE.parent,force=True)
                if archive:archive_paths.remember(root,archive)
                continue
            print(tr('1 - CUTE\n2 - SPORT (recomendado)\n3 - FULL POWER\n0 - Voltar'))
            pr=input(tr('Perfil [2]: ')).strip() or '2'
            if pr not in ('1','2','3'):continue
            if not yes(input(tr('Jogo e launcher fechados? S/N [N]: '))):continue
            closed()
            export_manual(root,{'1':3,'2':5,'3':8}[pr])
        except (OSError,ValueError,KeyError,subprocess.CalledProcessError) as e:
            print(tr('Nao concluido:'),e)

if __name__=='__main__':
    try:
        if len(sys.argv)>=2 and sys.argv[1]=='--check-audio':
            root=Path(sys.argv[2]).resolve() if len(sys.argv)==3 else core.detected_root()
            if root is None:root=core.choose_root(None)
            if root is None:raise ValueError('VISE folder not found')
            check_audio(root)
        elif len(sys.argv)==2 and sys.argv[1]=='--manual':manual_main()
        else:main()
    except (KeyboardInterrupt,EOFError):print(tr('\nEncerrado.'))
    except (OSError,ValueError,subprocess.CalledProcessError) as e:
        print(tr('Nao concluido:'),e)
        sys.exit(1)

