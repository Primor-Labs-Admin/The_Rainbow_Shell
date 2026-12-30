# Contributing · Como contribuir

**Official destination / Destino oficial:** contribute only to `Primor-Labs-Admin/The_Rainbow_Shell`. The former ctport is retired; no pushes, PRs or synchronization there. / Contribua exclusivamente neste repositório. Não envie nada ao repositório descontinuado. [Continuity / Continuidade](docs/CONTINUIDADE_OFICIAL.md).

*English first · Português junto*

## Never send / Nunca envie

These are refused, in issues, pull requests, mods or links, no exceptions:
Estes são recusados, em issues, pull requests, mods ou links, sem exceção:

- ROM files (`.sfc`, `.smc`), or any file made from a ROM / arquivos de ROM ou feitos a partir de uma ROM;
- saves and savestates (`.srm`, `.state`, `.rsave`) / saves e savestates;
- graphics, sprites, fonts, music, sound effects, voices or text taken from the game, even small pieces or converted to
  another format (PNG, WAV, JSON, C arrays...) / gráficos, sprites, fontes, música, efeitos, vozes ou textos tirados do
  jogo, mesmo pedaços pequenos ou convertidos para outro formato;
- files the program builds from your ROM on your machine (`ct_assets.dat`, `ct_tables.dat`, `.ctmd`, the prepared data
  folder) / arquivos que o programa monta da sua ROM no seu computador;
- screenshots or recordings showing game art or with game audio / capturas ou gravações com arte ou áudio do jogo;
- voices, art or audio made by someone else without their permission / vozes, arte ou áudio de outra pessoa sem a
  permissão dela.

## Welcome / Bem-vindo

- **Bug reports.** Say your system (distribution, desktop, graphics card), what you did step by step, and paste the
  start-up log `~/.local/state/the-rainbow-shell/inicializacao.log` (plain text, no game data). / **Relatos de erro.**
  Diga o seu sistema, o que você fez passo a passo e cole o registro da abertura (texto, sem dados do jogo).
- **Code.** C (engine), GDScript (Abalone), Python (tools). With mods off, the game must behave like the original: a
  change there is a bug unless it is an intended feature with its own setting. Add or update a test. / **Código.** Com
  os mods desligados, o jogo tem que se comportar como o original; mudança ali é erro, a não ser que seja um recurso de
  propósito com ajuste próprio. Inclua ou atualize um teste.
- **Mods** with **new content only**, packaged and checked as in [`docs/MODS.md`](docs/MODS.md). Your own art, text
  and sound are fine if you made them (or have the rights) and say under which license you share them. / **Mods** só
  com **conteúdo novo**, empacotados e conferidos como em [`docs/MODS.md`](docs/MODS.md).
- **Translations and docs.** / **Traduções e documentação.**

## Before a pull request / Antes de um pull request

The maintainers run the same checks used to publish this repository: no game-file extensions, no ROM-sized files, no
forbidden folders, a byte scan against the ROM (24-byte windows) and a scan for passages of the game's script. A pull
request that fails them is closed. / Os mantenedores rodam as mesmas travas usadas para publicar este repositório:
sem extensões de jogo, sem arquivo do tamanho da ROM, sem pastas proibidas, varredura de bytes contra a ROM e
varredura de trechos do roteiro do jogo. Pull request que falhar é fechado.

Only the latest version is kept: the history is replaced on each release, so your pull request may be re-applied by
hand. Contributions are credited in the commit message. / Só a última versão fica: o histórico é trocado a cada
versão, então o seu pull request pode ser reaplicado à mão. O crédito vai na mensagem do commit.

By contributing you agree that your contribution is published under the [MIT license](LICENSE) of this repository. /
Ao contribuir, você concorda que a sua contribuição seja publicada sob a [licença MIT](LICENSE) deste repositório.
