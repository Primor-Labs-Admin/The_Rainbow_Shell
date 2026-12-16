## 1.0.9 — manutenção candidata: Madrepérola global (16/12/2026)

- Corrige propagação do tema em confirmações de saída, saves, avisos, diário, pausa Start e HUDs; alternância reversível no mesmo host.
- Minimapa nativo segue a preferência da sessão no próximo quadro renderizado, sem reiniciar e sem alterar descoberta ou saves; registro temporário validado.
- Nova regressão: GLOBAL_UI 26/26 e minimapa 152/152 aprovadas na CI 49769107689, commit 1381164b; comparativos e builds em verificação. Nenhuma substituição da release oficial v1.09.

## 1.0.9 — consolidação de distribuição (16/12/2026)

- Madrepérola R16 integrada como tema visual opcional; Abalone permanece como padrão. Ferramentas R17 de homologação isolada e atualização de módulos preservadas no código-fonte.
- Três estados independentes da pausa Start com data local e backup por estado; nove slots nativos preservados, sem mudança no formato SRAM.
- Catálogo inicial de interface em inglês, independente do idioma dos diálogos; correção da tradução de descrições completas das técnicas de batalha.
- Recuperação 2.5D do fundo sob sprites otimizada para tempo linear por linha.
- Pacotes Linux x86_64 e Windows x86_64 com iniciadores de dois cliques (`JOGAR` e `JOGAR.exe`), sem ROM, saves ou dados comerciais incorporados.
- Evidências da release 1.0.9: CI R16 49670066129 (10/10), CI R17 49680760931 (2/2), pacote-fonte 49706089323 (3/3), publicação oficial 49707096807 (4/4) e regressão de saves/launcher 49708343020 (1/1), revalidação pós-publicação 49708404876 (3/3 jobs de teste/compilação). Homologação física H01–H13 continua pendente e não é declarada como gameplay aprovado.

## 1.0.8 — manutenção de código (14/12/2026)

- Abalone: nomeação da Epoch e dos personagens com células literais, setas verticais e fade isolado; impede reaparecimento de menus anteriores. Corrige também a declaração após rótulo para MinGW GCC 10.

- Abalone compacto: durante a seleção de alvo, substitui a lista por uma moldura com o nome da ação confirmada.
- Descrição de técnica: resolve o texto completo antes de apresentar a tradução.
- 2.5D: recuperação de fundo sob sprites em tempo linear por linha.
- Interface: preferência English/Português e catálogo inicial de 269 mensagens.
- Versão 1.0.8 mantida por decisão do produtor; publicação do código não implica nova release ou executável homologado. Testes integrais e gameplay pendentes. Ver docs/LINUX_BATALHA_I18N_20261214.md na raiz.

## DEV03 — Abalone e jogo em uma janela (09/12/2026)
Decisão do produtor: iniciar no Abalone widescreen, jogo dentro da mesma janela; Home/Guide alterna pausa e retomada. Implementação candidata integrada ao motor SDL e launcher Godot, compilada e verificada com 20 asserções de janela X11/quadros sintéticos, sem segunda janela. Joystick físico, gameplay, Wayland, áudio e desempenho real ainda não homologados. Ver docs/ABALONE_JANELA_UNICA.md. Base DEV02 preservada; sem alteração GitHub, main ou Jerky.

## [Unreleased]

### DEV05.15 (candidata local)
- Codec de vídeo de campo, estágio diagnóstico de nove componentes e transcrição opt-in de mods efetivamente lidos; save states continuam bloqueados. Ver docs/DEV05.15-VIDEO-MODS.md.

### DEV05.12 (candidata local)
- Identidade canônica por conteúdo e APIs de estágio vinculadas ao manifesto; inventário inicial do host. Salvamento integral continua bloqueado. Ver `docs/DEV05.12-IDENTIDADE.md`.

### DEV05.11 (candidata local)
- Coordenação parcial TRSSTG02 de seis componentes e SPC nativo, com restauração isolada e rejeição de WRAM divergente. Retomada de partidas continua bloqueada.

### DEV05.10 (candidata local)
- VM candidata sem eventos de entrada; componente SPC nativo com relógio, FIFO e HDMA; sonda de diagnóstico de campo. Save state integral ainda bloqueado. Ver docs/DEV05.10-ISOLAMENTO.md.

### Field and world
- The party's followers take their step and animation inside their own turn of the scripts, as on the cartridge: an
  object that draws a random number after them draws the cartridge's (Death Peak).
- An object brought back by a script keeps its own countdown to its next turn: Marle and Frog take the cartridge's poses
  after the exchange at Frog's joining.
- The lead's animation keeps the cartridge's beat when a script hands him back his own control at the End of Time, and the
  sparkles there change on the cartridge's frame.
- After a menu the animated tiles start again from the tileset's own graphics, as on the cartridge (Truce's fountain
  after the shop).
- A menu's entry fade draws the field's own picture from its first frame: the colours that step on that frame show,
  as on the cartridge (the flames in the End of Time's shop).
- After the menu, the room's background keeps the menu's blank cells in the tilemap's last column, as on the cartridge
  (the left edge of Arris dome).
- While a song loads, the screen keeps the colour effect the console last shipped, as on the cartridge (the red flash on
  the bridge before the Black Tyrano).
- When a script hands control back to the player, the leader's idle animation keeps its step, and the animations of
  the characters around him with it, as on the cartridge (the R-series before their fight).
- On the world map, A pressed as a step ends enters the location on the leader's next frame, as on the cartridge: the
  fade out begins on the cartridge's frame (the Keeper's Dome road in 2300 A.D.).
- A message box stops typing while the screen fades into a menu, as on the cartridge (`Got 1 Lapis!` before Algetty's
  shop).

### Battle
- The hands over a combo tech's partners blink in the cartridge's colours (Ice Sword in the Geno Dome's elevator).
- While a fight boots with sprites on the sub screen alone, a sprite of the lowest priority stays under the sub screen's
  layer (the Naga-ette under the carpet in Manoria's cathedral).
- At the end of an effect, the room's colours come back a picture later, after that frame's palette upload, as on the
  cartridge (the light in Medina's inn).
- A script's reset of a combatant's draw offsets is on the picture a frame later, as on the cartridge (the Flea's
  orbit around Frog).

### Menu
- In the party exchange screen the characters' weapons keep their colours, as on the cartridge (a white pixel on Crono's
  foot).
- With the items confiscated (the Blackbird), going back from the Item screen to the ribbon leaves the item window
  empty, as on the cartridge.
- The party panels show each member's own attack icon, not the weapon's: it stays with the weapons confiscated. An empty
  equipment slot's name is blank instead of a number.
- While a Tech's target is being picked, the list's scrollbar arrows stop blinking and pick up where they stopped, as
  on the cartridge.

## [0.32.0-preview] - 2026-12-03

The game data (`ct_assets.dat`) is the same as 0.31.0's: it can be copied across.

### Battle
- The last form's exit (the Core) waits out its effect teardown's last frame before the exit tail, as on the cartridge:
  the field's animated tiles and the play clock come back in step.
- A layer on the sub screen alone takes its own line scroll: the Core's scene waves over the vortex in its collapse.
- After a fight, the lead waits for the return's last frame before walking, as on the cartridge.
- A layer on the sub screen is not drawn when the colour math takes the fixed colour (the Core's green rays).

### Field and world
- The lead keeps the animation a script gave him when he goes back to his own control (Crono's nod to the queen).
- The fade before the race keeps the bottom lines black.
- A world object spawned with the object table full restarts the last one, as on the cartridge (the Day of Lavos record).

### Tools
- `tools/rom_coverage.py` reads bare and ranged ROM citations; the source now cites the routines and addresses its
  coverage map found ported but unnamed.

## [0.31.0-preview] - 2026-12-02

The game data (`ct_assets.dat`) is the same as 0.30.0's: it can be copied across.

### Battle
- A dissolving enemy blanks only its own tiles in the fight's sprite memory.
- A teleport keeps the movers' feet in the picture.
- A pose published on an action's last frame is shown, as on the cartridge.
- An afterimage's copies are drawn at the points just recorded, and behind the objects drawn after their combatant
  (the Flea's jump, the attract's Ice Sword, the Core's fight).
- An effect object, the selection bracket and the target hand keep their own sprite priority.
- A fight's boot shows the colours the console ships every frame, and stops the field's sprite palette effects
  (Kajar's statue).
- A fight's sprite uploads send the whole zeroed runs, so an absent combatant's slot is blank (the Blackbird).
- An effect object linked to a teleporting leader keeps the leader's point on the teleport's frame.
- The fight's exit: the first four sprites leave the screen, a corpse with no routine waits for the whole action, the
  victory message types one more letter on its first frame, and the scroll counters are stored before the drift.

### Field and world
- A sprite on both screens adds its own colour to itself, as on the console.
- A room's load keeps the tilemap half it does not rewrite.
- The lead's walk animation starts on the frame the d-pad starts the walk.
- A menu's entry fade is drawn live; the field menu's video memory is kept in the tilemap image.
- The dialogue's decision hand is the menu font's characters, in the text's palette.
- The window wave's text box takes the colour window per pixel.
- The diagonal walk starts from the lead's own position.

### Menu
- A sale's close restarts the shop scrollbar's blink.
- The Tech list's cursor wraps when the list has no scroll range.

### Tools
- `tools/no_drift_lint.py`: the simulation reads no host clock or random source.
- `tools/rom_coverage.py`: the ROM routines the cartridge calls along the playthrough that `src/` never names.

### Project
- A changelog, a security policy, a code of conduct, issue labels, CODEOWNERS and a proposal template.

## [0.30.0-preview] - 2026-11-30

The game data (`ct_assets.dat`) is the same as 0.29.0's: it can be copied across.

### Setup
- The progress bar steps through the recipe replay.
- A generator's output is read as UTF-8 on every system.

### Field and world
- The impact on 65,000,000 B.C. is drawn on the world map.
- Five picture fixes from the audit of playthrough legs 104-125.

### Battle
- Enemies and dissolving corpses are drawn from the tiles the fight's sprite memory holds.

### Tools
- `CT_SHOTS_VRAM` saves the video, work and colour memory beside each screenshot.

## [0.29.0-preview] - 2026-11-28

Make the game data again: `ct_assets.dat` gains one table of the Tech screen.

### Playthrough
- The graded route reaches "The End": legs 138-160, the whole route matching the cartridge on its clock.

### Battle, field and menus
- Seven picture fixes from the audit of legs 138-160, including the sprite line limits in a fight.
- Item use past the eighth record, the Tech list's stars, the target overlay's colours.

## [0.28.0-preview] - 2026-11-26

Make the game data again: `ct_assets.dat` gains the data of Lavos's last form.

### Battle
- Lavos's last form: the era backgrounds, the body's colours and its own end routine.
- Corpses leave the target lists; the results' first line plays its sound.

### Field and world
- The door test reads the ROM's exit plane; the Black Omen's marker on the world map.

### Playthrough
- Leg 00 starts from the port's own power-on.

## [0.27.0-preview] - 2026-11-22

Make the game data again: `ct_assets.dat` gains the characters' names for the battle's messages.

### Battle
- Counters: a fallen target with no death counter dies before the counter loop.

### Assets
- The name pointers of the variable-width font are packed (issue #11).

## [0.26.0-preview] - 2026-11-21

### Sound
- Sound commands inside loads, menus and fights follow the cartridge's order and timing.

### Battle and field
- ATB, the Gate warp's hand-off, the chase script ops.

## [0.25.0-preview] - 2026-11-18

- First tagged version in this changelog. Earlier history is in the git log.


## DEV05 candidata 2
- Nove slots convencionais em três imagens SRAM; armazenamento de estados manual/temporário independente (isolado, não habilitado).

### DEV05 — TE-15
- Ação Missões na faixa Y integrada (Linux/Abalone), leitura transitória do estado narrativo e catálogo inicial; homologação de gameplay e build Release pendentes.

## DEV05.1 (candidata local)
HUD de batalha Abalone, foco explícito, filtros de apresentação, sinal Start e ajustes de margens. Ver docs/DEV05.1_ABALONE.md.

### DEV05.13 (candidata local)
- Digest de tabelas efetivas e codec parcial de relógios do campo; sonda diagnóstica, sem restauração. Ver docs/DEV05.13-RECURSOS-E-RELOGIOS.md.

### DEV05.14 (candidata local)
- Identidade canônica de `CtSettings`, executável em execução e ambiente SDL selecionado na sonda; coordenador diagnóstico de oito componentes com relógio. Nenhuma retomada integral habilitada. Ver `docs/DEV05.14-CONFIG-RELOGIOS.md`.

### DEV05.16 (candidata local)
- Codec diagnóstico de entrada, estágio de dez componentes, recusa de fases instáveis e digest do PCM alternativo efetivo. Sem instalação do candidato. Ver `docs/DEV05.16-ENTRADAS-FASES-PCM.md`.

### DEV05.17 (candidata de continuidade)
- Identidades parciais dos recursos de voz decodificados, registro de sprites novos e layout/menu amplo; a sonda recusa vozes pendentes de reprodução. Sem instalação de snapshots. Ver `docs/DEV05.17-RECURSOS-EXTERNOS.md`.

### DEV05.18 (candidata de continuidade)
- Registro diagnóstico de menus/transições, stash e destino; máscara de validade VRAM vinculada ao estágio de onze componentes. Sem instalação. Ver `docs/DEV05.18-MENUS-TRANSICOES-CACHES.md`.

### DEV05.19 (candidata de continuidade)
- Envelope diagnóstico parcial de seis componentes obtidos na fronteira do host de campo, com cobertura faltante explícita e restauração isolada. Nenhuma instalação ou escrita de save. Ver `docs/DEV05.19-CAPTURA-CONJUNTA.md`.

### DEV05.20 (candidata de continuidade)
- Recaptura SPC destacada e equivalência sintética em dois processos. Ver `docs/DEV05.20-EQUIVALENCIA.md`.

### DEV05.21–24 (candidata de laboratório)
- Preparação verificada, armazenamento e recuperação diagnósticos auto/quick, histórico limitado e ramificação após validação. Sem instalação em gameplay. Ver `docs/DEV05.21-24-CHECKPOINTS-DIAGNOSTICOS.md`.

### DEV05.25–30 (candidata diagnóstica)
- Registro parcial de movimento da VM, sondas de mundo/combate, troca privada com falhas injetadas e testes de regressão; portão de gameplay permanece fechado. Ver `docs/DEV05.25-30-VALIDACAO.md`.

### DEV06 (candidata)
- Checkpoints convencionais validados antes de rotação, recuperação separada no Abalone, avanço rápido experimental de campo com portão conservador. Save states ainda bloqueados. Ver `docs/DEV06-TEMPORALIDADE.md`.

### DEV07 candidata
- Perfis visuais básicos nativos com prioridade de mods externos. Ver `docs/DEV07-RECUPERACAO-VISUAL.md`.

### DEV07.1
- Diagnóstico distinto de falhas de inicialização Abalone: bloqueio, seleção, dados/tabelas; sem alteração da lógica de saves.
