# Salas 3D transformadas em imagem (01/01/2027)

Versão separada, pedida pelo produtor a partir de `SALAS_EM_IMAGEM_ANALISE.md`. Ramo próprio; a versão 3D não mudou.

- **Salas:** `mercado` (cena 17) e `pousada2` (quarto de cima da pousada, cena 12). O quarto entrou porque a câmera do
  mercado nunca anda (a sala cabe na tela): sozinho ele não mostraria o efeito na câmera em movimento.
- **Como:** `motor/tools/sala_imagem.c` desenha a sala com o próprio código do motor, de uma câmera parada, e
  `tools/sala_em_imagem.py` grava a cor (WebP 95, bordas suavizadas) e a distância de cada ponto (sem perdas). No motor, a
  linha `imagem` (`cenario_25d.h`) troca as peças: a sala é copiada para a tela e desliza inteira; personagens, sombras,
  luz, setas e `apoio` seguem as mesmas contas, com a câmera da gravação. Essas salas não passam pela placa de vídeo.
- **Limites:** só salas `semluz` e sem `quando` (partes que mudam); escala 4, a única que o jogo usa.

## Medido (4 núcleos, sem placa de vídeo, 1592 x 896, 3 repetições)

| | mercado 3D | mercado imagem | quarto 3D | quarto imagem |
|---|---|---|---|---|
| ler a sala | 123–198 ms | 14 ms | 171–182 ms | 38–39 ms |
| quadro, câmera parada | 1,1–1,2 ms | 1,1–1,2 ms | 1,0–1,2 ms | 1,0–1,2 ms |
| quadro, câmera andando | 12 ms (só no teste) | 1,4–1,7 ms | 23 ms | 1,6–2,0 ms |
| memória | 23 MB | 4 MB | 25 MB | 18 MB |
| arquivos, comprimidos | 1,42 MB | 0,14 MB | 1,90 MB | 0,20 MB |

Com a placa de vídeo o 3D em movimento custa menos que isso; não foi medido numa placa real.

## Comparado

- Imagem: 41 a 42 dB com a câmera no ponto da gravação; 0,2 a 0,3% dos pontos mudam de modo visível (bordas).
- Quem fica à frente de quem: figura de teste em 736 posições, com a câmera do jogo: diferença de no máximo 1 ponto
  percentual; com a câmera do quarto nos extremos (97 e 119), no máximo 4.
- Jogado nas duas versões com os mesmos comandos: andar, falar com o bicho do balcão, sair para o mapa; no quarto, andar em
  volta das camas, entrar e sair pela escada. Mesmos quadros, fora o ângulo: com a câmera longe do ponto da gravação o
  quarto fica um pouco menor e mais baixo ou mais alto que no 3D (perda de paralaxe).

## Segunda leva: mais 13 salas (15 das 26)

Bilheteria, cafe53, casa15, casa56, casa61, feira7, feira8, loja39, cozinha, quarto e quarto dos pais da Lucca, sala do
Crono e vizinho: todas as que não têm `quando`. Aplicar com `tools/sala_em_imagem.py`, na cópia do pacote.

- **Câmera:** medida no jogo em 3 pontos de cada sala. Só anda em `pousada2`, `lucca_cozinha` e `feira7`; nas outras 12
  fica parada, e a gravação é feita exatamente daí. Nessas 12 o ganho é na carga e na memória, não no quadro.
- **Medido nas 15 (média, sem placa de vídeo):** ler a sala 193 -> 31 ms; memória por sala 28 -> 8 MB; quadro com a câmera
  andando 20,5 -> 1,5 ms. Nas tendas da feira a carga quase não muda (cerca de 125 -> 105 ms). Pasta das salas: 261 -> cerca de 142 MB.
- **Comparado:** figura de teste a cada 10 pixels. Nas 12 salas de câmera parada, nenhuma diferença em quem cobre quem;
  imagem de 37 a 42 dB. Nas 3 de câmera que anda muda o ângulo e, longe do ponto da gravação, o tamanho da sala na tela
  (na cozinha, até uns 10%); na `feira7`, figuras no meio das árvores da borda podem aparecer mais ou menos.
- **Jogado:** cada uma das 13 com os mesmos comandos nas duas versões: mesmos personagens, falas e setas.

## Falta

As outras 11 salas têm partes que mudam (porta, baú, cama, bandeiras) e pedem um recorte por estado. Nenhum teste em placa de
vídeo real.
