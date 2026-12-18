# R07 — Estabilidade, quedas de modo visual e modo seguro, 1.0.9

Data: 18/12/2026. Ramo de trabalho: `claude/project-thread-h8i5pa`, a partir de `81e4f63` (o ramo
`fix/1.0.9-video-regressions-r01` está em `91ab0dc`, com o PR #23 do R06 juntado e CI verde). Versão do código: 1.0.9,
sem alteração. `main` e a release estável não foram tocadas.

O handover lista três regressões ainda sem homologação: travamento ao abrir técnicas triplas, recorte widescreen numa
área de plataformas suspensas e queda temporária para 2D numa floresta não identificada. Pede também registro do modo
escolhido contra o modo desenhado e um retorno automático a modo seguro que não mude a preferência do jogador.

Todas as medidas abaixo foram feitas no motor Release (mesma compilação do pacote) com dados preparados a partir da
ROM do produtor e saves dele, em pasta privada fora do Git. Nenhuma imagem do jogo, save ou dado extraído está neste
documento, no Git ou na CI.

## 1. Técnicas triplas (issue #19)

- **Causa (corrigida antes, em `4687537`, Capivara Elétrica):** um laço de 32 bits do grupo 36 sem limite andava até o
  sentinela zero e podia girar cerca de 2³² vezes ao escolher a aba das técnicas triplas.
- **Prova nova (controle negativo):** o motor foi compilado duas vezes, com e sem o `4687537`. Roteiro: save local do
  produtor (arquivo 15, slot 1, grupo de três), menu Y, Técnicas, aba das triplas, troca de personagem, lista, volta.
  Ferramenta nova `tools/te_host.py`, comando `gaps NOME S`: mede o maior intervalo entre dois quadros publicados e
  todos os intervalos acima de 100 ms.

| Motor | Medidas | Com pausa > 100 ms | Pior espera |
|---|---|---|---|
| Sem `4687537` | 8 | 7 | 3.558 ms (2 quadros em 4 s ao escolher a Marle) |
| Atual, interface original | 8 | 0 | 19,4 ms |
| Atual, interface Abalone (`--ui`) | 8 | 0 | 18,5 ms |

As listas mostradas são as mesmas nos dois motores. Classificação: **Testado automaticamente** em dados locais;
aguardando homologação do produtor.

## 2. Recorte widescreen nas plataformas com correntes (Monte Woe, loc 393)

- **Onde:** save local do produtor (arquivo 09, slot 3), caminhando pelas plataformas presas por correntes até a luta
  com as gárgulas. Em 16:9, 16:10 e 21:9 a borda direita da luta mostrava uma faixa cinza e preta de 16 px no formato
  das caixas da interface (a de cima, com HP e MP, e a de mensagem embaixo). Não acontece em 4:3.
- **Causa:** a sala tem 512 px de largura e o encontro leva a câmera do jogo de 256 para 272. Os 16 px da direita da
  tela original passam a ser colunas 512–527 do mapa, fora da sala. A imagem larga da luta tratava essas colunas como
  "além da sala" e desenhava ali as camadas de fundo; nas linhas das caixas da interface o mundo vem justamente dessa
  imagem larga (para tremer junto com a tela), e a faixa aparecia com o formato das caixas.
- **Correção (`motor/src/field.c`):** as 256 colunas da tela original são sempre o mapa, como a própria tela desenha,
  onde quer que a câmera do jogo esteja. A regra "além da sala" vale só para as laterais novas.
- **Diagnóstico novo** (com `CT_WIDE_WHY=1`): `[wide-battle] ... view-past-room=N px` e uma conferência que compara,
  em cada quadro de luta, a imagem larga com a tela original nas mesmas colunas
  (`arena beside the view vs the view's own: 0 of 57344 px differ`).

| Medida (mesmo roteiro, 58 quadros) | Antes | Depois |
|---|---|---|
| 16:9, quadros com a faixa (detector de cor na borda direita) | 41 | 0 |
| 16:10 | (não medido antes) | 0 |
| 21:9 | (não medido antes) | 0 |
| Colunas da tela original fora da sala desenhadas pelo mapa | — | 3.584 px por quadro (16 × 224) |
| Imagem larga contra a tela original nas mesmas colunas | — | 0 diferenças |

Também medi as emendas verticais mais fortes da imagem: a da borda esquerda da tela original fica sobre as colunas
271/272 e 255/256 do mapa, e a conferência acima dá 0 diferenças entre lados e centro. É o desenho do próprio mapa,
não corte. O vídeo do produtor (8–10 s) não está nesta máquina: a ligação entre ele e esta faixa é **provável, não
confirmada**. Classificação: **Testado automaticamente**; aguardando homologação do produtor.

## 3. Floresta que cai para 2D (voxel)

- **Onde:** loc 145 (save local do produtor, arquivo 04, slot 2), e também loc 244 e 282 (achados do R05). Com o voxel
  ligado, o quadro trocava entre diorama e 2D a cada poucos quadros: 22 trocas em 15 s e 785 quadros em 2D.
- **Causa:** o diorama recusava todo quadro em que um personagem entra na mistura de cor de uma camada (a sombra das
  copas sobre quem anda, `objsub`). Essa mistura muda só a cor do pixel do personagem, que já está nos registros do
  quadro; não há geometria nova para o diorama entender.
- **Correção (`motor/src/field.c`):** a mistura deixa de derrubar o diorama, que desenha o personagem com a cor que o
  quadro 2D deu. Os outros motivos de 2D (menus, transições, janelas, `bg3row` do Fim do Tempo, `mask` de interiores)
  não mudam.

| Medida (loc 145, mesmo roteiro) | Antes | Depois |
|---|---|---|
| Trocas entre diorama e 2D | 22 | 0 |
| Quadros em 2D por `objsub` | 785 | 0 |
| Quadros no diorama | — | 1.074 de 1.133 (59 da entrada com fade) |
| Quadros no diorama com personagem na mistura | — | 802 |

Conferi a olho 4 quadros com mistura (2D e diorama do mesmo quadro): cores dos personagens coerentes com o 2D; quem
está na sombra do relevo fica mais escuro pela sombra do próprio diorama. Classificação: **Testado
automaticamente** (contagens) + conferência visual minha; aguardando homologação do produtor.

## 4. Modo escolhido contra modo desenhado

Linha nova, sempre ligada, no log da sessão (só números, nada do jogo), uma por visita a um local (e uma por minuto
numa visita longa; a última sai ao fechar):

```
[visual-resumo] loc=145 quadros=1133 voxel pedido=1 desenhado=1074 (sprite na mistura de cor 802) fade=59 | largura pedida=398 na largura=1133 | 2.5D pedido=0 desenhado=0
```

Diz o que o jogador escolheu (voxel, largura, 2.5D), quantos quadros saíram assim e por que os outros saíram em 2D. As
linhas antigas de teste (`CT_TE_VOXEL_WHY`, `CT_WIDE_WHY`) continuam; `CT_TE_VOXEL_WHY` ganhou `[voxel-mix]`.

## 5. Modo visual seguro depois de um fim inesperado

O voxel já volta sozinho a cada quadro que pode ser desenhado (o 2D de um quadro não muda escolha nenhuma). Faltava o
caso do motor fechar sem aviso. Agora (`abalone/project/launcher_nativo.gd`, `importar_rom.gd`):

- código de saída fora de 0, 73, 74 e 75 (fim normal ou recusa explicada), com efeitos visuais nativos ligados: a
  mensagem avisa e a **próxima partida abre uma vez** sem voxel, 2.5D, widescreen, MMPX e efeito do motor;
- as escolhas gravadas não mudam; a partida seguinte volta a usá-las;
- uma sessão segura que também cai não arma outra; recuperação e modo clássico seguem como antes.

Prova: `tests/ui_abalone_prova.sh` 198 verificações, 0 falhas (6 novas). Controle negativo: com o armamento
desligado no código a prova falha em "fim inesperado (139) com voxel ligado arma uma sessão segura e avisa".
Classificação: **Testado automaticamente**; o fluxo com uma queda de verdade não foi provocado.

## O que não foi feito no R07

- O vídeo do produtor não foi visto; o local exato do recorte é dedução (ver 2).
- Combinações de mods, controles, pausa, saves, idioma e som: cobertos pelas provas existentes que a CI roda e pela
  regressão real de 16 itens do pacote (R09). Nada novo foi escrito para eles neste lote.
- Nenhuma medida em hardware físico (Arc B570, J4125).

## Como repetir (na máquina com os dados)

```
DISPLAY=:0 python3 -I tools/te_host.py --motor BIN --dados DADOS --sram SAVE --saida SAIDA --slot N [--ui] \
  --env ARQ ROTEIRO     # ARQ com CT_TE_NATIVE_WIDE=16:9, CT_WIDE_WHY=1, CT_TE_NATIVE_VOXEL=1, CT_TE_VOXEL_WHY=1
```

O roteiro aceita `gaps NOME S` para medir pausas. As linhas `[visual-resumo]` saem no log de toda sessão.

## Reversão

Os commits do R07 são independentes do R06: `git revert` de cada um devolve o comportamento anterior (faixa na luta,
queda para 2D na floresta, sem modo seguro).

## Próximo passo

R08: matriz 4:3, 16:9, 16:10, 21:9 e roteiro de medição para a máquina do produtor. R09: pacotes candidatos 1.1.0.
