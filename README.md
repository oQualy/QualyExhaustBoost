# QualyExhaust Overhaul 2.0

![QualyExhaust Overhaul 2.0](banner.png)

**Original Rockstar audio. Reengineered for realism.**  
*Áudio original da Rockstar. Reprojetado para maior realismo.*

[**Download / Baixar 2.0**](https://github.com/oQualy/QualyExhaustBoost/releases/tag/v2.0) · [English](#english) · [Português (Brasil)](#português-brasil)

> Download the compiled release ZIP, not the GitHub-generated source archive. / Baixe o ZIP compilado da release, não o arquivo de fontes automático do GitHub.

## English

QualyExhaust Overhaul 2.0 replaces QualyExhaustBoost. It is a vehicle audio overhaul, not just a volume boost. It works directly with Rockstar's original sound banks and audio system, preserving their sonic identity, natural transitions and spatial positioning. No external engine recordings; no changes to physical RPM, horsepower or handling.

### QualyEngineLab — Engine sound optimization

- **213 vehicle models and 72 native sound-bank groups.**
- Individual model identification and real-time granular playback phase, pitch and cadence calibration across the RPM-related range.
- 134 individual mechanical-reference adjustments across R3/R4, alongside existing bank-based calibration. Vehicles can retain distinct characteristics even when sharing the same original recordings.
- Harley-Davidson-inspired V-Twin Potato-Potato idle cadence on Avarus, Sovereign and Zombie Bobber.
- Engine calibration stays active for the player and traffic, independently of exhaust boost.

The native recordings limit achievable fidelity; coverage does not mean all 213 models were individually sound-tested or match their real-world counterparts exactly.

### QualyDSP — Clean exhaust boost

Selective amplification with smooth gain transitions and dynamic peak control, without additional exhaust EQ. Preserves the calibrated timbre and original spatial positioning.

| Profile | Gain |
|---|---:|
| CUTE | +3 dB |
| SPORT (default) | +6 dB |
| FULL POWER | +9 dB |
| CUSTOM | 0–9 dB (0.5 dB steps) |

Upgraded exhaust required where customization is available. Cataloged stock-only vehicles such as Thrax receive extra effects only while driven by the player. Stock NPC exhausts are not boosted; EngineLab remains active in traffic.

### Pops, flames, turbo and first-person audio

- Native exhaust pops during supported shifts and deceleration; dynamic flames on supported outlets.
- Native turbo enhancement where supported, independent pop and flame switches.
- First-person spatial car audio correction. Compatible Darner builds use **Centred Car Sound** instead of the standalone Interior Fix ASI; enable that option in Darner. Unknown versions ask for confirmation.
- Personal watercraft remain native. Effects depend on original banks and supported routes.

### Controls

**ESC > VISE Plugins > QualyExhaust Overhaul**

- **Ctrl+B:** toggle exhaust boost only; previous gain retained.
- **Ctrl+Shift+B:** cycle CUTE, SPORT and FULL POWER.
- Adjust gain, pops and flames in the integrated menu. Compatible preferences are saved.

### Installation

Requires GTA VI 1.0.2.1, Windows x64 and VISE with ASI support.

1. Download **QualyExhaust_Overhaul_2.0.zip** from the [official release](https://github.com/oQualy/QualyExhaustBoost/releases/tag/v2.0). Extract everything into a new folder. Close the game and launcher.
2. Run **Instalar.bat**, select Install/Update and confirm the VISE folder and original local audio.rpf if prompted.
3. Wait for 100% and file verification. Backups and compatible preferences are retained.
4. For manual installation, run **Instalacao_Manual.bat** and follow the exported README.txt. No game files are changed during export.
5. To uninstall an automatic installation, use option 2. For manual installation, restore your own backups. Never delete shared plugin/mod folders.

No separate Python, compiler or previous Qualy version required. R4 was compiled and gameplay-tested by Qualy; final installer changes were tested with offline fixtures. Other runners, Linux and custom vehicle packs have not been fully validated.

## Português (Brasil)

O QualyExhaust Overhaul 2.0 substitui o QualyExhaustBoost. É uma reformulação do áudio automotivo, não apenas um aumento de volume. Trabalha diretamente com os bancos sonoros e o sistema de áudio originais da Rockstar, preservando a identidade sonora, as transições naturais e a espacialização. Sem gravações externas de motores, sem alterar RPM físico, potência ou dirigibilidade.

### QualyEngineLab — Otimização dos motores

- **213 modelos de veículos e 72 grupos de bancos sonoros nativos.**
- Identificação individual e calibração em tempo real de fase, afinação e cadência da reprodução granular, ao longo da faixa relacionada ao RPM.
- 134 ajustes individuais baseados em referências mecânicas acumulados em R3/R4, além das calibrações anteriores por banco. Veículos que compartilham gravações podem apresentar características sonoras distintas.
- Marcha lenta V-Twin inspirada nas Harley-Davidson, com o icônico ritmo Potato-Potato na Avarus, Sovereign e Zombie Bobber.
- Calibração ativa no jogador e no trânsito, independentemente da amplificação do escapamento.

As gravações nativas limitam a fidelidade possível. A cobertura não significa que todos os 213 modelos foram testados individualmente ou correspondam exatamente aos motores reais.

### QualyDSP — Escapamentos esportivos

Amplificação seletiva com transições suaves de ganho e controle dinâmico de picos, sem equalização adicional do escapamento. Preserva o timbre calibrado e a espacialização original.

| Perfil | Ganho |
|---|---:|
| CUTE | +3 dB |
| SPORT (padrão) | +6 dB |
| FULL POWER | +9 dB |
| CUSTOM | 0–9 dB (passos de 0,5 dB) |

Exige escapamento esportivo quando personalizável. Veículos catalogados sem opções de escapamento, como Thrax, recebem efeitos extras apenas quando conduzidos pelo jogador. Escapamentos originais de NPCs não recebem boost; EngineLab permanece ativo no trânsito.

### Pops, chamas, turbo e áudio em primeira pessoa

- Estalos nativos nas trocas e desacelerações suportadas, chamas dinâmicas nas saídas compatíveis.
- Valorização do turbo nativo onde suportado e controles independentes de pops e chamas.
- Correção espacial automotiva em primeira pessoa. No Darner compatível, ative **Centred Car Sound** em vez do ASI Interior Fix. Versões desconhecidas pedem confirmação.
- Jet skis permanecem nativos. Os efeitos dependem dos bancos originais e rotas suportadas.

### Controles

**ESC > VISE Plugins > QualyExhaust Overhaul**

- **Ctrl+B:** liga/desliga apenas o boost, preservando o último ganho.
- **Ctrl+Shift+B:** alterna CUTE, SPORT e FULL POWER.
- Ajuste ganho, pops e chamas no menu integrado; preferências compatíveis são salvas.

### Instalação

Requer GTA VI 1.0.2.1, Windows x64 e VISE com suporte a ASI.

1. Baixe **QualyExhaust_Overhaul_2.0.zip** na [release oficial](https://github.com/oQualy/QualyExhaustBoost/releases/tag/v2.0). Extraia tudo em uma pasta nova. Feche jogo e launcher.
2. Execute **Instalar.bat**, selecione Instalar/Atualizar e confirme a pasta VISE e o arquivo local original audio.rpf, se solicitado.
3. Aguarde 100% e a verificação dos arquivos. Backups e preferências compatíveis são preservados.
4. Para instalação manual, execute **Instalacao_Manual.bat** e siga o README.txt exportado. A exportação não instala nada no jogo.
5. Para desinstalar uma instalação automática, use a opção 2. Em instalações manuais, restaure seus backups. Nunca apague pastas compartilhadas de plugins ou mods.

Não exige instalação separada de Python, compilador ou versão anterior do Qualy. A R4 foi compilada e testada em jogo por Qualy; as últimas correções do instalador passaram por testes offline. Outros launchers, Linux e packs de veículos não foram integralmente validados.

## Source code and licenses / Código-fonte e licenças

Free mixed-license distribution / Distribuição gratuita com licenciamento misto. The 2.0 open-component source archive **QualyExhaust_Overhaul_2.0_Fontes_Abertas.zip** is attached to the [v2.0 release](https://github.com/oQualy/QualyExhaustBoost/releases/tag/v2.0). It includes open installer, menu, ShiftPopBang, Interior Fix and supporting sources. QualyEngineLab and QualyDSP private 2.0 sources are excluded. The existing repository files and earlier GPL releases remain historical and retain their original terms. Use the attached 2.0 source archive, not the automatically generated source archives.

O ZIP de fontes abertas está anexado à release 2.0. As fontes privadas da 2.0 do QualyEngineLab e QualyDSP não estão incluídas. O código histórico e as versões GPL anteriores permanecem sob suas licenças originais. Consulte Documentacao/LICENCAS.md, LICENSE e Licencas/ nos pacotes. Extractor embedded-data provenance and some dependency notices remain unresolved / A procedência de dados incorporados ao extrator e alguns avisos de dependências permanecem pendentes, conforme EXTRATOR.md. No claim of legal clearance / Sem declaração de liberação jurídica.

Credits / Créditos: Qualy (oQualy), charliik (ShiftPopBang), VISE SDK and OpenRage contributors. All original notices retained. No game archives or locally extracted files are distributed. Unofficial fan project, not affiliated with Rockstar Games or Take-Two Interactive.

[Report issues / Relatar problemas](https://github.com/oQualy/QualyExhaustBoost/issues) · [Previous releases / Versões anteriores](https://github.com/oQualy/QualyExhaustBoost/releases)
