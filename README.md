<p align="center">
  <img src="abalone/project/branding/capivara-eletrica-dark.png" alt="Capivara Elétrica" width="160">
</p>

<h1 align="center">The Rainbow Shell</h1>

<p align="center">
  A native engine for Linux and Windows and a new interface for your own copy of the classic SNES game <i>Chrono Trigger</i> (USA).<br>
  Um motor nativo para Linux e Windows e uma interface nova para a sua cópia do clássico <i>Chrono Trigger</i> de SNES (EUA).
</p>

<p align="center">
  <b>Executive production and creative direction / Produção executiva e direção criativa: Capivara Elétrica</b> ·
  <a href="https://www.youtube.com/@CapivaraEletricaLab">YouTube @CapivaraEletricaLab</a> ·
  <a href="#support-capivara-elétrica">☕ Support / Apoie</a>
</p>

*English first · [Português mais abaixo](#português)*

> **Unofficial fan project.** Not affiliated with, endorsed by or sponsored by Square Enix, Nintendo or any owner of
> the *Chrono Trigger* trademarks. This repository contains **no part of the game**: no ROM, no saves, no graphics,
> no music or sound, no text and no data extracted from the game. You need your own, legally obtained copy of
> *Chrono Trigger* (SNES, USA). *Chrono Trigger* is named here only to say which game this works with.

## What it is

The Rainbow Shell runs *Chrono Trigger* on Linux and Windows as a native C program, with a new interface on top:

- **The engine** (`motor/`) is a C re-implementation of the game's logic, checked frame by frame against the original
  program running in an embedded SNES core. It started from the MIT-licensed [BelthasarProject](https://github.com/TemplarServant/BelthasarProject)
  (see [`motor/ORIGEM.md`](motor/ORIGEM.md)).
- **Abalone** (`abalone/`) is the interface, built with [Godot 4.4](https://godotengine.org/): start screen, settings,
  saves, mods, and the in-game interface. Menus, dialogue boxes, battle commands, shops and the world map are drawn by
  Abalone with its own panels and font ([`docs/TUI1.md`](docs/TUI1.md)); the game's rules, timing and numbers stay the
  engine's.

**Nothing of the game is shipped.** On first run you point the program at **your own** ROM file. It checks the file,
then builds the data the game needs **on your computer**, into your user folder (10 to 30 minutes, once). The ROM is
never modified and nothing is sent anywhere.

## Official repository and continuity

Development and distribution now share this single repository. The old ctport repository is retired; no agent may publish or synchronize anything there. See [continuity policy](docs/CONTINUIDADE_OFICIAL.md). The current published release is [v1.2.0](https://github.com/Primor-Labs-Admin/The_Rainbow_Shell/releases/tag/v1.2.0). Older release sections are historical records, not current instructions.

## Version 1.2.0 — what is new

- **Dobra Viva grows (preview).** The whole world map in 1000 A.D. and 600 A.D., Guardia Forest, Guardia Castle in both eras, and the start of 600 A.D. (Truce Canyon and the village houses).
- **Party redrawn.** New HD sprites for Crono, Marle, Lucca, Frog, Robo and Ayla, and most of Magus; his remaining poses still use the original art.
- **New opening video** on a new game, skippable with any button. The four older videos are gone.
- **New Game +** from any of your saves, an image limit setting, and optional screenshot and sound attachments in *Send a report*.
- **Fixes from player reports.** Frog's Masamune is equipped and damaged saves are repaired on load; Dobra Viva now uses every processor core; turning Dobra Viva or HD sprites off is remembered; the Windows 0xC0000142 preparation error is retried (not confirmed on a real Windows PC).
- **Much smaller download**, with compact art and sounds.

## Version 1.1.9 — what is new

- **Dobra Viva (preview).** The Millennial Fair, the houses of Truce, Crono's and Lucca's homes, the inn, the market, the time gate and part of the 1000 A.D. map rebuilt in 3D. Outside Truce the original look stays, with the exception of a few rooms that share the same floor plan.
- **HD sprites (preview).** The party and many townsfolk redrawn, following the original sprite frame by frame. Characters not redrawn yet appear in the original art.
- Two independent switches on the *Dobra Viva* page of the title menu. Both come turned on and are heavier on the graphics card; the choice applies to the next game and saves are not touched.
- **Send a report.** Bugs and ideas can be sent from the title screen or the pause menu, with no name or e-mail.
- The old orchestra left the package: the game plays its original music.

## Version 1.1.7 — what is new

- **Two redrawn interfaces.** Abalone is now minimal, words over the live scene; Time Egg is a watchmaker's panel. Each has its own menu, battle and launcher layout. Rebirth gained the technique name over the hero, a panel with the party, the character switch over the list and the battle rewards piled on the right, with no button to press.
- **Enemy HP bars** (off by default): always, or with a `?` until you beat that enemy for the first time.
- **Voices.** Robo re-recorded, new Frog, Crono, Marle and Ayla lines, new boss voices, boss lines in English and a *Mixed* mode for double and triple techniques. Bosses speak less often and after the hero.
- **English.** One language option for the whole game and English technique names.
- The Epoch is drawn in HD on the world map, and the HD map figures are lighter to run.
- **Second build (2026-12-28).** The dialogue of the double and triple techniques says the new technique names (54 lines re-recorded in Portuguese), and the sound keeps a larger cushion, so small delays no longer cut it.

## Historical record — 1.1.0 candidate

The producer chose the number 1.1.0 for the next publication (2026-12-18). It is the 1.0.9 handover work R05–R09 on
the branch `fix/1.0.9-video-regressions-r01`; `main` and the published v1.09 are unchanged until the producer
approves. What changes for the player:

- **New Y menu in the new interfaces.** Abalone and Madrepérola draw their own icons in the Y menu (no more original
  icons there), the typed item description no longer flashes in English before Portuguese, and the character
  portraits and full-body figures are new illustrations (*Settings > Interface > New portraits and figures*, on in the
  recommended profile). The illustrations come in the **Extensoes** package (R65), never in this repository.
- **Double and triple techs in English unison.** With the game in English, the characters say the original English
  tech name together (Robo and Frog with their robot and frog effects); with the game in Portuguese, the Portuguese
  unison stays. The recordings come in the **Vozes** package (R14.9); since 25/12/2026 they are also in [`vozes/`](vozes/LEIA-ME.md).
- **Faster 2.5D and voxel.** The 2.5D renderer went from about 21 ms to 4–6 ms per frame and the voxel diorama's
  rasteriser is faster too, both byte for byte identical to the previous output.
- **Stability fixes.** No grey strip at the right edge of the gargoyle fight on the chained platforms in widescreen;
  the voxel diorama no longer flickers back to 2D in forests where characters walk under the tree shade; after an
  unexpected engine exit the next match opens once in a safe visual mode (your choices stay saved).
- **Measuring your own machine.** The Linux package brings `diagnostico/MEDIR.sh`, which measures the engine in every
  width and look and writes numbers only.

Records: [R05](docs/HANDOVER_VOXEL_RASTER_R05.md), [R06](docs/HANDOVER_25D_PERF_R06.md),
[R07](docs/HANDOVER_ESTABILIDADE_R07.md), [R08](docs/HANDOVER_MATRIZ_R08.md), [1.1.0](docs/RELEASE_1.1.0.md).
Physical acceptance H01–H13 on the producer's machines is still pending.

## Historical release — 1.0.9

**Historical source (main, 2026-12-16):** includes the global Madrepérola theme fix (exit confirmations, host panels, live native minimap palette and bilingual messages), validated at functional commit `70ab48f9` by [CI 49769531587](https://github.com/Primor-Labs-Admin/The_Rainbow_Shell/actions/runs/49769531587). The OpenCode roadmap and test infrastructure were consolidated via [PR #18](https://github.com/Primor-Labs-Admin/The_Rainbow_Shell/pull/18); new gameplay features remain pending. The previously published v1.09 binaries are separate from this newer source; do not assume they include these maintenance fixes. The version remains 1.0.9.

The 1.0.9 candidate consolidates the current engine and Abalone work with the optional Madrepérola visual theme. Abalone remains the default; Madrepérola is selectable and reversible. The candidate includes the three independent Start pause states with per-slot dates and backups, the nine native save slots, the initial English interface catalog (separate from the game's dialogue language), the complete-phrase battle-technique localization fix, and the linear-time 2.5D background recovery. The R17 local acceptance tools and records are included in the source tree.

Automated evidence: Madrepérola R16 CI 49670066129 (10/10), R17 acceptance CI 49680760931 (2/2), source package CI 49706089323 (3/3), official distribution release CI 49707096807 (4/4), and save-date/launcher regression CI 49708343020 (1/1), plus full post-release package revalidation CI 49708404876 (3/3 validation/build jobs; publication intentionally skipped). These checks do **not** replace physical producer acceptance: gameplay, audiovisual review, real-hardware performance and save/recovery checks H01–H13 remain pending. The package contains no ROM, saves or extracted game data; first-run import is performed locally from the player's own copy.

**Published release:** [The Rainbow Shell 1.0.9 — v1.09](https://github.com/Primor-Labs-Admin/The_Rainbow_Shell/releases/tag/v1.09). [Linux x86_64 package](https://github.com/Primor-Labs-Admin/The_Rainbow_Shell/releases/download/v1.09/TheRainbowShell-Linux-x86_64.tar.gz) · [Windows x86_64 package](https://github.com/Primor-Labs-Admin/The_Rainbow_Shell/releases/download/v1.09/TheRainbowShell-Windows-x86_64.zip) · [SHA256SUMS.txt](https://github.com/Primor-Labs-Admin/The_Rainbow_Shell/releases/download/v1.09/SHA256SUMS.txt). Historical publication note; the current official repository is public. See [the R17 consolidation and validation record](docs/CONSOLIDACAO_MADREPEROLA_R17.md) and [the 1.0.9 release record](docs/RELEASE_1.0.9.md).

## Version 1.0.9 — what is in it

- **New in 1.0.9:**
  - **Madrepérola, optional.** A reversible visual theme for the launcher and the Start/save-load presentation; Abalone remains the default. It changes presentation, not game rules.
  - **Safer pause saves with dates.** Three independent Start pause states, each with its own backup and local save date; the nine native slots remain separate and the SRAM format is unchanged.
  - **English interface.** The launcher and supported native screens can switch between English and Portuguese independently of the game's dialogue language. This is an initial catalog; dynamic strings and mod-provided text may remain untranslated.
  - **Battle and 2.5D fixes.** Full technique descriptions are resolved before localization, and 2.5D background recovery uses a linear per-row nearest-map pass.
  - **Orchestra in the music.** Most of the game's music now plays with real orchestral instruments (strings, brass,
    woodwinds, piano, harp, organ, timpani, bass drum and more) instead of the chip's synthesized sounds. Synths
    become their orchestral equivalent; choirs, sound effects and exotic percussion keep the original sound. Turn it
    off in *Settings > Sound > Instruments: Original*. It comes in the **Vozes** package (R14.7).
  - The 1.0.7 changes below are included in this version.
  - **Compact battle menu.** When a character's gauge fills, a small menu opens right beside that character, in the
    look of the Abalone main menu (the character's name in spaced capitals, *Ataque*, *Técnica*, *Item*, the chosen
    row highlighted), with a one-line hint under it; the party sits in small cards in the top-right corner. The old
    wide strip is kept: *Settings > Interface > Battle menu > Classic* (takes effect on the next match). Buttons,
    rules and timing are the game's own; only where and how the menu is drawn changes.
  - The hand in the battle menu no longer disappears while someone is choosing (in both the compact and the classic
    menu).
  - **The cursor goes to whoever just became ready** when it is resting on another character you have not touched
    yet: *Settings > Battle > Cursor follows whoever is ready* (on by default).
  - Five solo techniques had kept old, long voice lines; they now say only the menu name, like all the others
    (*Luz Suprema*, *Nevasca*, *Inferno*, *Choque*, *Escuridão*), in the **Vozes** package (R14.6).
  - **Diorama V6** (*Settings > Visual effects > 3D voxel diorama*, experimental): the sides of walls and cliffs no longer stretch
    and shimmer when the camera moves, the camera is closer, and outdoors the world goes on past the map's edge into a
    fog. Written from scratch in C; the idea came from studying the MIT-licensed Dramatic Shape Voxel Mod (no code
    copied).
- 1.0.6: the 60 dual and triple techniques have new, longer Portuguese names (for example *Ciclone de
  Fogo*, *Triângulo Elemental*, *Sonho Dourado*), shown by the Abalone interface.
  When a dual or triple technique is used, all the characters in it now say its name **together, at the same
  time** (*unison*). The old way, where they call and answer each other with the old names, is kept unchanged:
  *Settings > Sound > Falas das técnicas em dupla e trio > Diálogo* (takes effect on the next match). Unison is the default; if you had chosen
  *Diálogo* before, it is kept. Known issue: two dual techniques share the same English name in the game ("Fire
  Whirl"), so the menu shows both as *Ciclone de Fogo*; the voice is right for each one.
- 1.0.5: *Salvar* (save) and *Salvar e sair* (save and quit) in the Start pause panel work.
  *Salvar* keeps the game at the spot where you are, in a file of its own next to the 9 slots (the 9 slots are not
  touched); *Salvar e sair* does the same and closes the match. To come back: *Jogar > Continuar de onde parei* (*Continuar jogo* loads the most
  recent of the two). The place reloads as when you walk into it: you come back at the same spot and facing the same
  way, but the music and the monsters of that place start over. Not during a battle, a cutscene or a screen
  transition: the panel says why. Works on the field and on the world map.
- 1.0.4: new sounds for techniques and attacks: 135 sounds remade, among them the ice, fire and
  lightning spells, healing and support magic, the characters' technique strikes and the monsters' special attacks.
  Synthetic sounds made with [ElevenLabs](https://elevenlabs.io), in the **Vozes** package with the 1.0.2 sounds, on
  by default; *Sound > Audio: Sons novos > Original* brings back the game's own sounds. Normal attacks and critical
  hits no longer have a voice or shout: only the new strike sound plays. The voices of the techniques stay, without
  their old effect on top. Sounds that repeat until they stop (like the flame of Fire) are still the game's own.
- Also in 1.0.4: the Start pause panel has *Menu do Rainbow Shell*, which opens the Abalone menu. On Windows the
  controller's Home (guide) button is taken by the Xbox Game Bar; the keyboard's Home key still works.
- 1.0.3: the 3D diorama view was remade with a look of its own (a scale model with a low sun and real shadows, now
  also in battles), off by default: *Vídeo > Diorama voxel (experimental)*. Idea inspired by the Dramatic Shape Voxel
  Mod (MIT); no code copied.
- 1.0.2: new battle sounds: the weapons and critical hits of the seven characters, the most common monster
  attacks (blows, kicks, claws, bites, pecks, slime) and the defeated monster, plus a softer, lower menu cursor and
  "time bar full" sound. A new sound may now ring
  to its end even when it is longer than the original one, and the sound output is smoother (better resampling, less
  high-pitched hiss).
- 1.0.1: in normal attacks the characters only shouted (no words); since 1.0.4 attacks have no voice.

- In-game interface drawn by Abalone (dialogue, choices, item/equipment/technique menus, settings, party, save,
  battle, shops, world map, name screen, pause).
- Wide screen 16:9 or the original 4:3, window or full screen.
- Picture styles: sharp, smooth, smooth outlines (xBR-like), CRT, analog TV (composite cable), cinematic, and others.
- An optional 3D "diorama" view of the field and of battles (a scale model with sun and shadows), off by default.
- Native saves (9 slots, with a picture of the moment), saving at the game's save points or anywhere on the field
  and world map from the Start pause, and import of an existing
  `.srm` battery save into a slot of your choice (the original file is never changed).
- Optional mods in `.trsmod` packages, installed from the `mods` folder next to the game
  ([`docs/MODS.md`](docs/MODS.md)). The classic game, without mods, is one button away.
- Screenshot with F12 (what you see, interface included).

**Honest status.** Linux x86_64: an automated 16-step play test with a real cartridge dump passes 16 of 16. Windows
(new in 1.0.1): the same 16 steps pass 16 of 16 through the Windows package under Wine, the layer that runs
Windows programs on Linux, **not on a real Windows PC yet** — please report what you find. macOS and real SNES hardware are
**not tested**. This is not a remaster: art and music are the ones
built from your own copy, and no complete translation is promised.

## Play (Linux x86_64)

1. Download `TheRainbowShell-Linux-x86_64.tar.gz` from the [Releases](../../releases) page and check it with the
   `.sha256` file next to it.
2. Extract it into a folder of yours and double-click **JOGAR** (or run `./iniciar.sh`).
3. First time only: choose *Jogar > Abrir ROM* and point to your *Chrono Trigger* (USA) ROM — `.sfc` or `.smc`,
   4 MiB, a 512-byte copier header is accepted:

   | | |
   |---|---|
   | CRC32 | `2D206BF7` |
   | SHA-1 | `de5822f4f2f7a55acb8926d4c0eaa63d5d989312` |

   The first preparation needs Python 3, CMake, Ninja, a C compiler and the SDL2 development files:

   ```sh
   sudo apt install python3 cmake ninja-build build-essential libsdl2-dev      # Debian, Ubuntu, Mint
   sudo pacman -S --needed python cmake ninja base-devel sdl2                  # Arch, CachyOS, Manjaro
   ```

Default controls: arrows move · Z confirm · X cancel · A run · S menu · Enter pause · F3 [resource panel](docs/PAINEL_DE_RECURSOS.md) · F11 full screen · F12
screenshot. Gamepads work out of the box; everything can be remapped in *Configurações*.

Your files: `~/.local/share/the-rainbow-shell/` (saves in `dados/saves/`); start-up log in
`~/.local/state/the-rainbow-shell/inicializacao.log`.

## Play (Windows 10 and 11, 64-bit)

1. Download `TheRainbowShell-Windows-x86_64.zip` from the [Releases](../../releases) page (optional check: compare
   with the `.sha256` file, e.g. `certutil -hashfile TheRainbowShell-Windows-x86_64.zip SHA256`).
2. Right-click the ZIP > *Extract All* into an ordinary folder such as `C:\Jogos` — not inside OneDrive (Desktop and
   Documents are often in OneDrive): the game does not follow links and tells you if the folder is there.
3. Double-click **JOGAR.exe**. The program is not signed, so Windows may show "Windows protected your PC": click
   *More info* and then *Run anyway*.
4. First time only: *Jogar > Abrir ROM* and point to your ROM (same checks as above). Nothing to install: the package
   carries Godot, SDL2, Python and the data-preparation program.

Your files: `%APPDATA%\the-rainbow-shell\` (saves in `dados\saves\`); logs in `%LOCALAPPDATA%\the-rainbow-shell\`
(`inicializacao.log`, `motor.log`).

## Build from source

See [`docs/COMPILAR.md`](docs/COMPILAR.md): build the engine, fetch the two runtime dependencies (Godot 4.4.1 and a
portable SDL2), and assemble the same package that is published in Releases. The Windows package is built on Linux
with MinGW-w64 (section 6 there).

## Mods

The Linux and Windows packages come with four official mod packages, installed on first start and also published on the
[Releases](../../releases) page. Each one can be switched off:

| Package | What it does |
|---|---|
| **Idioma** | Brazilian Portuguese: the interface, item, technique and enemy names, descriptions, menus, shops, places, battle messages and the game's dialogue (a fan translation; not every text is reviewed yet). Also the optional "Crono speaks" lines, off by default. |
| **Vozes** | Voices for the seven playable characters: Brazilian Portuguese lines on techniques, double and triple techniques (normal attacks have no voice). Also the new battle sounds (hits, techniques, monster attacks, cursor, time bar full). Synthetic voices and sounds made with [ElevenLabs](https://elevenlabs.io). |
| **Widescreen** | The 16:9 picture: wide menus, objects at the sides, map adjustments. |
| **Extensoes** | Picture effects, transparent windows, faster magic animations, 2.5D depth on the field, timing options. |

A `.trsmod` is a ZIP with one folder per mod, each with a `mod.json`. Mods only carry **new** content (or settings),
never bytes of the game. Format, rules and how to make your own: [`docs/MODS.md`](docs/MODS.md).

## Contributing

Bug reports and code are welcome. **Never** attach ROMs, saves, game art, game audio or game text. Read
[`CONTRIBUTING.md`](CONTRIBUTING.md) first.

## Support Capivara Elétrica

If you enjoy my work, you can buy me a coffee. Support is optional: it goes to the creator and the channel, not to the
game or its trademarks, and it unlocks nothing. The project stays free for everyone.

- ☕ Ko-fi: <https://ko-fi.com/capivaraeletrica>
- 🇧🇷 Pix (Brazil): `d15385fa-50a0-49a7-b07d-3de0e30ea5e9`

## Credits and licenses

**Based on the BelthasarProject.** The Rainbow Shell is based on, and grew out of, the
[BelthasarProject](https://github.com/TemplarServant/BelthasarProject) by TemplarServant and The BelthasarProject
contributors (MIT license): its C engine is the starting point of our `motor/`. Many thanks to them for that work.

**Rebirth theme.** The Rebirth interface (dialogue, battle, menus and map) was designed and written by
[Iúri Gustavo](https://github.com/iurigustavo) (pull request #79), and adapted to the current code.

The Rainbow Shell's own code is under the [MIT license](LICENSE) (Copyright (c) 2026 Capivara Elétrica). The engine
keeps the MIT license and copyright notice of the project it came from ([`motor/LICENSE`](motor/LICENSE)). Every
third-party piece, what it is used for and its license: [`AVISOS_DE_TERCEIROS.md`](AVISOS_DE_TERCEIROS.md) and
[`motor/CREDITS.md`](motor/CREDITS.md).

*Chrono Trigger* © Square Enix. "Chrono Trigger" is a trademark of Square Enix. SNES is a trademark of Nintendo.

Much of the code and documentation was written with the help of AI assistants:
[Claude Code](https://claude.com/claude-code) (Anthropic) and ChatGPT / Codex (OpenAI), under the direction of the
producer.

---

## Português

> **Projeto de fã, não oficial.** Sem ligação com a Square Enix, a Nintendo ou qualquer dona das marcas de *Chrono
> Trigger*, e sem o apoio delas. Este repositório **não traz nenhuma parte do jogo**: nem ROM, nem saves, nem gráficos,
> nem música ou som, nem texto, nem dados extraídos do jogo. Você precisa da sua própria cópia legal de *Chrono
> Trigger* (SNES, EUA). O nome *Chrono Trigger* aparece aqui só para dizer com qual jogo isto funciona.

### O que é

O The Rainbow Shell roda *Chrono Trigger* no Linux e no Windows como programa nativo em C, com uma interface nova por cima:

- **O motor** (`motor/`) reimplementa em C a lógica do jogo e é conferido quadro a quadro contra o programa
  original rodando num núcleo de SNES embutido.
  Começou do [BelthasarProject](https://github.com/TemplarServant/BelthasarProject), de licença MIT (ver
  [`motor/ORIGEM.md`](motor/ORIGEM.md)).
- **O Abalone** (`abalone/`) é a interface, feita em [Godot 4.4](https://godotengine.org/): tela inicial,
  configurações, saves, mods e a interface dentro do jogo. Menus, caixas de diálogo, comandos de combate, lojas e
  mapa-múndi são desenhados pelo Abalone, com os painéis e a fonte dele ([`docs/TUI1.md`](docs/TUI1.md)); as regras,
  o tempo e os números do jogo continuam com o motor.

**Nada do jogo é distribuído.** Na primeira vez você indica a **sua** ROM. O programa confere o arquivo e monta os dados
que o jogo precisa **no seu computador**, na sua pasta de usuário (de 10 a 30 minutos, uma vez só). A ROM nunca é
alterada e nada é enviado para a internet.

### Repositório oficial e continuidade

Desenvolvimento e distribuição usam este único repositório. O antigo ctport foi descontinuado; nenhum agente deve enviar ou sincronizar qualquer coisa nele. Consulte a [política de continuidade](docs/CONTINUIDADE_OFICIAL.md). Release atual: [v1.2.0](https://github.com/Primor-Labs-Admin/The_Rainbow_Shell/releases/tag/v1.2.0). As seções de versões anteriores são registros históricos, não instruções vigentes.

### Versão 1.2.0 — o que tem de novo

- **A Dobra Viva cresceu (prévia).** O mapa do mundo inteiro em 1000 A.D. e em 600 A.D., a floresta de Guardia, o castelo de Guardia nas duas épocas e o começo do ano 600 (cânion de Truce e casas da vila).
- **Grupo redesenhado.** Sprites em HD novos para Crono, Marle, Lucca, Frog, Robo e Ayla, e a maior parte do Magus; as poses que faltam dele ainda usam a arte original.
- **Vídeo de abertura novo** no jogo novo; qualquer botão pula. Os quatro vídeos antigos saíram.
- **Novo jogo +** a partir de qualquer partida sua, limite de imagens e anexo opcional de imagem e som em *Enviar chamado*.
- **Correções de relatos.** O Frog fica com a Masamune, e as partidas estragadas são consertadas ao carregar; a Dobra Viva usa todos os núcleos do processador; desligar a Dobra Viva ou os Sprites em HD fica gravado; o erro 0xC0000142 da preparação no Windows é contornado (sem confirmação num Windows de verdade).
- **Download bem menor**, com arte e sons compactados.

### Versão 1.1.9 — o que tem de novo

- **Dobra Viva (prévia).** A Feira do Milênio, as casas da vila de Truce, a casa do Crono, a da Lucca, a pousada, o mercado, o portal do tempo e parte do mapa de 1000 A.D. reconstruídos em 3D. Fora de Truce fica o visual original, com exceção de algumas salas que usam a mesma planta.
- **Sprites em HD (prévia).** O grupo e muitos moradores redesenhados, seguindo o sprite original quadro a quadro. Quem ainda não foi redesenhado aparece com a arte original.
- Duas chaves independentes na página *Dobra Viva* da tela inicial. As duas vêm ligadas e pedem mais da placa de vídeo; a escolha vale na próxima partida e os saves não mudam.
- **Enviar chamado.** Bugs e ideias podem ser enviados da tela inicial ou da pausa, sem nome nem e-mail.
- A orquestra antiga saiu do pacote: o jogo toca a música original.

### Versão 1.1.7 — o que tem de novo

- **Duas interfaces redesenhadas.** A Abalone agora é minimalista, com palavras sobre a cena viva; o Time Egg é um painel de relojoeiro. Cada uma tem menu, luta e launcher próprios. A Rebirth ganhou o nome da técnica sobre o personagem, um painel com o grupo, a troca de personagem sobre a lista e os ganhos da luta empilhados à direita, sem precisar apertar nada.
- **Barra de vida dos inimigos** (vem desligada): sempre, ou com um `?` até você derrotar aquele inimigo pela primeira vez.
- **Vozes.** Robo regravado, falas novas de Frog, Crono, Marle e Ayla, vozes novas de chefes, falas dos chefes em inglês e o modo *Misto* para as técnicas duplas e triplas. Os chefes falam menos e depois do herói.
- **Inglês.** Uma opção só de idioma para o jogo todo e nomes de técnicas em inglês.
- A Epoch aparece em HD no mapa-múndi, e os bonecos em HD do mapa ficaram mais leves.
- **Segunda montagem (28/12/2026).** Os diálogos das técnicas duplas e triplas dizem os nomes novos (54 falas regravadas), e o som guarda mais folga: atrasos pequenos não o cortam mais.

### Registro histórico — candidata 1.1.0

O produtor escolheu o número 1.1.0 para a próxima publicação (18/12/2026). É o trabalho do handover 1.0.9, R05 a
R09, no ramo `fix/1.0.9-video-regressions-r01`; a `main` e a v1.09 publicada não mudam até a aprovação do produtor. O
que muda para quem joga:

- **Menu do Y novo nas interfaces novas.** Abalone e Madrepérola desenham ícones próprios no menu do Y (sem os ícones
  originais ali), a descrição digitada do item não pisca mais em inglês antes do português, e os retratos e as figuras
  de corpo inteiro dos personagens são ilustrações novas (*Configurações > Interface > Retratos e figuras novos*, ligado
  no perfil recomendado). As ilustrações vêm no pacote **Extensoes** (R65), nunca neste repositório.
- **Técnicas em dupla e trio em uníssono em inglês.** Com o jogo em inglês, os personagens dizem juntos o nome original
  da técnica em inglês (Robo e Frog com os efeitos de robô e de sapo); com o jogo em português, continua o uníssono em
  português. As gravações vêm no pacote **Vozes** (R14.9); desde 25/12/2026 também estão em [`vozes/`](vozes/LEIA-ME.md).
- **2.5D e voxel mais rápidos.** O 2.5D passou de cerca de 21 ms para 4 a 6 ms por quadro e o desenho do diorama voxel
  também ficou mais rápido, os dois idênticos byte a byte ao resultado anterior.
- **Correções de estabilidade.** Sem faixa cinza na borda direita da luta com as gárgulas nas plataformas com
  correntes em widescreen; o diorama voxel não volta mais para 2D piscando nas florestas onde os personagens andam na
  sombra das árvores; depois de um fechamento inesperado do motor, a próxima partida abre uma vez em modo visual
  seguro (suas escolhas continuam gravadas).
- **Medir a sua máquina.** O pacote Linux traz `diagnostico/MEDIR.sh`, que mede o motor em todas as larguras e
  visuais e grava só números.

Registros: [R05](docs/HANDOVER_VOXEL_RASTER_R05.md), [R06](docs/HANDOVER_25D_PERF_R06.md),
[R07](docs/HANDOVER_ESTABILIDADE_R07.md), [R08](docs/HANDOVER_MATRIZ_R08.md), [1.1.0](docs/RELEASE_1.1.0.md).
A homologação física H01 a H13 nas máquinas do produtor continua pendente.

### Release histórica — 1.0.9

**Fonte histórica (main, 16/12/2026):** inclui a correção global Madrepérola (confirmações de saída, painéis do host, paleta do minimapa nativo em tempo real e mensagens bilíngues), validada no commit funcional `70ab48f9` pela [CI 49769531587](https://github.com/Primor-Labs-Admin/The_Rainbow_Shell/actions/runs/49769531587). Roadmap e infraestrutura de testes OpenCode consolidadas pela [PR #18](https://github.com/Primor-Labs-Admin/The_Rainbow_Shell/pull/18); novos recursos de gameplay permanecem pendentes. Os binários v1.09 publicados anteriormente são distintos desta fonte mais recente; não presumir que contenham as correções de manutenção. Versão mantida em 1.0.9.

A candidata 1.0.9 consolida o motor e o trabalho recente do Abalone com o tema visual opcional Madrepérola. O Abalone continua como padrão; Madrepérola pode ser selecionada e revertida. A candidata inclui os três estados independentes da pausa Start com datas e backups próprios, os nove slots nativos, o catálogo inicial da interface em inglês (separado do idioma dos diálogos), a correção da tradução das descrições completas das técnicas de batalha e a recuperação 2.5D do fundo em tempo linear. As ferramentas locais de homologação R17 e seus registros permanecem no código-fonte.

Evidências automatizadas: CI Madrepérola R16 49670066129 (10/10), aceitação R17 49680760931 (2/2), pacotes da fonte integrada 49706089323 (3/3), publicação oficial 49707096807 (4/4) e regressão de saves/launcher 49708343020 (1/1), além da revalidação completa pós-publicação 49708404876 (3/3 jobs de teste/compilação; publicação intencionalmente ignorada). Esses testes **não** substituem a homologação física do produtor: gameplay, avaliação audiovisual, desempenho em hardware real e testes de saves/recuperação H01–H13 continuam pendentes. O pacote não contém ROM, saves nem dados extraídos do jogo; a importação inicial ocorre localmente a partir da cópia do próprio jogador.

**Release publicada:** [The Rainbow Shell 1.0.9 — v1.09](https://github.com/Primor-Labs-Admin/The_Rainbow_Shell/releases/tag/v1.09). [Pacote Linux x86_64](https://github.com/Primor-Labs-Admin/The_Rainbow_Shell/releases/download/v1.09/TheRainbowShell-Linux-x86_64.tar.gz) · [Pacote Windows x86_64](https://github.com/Primor-Labs-Admin/The_Rainbow_Shell/releases/download/v1.09/TheRainbowShell-Windows-x86_64.zip) · [SHA256SUMS.txt](https://github.com/Primor-Labs-Admin/The_Rainbow_Shell/releases/download/v1.09/SHA256SUMS.txt). Nota histórica de publicação; o repositório oficial atual é público. Veja o [registro de consolidação R17](docs/CONSOLIDACAO_MADREPEROLA_R17.md) e o [registro da versão 1.0.9](docs/RELEASE_1.0.9.md).

## Versão 1.0.9 — o que tem

- **Novo na 1.0.9:**
  - **Madrepérola, opcional.** Tema visual reversível para o launcher e a apresentação da pausa/seleção de saves; o Abalone continua como padrão. Muda a apresentação, não as regras do jogo.
  - **Saves da pausa com datas.** Três estados independentes no Start, cada um com backup próprio e data local; os nove slots nativos continuam separados e o formato SRAM não muda.
  - **Interface em inglês.** O launcher e as telas nativas compatíveis alternam entre inglês e português independentemente do idioma dos diálogos. O catálogo é inicial; textos dinâmicos e conteúdo de mods podem permanecer sem tradução.
  - **Correções de batalha e 2.5D.** A descrição completa das técnicas é resolvida antes da tradução, e a recuperação do fundo 2.5D usa busca linear por linha.
  - **Orquestra nas músicas.** A maior parte da música do jogo agora toca com instrumentos de orquestra (cordas,
    metais, madeiras, piano, harpa, órgão, tímpano, bumbo e mais) em vez dos sons sintetizados do chip. Os
    sintetizadores viram o equivalente de orquestra; coro, efeitos e percussão exótica continuam com o som original.
    Para desligar: *Configurações > Som > Instrumentos: Original*. Vem no pacote **Vozes** (R14.7).
  - As mudanças da 1.0.7 abaixo também estão nesta versão.
  - **Menu de combate compacto.** Quando a barra de um personagem enche, abre um menu pequeno colado nele, com o
    visual do menu principal do Abalone (o nome em maiúsculas espaçadas, *Ataque*, *Técnica*, *Item*, a linha
    escolhida em destaque), com uma dica de uma linha embaixo; a equipe fica em cartões pequenos no canto de cima, à
    direita. A faixa larga de antes continua: *Configurações > Interface > Menu de combate > Clássico* (vale na próxima
    partida). Botões, regras e tempo são os do jogo; só muda onde e como o menu é desenhado.
  - A mão do menu de combate não some mais enquanto alguém está escolhendo (no compacto e no clássico).
  - **O cursor vai para quem acabou de ficar pronto** quando está parado em outro personagem em que você ainda não
    mexeu: *Configurações > Combate > Cursor segue quem está pronto* (ligado por padrão).
  - Cinco técnicas solo ainda tinham falas antigas e longas; agora dizem só o nome do menu, como todas as outras
    (*Luz Suprema*, *Nevasca*, *Inferno*, *Choque*, *Escuridão*), no pacote **Vozes** (R14.6).
  - **Diorama V6** (*Configurações > Efeitos visuais > Diorama 3D voxel*, experimental): os lados de paredes e penhascos não
    esticam nem tremem mais quando a câmera anda, a câmera fica mais perto, e ao ar livre o mundo continua além da
    borda do mapa e some numa névoa. Código próprio em C; a ideia veio de estudar o Dramatic Shape Voxel Mod
    (licença MIT), sem copiar código.
- 1.0.6: as 60 técnicas duplas e triplas ganharam nomes novos, mais longos (por exemplo *Ciclone de
  Fogo*, *Triângulo Elemental*, *Sonho Dourado*), mostrados pela interface do Abalone.
  Quando uma técnica dupla ou tripla é usada, todos os personagens dela agora dizem o nome **juntos, ao mesmo tempo**
  (*uníssono*). O jeito antigo, em que eles chamam e respondem um ao outro com os nomes antigos, continua igual:
  *Configurações > Som > Falas das técnicas em dupla e trio > Diálogo* (vale na próxima partida). O uníssono é o padrão; quem já tinha
  escolhido *Diálogo* continua com ele. Aviso conhecido: duas duplas têm o mesmo nome em inglês no jogo ("Fire
  Whirl"), por isso o menu mostra as duas como *Ciclone de Fogo*; a voz de cada uma está certa.
- 1.0.5: *Salvar* e *Salvar e sair* no painel de pausa do Start passaram a funcionar. *Salvar* guarda o jogo
  no ponto onde você está, num arquivo próprio ao lado dos 9 espaços (os 9 espaços não mudam); *Salvar e sair* faz o
  mesmo e fecha a partida. Para voltar: *Jogar > Continuar de onde parei* (*Continuar jogo* carrega o mais recente
  dos dois). O lugar recarrega como quando você entra nele: você volta no mesmo ponto e virado para o mesmo lado, mas
  a música e os monstros daquele lugar recomeçam. Não dá durante uma luta, uma cena ou uma troca de tela: o painel
  diz o motivo. Funciona no campo e no mapa-múndi.
- 1.0.4: sons novos de técnicas e ataques: 135 sons refeitos, entre eles as magias de gelo, fogo e
  raio, as curas e magias de apoio, os golpes das técnicas dos personagens e os ataques especiais dos monstros. Sons
  sintéticos feitos com [ElevenLabs](https://elevenlabs.io), no pacote **Vozes** junto dos sons da 1.0.2, ligados por
  padrão; *Som > Áudio: Sons novos > Original* volta aos sons do próprio jogo. O ataque normal e o crítico não têm
  mais voz nem grito: toca só o som de golpe novo. As vozes das técnicas continuam, sem o efeito antigo por cima. Os
  sons que repetem até parar (como a chama do Fogo) continuam os do jogo.
- Também na 1.0.4: o painel de pausa do Start tem *Menu do Rainbow Shell*, que abre o menu do Abalone. No Windows
  o botão Home (guia) do controle é tomado pela Xbox Game Bar; a tecla Home do teclado continua funcionando.
- 1.0.3: a vista 3D "diorama" foi refeita com cara própria (uma maquete com sol baixo e sombras de verdade, agora
  também nas lutas), desligada por padrão: *Vídeo > Diorama voxel (experimental)*. Ideia inspirada no Dramatic Shape
  Voxel Mod (MIT); nenhum código copiado.
- 1.0.2: sons novos de combate: as armas e os críticos dos sete personagens, os golpes mais comuns dos
  monstros (pancadas, chutes, garras, mordidas, bicadas, gosmas) e o monstro derrotado, e um som de cursor e de "barra
  de tempo cheia" mais grave e suave. Um som novo
  agora pode tocar até o fim mesmo sendo mais longo que o original, e a saída de som ficou mais limpa (reamostragem
  melhor, menos chiado agudo).
- 1.0.1: nos ataques normais os personagens só gritavam (sem palavras); desde a 1.0.4 o ataque não tem voz.

- Interface do Abalone dentro do jogo (diálogos, escolhas, menus de itens, equipamento e técnicas, ajustes, grupo,
  salvar, combate, lojas, mapa-múndi, tela de nome, pausa).
- Tela larga 16:9 ou a 4:3 original, em janela ou tela cheia.
- Estilos de imagem: nítido, suave, contornos suaves (no estilo xBR), CRT, TV analógica (cabo composto),
  cinematográfico e outros.
- Vista "diorama" 3D opcional do campo e das lutas (uma maquete com sol e sombras), desligada por padrão.
- Saves próprios (9 espaços, com a imagem do momento), salvar nos pontos de salvar do jogo ou em qualquer ponto do
  campo e do mapa-múndi pela pausa do Start, e importar um save `.srm`
  para o espaço que você escolher (o arquivo original nunca é alterado).
- Mods opcionais em pacotes `.trsmod`, instalados da pasta `mods` ao lado do jogo ([`docs/MODS.md`](docs/MODS.md)).
  O jogo clássico, sem mods, fica a um botão.
- Captura de tela com F12 (o que você vê, com a interface).

**Situação, sem exagero.** Linux x86_64: um teste automático de 16 passos jogando com a cópia real de um cartucho passa
16 de 16. Windows (novo na 1.0.1): os mesmos 16 passos passam 16 de 16 pelo pacote do Windows no Wine, a camada que
roda programas do Windows no Linux, **ainda não num PC com Windows de verdade** — relate o que achar. macOS e o SNES de
verdade **não foram testados**. Não é remasterização: a arte e a
música são as montadas da sua própria cópia, e não há promessa de tradução completa.

### Jogar (Linux x86_64)

1. Baixe `TheRainbowShell-Linux-x86_64.tar.gz` na página [Releases](../../releases) e confira com o arquivo `.sha256`
   ao lado.
2. Extraia numa pasta sua e dê dois cliques em **JOGAR** (ou rode `./iniciar.sh`).
3. Só na primeira vez: escolha *Jogar > Abrir ROM* e aponte a sua ROM de *Chrono Trigger* (EUA) — `.sfc` ou `.smc`,
   4 MiB, cabeçalho de 512 bytes é aceito (CRC32 `2D206BF7`). A preparação precisa de Python 3, CMake, Ninja, um
   compilador C e os arquivos de desenvolvimento do SDL2 (comandos na seção em inglês acima).

Controles padrão: setas movem · Z confirma · X cancela · A corre · S menu · Enter pausa · F3 [painel de recursos](docs/PAINEL_DE_RECURSOS.md) · F11 tela cheia · F12 captura.
Controle (gamepad) funciona direto; tudo pode ser trocado em *Configurações*.

Seus arquivos: `~/.local/share/the-rainbow-shell/` (saves em `dados/saves/`); registro da abertura em
`~/.local/state/the-rainbow-shell/inicializacao.log`.

### Jogar (Windows 10 e 11, 64 bits)

1. Baixe `TheRainbowShell-Windows-x86_64.zip` na página [Releases](../../releases) (conferência opcional com o arquivo
   `.sha256`, por exemplo `certutil -hashfile TheRainbowShell-Windows-x86_64.zip SHA256`).
2. Botão direito no ZIP > *Extrair Tudo* numa pasta comum, como `C:\Jogos` — fora do OneDrive (a Área de Trabalho e os
   Documentos costumam estar no OneDrive): o jogo não segue atalhos e avisa se a pasta estiver lá.
3. Dois cliques em **JOGAR.exe**. O programa não tem assinatura paga; se o Windows mostrar "O Windows protegeu o
   computador", clique em *Mais informações* e depois em *Executar assim mesmo*.
4. Só na primeira vez: *Jogar > Abrir ROM* e aponte a sua ROM (as mesmas conferências de cima). Não precisa instalar
   nada: o pacote traz o Godot, o SDL2, o Python e o programa que prepara os dados.

Seus arquivos: `%APPDATA%\the-rainbow-shell\` (saves em `dados\saves\`); registros em
`%LOCALAPPDATA%\the-rainbow-shell\` (`inicializacao.log`, `motor.log`).

### Compilar

Ver [`docs/COMPILAR.md`](docs/COMPILAR.md): compilar o motor, baixar as duas dependências do pacote (Godot 4.4.1 e um
SDL2 portátil) e montar o mesmo pacote publicado em Releases. O pacote do Windows é montado no Linux com o MinGW-w64
(seção 6 de lá).

### Mods

Os pacotes para Linux e Windows vêm com quatro pacotes de mod oficiais, instalados na primeira abertura e também publicados na
página [Releases](../../releases). Cada um pode ser desligado:

| Pacote | O que faz |
|---|---|
| **Idioma** | Português do Brasil: interface, nomes de itens, técnicas e inimigos, descrições, menus, lojas, lugares, mensagens de combate e os diálogos do jogo (tradução de fã; nem todo texto foi revisado ainda). Traz também as falas opcionais do "Crono falante", desligadas por padrão. |
| **Vozes** | Vozes dos sete personagens jogáveis: falas em português nas técnicas, técnicas duplas e triplas (o ataque normal não tem voz). Traz também os sons novos de combate (golpes, técnicas, ataques de monstros, cursor, barra de tempo cheia). Vozes e sons sintéticos feitos com [ElevenLabs](https://elevenlabs.io). |
| **Widescreen** | A imagem 16:9: menus largos, objetos nas laterais, ajustes de mapa. |
| **Extensoes** | Efeitos de imagem, janelas transparentes, magias mais rápidas, profundidade 2.5D no campo, opções de tempo. |

Um `.trsmod` é um ZIP com uma pasta por mod, cada uma com o seu `mod.json`. Mods só levam conteúdo **novo** (ou
ajustes), nunca bytes do jogo. Formato, regras e como fazer o seu: [`docs/MODS.md`](docs/MODS.md).

### Como contribuir

Relatos de erro e código são bem-vindos. **Nunca** anexe ROM, saves, arte, áudio ou texto do jogo. Leia antes o
[`CONTRIBUTING.md`](CONTRIBUTING.md).

### Apoie a Capivara Elétrica

Se você gosta do meu trabalho, pode me pagar um café. O apoio é voluntário: vai para o criador e o canal, não para o
jogo nem para as marcas dele, e não libera nada em troca. O projeto continua gratuito para todos.

- 🇧🇷 Pix (chave aleatória): `d15385fa-50a0-49a7-b07d-3de0e30ea5e9`
- ☕ Ko-fi: <https://ko-fi.com/capivaraeletrica>

### Créditos e licenças

**Baseado no BelthasarProject.** O The Rainbow Shell é baseado no
[BelthasarProject](https://github.com/TemplarServant/BelthasarProject), de TemplarServant e The BelthasarProject
contributors (licença MIT): o motor em C dele é o ponto de partida do nosso `motor/`. Muito obrigado a eles por esse trabalho.

**Tema Rebirth.** A interface Rebirth (diálogo, luta, menus e mapa) foi desenhada e escrita por
[Iúri Gustavo](https://github.com/iurigustavo) (pull request #79) e adaptada ao código atual.

O código do The Rainbow Shell está sob a [licença MIT](LICENSE) (Copyright (c) 2026 Capivara Elétrica). O motor mantém a
licença MIT e o aviso de copyright do projeto de onde veio ([`motor/LICENSE`](motor/LICENSE)). Cada peça de terceiros,
para que serve e a licença dela: [`AVISOS_DE_TERCEIROS.md`](AVISOS_DE_TERCEIROS.md) e
[`motor/CREDITS.md`](motor/CREDITS.md).

*Chrono Trigger* © Square Enix. "Chrono Trigger" é marca da Square Enix. SNES é marca da Nintendo.

Boa parte do código e da documentação foi escrita com a ajuda de assistentes de IA:
[Claude Code](https://claude.com/claude-code) (Anthropic) e ChatGPT / Codex (OpenAI), sob a direção do produtor.
