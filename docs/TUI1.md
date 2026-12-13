# TUI1 — interface Abalone dentro do jogo (DEV09)

Decisão do produtor (2026-12-11): **toda** a interface do jogo (menus, opções, técnicas, itens, equipamento,
lojas, salvar, diálogos, combate, HUD, nomes, placas de era e de capítulo) passa a ser desenhada pelo Abalone, com
os painéis e a fonte lisa do Abalone. Nenhuma letra do jogo original deve restar na tela. Os comandos, as regras, os
índices e o tempo do jogo não mudam: só a apresentação.

## Como funciona

1. O motor continua rodando o jogo inteiro. Quando `TRS_UI_ABALONE=1` numa sessão integrada (`TRS_EMBEDDED=1`), as
   rotinas que desenhariam janela e letra **não pintam mais** no quadro: elas registram o que seria desenhado
   (`motor/src/ct_ui.h`).
   - Janela (painel) → `CtUiPanel(x,y,w,h,tipo,alfa)`
   - Letra/linha de texto → `CtUiText` / `CtUiTextMenuCodes` / `CtUiGlyph` (letras vizinhas da mesma linha e cor
     viram um texto só)
   - Mãozinha/cursor → `CtUiCursor`; barras HP/MP/ATB → `CtUiGauge`; ícones de equipamento → `CtUiIcon`
2. Nas telas de menu cheio (`CT_UI_MENU`) o motor limpa o fundo para a **cor-chave 255,0,254**, mantendo no quadro
   só o que é arte do jogo (personagens, retratos, sprites de ícone). O Abalone pinta o fundo e os painéis por baixo
   do quadro e as letras por cima.
3. No campo, no mapa-múndi e no combate (`CT_UI_FIELD`, `CT_UI_BATTLE`) o quadro é a cena; o Abalone desenha os
   painéis e as letras por cima.
4. O apresentador publica os registros do quadro (arquivo `ui` da pasta da sessão) **antes** do quadro (`frame`,
   TAF2), com o mesmo número de sequência. O Abalone casa os dois pelo número.
5. Desligado (`TRS_UI_ABALONE` ausente, motor fora do Abalone, modo clássico) = o motor desenha exatamente como antes.

As palavras vêm em UTF-8. Os nomes e textos do jogo em PT-BR vêm da tabela de texto do pacote Idioma
(`motor/src/texto_jogo.h`, `CT_TEXTO_JOGO`), indexada pelo id do jogo (item, técnica, inimigo, descrição, capítulo,
era, lugar, rótulo de menu, mensagem de batalha). Sem a tabela, sai o texto do jogo como sempre.

## Quadro TAF2 (arquivo `frame`)

| byte | campo |
|---|---|
| 0 | `TAF2` |
| 4 | u32 sequência |
| 8, 12 | u32 largura, altura da imagem (escala interna k já aplicada) |
| 16, 20 | u32 largura, altura lógicas (pixels do jogo: 256×224, ou a largura do widescreen × 224) |
| 24 | u32 proporção do pixel ×1000 (1167 = 4:3 do SNES; 1000 = pixel quadrado) |
| 28 | reservado |
| 32 | RGB24, linha a linha |

Só com `TRS_FRAME_NATIVO=1`. O Abalone amplia o quadro com os filtros dele (`abalone/project/filtros_video.gd`:
nítido, suave, linhas, CRT, LCD). Sem a variável, o motor manda o TAF1 antigo (leitura do renderizador).

## Registros TUI1 (arquivo `ui`)

Cabeçalho, 24 bytes, little-endian:

| byte | campo |
|---|---|
| 0 | `TUI1` |
| 4 | u32 sequência (= a do quadro) |
| 8, 10 | u16 largura, altura do espaço (= tamanho lógico do quadro) |
| 12 | u8 tela: 0 campo, 1 menu cheio, 2 combate, 3 título |
| 13 | u8 versão = 1 |
| 14 | u16 número de registros |
| 16 | u8 brilho da tela + 1 (1–16, o INIDISP do jogo; 0 = não informado = cheio): o Abalone escurece painéis e letras junto com a imagem (fuga, derrota, fim de combate) |
| 17 | reservado (7 bytes) |

Cada registro: 20 bytes + texto UTF-8.

| byte | campo |
|---|---|
| 0 | u8 tipo: 1 painel, 2 texto, 3 cursor, 4 barra, 5 ícone |
| 1, 2, 3 | u8 a, b, c (ver abaixo) |
| 4, 6, 8, 10 | i16 x, y, w, h (pixels lógicos) |
| 12, 14 | u16 v1, v2 |
| 16 | u16 tamanho do texto em bytes |
| 18 | reservado |

- Painel: a = tipo (0 menu, 1 diálogo, 2 comandos do combate, 3 mensagem/ajuda, 4 barra de seleção, 5 faixa de
  título); b = opacidade 0–255.
- Texto: a = tamanho (8 menu, 12 diálogo, 16 título); b = cor (0 normal, 1 apagado, 2 destaque, 3 ciano/subiu,
  4 título, 5 aviso, 6 desceu); c = alinhamento (0 esquerda, 1 direita, 2 centro); w = largura da caixa (células×8).
  v1 bit 0 = título pequeno dos menus do Abalone: maiúsculas com as letras espaçadas (`CtUiHeading`; o menu de combate
  compacto usa no nome de quem age). Um Abalone antigo ignora o bit e desenha o texto normal.
- Cursor: a = 0 mão, 1 seta, 2 alvo, 3 seta de rolagem para cima, 4 seta de rolagem para baixo (caixa 8×8 em x, y).
- Barra: a = 0 HP, 1 MP, 2 ATB; v1/v2 = valor/máximo.
- Ícone: v1 = código do ícone do jogo (20–2F).

## Ferramentas de teste (sem Godot)

- `tools/te_host.py`: faz o papel do Abalone (pasta de sessão, entrada TAI1, quadro TAF2, registros TUI1), roda um
  roteiro (`wait`, `press`, `hold`, `shot`, `quit`) e guarda os quadros. Usa sempre uma **cópia** do save.
- `tools/tui1_ver.py`: desenha o quadro + registros como o Abalone desenharia (referência) e `--dump` lista os
  registros.

Exemplo:

```
python3 -I tools/te_host.py --motor build/TheRainbowShell --dados DADOS --sram SAVE.srm --saida /tmp/o \
  --slot 3 --ui --env motor_env.txt roteiro.txt
```
