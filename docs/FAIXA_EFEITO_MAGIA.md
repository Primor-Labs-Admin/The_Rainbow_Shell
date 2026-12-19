# Efeito de magia sob a faixa do menu de combate

## O defeito

Na luta, o jogo original desenha o menu (a "faixa") dentro da imagem, em linhas próprias: as linhas 8-55 ou 160-207, e a janela de
mensagem perto de 184-207. Nessas linhas o hardware usa os registros do menu (HDMA `$C02B/$C02F`), e a camada de efeitos (BG3 +
mistura de cor, que faz as magias e ataques de tela cheia) não vale ali. O compositor do motor (`btFxCompose`, battle.c) marca essas
linhas como "não modeladas" e deixa o quadro como está.

Com a interface (painéis TUI1 do Abalone/Madrepérola por cima da imagem) o motor não pinta mais a faixa: o menu compacto não tem
faixa nenhuma, e as janelas transparentes deixam ver o que há embaixo. Mas o jogo continua achando que a faixa está lá, então nas
linhas dela o efeito de tela cheia sumia e sobrava um retângulo sem o efeito (feixes e bolas de luz cortados em linha reta).

## A correção

`gBattleFxHudOpen` (battle.h) liga quando a interface desenha o HUD: interface TUI1 ligada, janela de vidro (`g_uiAbalone`) ou
opacidade das janelas abaixo de 100%. field.c a define a cada quadro. Com ela ligada, `btFxCompose` trata as linhas da faixa como as
linhas que um mod de "preencher linhas de baixo" já tratava (`gBattleFxArenaRows`) e como as laterais do widescreen já eram
tratadas: usam os registros da linha de arena mais próxima, com o mesmo conjunto de efeitos (`BT_FX_SIG` igual ao da maioria das
linhas). As linhas de borda da faixa, que o primeiro passo desenhava com a mistura de cor própria do menu, voltam ao estado de antes
da mistura e são refeitas do mesmo jeito.

Desligada (o menu clássico pintado no quadro, sem interface), nenhum caminho novo roda: a conta é a mesma de antes.

`TRS_FAIXA_EFEITO=0` desliga a correção (só para comparar com o corte antigo).

## Prova

`tests/rainbow/faixa_efeito_prova.py` (precisa do `ct_assets.dat` e do save 16 do jogador, fora do Git; ver o cabeçalho): filma o
começo da luta do Lavos, em que ele solta feixes e bolas de luz que enchem a tela, e conta os pixels amarelos nas linhas 160-207.

| cenário (menu compacto) | maior contagem na faixa |
|---|---|
| 4:3, corrigido | 2.720 |
| widescreen 16:9, corrigido | 2.720 |
| widescreen 16:9, corrigido com `TRS_FAIXA_EFEITO=0` (controle negativo) | 65 |
| widescreen 16:9, motor de antes | 65 |

O script sai 0 com os quatro itens OK. Numa bancada à parte, com a mesma filmagem: 4:3 com o motor de antes, 0; e com a opacidade das
janelas em 50% (`CT_UI_MOD`, `CT_UI_PROFILE=50`) e widescreen, motor de antes 65 e corrigido 2.344.

Limites: medido no Lavos (menu compacto e janelas transparentes, 4:3 e widescreen), pelo script; não visto por ninguém jogando.
A faixa de baixo do jogo normal e as janelas de mensagem sobre outras magias seguem a mesma regra, mas não foram filmadas uma a uma.
Onde o efeito depende da rolagem de BG3 por linha (feixes que se inclinam), na faixa ele segue a rolagem da linha de arena mais
próxima, não a que o menu teria; o feixe continua reto para baixo.
