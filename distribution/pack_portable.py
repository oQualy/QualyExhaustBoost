"""Create a portable distribution from the approved MSVC build and official CPython."""
import hashlib
import json
import os
from pathlib import Path
import shutil
import sys
import zipfile

ROOT=Path(__file__).resolve().parents[1]
STAGE=ROOT/'portable-stage'
if STAGE.exists():shutil.rmtree(STAGE)
STAGE.mkdir()
shutil.copytree(ROOT/'Data',STAGE/'Data',ignore=shutil.ignore_patterns('build','__pycache__','Runtime','Prebuilt'))
shutil.copy2(ROOT/'Instalar.bat',STAGE/'Instalar.bat')
data=STAGE/'Data'
pre=data/'Prebuilt';pre.mkdir()
hashes={}
for name in ('QualyDSP.asi','ShiftPopBang.asi'):
    src=ROOT/'Data/Core/build'/name
    shutil.copy2(src,pre/name)
    hashes[name]=hashlib.sha256(src.read_bytes()).hexdigest()
(pre/'manifest.json').write_text(json.dumps({'format':1,'source_commit':os.environ['GITHUB_SHA'],'files':hashes},indent=2),encoding='utf-8')
rt=data/'Runtime';rt.mkdir()
with zipfile.ZipFile(sys.argv[1]) as z:
    z.extractall(rt)
pth,=rt.glob('python*._pth')
# CPython embeddable isolates sys.path; include both main and child-script modules.
pth.write_text(pth.read_text().rstrip()+'\n..\n..\\Core\\catalog\n',encoding='utf-8')
# The official runtime ships its own license; do not remove it.
assert (rt/'LICENSE.txt').is_file()
readme=data/'LEIA-ME.txt'
readme.write_text(
    'QUALY EXHAUST BOOST 1.0 - PORTABLE INSTALLER\n\n'
    'Execute Instalar.bat com o jogo e launcher fechados.\n'
    'Requer Windows x64 e VISE. Python e plugins pre-compilados incluidos; '
    'nao precisa instalar Python nem Visual Studio Build Tools.\n'
    'Ctrl+B: CUTE / SPORT / FULL POWER / OFF.\n'
    'Usa somente os dados locais do jogo. Se audio.rpf estiver comprimido, '
    'a extracao manual de arquivos originais pode ser necessaria.\n\n'
    'Run Instalar.bat with the game and launcher closed.\n'
    'Requires Windows x64 and VISE. Bundled Python and prebuilt plugins; '
    'no separate Python or Visual Studio installation.\n'
    'Ctrl+B cycles profiles. May require original files manually extracted '
    'from your local game if the archive is compressed.\n'
    'Tested gameplay target: GTA VI 1.0.2.1 / Darner + VISE.\n'
    'Source and third-party licenses are included.\n',encoding='utf-8')
