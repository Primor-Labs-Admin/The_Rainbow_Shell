# R06 — Desempenho do 2.5D (profundidade e luz nativas), 1.0.9

Data: 18/12/2026. Ramo de trabalho: `claude/project-thread-h8i5pa`, a partir de `200ef15` (ramo
`fix/1.0.9-video-regressions-r01` depois do PR #22). Versão do código: 1.0.9, sem alteração. `main` e a release
estável não foram tocadas.

## Nome da etapa

O handover R04–R09 chama de **R06** o desempenho do 2.5D (`motor/src/vis25d.c`). O documento
`docs/HANDOVER_VOXEL_SHADOWS_R06.md`, que já existia, trata do cache da sombra do diorama voxel; continua valendo e
não foi mexido.

## Como foi medido

- **Ferramenta nova, privada por natureza:** `CT_25D_CAPTURA=PASTA` (opcional, `motor/src/vis25d_captura.h`) grava,
  quadro a quadro, tudo o que o renderizador lê (donos, marcas de mundo, quadro, pano do mapa sob a tela, brilho,
  cena, perfil). `CT_25D_CAPTURA_MAX` limita a quantidade e `CT_25D_CAPTURA_PASSO` guarda um quadro a cada N. Os
  arquivos têm imagens do jogo: ficam numa pasta privada, nunca no Git, na CI ou em pacote.
- **Réplica:** `motor/tests/ct_25d_replay.c` lê as capturas, desenha cada quadro com o código atual e com o do R04
  (`vis25d.c` de `8760fe8`, extraído do Git com os símbolos renomeados), compara os bytes RGB e mede cada um
  (mediana de 3 repetições por quadro), em qualquer escala (`-k 1234`) e com fios auxiliares (`-t N`). Imprime
  p50/p95/p99/máximo e quantos quadros passaram de 12 ms (onde a escala adaptativa começa a descer), 16,67 ms,
  33,3 ms e 50 ms.
- **No motor de verdade:** `CT_25D_TEMPOS=ARQUIVO` grava o tempo de cada quadro 2.5D (`cena largura escala ms`) e
  `tools/te_25d_tempos.py` resume, com processador e sistema. `CT_25D_CONFERE=1` desenha cada quadro uma segunda vez
  só no fio principal e compara byte a byte (diagnóstico; custa um desenho a mais).
- **Máquina das medidas:** nuvem de desenvolvimento, "Intel Xeon Processor" (modelo não informado pela nuvem),
  4 CPUs lógicas, Linux x86_64, GCC `-O3` (Release, como o pacote). Sem GPU relevante: o 2.5D é todo na CPU; a
  textura enviada à tela tem o mesmo tamanho de antes. **Não é a máquina do produtor nem o J4125**: estes números
  servem para comparar R04 e R06 na mesma máquina, não como FPS de ninguém.
- **Quadros:** 1.850 quadros reais capturados no motor (perfis nativos `leve` e `luz` do Abalone, escala 2),
  10 sequências andando pelo cenário: mapa-múndi, montanha clara, palácio iluminado, salão escuro com lampião,
  nas larguras 4:3 (256), 16:10 (358), 16:9 (398) e 21:9 (522). Saves do jogador, cópia privada.

## Onde o tempo estava (perfil de instruções)

callgrind, perfil `luz`, 16:9, escala 2, código de antes do R06 (`200ef15`, que desenha igual ao R04 e já tinha o
`4e3de1d` de "pular raios de bloom sem contribuição"):

- 12 quadros de montanha clara: perspectiva + névoa + luz + vinheta por pixel de saída (estágio 3) **~60%**, metade
  disso nos quatro vizinhos bilineares e em `floor`; bloom ~15%; desfoque ~8%; resto (sombras, halos locais,
  preparo) ~5%;
- 12 quadros mais claros da mesma subida, já com o estágio 3 refeito: o teste de visibilidade do raio do bloom
  (`haloVisible`, 7 milhões de chamadas) sozinho era **~27%**.

## O que mudou

Todas as trocas reproduzem exatamente a aritmética do R04 (mesmas operações, mesma ordem, mesmos tipos). Nada
mudou em perfis, opções, sprites, sombras, halos, névoa, vinheta, brilho, escala adaptativa ou modo original.

- **Estágio 3** (`perspectiveRows`): o que só depende da linha (y, perspectiva, névoa, linhas bilineares e seus
  pesos, parte da vinheta, poça de luz) e o que só depende da coluna (coluna de origem, distância ao centro, parte da
  vinheta) é calculado uma vez; `floor` virou `Ct25dFloor` (mesmo inteiro, sem chamada de biblioteca); os quatro
  vizinhos ficaram escritos na ordem do R04 (cima-esquerda, cima-direita, baixo-esquerda, baixo-direita) com os mesmos
  pesos.
- **Bloom** (`bloomRows`): a luminância de cada pixel de mapa é calculada uma vez (mesma expressão em `float`), e o
  raio de visibilidade de cada um dos 8 vizinhos fixos virou uma lista de pixels (`rayPath`/`rayVisible`): os passos
  de Bresenham só dependem do deslocamento, e os três testes são os do `haloVisible`. O R04 copiava o resultado de
  volta para o buffer do desfoque; agora a perspectiva lê direto o resultado (mesmos valores).
- **Linhas em paralelo:** desfoque (as duas passadas), luminância, bloom e perspectiva viraram funções de um
  intervalo de linhas. `Ct25dSetParallel` (novo em `vis25d.h`) deixa o hospedeiro dividir as linhas; sem ele (padrão,
  testes) tudo roda no fio que chamou. Cada linha é calculada pelo mesmo código em qualquer fio, então o quadro é o
  mesmo byte a byte. No motor, `motor/src/vis25d_paralelo.h` cria um pequeno grupo de fios SDL quando o 2.5D é
  aceito: padrão = CPUs − 1, no máximo 3 (4 fios no total); `CT_25D_THREADS=N` escolhe (0 = só o fio principal).
  O log mostra `[depth] N helper threads for the rows`.

Ideias **recusadas** por não terem prova de igualdade: trocar `double` por `float` na perspectiva, juntar os pesos
bilineares numa soma diferente, pular a divisão por `ws`, desenhar a escala 3 a partir da 2 e recortar o bloom por
blocos.

## Resultados (mesma máquina, réplica dos quadros reais)

Tempos do renderizador em ms (p50 / p95 / p99 / máximo). "1 fio" = R06 sem auxiliares; "4 fios" = R06 com 3
auxiliares (padrão do motor numa máquina de 4 CPUs). Escala 2 é a padrão do Abalone; 1, 3 e 4 com metade dos quadros.

| Cena, perfil | Tela | k | Quadros | R04 p50 / p95 / p99 / máx | R06 1 fio p50 / p95 / p99 / máx | R06 4 fios p50 / p95 / p99 / máx | >12 / >16,67 / >33,3 / >50 ms (R04 → 1 fio → 4 fios) | Quadros diferentes |
|---|---|---|---|---|---|---|---|---|
| mapa-múndi, leve | 16:9 (398) | 2 | 200 | 21,0 / 21,1 / 21,2 / 21,5 | 12,2 / 12,3 / 12,4 / 12,5 | 4,0 / 4,5 / 4,7 / 5,2 | 200/200/0/0 → 145/0/0/0 → 0/0/0/0 | 0 e 0 |
| mapa-múndi, luz | 16:9 (398) | 2 | 200 | 21,2 / 21,6 / 22,2 / 23,0 | 12,3 / 12,6 / 12,9 / 13,0 | 4,0 / 4,5 / 4,7 / 5,1 | 200/200/0/0 → 159/0/0/0 → 0/0/0/0 | 0 e 0 |
| montanha clara, leve | 16:9 (398) | 2 | 200 | 21,5 / 21,7 / 21,8 / 21,8 | 15,1 / 15,3 / 15,4 / 15,5 | 5,6 / 6,8 / 7,0 / 7,3 | 200/200/0/0 → 153/0/0/0 → 0/0/0/0 | 0 e 0 |
| montanha clara, luz | 16:9 (398) | 2 | 200 | 21,4 / 22,0 / 22,7 / 27,5 | 15,1 / 15,4 / 15,9 / 16,6 | 5,5 / 5,9 / 6,6 / 7,0 | 200/200/0/0 → 153/0/0/0 → 0/0/0/0 | 0 e 0 |
| mapa-múndi 2, luz | 16:9 (398) | 2 | 200 | 20,8 / 21,2 / 21,3 / 21,7 | 12,2 / 12,4 / 12,6 / 12,7 | 4,1 / 5,0 / 5,3 / 5,7 | 200/200/0/0 → 158/0/0/0 → 0/0/0/0 | 0 e 0 |
| palácio iluminado, luz | 16:9 (398) | 2 | 200 | 20,5 / 20,8 / 20,9 / 21,1 | 12,7 / 12,8 / 13,0 / 13,1 | 4,8 / 5,0 / 5,4 / 5,6 | 200/200/0/0 → 157/0/0/0 → 0/0/0/0 | 0 e 0 |
| salão escuro com lampião, luz | 16:9 (398) | 2 | 200 | 20,3 / 20,7 / 21,0 / 21,9 | 11,8 / 12,1 / 12,2 / 14,3 | 4,1 / 4,3 / 4,5 / 4,9 | 200/200/0/0 → 18/0/0/0 → 0/0/0/0 | 0 e 0 |
| salão escuro, luz | 4:3 (256) | 2 | 150 | 13,1 / 13,2 / 13,2 / 13,2 | 7,6 / 7,7 / 7,7 / 7,7 | 2,7 / 2,9 / 3,0 / 3,0 | 110/0/0/0 → 0/0/0/0 → 0/0/0/0 | 0 e 0 |
| mapa-múndi, leve | 16:10 (358) | 2 | 150 | 18,9 / 19,1 / 19,5 / 19,5 | 11,1 / 11,2 / 11,4 / 11,4 | 3,6 / 4,2 / 4,3 / 4,4 | 150/123/0/0 → 0/0/0/0 → 0/0/0/0 | 0 e 0 |
| palácio iluminado, luz | 21:9 (522) | 2 | 150 | 26,7 / 27,3 / 27,8 / 28,5 | 16,4 / 16,8 / 17,8 / 18,2 | 6,0 / 6,4 / 7,1 / 7,2 | 150/150/0/0 → 150/18/0/0 → 0/0/0/0 | 0 e 0 |
| montanha clara, luz | 16:9 (398) | 1 | 100 | 11,9 / 12,2 / 12,7 / 12,8 | 8,4 / 8,7 / 8,9 / 8,9 | 3,8 / 4,0 / 4,3 / 4,3 | 24/0/0/0 → 0/0/0/0 → 0/0/0/0 | 0 e 0 |
| montanha clara, luz | 16:9 (398) | 3 | 100 | 37,3 / 37,8 / 38,6 / 40,5 | 26,0 / 26,6 / 27,2 / 28,7 | 8,6 / 8,9 / 9,0 / 9,9 | 100/100/76/0 → 100/100/0/0 → 0/0/0/0 | 0 e 0 |
| montanha clara, luz | 16:9 (398) | 4 | 100 | 21,9 / 22,4 / 23,0 / 23,2 | 15,6 / 16,1 / 16,8 / 17,2 | 6,1 / 6,4 / 6,6 / 7,3 | 100/100/0/0 → 76/2/0/0 → 0/0/0/0 | 0 e 0 |
| salão escuro, luz | 4:3 (256) | 1 | 75 | 6,9 / 7,0 / 7,1 / 7,1 | 3,2 / 3,3 / 3,3 / 3,4 | 1,4 / 1,6 / 1,6 / 1,8 | 0/0/0/0 → 0/0/0/0 → 0/0/0/0 | 0 e 0 |
| salão escuro, luz | 4:3 (256) | 3 | 75 | 23,5 / 23,7 / 24,0 / 24,5 | 14,9 / 15,3 / 15,3 / 15,3 | 4,8 / 5,1 / 5,4 / 5,7 | 75/75/0/0 → 61/0/0/0 → 0/0/0/0 | 0 e 0 |
| salão escuro, luz | 4:3 (256) | 4 | 75 | 13,4 / 13,6 / 14,0 / 14,3 | 8,0 / 8,1 / 8,3 / 8,8 | 3,0 / 3,2 / 3,4 / 4,0 | 59/0/0/0 → 0/0/0/0 → 0/0/0/0 | 0 e 0 |
| palácio iluminado, luz | 21:9 (522) | 1 | 75 | 14,2 / 14,4 / 14,6 / 14,7 | 7,6 / 7,8 / 7,9 / 7,9 | 3,6 / 3,8 / 3,9 / 4,0 | 75/0/0/0 → 0/0/0/0 → 0/0/0/0 | 0 e 0 |
| palácio iluminado, luz | 21:9 (522) | 3 | 75 | 47,4 / 47,9 / 48,2 / 48,6 | 30,7 / 31,0 / 31,3 / 31,5 | 9,9 / 10,3 / 10,7 / 11,1 | 75/75/75/0 → 75/75/0/0 → 0/0/0/0 | 0 e 0 |
| palácio iluminado, luz | 21:9 (522) | 4 | 75 | 27,3 / 27,8 / 28,0 / 28,2 | 16,9 / 17,3 / 17,4 / 17,6 | 6,7 / 7,0 / 7,2 / 7,2 | 75/75/0/0 → 75/57/0/0 → 0/0/0/0 | 0 e 0 |

Antes do R06 (`200ef15`, mesma réplica, escala 2, 16:9) o p50 era 15,8–21,0 ms conforme a cena (mapa-múndi
16,7; montanha clara 21,0; palácio iluminado 17,1; salão com lampião 15,8): parte do ganho sobre o R04 já vinha do
`4e3de1d`.

Resumo: na escala 2 em 16:9 o R04 levava 20,3–21,5 ms (todos os quadros acima de 16,67 ms); o R06 leva
11,8–15,1 ms num fio só e **4,0–5,6 ms** com os auxiliares, **sem nenhum quadro acima de 12 ms**. No 21:9 o pior p99
caiu de 27,8 para 7,1 ms. Os 19 casos (10 cenas, 4 larguras, escalas 1–4) deram **0 quadros diferentes** do R04.

**No motor de verdade** (montanha clara, perfil `luz`, 16:9, escala 2, adaptativa desligada, ~23 s andando,
`CT_25D_TEMPOS`): sem auxiliares p50 15,07 / p95 15,44 / p99 15,85 / máx 26,14 ms, 920 de 1.101 quadros acima de
12 ms; com 3 auxiliares p50 5,67 / p95 6,65 / p99 7,33 / máx 10,77 ms, **0 de 1.399** acima de 12 ms. Mais quadros
no mesmo tempo porque o jogo deixou de esperar o desenho.

**Memória:** +519 KiB fixos (luminância 544×224 `float` e três tabelas por coluna); 3 fios auxiliares (pilha padrão
do sistema). Nenhuma textura nova; o tamanho do que vai para a GPU não mudou.

## Provas

Classificação: **Implementado, compilado e testado automaticamente; conferido no motor real com dados do jogador
nesta máquina. Aguardando homologação no hardware do produtor e no J4125 (R08).**

1. Réplica (`ct_25d_replay`): 1.850 quadros reais × 19 casos de tela/escala/fios, **0 diferenças** com o R04.
   Controles negativos (código mudado de propósito, detectados em 20 quadros de montanha clara): peso bilinear
   trocado 15, raio do bloom encurtado 15, `floor` sem a correção dos negativos 15, última linha não entregue aos
   fios 20.
2. `motor/tests/ct_25d_perf_equivalence_test.c` (CI): agora com os perfis nativos `leve` e `luz`, uma caixa fixa na
   tela dentro do mapa e um segundo sprite; cada caso também com as linhas entregues fora de ordem e em pedaços
   desiguais; o canto de cima à esquerda ficou mapa para exercitar as coordenadas negativas da perspectiva.
   **160 comparações exatas** (240 com 3 fios reais). Os quatro controles acima e "pixel fora do mapa emite brilho"
   fazem o teste falhar (5 de 5).
3. ThreadSanitizer: o mesmo teste com 3 fios POSIX reais (CI, `-DCT_25D_THREADS_TEST`) e a réplica com 3 fios em
   quadros reais: **nenhum aviso**.
4. Motor real com `CT_25D_CONFERE=1`: **3.600 quadros** comparados (montanha `luz` 16:9 escala 2, palácio `leve`
   21:9 escala 4, salão `luz` 4:3 escala 3, mapa-múndi `leve` 16:10 escala 1), **0 diferentes**, 3 auxiliares.
5. `motor/tests/ct_25d_captura_test.c` (CI, ASan+UBSan): um quadro sintético com pano do mapa enrolado e origem
   negativa, máscara de rolagem cortando a tela, sprites nas duas bordas da máscara, margens widescreen e caixa fixa:
   capturado e lido de volta, desenha igual byte a byte nas escalas 1–4; sem a variável nada é gravado; passo e
   limite respeitados; arquivo cortado, assinatura errada e byte sobrando recusados. 21 verificações. Controles:
   máscara sem o deslocamento e pano sem o enrolar dos negativos fazem o teste falhar.
6. `tests/rainbow/test_25d_tempos.py` (CI): 7 verificações do resumo (percentis, limites, linhas ruins, vazio).
7. Já existentes, com o código novo: `motor/tests/ct_depth_test.c` com ASan+UBSan passou.

## Para medir na máquina do produtor (R08)

Com o pacote candidato, numa sessão com "Profundidade e iluminação (HD-2D)" ligada, o motor aceita
`CT_25D_TEMPOS=arquivo` e `tools/te_25d_tempos.py arquivo` mostra os percentis com o processador. O passo a passo
para o jogador entra no roteiro do R08.

## Limitações e próximo passo

- Não medido no hardware do produtor (CachyOS, Arc B570, 12 CPUs) nem no J4125; nem no Windows real. A CI compila
  o motor do Windows; o pacote do Windows e o teste no Wine vêm no R09.
- Num processador de 1 ou 2 núcleos o ganho é só o do fio único (11,8–15,1 ms em 16:9 aqui).
- Próximo: R07 (estabilidade e combinação de mods: técnicas triplas, recorte widescreen nas plataformas suspensas,
  volta temporária ao 2D na floresta).
