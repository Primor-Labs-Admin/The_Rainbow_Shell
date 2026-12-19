# Trava ao andar no Monte Woe com tela larga (18/12/2026)

Relato do produtor: o jogo "trava ao caminhar pelo mapa" no Monte Woe (loc 393) com tela larga. A correção anterior (R07)
tratava só a faixa cinza da luta das gárgulas; não tratava travamento.

## Causa (medida)
- Pacote 1.1.0, save 09 slot 3, segurando para baixo por 12 s em 16:9: 13 a 15 esperas de ~0,45 s entre duas imagens
  publicadas (pior 575 ms). Em 4:3: nenhuma.
- O motor roda o jogo normalmente (strace: 11 passadas de lógica na espera de 0,43 s), mas **não publica a imagem**.
  Em `hostPaceDo` (`motor/src/field.c`), todo quadro atrasado em 1 quadro ou mais pula o `present` "até alcançar". Em
  16:9 o quadro custa ~30 ms nesta CPU (4:3: ~16 ms; orçamento a 60 Hz: 16,7 ms), então nunca alcança: a imagem só volta
  quando o atraso passa de `HOST_STALL_MS` (250 ms) e o relógio é reancorado. Resultado: uma imagem a cada ~0,45 s.
- Máquina rápida o bastante para 60 quadros/s em 16:9 nesse lugar não tem o problema; uma que fique perto do limite tem.

## Correção
`HOST_MAX_SKIPS 1`: no máximo uma imagem pulada em seguida. O tempo do jogo e o som não mudam; só a taxa da imagem cai
para 30/s no pior caso, em vez de congelar. Descartados com medida: fundo parado (`SetStill`), anel (`SetRing`, devolve 0),
ritmo adaptativo (só 2.5D/voxel).

## Prova (mesmo roteiro, máquina de nuvem sem GPU)
| Motor | 4:3 esperas >100 ms | 16:9 esperas >100 ms | 16:9 pior espera |
|---|---|---|---|
| 1.1.0 (antes) | 2 (carga) | 13 a 15 | 518 a 584 ms |
| com a correção | 0 | 0 a 1 | 80 a 102 ms |

Teste de regressão real (dados e save do próprio produtor, só números):
`python3 -I tests/rainbow/andar_sem_congelar_prova.py --motor BIN --dados DADOS --sram SAVE --slot 3 --saida PASTA_VAZIA`.
Controle negativo: o motor 1.1.0 falha (15 > 2). Classificação: **Testado automaticamente**; aguardando homologação do
produtor no PC dele. Versão, tag e release v1.1.0 não foram alteradas.
