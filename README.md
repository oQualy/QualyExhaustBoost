# QualyExhaustBoost

**1.2 — First-Person Audio Fix | GTA VI exhaust audio and visual effects mod compatible with VISE. Requires VISE for the exhaust boost.**

QualyExhaustBoost enhances the original vehicle exhaust sounds without replacing them with external recordings. It adds a more aggressive exhaust character to vehicles with sport exhaust upgrades while retaining their individual sound. The bundled first-person correction is independent of exhaust boost profiles.

> [!IMPORTANT]
> **The mod’s effects apply exclusively to non-stock (aftermarket) exhausts. Stock exhausts receive no boost; the independent first-person listener correction can affect their spatial presentation.**

## Download and gameplay demonstration

**[Download QualyExhaustBoost 1.2](https://github.com/oQualy/QualyExhaustBoost/releases/latest)**

https://github.com/user-attachments/assets/34470d61-a479-4a9e-952d-7026486b330d

## Features

- Enhanced native exhaust audio for sport exhaust upgrades.
- Independent processing for multiple vehicles, with improved continuity during vehicle changes and motorcycle recovery.
- Refined exhaust clarity, pops, backfires and dynamic flames.
- Three selectable boost profiles and an OFF mode.
- In-game VISE notifications when switching profiles.
- Automatic first-person vehicle audio correction using the independent QualyInteriorAudioFix plugin.
- Compact bilingual installer with automatic Windows language detection (English or Brazilian Portuguese), installation, updates and removal.

## In-game controls

Press **Ctrl+B** to cycle **CUTE → SPORT → FULL POWER → OFF** without restarting the game. The first-person correction is automatic and independent of Ctrl+B.

## Installation

1. Download `QualyExhaustBoost_v1.2.zip` from the [latest release](https://github.com/oQualy/QualyExhaustBoost/releases/latest).
2. Extract the ZIP and close the game and launcher.
3. Run Instalar.bat, choose Install / Update, and select a profile. Preparation may take a few minutes.

Requires a working VISE installation. The release ZIP includes the Windows x64 Python runtime and precompiled plugins; no separate Python or Visual Studio C++ Build Tools installation is needed. Download the release ZIP, not the GitHub-generated source archive, for installation. Building from source may require Python and C++ Build Tools. The installer uses original local game audio data; no original game audio assets are bundled. The bundled OpenRage CLI extracts and verifies the supported audio configuration automatically when needed; no separate OpenRage installation is required.

## Version 1.2 — First-Person Audio Fix

- Includes the automatic QualyInteriorAudioFix v1.0 plugin.
- Removes the audio-extraction verification menu option; automatic extraction remains unchanged.
- Keeps the existing exhaust DSP and pops/flames binaries unchanged.
- Existing v1.1 installer backups are migrated; any previously installed standalone interior plugin is preserved as the uninstall baseline.
- For an existing v1.1 installation, the interior fix can also be installed manually by copying the single ASI from Data/InteriorFix to native/plugins. Use the v1.2 installer for a fully managed update.

The standalone correction is also available at [Qualy First-Person Audio Fix](https://github.com/oQualy/Qualy-First-Person-Audio-Fix). Do not install a duplicate copy. Full manual installation of the exhaust boost is not included in this release.

## Compatibility

Gameplay tested with GTA VI 1.0.2.1, Darner and VISE. Linux ports that can load Windows VISE and ASI plugins through a compatibility layer may work, but Linux, other runners and custom vehicle packs have not been fully validated. Version 1.1 was verified on Windows with a clean installation, automatic extraction of all three required audio configuration files, and gameplay. The existing boost plugins remain unchanged; v1.2 adds the independent interior audio plugin. The standalone automatic interior plugin was tested in gameplay on Windows; the v1.2 installer was successfully run and its installed ASI confirmed. A separate full gameplay test of the combined v1.2 package has not been reported.

## Português (Brasil)

> [!IMPORTANT]
> **Os efeitos do mod são aplicados exclusivamente a escapamentos não originais (modificados). Escapamentos originais não recebem boost; a correção independente em primeira pessoa também pode afetar sua espacialização.**

O QualyExhaustBoost melhora o ronco original dos escapamentos esportivos, preservando o caráter sonoro de cada veículo. O mod inclui processamento independente por veículo, melhorias de continuidade na troca de veículos, pops, flames e perfis selecionáveis durante o jogo.

**Ctrl+B:** CUTE → SPORT → FULL POWER → OFF, com notificação do VISE. A correção de áudio em primeira pessoa é automática e independente do perfil.

Baixe o ZIP na [release mais recente](https://github.com/oQualy/QualyExhaustBoost/releases/latest), extraia, feche o jogo e o launcher e execute o instalador. A preparação pode levar alguns minutos. O idioma é detectado automaticamente pelo Windows. O VISE é obrigatório. O ZIP da release já inclui Python para Windows x64 e os plugins compilados; não é necessário instalar Python ou Visual Studio C++ Build Tools separadamente. A extração dos arquivos locais de áudio é automática, sem precisar instalar OpenRage. Linux com camada de compatibilidade pode funcionar, mas ainda não foi validado. A v1.1 foi testada com instalação limpa e gameplay no Windows. A v1.2 inclui o corretor independente; o corretor automático independente foi testado em gameplay no Windows; o instalador v1.2 foi executado com sucesso e a presença do ASI foi confirmada. O pacote integrado ainda não teve um teste completo de gameplay relatado. Para adicionar apenas o corretor a uma instalação v1.1, copie o ASI de Data/InteriorFix para native/plugins com o jogo fechado. Para atualização gerenciada, use o instalador v1.2.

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

