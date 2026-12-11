# Compilar e montar o pacote · Build and package

*Português primeiro · [English below](#english)*

Tudo aqui roda sem nada do jogo. A ROM só entra na primeira abertura do jogo, na máquina de quem joga, e (se você
quiser) na auditoria final do pacote, que só lê o arquivo.

## 1. Ferramentas

```sh
sudo apt install build-essential cmake ninja-build libsdl2-dev python3 patchelf curl unzip   # Debian, Ubuntu, Mint
sudo pacman -S --needed base-devel cmake ninja sdl2 python patchelf curl unzip              # Arch, CachyOS, Manjaro
```

## 2. O motor

O pacote usa o motor sem tabelas do jogo compiladas dentro (`CT_DATAFREE=ON`) e só o executável jogável
(`CT_SO_JOGO=ON`); as tabelas vêm dos dados que a primeira abertura monta da ROM do jogador.

```sh
cmake -S motor -B build/motor -G Ninja -DCMAKE_BUILD_TYPE=Release -DCT_DATAFREE=ON -DCT_SO_JOGO=ON
ninja -C build/motor TheRainbowShell
```

Para desenvolver o motor com a sua ROM (oráculo, receitas, suíte de regressão), veja [`motor/README.md`](../motor/README.md)
e [`motor/docs/TESTING.md`](../motor/docs/TESTING.md). Tudo o que essa preparação gera da ROM fica fora do Git
(`.gitignore`).

## 3. Dependências do pacote

```sh
bash scripts/te_dependencias.sh build/deps
```

Baixa e confere, só de fontes oficiais: o SDL2 2.30.10 (compilado como biblioteca portátil, áudio e vídeo carregados na
hora) e o Godot 4.4.1 oficial (o editor, só para importar os recursos do Abalone, e o modelo de exportação "release",
que vai no pacote). SHA-256 esperados:

| Arquivo | SHA-256 |
|---|---|
| `SDL2-2.30.10.tar.gz` (fonte) | `f59adf36a0fcf4c94198e7d3d776c1b3824211ab7aeebeb31fe19836661196aa` |
| `sdl/lib/libSDL2-2.0.so.0.3000.10` (compilada aqui; muda com o compilador) | conferida no pacote por `SHA256SUMS` |
| `runtime/linux_release.x86_64` (Godot 4.4.1 release) | `820f3fec74869f088dc4509737a5d30a8b54208a75d148ec26da9e0e839d9d9a` |

## 4. O pacote

```sh
bash scripts/te_pacote_final.sh build/pacote build/motor/TheRainbowShell \
  build/deps/sdl/lib/libSDL2-2.0.so.0.3000.10 build/deps/runtime PASTA_DOS_MODS [SUA_ROM.sfc]
```

- `PASTA_DOS_MODS`: pasta com os pacotes `.trsmod` que vão junto (os publicados estão na página Releases).
- `SUA_ROM.sfc` (opcional): só leitura, para auditar que nenhum trecho dela entrou no pacote.
- Precisa rodar dentro de um clone Git: o kit da primeira abertura leva a fonte do motor do commit atual.

Sai `build/pacote/TheRainbowShell-Linux-x86_64.tar.gz` e o `.sha256` dele. A pasta `TheRainbowShell/` tem `JOGAR`,
`iniciar.sh`, o Abalone, o motor com o SDL2 ao lado, o Godot, o kit da primeira abertura, os mods e as licenças.

## 5. Testes

| Comando | O que confere | Precisa do jogo? |
|---|---|---|
| `python3 -I tests/rainbow/test_migrar_saves.py && python3 -I tests/trsmod_auditoria_sintetica.py` | cópia das pastas antigas do jogador; regras dos pacotes de mod | não |
| `GODOT=build/deps/runtime/godot bash tests/ui_abalone_prova.sh` | interface Abalone no jogo (painéis, filtros, combate com um menu só, pausa), com sessões falsas de desenho próprio; com `DISPLAY` também confere pixels | não |
| `python3 -I tests/rainbow/dev09_regressao_real.py --pacote PACOTE.tar.gz --rom SUA_ROM.sfc --srm SEU_SAVE.srm --saida /tmp/reg --display :99` | 16 passos jogando de verdade pelo pacote (preparação, novo jogo, save, combate, derrota...) | sim, a sua cópia |
| `motor/tools/regress.py --quick` (depois da preparação do motor) | suíte do motor contra o oráculo | sim, a sua cópia |

---

## English

Nothing here needs the game. The ROM is only used on the player's machine at first start and, optionally, read by
the final package audit.

1. **Tools:** see the `apt` / `pacman` lines above.
2. **Engine:** `cmake -S motor -B build/motor -G Ninja -DCMAKE_BUILD_TYPE=Release -DCT_DATAFREE=ON -DCT_SO_JOGO=ON`
   then `ninja -C build/motor TheRainbowShell`. `CT_DATAFREE` loads the game's tables from the data the first start
   builds from the player's ROM; `CT_SO_JOGO` builds only the playable executable. Engine development with your ROM
   (oracle, recipes, regression suite): [`motor/README.md`](../motor/README.md).
3. **Package dependencies:** `bash scripts/te_dependencias.sh build/deps` fetches SDL2 2.30.10 (built as a portable
   library) and the official Godot 4.4.1 editor and release export template, checking the hashes in the table above.
4. **Package:** `bash scripts/te_pacote_final.sh build/pacote build/motor/TheRainbowShell
   build/deps/sdl/lib/libSDL2-2.0.so.0.3000.10 build/deps/runtime MODS_DIR [YOUR_ROM.sfc]` — `MODS_DIR` holds the
   `.trsmod` packages to ship; the optional ROM is only read, to audit that none of it entered the package. Run it
   inside a Git clone: the first-start kit carries the engine source of the current commit.
5. **Tests:** the table above (first two rows need no game data).
