# QualyExhaustBoost

**1.3 | GTA VI exhaust audio and visual effects mod compatible with VISE. Requires VISE for the exhaust boost.**

QualyExhaustBoost enhances the original vehicle exhaust sounds without replacing them with external recordings. It adds a more aggressive exhaust character to vehicles with sport exhaust upgrades while retaining their individual sound. The bundled first-person correction is independent of exhaust boost profiles.

> [!IMPORTANT]
> **The mod’s effects apply exclusively to non-stock (aftermarket) exhausts. Stock exhausts receive no boost; the independent first-person listener correction can affect their spatial presentation.**

## Download and gameplay demonstration

**[Download QualyExhaustBoost 1.3](https://github.com/oQualy/QualyExhaustBoost/releases/latest)**

https://github.com/user-attachments/assets/34470d61-a479-4a9e-952d-7026486b330d

## Features

- Enhanced native exhaust audio for sport exhaust upgrades.
- Independent processing for multiple vehicles, with improved continuity during vehicle changes and motorcycle recovery.
- Refined exhaust clarity, pops, backfires and dynamic flames.
- Three selectable boost profiles and an OFF mode.
- In-game VISE notifications when switching profiles.
- Automatic first-person vehicle audio correction using the independent QualyInteriorAudioFix plugin.
- Supports separate game and VISE directories, including manual selection of the local audio.rpf.
- Local manual installation export for custom plugin/mod directories.
- Compact bilingual installer with automatic Windows language detection (English or Brazilian Portuguese), installation, updates and removal.

## In-game controls

Press **Ctrl+B** to cycle **CUTE → SPORT → FULL POWER → OFF** without restarting the game. The first-person correction is automatic and independent of Ctrl+B.

## Installation

1. Download `QualyExhaustBoost_v1.3.zip` from the [latest release](https://github.com/oQualy/QualyExhaustBoost/releases/latest).
2. Extract the ZIP and close the game and launcher.
3. Run Instalar.bat, choose Install / Update, and select a profile. Preparation may take a few minutes.

Requires a working VISE installation. The release ZIP includes the Windows x64 Python runtime and precompiled plugins; no separate Python or Visual Studio C++ Build Tools installation is needed. Download the release ZIP, not the GitHub-generated source archive, for installation. Building from source may require Python and C++ Build Tools. The installer uses original local game audio data; no original game audio assets are bundled. The bundled OpenRage CLI extracts and verifies the supported audio configuration automatically when needed; no separate OpenRage installation is required.

### Separate game / VISE folders
Use option 3 to select the directory containing vise_core.dll and ViceHook.dll. The installer looks for audio.rpf in the VISE directory, its parent, a bounded set of higher directories, and the installer directory. If it is missing, the installer asks for the original archive or game folder. Option 4 in Instalar.bat can change that path at any time. Nothing needs to be moved; the selected path is saved per VISE directory. The original audio.rpf is read only.

### Manual installation
Run `Instalacao_Manual.bat`, select Prepare files, choose a profile and an export destination outside the game. Use its path options to change the VISE folder or audio.rpf if necessary. The installer generates a local set of files in a new folder, without installing the mod. Copy the contents of its Files directory into your custom VISE layout, preserving paths, following the included README.txt and manifest.json. Back up existing files before copying. Manual copies are not managed by the automatic uninstaller; remove or restore them using the manifest and your backup. Do not distribute the locally generated files.

## Version 1.3 — Installer compatibility
- Independently locates the original local audio.rpf and VISE, with manual selection and saved paths.
- Adds a separate `Instalacao_Manual.bat` for local manual preparation/export without changing game or VISE files.
- Keeps all three shipped ASI binaries byte-for-byte identical to 1.2, as well as all audio profiles and source DSP settings.
- Offline installer regression and simulated separate-directory tests passed. The owner verified a managed upgrade and local manual export with original archive extraction on Windows/Darner; the Jaxe layout still requires an in-game user test.

## Version 1.2 — What's new

- Includes the automatic QualyInteriorAudioFix v1.0 plugin.
- Removes the audio-extraction verification menu option; automatic extraction remains unchanged.
- Keeps the existing exhaust DSP and pops/flames binaries unchanged.
- Existing v1.1 installer backups are migrated; any previously installed standalone interior plugin is preserved as the uninstall baseline.
- For an existing v1.1 installation, the interior fix can also be installed manually by copying the single ASI from Data/InteriorFix to native/plugins. Use the v1.2 installer for a fully managed update.

The standalone correction is also available at [Qualy First-Person Audio Fix](https://github.com/oQualy/Qualy-First-Person-Audio-Fix). Do not install a duplicate copy.

## Compatibility

Gameplay tested with GTA VI 1.0.2.1, Darner and VISE. Linux ports that can load Windows VISE and ASI plugins through a compatibility layer may work, but Linux, other runners and custom vehicle packs have not been fully validated. Version 1.1 was verified on Windows with a clean installation, automatic extraction of all three required audio configuration files, and gameplay. The existing boost plugins remain unchanged; v1.2 adds the independent interior audio plugin, tested separately in Windows gameplay. The owner successfully ran the v1.2 installer and confirmed the included ASI. Version 1.3 adds independent installer paths and local manual export. The v1.3 installer has been verified with offline fixtures and a Windows/Darner upgrade and manual export; Jaxe itself has not yet been tested.

## Português (Brasil)

> [!IMPORTANT]
> **Os efeitos do mod são aplicados exclusivamente a escapamentos não originais (modificados). Escapamentos originais não recebem boost; a correção independente em primeira pessoa também pode afetar sua espacialização.**

O QualyExhaustBoost melhora o ronco original dos escapamentos esportivos, preservando o caráter sonoro de cada veículo. O mod inclui processamento independente por veículo, melhorias de continuidade na troca de veículos, pops, flames e perfis selecionáveis durante o jogo.

**Ctrl+B:** CUTE → SPORT → FULL POWER → OFF, com notificação do VISE. A correção de áudio em primeira pessoa é automática e independente do perfil.

Baixe o ZIP na [release mais recente](https://github.com/oQualy/QualyExhaustBoost/releases/latest), extraia, feche o jogo e o launcher e execute o instalador. A preparação pode levar alguns minutos. O idioma é detectado automaticamente pelo Windows. O VISE é obrigatório. O ZIP da release já inclui Python para Windows x64 e os plugins compilados; não é necessário instalar Python ou Visual Studio C++ Build Tools separadamente. A extração dos arquivos locais de áudio é automática, sem precisar instalar OpenRage. Linux com camada de compatibilidade pode funcionar, mas ainda não foi validado. A v1.1 foi testada com instalação limpa e gameplay no Windows. A v1.2 inclui o corretor independente, testado em gameplay no Windows. O instalador da v1.2 foi executado com sucesso e o ASI foi confirmado. O pacote integrado ainda não teve um teste completo de gameplay relatado. Para adicionar apenas o corretor a uma instalação v1.1, copie o ASI de Data/InteriorFix para native/plugins com o jogo fechado. Para atualização gerenciada, use o instalador da v1.3.

### Novidades da v1.3

- Localização do audio.rpf independente da pasta VISE. Se não encontrado, informe o arquivo original ou a pasta do jogo. A opção 4 do Instalar.bat permite alterar o caminho; o caminho é salvo por instalação do VISE.
- Execute Instalacao_Manual.bat e selecione Preparar arquivos para preparar os componentes locais sem instalar nada no jogo. Copie o conteúdo da pasta Files para seu VISE mantendo os caminhos, seguindo o README e o manifesto de arquivos; faça backup antes. A desinstalação automática não gerencia cópias manuais. Não redistribua os arquivos locais gerados.
- Os três plugins ASI e os perfis de áudio permanecem idênticos aos da v1.2. Testes simulados aprovados. Atualização e exportação manual validadas pelo autor no Windows/Darner; falta validar o Jaxe.

## Source code and licenses / Código-fonte e licenças

The source files and build scripts are publicly available for review:

- [QualyDSP source (C++ and assembly)](Data/Core/dsp)
- [ShiftPopBang source (C++)](Data/Core/pops/ShiftPopBang.cpp)
- [QualyInteriorAudioFix source](Data/InteriorFix/Source)
- [Installer source (Python)](Data/installer.py), [automatic extraction](Data/audio_inputs.py), [UI](Data/ui.py) and [Windows launcher](Instalar.bat)
- [Build script](Data/Core/build.bat) — run `build.bat metal` from `Data/Core` to build both plugins with Visual Studio C++ Build Tools.

The root [LICENSE](LICENSE) reproduces the existing [GNU GPL v3 license in Data/Core](Data/Core/LICENSE). The [ShiftPopBang MIT license and original copyright notice](Data/Core/pops/LICENSE) remain intact and apply to the MIT-licensed component. Third-party components retain their respective licenses. OpenRage 0.2.0 CLI is included unmodified in the release ZIP with the upstream license notices, [upstream source](https://github.com/openragee/openrage) and README.

Os links acima permitem consultar os códigos-fonte, o instalador e o script de compilação. As licenças originais GPL v3 e MIT foram preservadas.

## Feedback

Report compatibility issues and vehicle-specific behavior through [GitHub Issues](https://github.com/oQualy/QualyExhaustBoost/issues).

The previous [1.0 Preview](https://github.com/oQualy/QualyExhaustBoost/releases/tag/v1.0-preview) remains available for historical reference.

## Disclaimer

Unofficial fan project, not affiliated with Rockstar Games or Take-Two Interactive. Third-party components remain subject to their respective licenses.

