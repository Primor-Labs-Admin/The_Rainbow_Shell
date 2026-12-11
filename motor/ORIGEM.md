# motor/: where this code came from · de onde veio este código

*English first · Português abaixo*

- **Project:** BelthasarProject, by "The BelthasarProject contributors"
  ([github.com/TemplarServant/BelthasarProject](https://github.com/TemplarServant/BelthasarProject)).
- **License:** MIT ([`LICENSE`](LICENSE)), with its copyright notice kept as the license requires. It includes
  LakeSnes, also MIT ([`snes/LICENSE.LakeSnes.txt`](snes/LICENSE.LakeSnes.txt)). Their credits:
  [`CREDITS.md`](CREDITS.md).
- **Version taken:** commit `7bb109a921988e8d4316836ad91c8020b2ec20e5` (2026-12-06), main branch, CHANGELOG up to
  0.32.0-preview. Since then the code is developed here as The Rainbow Shell's engine; changes are noted in
  [`CHANGELOG.md`](CHANGELOG.md) and in the source.
- **Not copied** from that project: its Git history and CI, its agent instructions, `docs/media/` (screenshots and
  video of the game), the Android project (a prebuilt `.jar`), and `disasm/` (reverse-engineering notes, some quoting
  short pieces of the ROM; no code here includes or reads them).

## Short runs equal to the ROM that stay (checked)

The public tree is scanned against the ROM before every publication (24-byte windows, plus the engine's own
`tools/release/scan_rom_leaks.py` and `scan_dialogue.py`). These are the only findings, and why they stay:

| File | Size | What it is | Why it stays |
|---|---|---|---|
| `src/menu.c` (`CT_LOADER_NODE`) | 24 B, decimal | Cursor positions of the Load screen and where each direction goes | Functional table of numbers, not art or text |
| `tools/parse_ppu_state.py` (`swirl`) | 31-32 B | A 16-colour palette in an analysis tool | Tool, not part of the game; 16 colours |
| `tools/regress_checks.json` | 26-32 B | Expected value of one test (13 colours of an enemy read from memory) | Test result of the regression suite |
| `src/ct_te_host_phase.h` | 34 B | The sequence 0, 1, 2, ..., 33 | Counting by one; it happens to occur in the ROM |

Also accepted as structure, not content (they only show up with 16-byte windows): bit tables, ramps, number lists and
the Gaussian table of the SNES sound chip (`snes/dsp.c`, `src/sound/mixer.c`).

## What lives outside the repository

Everything the setup and the game build from the player's ROM (`ct_assets.dat`, `ct_tables.dat`, `src/data/*.h`,
`src/xlat/*.c`, the copy of the ROM the setup makes, saves, `ct_debug*`) stays on the player's machine and is ignored by
Git. `tools/fetch_saves.py` downloads third-party battery saves for the engine's own test suite; they are never
committed.

---

## Português

- **Projeto:** BelthasarProject, de "The BelthasarProject contributors" (link acima), licença **MIT**, com o aviso de
  copyright mantido em [`LICENSE`](LICENSE), como a licença pede. Inclui o LakeSnes, também MIT. Créditos deles em
  [`CREDITS.md`](CREDITS.md).
- **Versão de origem:** commit `7bb109a` (06/12/2026). Desde então o código é desenvolvido aqui como o motor do
  The Rainbow Shell.
- **Não copiado:** histórico e CI deles, instruções de agentes, `docs/media/` (capturas e vídeo do jogo), o projeto
  Android (um `.jar` pronto) e `disasm/` (notas de engenharia reversa, algumas com trechos curtos da ROM; nenhum código
  aqui lê essas notas).
- **Trechos curtos iguais à ROM que ficam:** os quatro da tabela acima (posições de cursor, uma paleta numa
  ferramenta, um valor esperado de teste e a sequência 0 a 33), conferidos a cada publicação.
- **Fora do repositório:** tudo o que a preparação e o jogo montam da ROM de quem joga fica na máquina dessa pessoa.
