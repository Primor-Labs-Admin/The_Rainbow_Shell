# Third-party notices · Avisos de terceiros

*English and Português side by side.*

The Rainbow Shell's own code is under the MIT license in [`LICENSE`](LICENSE) (Copyright (c) 2026 Capivara Elétrica).
It stands on other people's work, listed here with what each piece is used for and its license. The engine's full list
of sources and research leads is [`motor/CREDITS.md`](motor/CREDITS.md).

O código próprio do The Rainbow Shell está sob a licença MIT de [`LICENSE`](LICENSE). Ele se apoia no trabalho de
outras pessoas, listado aqui com o uso de cada peça e a licença dela. A lista completa de fontes do motor é
[`motor/CREDITS.md`](motor/CREDITS.md).

## The game · O jogo

*Chrono Trigger* (SNES, 1995) is by Square Co., Ltd., now Square Enix. Every byte of the game belongs to them, and
none of it is in this repository: the program reads the game from a copy that you own. "Chrono Trigger" is a trademark
of Square Enix; SNES is a trademark of Nintendo. This project is not affiliated with or endorsed by either.

*Chrono Trigger* é da Square Co., Ltd., hoje Square Enix. Cada byte do jogo é deles e nenhum está neste repositório: o
programa lê o jogo da cópia que você tem. Este projeto não tem ligação com a Square Enix nem com a Nintendo.

## Code in this repository · Código neste repositório

| What · O quê | Where · Onde | Used for · Para quê | License · Licença |
|---|---|---|---|
| [BelthasarProject](https://github.com/TemplarServant/BelthasarProject), by The BelthasarProject contributors | `motor/` | The native C engine started from this project; it is now developed here ([`motor/ORIGEM.md`](motor/ORIGEM.md)) | MIT ([`motor/LICENSE`](motor/LICENSE)) |
| [LakeSnes](https://github.com/elzo-d/LakeSnes), by angelo_wf (elzo-d) and contributors | `motor/snes/` | The SNES core of the *oracle*, which runs your ROM on your machine to prepare the game's data and to check the engine | MIT ([`motor/snes/LICENSE.LakeSnes.txt`](motor/snes/LICENSE.LakeSnes.txt)) |
| [dr_mp3](https://github.com/mackron/dr_libs), by David Reid | `motor/src/dr_mp3.h` | Decoding the MP3 files of voice mods | Public domain (Unlicense) or MIT-0, at your choice |

## Shipped in the Linux package (not in this repository) · No pacote Linux (fora deste repositório)

| What · O quê | Version | Used for · Para quê | License · Licença |
|---|---|---|---|
| [Godot Engine](https://godotengine.org/) (official export template) | 4.4.1 | Runs the Abalone interface | MIT; Godot's own third-party notices travel in the package (`LICENCAS/COPYRIGHT.Godot.txt`) |
| [SDL2](https://github.com/libsdl-org/SDL) | 2.30.10 | Window, input and sound of the engine | zlib (`LICENCAS/LICENSE.SDL2.txt`) |

## Official mod packages (Releases and the Linux package) · Pacotes de mod oficiais

| Package · Pacote | Contents · Conteúdo | Origin · Origem |
|---|---|---|
| Idioma | Brazilian Portuguese fan translation (ids + Portuguese text only; the original text comes from the player's own data) · tradução de fã para o português (só ids e texto em português) | Written for this project · escrita para este projeto |
| Vozes | Synthetic voice lines in Portuguese and synthetic battle sounds (strikes, techniques, cursor) · falas sintéticas em português e sons sintéticos de batalha (golpes, técnicas, cursor) | Generated with [ElevenLabs](https://elevenlabs.io) for this project · gerados com ElevenLabs para este projeto |
| Widescreen | Settings, wide-menu icons, a bitmap font and world-map block edits · ajustes, ícones, uma fonte de pixels e edições de blocos do mapa-múndi | Icons drawn for this project; font8x8 by Daniel Hepper (public domain); map edits made for the engine · ícones próprios; font8x8 de Daniel Hepper (domínio público) |
| Extensoes | Settings only · só ajustes | This project · este projeto |

Before each release every package is scanned against the ROM (24-byte windows) and against the game's script (40
characters): no part of the game is inside. · Antes de cada versão, cada pacote é varrido contra a ROM e contra o
roteiro do jogo: nenhuma parte do jogo vai dentro.

Fonts shipped with the interface, all under the SIL Open Font License 1.1 (texts beside each font and in `LICENCAS/`). ·
Letras distribuídas com a interface, todas na licença SIL Open Font License 1.1 (textos ao lado de cada letra e em `LICENCAS/`).

| Font · Letra | Where · Onde | Theme · Tema |
|---|---|---|
| Crimson Pro | `abalone/project/madreperola/fonts/` | Madrepérola |
| Marcellus, by Astigmatic; Rosario, by The Rosario Project Authors | `abalone/project/abalone_ui/` | Abalone |
| Alegreya SC, by The Alegreya Project Authors; Alegreya Sans, by The Alegreya Sans Project Authors | `abalone/project/timeegg/` | Time Egg |

## Ideas and published methods · Ideias e métodos publicados

Written from scratch in this project; no code copied. · Escritos do zero neste projeto; nenhum código copiado.

| Method · Método | Where · Onde | Source · Fonte |
|---|---|---|
| Sharp bilinear | `abalone/project/filtros_video.gd` | Idea of Themaister's sharp-bilinear (libretro, public domain) |
| CRT beam and mask | `abalone/project/filtros_video.gd` | Idea of Timothy Lottes' crt-lottes (public domain). Nothing from crt-royale (GPL). |
| 3D diorama: scale model on a cut base, sun shadows, figures of blocks, battles on the model · diorama 3D | `motor/src/ct_voxel_diorama.h` | Idea of the [Dramatic Shape Voxel Mod](https://github.com/ChristianSilvermoon/DramaticShapeVoxelMod-Archive) by DramaticShape (MIT), the diorama mode of the Pokémon Gen 1 Recomp port. Nothing from that port (GPLv3) nor from the mod's code. |
| Smooth outlines (xBR) | `abalone/project/filtros_video.gd` | Hyllian's xBR edge rule (published 2011; his reference shader is MIT) |
| Analog TV (NTSC) | `abalone/project/filtros_video.gd` | Public YIQ coefficients; nothing from blargg's snes_ntsc (LGPL) or libretro NTSC shaders (GPL) |
| MMPX magnifier | `motor/src/ct_te_mmpx.h` | McGuire and Gagiu, *MMPX Style-Preserving Pixel Art Magnification*, JCGT 10(2), 2021 |

## Reverse-engineering references · Referências de engenharia reversa

Consulted for names and data layouts, checked against the ROM before use; no text or code copied unless stated in
[`motor/CREDITS.md`](motor/CREDITS.md): CTViewer (MIT), Temporal Flux notes, ctrando (MIT), Eternal Nightmare,
Data Crystal / TCRF, Chrono Compendium, ChronoRET (MIT), ct_disassembly (CC0), and the method of snesrev/zelda3.

## Videos · Vídeos

The opening videos shipped from this version on are by the **AiGamime** YouTube channel
([youtube.com/@AIGamime](https://www.youtube.com/@AIGamime)), used here with the author's permission, and credited to him.
The player can turn them off (Settings > General > "Vídeos do canal AiGamime"). The files are
`abalone/project/video/abertura.ogv` (new game), `abalone/project/video/demonstracao.ogv` (idle title screen),
`abalone/project/video/choque_marle.ogv` (Crono bumps into Marle at the Fair) and `abalone/project/video/marle_sumico.ogv` (Marle vanishes at the Telepod).

Os vídeos de abertura entregues a partir desta versão são do canal **AiGamime** no YouTube
([youtube.com/@AIGamime](https://www.youtube.com/@AIGamime)), usados aqui com autorização do autor e com os créditos
dados a ele. O jogador pode desligá-los (Configurações > Geral > "Vídeos do canal AiGamime"). Os arquivos são
`abalone/project/video/abertura.ogv` (jogo novo), `abalone/project/video/demonstracao.ogv` (tela de título parada),
`abalone/project/video/choque_marle.ogv` (Crono esbarra na Marle na Feira) e `abalone/project/video/marle_sumico.ogv` (Marle some no Telepod).

## Production · Produção

Executive production and creative direction · Produção executiva e direção criativa: **Capivara Elétrica**
([YouTube @CapivaraEletricaLab](https://www.youtube.com/@CapivaraEletricaLab)). The Capivara Elétrica logo
(`abalone/project/branding/`) is the producer's mark, not covered by the MIT license of the code. · O logotipo da
Capivara Elétrica é marca do produtor e não entra na licença MIT do código.

Written with the help of AI assistants: Claude Code (Anthropic) and ChatGPT / Codex (OpenAI). · Escrito com a ajuda de
assistentes de IA: Claude Code (Anthropic) e ChatGPT / Codex (OpenAI).
