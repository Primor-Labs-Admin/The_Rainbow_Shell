# Abalone e Time Egg: interfaces com disposição própria (27/12/2026)

Pedido do produtor: o Time Egg como versão do código de referência dele, a Abalone pelas diretrizes minimalistas
(cenário em evidência) e **as três primeiras interfaces diferentes entre si em agrupamento, disposição, estilo e
comportamento**, como a Rebirth já era. Madrepérola e Rebirth não mudam.

| | Madrepérola | Abalone | Time Egg |
|---|---|---|---|
| Ideia | janelas clássicas em grade | palavras sobre a cena viva | painel de relojoeiro |
| Menu | abas e quadros | opções numa linha ao pé, legenda embaixo, uma coisa por vez | coluna de navegação fixa, gaveta ao lado, rodapé de mostradores |
| Equipar | duas colunas | personagem grande no meio, comparação ao lado | ficha + encaixes |
| Salvar | lista de três | grade 3x3 com os nove | lista com detalhe |
| Luta | cartões no alto, lista ao lado de quem age | comandos fixos embaixo à esquerda; grupo em três linhas à direita; mensagens no alto | rodapé (ou topo) de três cartões; a lista sai do cartão de quem age |
| Passagem | nenhuma | 160 ms | 110 ms |
| Launcher | coluna + quadro | sem caixas, opções numa linha | uma placa só; abas no alto nos ajustes |

Paleta da Abalone: `#101B2B` painéis, `#E2C68D` seleção, `#EBF0F4` texto, `#70D4C1` indicadores.

## Onde está

- Motor: `menu_wide_temas.h` (páginas do Time Egg e peças comuns), `menu_wide_abalone.h` (páginas da Abalone), despacho em
  `CtMenuWideRender`; luta em `ct_ui_b.c` (`fixedTheme`, `fixedCards`, `compactPlace`). Só disposição: as linhas, a mão,
  as fontes de dados e a lógica de combate são as do menu compacto.
- Godot: `timeegg/janela.gd`, `abalone_ui/janela.gd`, ganchos `y_egg()`/`y_laca()` em `ui_abalone.gd`, launcher em `menu.gd`
  (`_layout_casa`, `_layout_tema`), pausa em `painel_abalone.gd`.
- Arte: `molduras/egg_*.png` e `molduras/abalone_nacar.png`, geradas por `tools/arte/materiais_interfaces.py`.
- Letras (SIL OFL 1.1): Alegreya SC e Alegreya Sans (Time Egg), Marcellus e Rosario (Abalone).

## Regras

- As passagens só mudam a opacidade das letras; a entrada responde na hora. "Reduzir efeitos luminosos" desliga.
- Transparência, escala do texto e retratos seguem os ajustes que já existiam.
- O fundo dos menus é a última cena mostrada do campo (referência à imagem do quadro, sem cópia até o menu abrir).

## Conferir

`timeegg/test_janela.gd`, `test_ui_abalone.gd`, `cap_real.gd` (sessões do `tools/te_host.py`) e
`motor/tests/ct_ui_batalha_compacta_test.c`.

## Otimização da interface (27/12)

Medido antes de mexer. O motor gasta cerca de 23% de um núcleo andando e 9% na luta, em laços de pixel espalhados: ficou
como está. O gargalo era a leitura dos registros da interface em `ui_abalone.gd`, que comparava os registros inteiros par a par.

- `_marcar_apertados` e `_marcar_folga`: números de cada linha separados uma vez, sem comparar dicionários.
- `_resolver_colisoes` e `_limite_vertical_texto`: a conta de posição vem antes da comparação cara.
- painéis e barras separados na leitura (`paineis`, `barras`), em vez de procurados por letra.

Leitura de 408 telas gravadas: média de 1961 para 525 µs, pior caso de 12,7 para 2,6 ms, com resultado idêntico.

## Menu de batalha da Abalone (29/12/2026, aprovado pelo produtor)

- Comandos embaixo à esquerda. Técnica e Item abrem uma lista **sobre** os comandos, um pouco para o lado; "Ataque" continua à vista atrás.
- Cada técnica mostra o custo à direita. A descrição aparece junto da linha marcada (embaixo; em cima, se faltar tela).
- A equipe fica no alto à direita, um cartão por personagem: nome, tempo e PRONTO à esquerda; HP e MP com barras à direita.
- Letras da classe 12 em linhas de 16 (antes, 6 em linhas de 12), para ocuparem a caixa.
- Vale só para a Abalone com o menu compacto; os outros temas não mudam. Prova: `motor/tests/ct_ui_batalha_compacta_test.c abalone`.
