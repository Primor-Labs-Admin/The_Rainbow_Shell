# Texto dentro das janelas (interface Abalone)

Pedido: nenhum texto pode ultrapassar os limites das janelas, em nenhuma interface.

## O que mudou

- `abalone/project/ui_abalone.gd`: depois de ler os registros TUI1, cada linha de texto
  é comparada com as bordas das janelas vizinhas (`_marcar_vizinhas`). Se cruza uma borda,
  `_afastar_de_bordas` empurra o texto para dentro, reduz a fonte ou o move na vertical.
  `_resolver_colisoes` reduz (mín. 70%) linhas que se tocam e iguala o tamanho de uma
  mesma coluna (ex.: lista de saves, equipamentos).
- `abalone/project/battle_hud.gd`: `label_at(..., ate)` reduz a fonte (mín. 60%) para
  caber na largura dada (nome, lista de inimigos, comandos, ajuda, HP/MP).
- Launcher (menu, casa, pausa): medido, sem estouros; nenhuma mudança necessária.

## Ferramentas

- `test_texto_janelas.gd`: teste sintético (sem dados do jogo), 7 verificações.
- `medir_texto.gd`: mede todo Label/Button do launcher (3 temas, PT/EN, 100% e 125%).
- `cap_real.gd`: renderiza sessões gravadas (`NOME.taf` + `NOME.tui`, via `te_host.py --ui`)
  nos 3 temas e imprime `PROBLEMA ...` para texto cruzando borda ou encostando em outra linha.
  Variáveis: `TRS_CAP_SESS`, `TRS_TEST_CAPTURE_DIR`, `TRS_DADOS`, `TRS_TEST_TAMANHO`.

As capturas do jogo ficam fora do repositório (regra: nada do jogo no repositório).

## Lacunas

Caixas de diálogo de campo, lojas e lutas não foram capturadas na bancada; a correção
do `battle_hud.gd` foi conferida só por leitura de código.
