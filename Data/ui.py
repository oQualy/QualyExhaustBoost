"""Installer language follows the Windows display language; English fallback."""
import ctypes
import sys

def language(get_ui_language=None):
    try:
        if get_ui_language is None:
            if sys.platform != 'win32':return 'en'
            get_ui_language=ctypes.windll.kernel32.GetUserDefaultUILanguage
        return 'pt-BR' if int(get_ui_language())==0x0416 else 'en'
    except (AttributeError,OSError,TypeError,ValueError):
        return 'en'

LANG=language()
PAIRS={
'INSTALACAO MANUAL':'MANUAL INSTALLATION',
'Prepara arquivos locais sem instalar no jogo.':'Prepares local files without installing into the game.',
'1 - Preparar arquivos\n2 - Alterar pasta VISE\n3 - Alterar caminho do audio.rpf\n0 - Sair':'1 - Prepare files\n2 - Change VISE folder\n3 - Change audio.rpf path\n0 - Exit',
'1 - Instalar / Atualizar\n2 - Desinstalar\n3 - Alterar pasta VISE\n4 - Alterar caminho do audio.rpf\n0 - Sair':'1 - Install / Update\n2 - Uninstall\n3 - Change VISE folder\n4 - Change audio.rpf path\n0 - Exit',
'audio.rpf nao localizado automaticamente.':'audio.rpf could not be located automatically.',
'Informe o caminho do audio.rpf original ou da pasta do jogo.':'Enter the path of the original audio.rpf or game folder.',
'Caminho do audio.rpf (0 para voltar)':'audio.rpf path (0 to go back)',
'audio.rpf invalido ou inexistente. Tente novamente.':'Invalid or missing audio.rpf. Try again.',
'Nao foi possivel salvar o caminho do audio.rpf.':'Could not save the audio.rpf path.',
'Pasta de destino da exportacao (0 para voltar)':'Export destination folder (0 to go back)',
'Pasta de destino inexistente.':'Export destination folder does not exist.',
'Escolha uma pasta fora do jogo e do VISE.':'Choose a folder outside the game and VISE.',
'Arquivos preparados. Nenhum arquivo do jogo ou VISE foi alterado:':'Files prepared. No game or VISE files were changed:',
'QualyInteriorAudioFix desconhecido; preservado.':'Unknown QualyInteriorAudioFix; preserved.',
'Correcao de audio em primeira pessoa: automatica.':'First-person audio correction: automatic.', 
'1 - Instalar / Atualizar\n2 - Desinstalar\n3 - Alterar pasta VISE\n4 - Verificar extracao de audio\n0 - Sair':'1 - Install / Update\n2 - Uninstall\n3 - Change VISE folder\n4 - Check audio extraction\n0 - Exit',
'Extraia do audio.rpf original com OpenRage, se necessario:':'Extract from the original audio.rpf using OpenRage, if needed:',
'Preparando a configuracao HQ a partir dos arquivos locais do jogo...':'Preparing the HQ configuration from local game files...',
'Caminho inesperado: ':'Unexpected path: ',
'Caminho redirecionado: ':'Redirected path: ',
'Arquivo esperado: ':'Expected a file: ',
'Falha de verificacao: ':'Verification failed: ',
'Feche o GTA VI e o launcher.':'Close GTA VI and the launcher.',
'Manifesto invalido.':'Invalid manifest.',
'Hash invalido.':'Invalid hash.',
'Backup corrompido: ':'Corrupt backup: ',
'Backup de formato desconhecido.':'Unknown backup format.',
'Alteracao externa durante transacao: ':'External change during transaction: ',
'Arquivos mudaram durante a preparacao. Nada instalado.':'Files changed during preparation. Nothing was installed.',
'Verificacao final falhou.':'Final verification failed.',
'Outro mod usa ':'Another mod uses ',
'; preservado.':'; preserved.',
'DAT166 desconhecido; preservado.':'Unknown DAT166; preserved.',
'QualyDSP desconhecido; preservado.':'Unknown QualyDSP; preserved.',
'ShiftPopBang de outra versao/mod; preservado.':'ShiftPopBang from another version/mod; preserved.',
'Catalogo desconhecido: ':'Unknown catalog: ',
'INI sem ProfileGainDb unico; preservado.':'INI does not have a unique ProfileGainDb; preserved.',
'Existe outro override DAT26 (audioconfig_common.dat26.rel); preservado.':'Another DAT26 override exists (audioconfig_common.dat26.rel); preserved.',
'Outro plugin de boost/flames ativo; preservado.':'Another boost/flame plugin is active; preserved.',
'Pacote HQ corrompido.':'Corrupt HQ package.',
'DAT166 precisa estar neutro.':'DAT166 must have neutral gain.',
'Nao foi possivel preparar os catalogos do audio.rpf.':'Could not prepare audio.rpf catalogs.',
'Build de pops nao reconhecido.':'Unrecognized pop plugin build.',
'Build DSP nao corresponde a rota unificada.':'DSP build does not match the unified route.',
'Backup antigo preservado no local:':'Previous backup preserved in place:',
'Arquivo modificado externamente: ':'File modified externally: ',
'Preparando componentes...':'Preparing components...',
'Preparando componentes... (Pode levar alguns minutos. Aguarde.)':'Preparing components... (This may take a few minutes. Please wait.)',
'Pacote de plugins invalido ou incompleto.':'Invalid or incomplete plugin package.',
'Instalado e verificado. Perfil:':'Installed and verified. Profile:',
'| pastas antigas arquivadas:':'| previous backup folders archived:',
'Nenhuma instalacao gerenciada por este instalador.':'No installation managed by this installer.',
'Estado anterior restaurado.':'Previous state restored.',
'Mod removido / arquivos anteriores restaurados.':'Mod removed / previous files restored.',
'Backups e configuracoes preservados em':'Backups and settings preserved at',
'1 - Instalar / Atualizar\n2 - Desinstalar\n3 - Alterar pasta VISE\n0 - Sair':'1 - Install / Update\n2 - Uninstall\n3 - Change VISE folder\n0 - Exit',
'Opcao [1]: ':'Option [1]: ',
'1 - CUTE\n2 - SPORT (recomendado)\n3 - FULL POWER\n0 - Voltar':'1 - CUTE\n2 - SPORT (recommended)\n3 - FULL POWER\n0 - Back',
'Perfil [2]: ':'Profile [2]: ',
'Jogo e launcher fechados? S/N [N]: ':'Are the game and launcher closed? Y/N [N]: ',
'1 - Remover o mod\n2 - Restaurar estado anterior a esta instalacao\n0 - Voltar':'1 - Remove the mod\n2 - Restore state before this installation\n0 - Back',
'Nao concluido:':'Could not complete:',
'\nEncerrado.':'\nExiting.',
'Pressione Ctrl+B durante o jogo para alternar o perfil quando desejar. O aviso do VISE mostra o perfil ativo.':'Press Ctrl+B in-game to change the profile whenever you like. The VISE notification shows the active profile.',
'Outro mod de audio instalado; arquivo preservado.':'Another audio mod is installed; its file was preserved.',
'Localizando a configuracao original de audio...':'Locating original audio configuration...',
'Nao foi possivel localizar a configuracao automaticamente.':'Configuration could not be located automatically.',
'Use o OpenRage para extrair o DAT166 original do audio.rpf (sounds_common.dat166.rel ou hash_eea904bacae41bbe).':'Use OpenRage to extract the original DAT166 from audio.rpf (sounds_common.dat166.rel or hash_eea904bacae41bbe).',
'Caminho do arquivo extraido (0 para voltar)':'Extracted file path (0 to go back)',
'Instalacao cancelada.':'Installation canceled.',
'Arquivo invalido ou build incompativel. Tente novamente.':'Invalid file or incompatible build. Try again.',
'Compilando componentes do mod...':'Building mod components...',
'Falha ao verificar a compilacao do ASI.':'ASI build verification failed.',
'Falha ao verificar a compilacao do DSP.':'DSP build verification failed.',
'Preparando o processamento de audio. A primeira leitura pode levar alguns minutos.':'Preparing audio processing. The first scan may take a few minutes.',
'Dados de processamento de audio indisponiveis para esta instalacao.':'Audio processing data unavailable for this installation.',
'Indexando amostras de turbo (leitura local unica)...':'Indexing turbo samples (one-time local scan)...',
'Indexando amostras nativas de pops (leitura local unica)...':'Indexing native pop samples (one-time local scan)...',
'Selecione a pasta que contem vise_core.dll e ViceHook.dll.':'Select the folder containing vise_core.dll and ViceHook.dll.',
'Tambem pode informar a pasta do jogo se o VISE estiver dentro de native.':'You can also enter the game folder if VISE is in its native subfolder.',
'Pasta do VISE (0 para voltar)':'VISE folder (0 to go back)',
'Informe o caminho da pasta.':'Enter a folder path.',
'Caminho invalido. Tente novamente.':'Invalid folder path. Try again.',
'VISE nao encontrado. Confira o caminho e tente novamente.':'VISE not found. Check the path and try again.',
'Catalogo de RPM alto invalido.':'Invalid high-RPM catalog.',
'Catalogo de bus invalido.':'Invalid bus catalog.',
'Catalogo de veiculos invalido.':'Invalid road catalog.',
'Modelo duplicado':'Duplicate model',
'Pacote de veiculo invalido':'Invalid road packet',
'Catalogo de veiculos invalido':'Invalid road catalog',
'Secao INI duplicada: ':'Duplicate INI section: ',
'Secao Granular duplicada no INI; preservada.':'Duplicate Granular INI section; unchanged.',
'Perfil granular duplicado; preservado.':'Duplicate granular profile; unchanged.',
'Ganho fora do intervalo: 0-8 dB.':'Gain out of range: 0-8 dB.',
'DAT166 nao reconhecido; nenhum arquivo alterado.':'Unrecognized DAT166; no changes made.',
'Campo de onda divergente.':'Wave field mismatch.',
'Limite do perfil base: 8 dB.':'8 dB base profile limit.',
'O ganho atual nao corresponde a uma versao conhecida.':'Current gain does not match a known version.',
}
TO_PT={v:k for k,v in PAIRS.items()}
def tr(s):
    return TO_PT.get(s,s) if LANG=='pt-BR' else PAIRS.get(s,s)
def yes(s):
    return s.strip().lower() in ('s','sim','y','yes')
def profile_help():
    return tr('Pressione Ctrl+B durante o jogo para alternar o perfil quando desejar. O aviso do VISE mostra o perfil ativo.')

