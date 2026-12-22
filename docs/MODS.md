# Mods do The Rainbow Shell · Mods

*Português primeiro · [English below](#english)*

Mods são opcionais e ficam separados do jogo. Desligados, o jogo é o clássico. Um mod **nunca** traz bytes do jogo:
só conteúdo novo feito por quem distribui (arte, áudio, texto próprio) ou ajustes (números, opções).

## Instalar

1. Copie os arquivos `.trsmod` para a pasta `mods` que fica ao lado de `JOGAR` (direto nela, sem subpastas; atalhos
   e caminhos de fora não são aceitos).
2. No jogo: *Configurações > Mods > Escolher mods para instalar*. Cada pacote da pasta aparece como
   *Disponível*, *Marcado*, *Instalado*, *Ativo n/m*, *Conflito* ou *Inválido*. Marque os que quiser e escolha
   *Instalar marcados*; *Atualizar pasta mods* lê a pasta de novo. Na primeira abertura, os pacotes que já vêm na pasta
   são instalados sozinhos.
3. Ligue e desligue cada recurso nas abas de *Configurações* (Tela, Efeitos visuais, Interface, Som, Combate...). Tirar o `.trsmod`
   da pasta desliga os módulos dele.

O jogo guarda uma cópia conferida (SHA-256 por módulo) em `mods/.installed/`.

## Formato: `.trsmod`

Um ZIP comum com um `pacote.json` e uma pasta por mod:

```
Exemplo.trsmod
├── pacote.json        {"formato": "trsmod/1", "nome": "Exemplo", "versao": "1", "mods": ["meu_mod"]}
└── meu_mod/
    ├── mod.json        o id do mod é igual ao nome da pasta
    └── ...             arquivos do mod (png, mp3, ogg, wav, txt, md, json; ctme, ctix, rgba)
```

O `mod.json` tem `id`, `name`, `description` e uma lista `options`; a primeira opção é a desligada. Cada opção pode
ajustar recursos do motor e da interface (por exemplo `ui_opacity` nas janelas, perfis de imagem), apontar arquivos
do próprio mod (áudio de voz, tabelas de texto) ou trazer trocas de bytes no formato
`{"addr": "C2:8772", "bytes": "...", "orig_sha256": "..."}`: só os bytes **novos** e o SHA-256 dos originais, para o
mod valer só na ROM certa. Para mover um trecho do jogo de lugar use `{"addr": "DESTINO", "copiar": "ORIGEM",
"tamanho": N}`: o jogo copia da ROM de quem joga, e o pacote não leva o trecho.

### Relações entre mods (`requer` e `conflita`, 22/12)

Campos opcionais no `mod.json` (pacotes antigos, sem eles, continuam valendo sem nenhuma regra):

```json
{"id": "meu_mod", "name": "Meu mod", "requer": ["outro_mod"], "conflita": ["mod_incompativel"], "options": [...]}
```

- `requer`: ligar este mod liga os listados junto (a primeira opção que não é a desligada); desligar um deles desliga este.
  Se um listado não está instalado, a troca é recusada e o jogo diz qual falta.
- `conflita`: ligar este mod desliga os listados, e o contrário vale também quando só o outro lado declara o conflito.
- Até 16 ids por lista, só `a-z 0-9 _`, nunca o próprio mod; o mesmo id não pode estar nas duas listas.
- A descrição da linha do mod mostra "Precisa de: …  Conflita com: …" e, ao trocar, a mensagem diz o que foi ligado ou desligado junto.

### Retratos e figuras novos (capacidade `retratos`, 1.1.0)

Uma opção com `"retratos": "retratos"` (nunca a primeira; só `id`, `name`, `patches: []` e `retratos`) troca a arte
dos personagens nos menus das interfaces Abalone e Madrepérola. O mod traz 15 PNG próprios em `retratos/`:

- `retratos/rosto/<nome>.png`: retrato quadrado, RGB ou RGBA, de 256 a 1024 px, para `crono marle lucca robo frog
  ayla magus epoch`;
- `retratos/corpo/<nome>.png`: figura de corpo inteiro com fundo transparente (RGBA, 128 a 1024 px de altura), para
  os sete personagens (o Epoch só tem retrato).

Faltando ou sobrando regra em qualquer arquivo, o pacote é recusado; no jogo a linha *Retratos e figuras novos*
(*Configurações > Interface*) liga e desliga. `tools/retratos_preparar.py` corta e reduz ilustrações grandes para este
formato (o fundo claro das figuras vira transparente).

## Regras que o jogo e a ferramenta conferem

- ZIP válido, até 2.000 arquivos e 256 MiB; nenhum caminho absoluto, com `..` ou `\`;
- todo arquivo dentro de uma pasta de mod com `mod.json` válido; id só com `a-z`, `0-9` e `_`, igual à pasta;
- só as extensões `json png mp3 ogg wav txt md` e os formatos próprios `ctme` (edições de mapa, um `mapa.ctme` por mod),
  `ctix` e `rgba` (sprites HD); nunca `.sfc .smc .srm .state .ctmd .dat`;
- troca de bytes igual ao que a ROM já tem no mesmo lugar é recusada (seria cópia).

Antes de distribuir, empacote e confira com a sua ROM (só leitura): a ferramenta também varre o pacote atrás de
qualquer trecho de 24 bytes igual à ROM. (A ferramenta ainda não conhece o formato `ctme`; um pacote com `mapa.ctme`
é recusado por ela, mas aceito pelo jogo.)

```sh
python3 -I tools/trsmod.py empacotar meu_mod -o MeuMod.trsmod --nome "Meu mod"
python3 -I tools/trsmod.py conferir MeuMod.trsmod --rom SUA_ROM.sfc     # distribua só se disser PACOTE OK
```

Use só arte, áudio e texto que você fez ou que tem direito de distribuir, e diga sob qual licença compartilha. Nunca
inclua nada extraído do jogo.

---

## English

Mods are optional and kept apart from the game; with them off, the game is the classic one. A mod **never** carries
bytes of the game: only new content made by whoever distributes it, or settings.

- **Install:** copy `.trsmod` files straight into the `mods` folder next to `JOGAR`, then *Configurações > Mods >
  Escolher mods para instalar*, mark them and *Instalar marcados*; switch features on and off in the *Configurações*
  tabs. Removing a `.trsmod` from the folder switches its modules off.
- **Format:** a ZIP with `pacote.json` (`{"formato": "trsmod/1", "nome": ..., "versao": ..., "mods": [...]}`) and one
  folder per mod, each with a `mod.json` whose `id` equals the folder name. Byte changes carry only the **new** bytes
  plus the SHA-256 of the original ones; `copiar` moves a piece of the game from the player's own ROM.
- **Rules:** at most 2,000 files and 256 MiB; no absolute paths, `..` or `\`; only `json png mp3 ogg wav txt md`
  plus the project's own `ctme`, `ctix` and `rgba`;
  never `.sfc .smc .srm .state .ctmd .dat`; a change equal to the ROM's own bytes is refused.
- **New portraits (`retratos`, 1.1.0):** an option with `"retratos": "retratos"` carries 15 PNG files of its own in
  `retratos/` (eight square portraits in `rosto/`, seven transparent full-body figures in `corpo/`) that replace the
  characters' art in the Abalone and Madrepérola menus; *Configurações > Interface > Retratos e figuras novos* switches it.
- **Before sharing:** `python3 -I tools/trsmod.py empacotar ...` then `python3 -I tools/trsmod.py conferir
  MyMod.trsmod --rom YOUR_ROM.sfc`; share only on `PACOTE OK`. Use only art, audio and text you made or may
  distribute, and state its license.
