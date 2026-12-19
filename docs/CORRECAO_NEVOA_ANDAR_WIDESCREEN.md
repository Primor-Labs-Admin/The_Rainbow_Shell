# Névoa no Monte Woe em tela larga ainda travava (19/12/2026)

Depois do PR 31 (imagem pulada em rajadas), o produtor testou e o Monte Woe em tela larga ainda trava nos momentos em que a
névoa passa sobre a tela; ele desligou a tela larga para seguir.

## O que é a névoa
No loc 393 uma camada translúcida (fundo "parado" em tela larga, `CtFieldSceneSetStill` com BG3) passa sobre o mapa todo e
mexe os deslocamentos das camadas a cada quadro. Por isso o mapa (1024x1024) é refeito (`CtFieldSceneBake`) em quase um a cada
dois quadros, em 4:3 e em 16:9.

## Causa (medida)
- Andando 40 s, pacote 1.1.0, mesma máquina de nuvem sem GPU: passadas acima de 25 ms: 23 em 4:3 e 749 em 16:9; p90 17,1 ms
  contra 32,2 ms (razão 1,88).
- Custo de uma refeitura (relógio dentro do motor, só durante a medida): 14,6 ms em 4:3 e 25,6 ms em 16:9. Os 11 ms extras
  são o fundo parado da tela larga em `draw_pass` (`motor/src/scene.c`): desenhava a camada no mapa inteiro (1024x1024) numa
  tela temporária de 4 MB nova a cada refeitura (malloc, calloc, faltas de página) e depois copiava coluna por coluna
  (passo de uma linha inteira por pixel), embora só leia 256 colunas (`stillCol`).
- Descartado com medida: `CtFieldSceneLayers` (0 ms por quadro no loc 393), `fieldWideAssemble` (0,25 ms), apresentar (1,3 ms).

## Correção (`motor/src/scene.c`)
1. A camada parada só desenha as metatiles que têm alguma das 256 colunas lidas (`gDrawClipX0`).
2. As três telas temporárias são mantidas entre refeituras (só zeradas).
3. A cópia vai linha por linha, com a tabela de colunas calculada uma vez.

Prova de que a imagem não muda: durante 1.350 refeituras (mesmo roteiro, 16:9) o mapa feito com o corte foi comparado byte
a byte (cores e máscara de prioridade) com o feito sem o corte: 0 diferenças (comparador temporário, não incluído).

## Prova de desempenho (mesmo roteiro)
| Motor | 16:9 passadas > 25 ms | p90 16:9 / p90 4:3 | custo de uma refeitura em 16:9 |
|---|---|---|---|
| 1.1.0 | 749 | 1,88 | 25,6 ms |
| com a correção | 33 a 84 | 1,31 | ~15 ms |

Teste de regressão real (dados e save do próprio produtor, só números):
`python3 -I tests/rainbow/nevoa_custo_largura_prova.py --motor BIN --dados DADOS --sram SAVE --slot 3 --saida PASTA_VAZIA`
(controle negativo: o motor 1.1.0 falha com 1,88 > 1,50). Classificação: **Testado automaticamente**; aguardando
homologação do produtor no PC dele. O que sobra de diferença para o 4:3 (1,31) é a imagem maior; cada refeitura ainda custa
~15 ms, quase o quadro inteiro de 60 Hz, em qualquer largura: uma máquina mais fraca que a de nuvem ainda perde quadros nas
partes com névoa (a imagem fica a 30/s, sem congelar, pelo PR 31). Refazer só a janela visível do mapa seria o próximo passo.
