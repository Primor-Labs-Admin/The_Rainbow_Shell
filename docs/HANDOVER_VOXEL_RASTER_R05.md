# R05 — Rasterizador do diorama voxel, 1.0.9

Data: 18/12/2026. Ramo de trabalho: `claude/project-thread-h8i5pa`, a partir de `9e9e27f` (ramo
`fix/1.0.9-voxel-visibility-r05`, PR #20), que por sua vez parte do R04 `44a6c75`. Versão do código: 1.0.9, sem
alteração. `main` e a release estável não foram tocadas.

## Nomes das etapas (para não confundir)

O handover R04–R09 chama de **R05** a otimização do rasterizador e de **R06** o desempenho do 2.5D. No ramo
`fix/1.0.9-voxel-visibility-r05` já existiam dois trabalhos com esses números: o descarte de grupos fora da câmera
(`docs/HANDOVER_VOXEL_VISIBILITY_R05.md`) e o cache da sombra do sol (`docs/HANDOVER_VOXEL_SHADOWS_R06.md`). Os dois
foram **mantidos** e este documento trata do que faltava da R05 do handover: o custo por pixel do rasterizador. O R06
do handover (2.5D) continua sendo a etapa seguinte.

## Medição do R04/9e9e27f antes de mexer

`tests/rainbow/test_voxel_raster_profile.c` (novo) separa preparo, bandas e finalização. Sala sintética "bosque"
64×64, 398×224, escala 2, 8 bandas: preparo 1,1 ms, **bandas 15,1 ms**, finalização 0,5 ms. Mais de 90% do quadro é o
desenho das bandas. Perfil de instruções (callgrind, mesma cena): `CtDioTri` 48,5%, `CtDioSky` 11,8%,
`CtDioSunShade` 10,2%, `CtDioFrameFinish` 4,4%, lateral dos blocos 3,9%, névoa do anel 3,5%.

## O que mudou em `motor/src/ct_voxel_diorama.h`

Todas as trocas reproduzem exatamente a aritmética anterior; nenhuma muda ordem de faces, recorte, profundidade,
prioridade, sombra, névoa, brilho, personagens, transições ou bandas.

- `CtDioTri`: os parâmetros do polígono saem da estrutura uma vez; `floorf` vira um piso inteiro exato
  (`CtDioFloorI`, com retorno a `floorf` fora da faixa segura); o sombreamento de um texel
  (`byte × k × tinta`, com o mesmo arredondamento e saturação) é memorizado por valor exato de `k` numa tabela por
  chamada de desenho (`CtDioShadeLut`, 32 entradas, chave = os bits do `float`). O caminho com esmaecimento do anel
  continua direto.
- `CtDioPoly`: caminho rápido quando todos os vértices estão à frente do plano próximo (sem recorte) e rejeição do
  polígono inteiro quando a caixa projetada cai fora da banda, com as mesmas comparações do triângulo.
- `CtDioSky`: as quatro cores de uma linha de texels são calculadas uma vez com as expressões originais e as linhas
  repetidas são copiadas.
- `CtDioFigureDraw`: pula as linhas de um personagem que não alcançam a banda (margem conservadora).
- `CtDioFrameBand`: a névoa só divide quando o pixel passa do limiar; o limiar em `1/z` é achado com `nextafterf` e o
  mesmo teste original, então a decisão é idêntica. O escurecimento do brilho usa uma tabela de 256 entradas.
- `CtDioFrameFinish`: redução especializada para escalas 2 e 3 (divisor constante); o laço genérico permanece.
- `CtDioRender` com `cull = 0` (referência dos testes de visibilidade) não usa a tabela de sombreamento.

Ideias **recusadas** por não terem prova de igualdade: reordenar o desenho para rejeitar por profundidade mais cedo,
trocar divisão por recíproco, pular trechos de linha, pré-teste do anel por polígono e fundir quadrados do piso.

## Provas

Classificação: **Implementado, compilado e testado automaticamente. Aguardando homologação em hardware (R08).**

1. `tests/rainbow/test_voxel_raster_equivalence.c` (novo): o cabeçalho atual contra o cabeçalho do R04 extraído do
   Git, no mesmo programa. 4 salas sintéticas (bosque 64×64, clareira, interior, arena de luta) × 5 estilos × 14 casos
   (as 8 larguras 256/306/340/358/398/448/522/544 em escala 2; escalas 1 e 3 em 256/398/544), 12 câmeras, bandas
   1/3/5/8 contra 1, brilho 15/9/0, tela apagada, caixa de texto, personagens (inclusive meio fora da tela e com
   furos), magia na arena e quadro repetido (acerto do cache de cena).
   **305 quadros, 1.204 buffers iguais byte a byte** (RGB ampliado, profundidade, máscara do que flutua, saída
   reduzida); 4 quadros recusados pelos dois lados pelo mesmo motivo. Também com ASan + UBSan.
2. `tests/rainbow/voxel_raster_controls.sh` (novo): roda o item 1 e depois troca **uma** constante da referência por
   vez (sombra de contato, faixas do céu, plano próximo, redução final, névoa, profundidade dos personagens, sombra do
   sol, lateral dos blocos). **8 de 8 trocas detectadas** (o teste falha em cada uma).
3. Testes que já existiam, com o cabeçalho novo: diorama 51 verificações × 9 larguras, V5 145, V6 240, movimento 53,
   superfície, atores, visibilidade 768 comparações iguais, cache do sol 576 quadros exatos. Sem falhas.
4. Quadros **reais**, só na área privada do produtor: o motor grava as entradas do quadro com `CT_TE_VOXEL_DUMP`;
   `tests/rainbow/voxel_dio_compare.c` (novo) desenha cada arquivo com os dois cabeçalhos. 102 quadros de 18 locais
   de 11 saves, escalas 1, 2 e 3, cache frio e quente: **612 quadros, 2.448 buffers iguais byte a byte**. Os arquivos
   têm pixels do jogo: ficam fora do Git e não foram publicados. O programa não contém nenhum dado do jogo.
5. Motor Linux (Release, data-free) recompilado com o cabeçalho novo. Compilação Windows e CI: ver o registro do CI
   deste ramo.

## Desempenho (com contexto; não é FPS)

Máquina: contêiner de nuvem, 4 vCPU Intel Xeon, gcc 13.3 `-O2`, sem GPU. Tempos de CPU do rasterizador, uma execução.

| Medida | R04 | R05 | R05 / R04 |
|---|---|---|---|
| 305 quadros sintéticos do diferencial | 3.265 ms | 2.574 ms | 79% |
| Bosque sintético 398×224, escala 2, bandas | 15,1 ms | 10,9 ms | 72% |
| Bosque sintético 398×224, escala 3, bandas | 31,1 ms | 21,2 ms | 68% |
| Bosque sintético 544×224, escala 2, bandas | 20,4 ms | 14,7 ms | 72% |
| 102 quadros reais, escala 1, 1 thread | 3,02 ms | 2,29 ms | 76% |
| 102 quadros reais, escala 2, 1 thread | 9,78 ms | 7,15 ms | 73% |
| 102 quadros reais, escala 3, 1 thread | 20,71 ms | 15,06 ms | 73% |

No jogo (motor R05, `CT_TE_VOXEL_PROFILE=1`, 16:9 = 398 px, escala 2, 3 threads, três cópias do jogo rodando ao mesmo
tempo na mesma máquina, portanto pessimista): 18 locais, 140 blocos de 120 quadros, médias de preparo 0,27 ms,
desenho 3,35 ms, finalização 0,32 ms; pior quadro isolado 19,9 ms; 4 quadros acima de 16,67 ms em 16.800.

## Limitações

- Nenhuma medição em hardware físico (Arc B570, J4125). Os números acima servem para comparar R04 e R05 na mesma
  máquina, não para prever quadros por segundo.
- O ganho é de CPU no rasterizador; a apresentação (envio da imagem, filtros do Abalone) não foi alterada.
- Achados para a R07, vistos com `CT_TE_VOXEL_WHY=1` nas mesmas cenas reais: dois locais de floresta e montanha
  alternam entre diorama e 2D pelo motivo `objsub`; um interior e o Fim do Tempo nunca entram (`mask`, `bg3row`).

## Como repetir

```
bash tests/rainbow/voxel_raster_controls.sh /tmp/r05          # diferencial + 8 controles (SAN=1 liga ASan/UBSan)
cc -std=c11 -O2 -Imotor/src tests/rainbow/test_voxel_raster_profile.c -lm -o /tmp/r05/perfil && /tmp/r05/perfil
```

Quadros reais (na máquina do produtor, fora do Git): abrir o jogo com `CT_TE_VOXEL_DUMP=/pasta/privada/q` e
`CT_TE_VOXEL_SHOTS_AT=600,900,1200`, depois seguir o cabeçalho de `tests/rainbow/voxel_dio_compare.c`.

## Reversão

Um commit só altera o cabeçalho e acrescenta os testes; `git revert` dele devolve o rasterizador do `9e9e27f`.

## Próximo passo

R06 do handover: perfil e otimização pixel a pixel idêntica de `motor/src/vis25d.c`.
