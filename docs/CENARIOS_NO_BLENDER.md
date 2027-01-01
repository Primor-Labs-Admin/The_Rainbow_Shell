# Cenários feitos no Blender e entregues como imagem

O caminho para cenários novos desde 01/01/2027 (floresta de Guardia, cenas 19, 20 e 119). O Blender desenha direto a cor e a distância
que o motor lê (`imagem`, em `cenario_25d.h`). Não há peças 3D para converter nem para carregar no jogo.

## Passo a passo

1. **Foto do mapa, só na máquina de quem faz.** Compile o motor com `-DCEN_FOTO` e rode a cena com `CT_CEN_FOTO=NOME`: saem
   `NOME_0.ppm` (o mapa plano) e `NOME_1` a `NOME_4` (as camadas; magenta = vazio). São imagens do jogo: **não vão para o Git
   nem para o pacote**.
2. **O roteiro do cenário** (`tools/cenarios/floresta.py`) lê nas camadas ONDE fica cada coisa e monta tudo com arte
   própria: troncos, copas, arbustos, pedras, trilhas, flores. As peças comuns (câmera, luz, materiais, plantas) estão em
   `tools/cenarios/comum.py`.
3. **Desenhar:** `python tools/cenarios/floresta.py 19 FOTO SAIDA.exr 24` (Python com `bpy` 5.3, numpy, scipy, Pillow e OpenEXR).
   Para testar um pedaço, some quatro números de 0 a 1 (esquerda, alto, direita, baixo).
4. **Instalar** (a mesma mata no ano 600 usa o mesmo desenho, com outro tom, e a mesma distância):

   ```
   python tools/cenarios/instala.py F19.exr FOTO19 SALAS 19 floresta 384 385 5000 4 -470 -430 1.12,1.04,0.80,1.15,1.12
   python tools/cenarios/instala.py F19.exr FOTO119 SALAS 119 floresta_600 384 385 5000 4 -470 -430 0.66,0.90,1.18,0.98,1.0 floresta
   python tools/cenarios/instala.py F20.exr FOTO20 SALAS 20 clareira 128 129 1600 4 -280 -175 1.12,1.04,0.80,1.15,1.12
   ```

   Do mapa do jogo só ficam os códigos de conferência de cada bloco. `F20.exr` sai de `floresta.py 20 FOTO20 F20.exr 40`.
5. **Jogar e comparar** com o original nos mesmos pontos: quem passa atrás e na frente de quê.

## Medidas que têm de bater

- Um ponto do jogo (X, D, H), que o mapa plano mostra em (X, D - H), fica no Blender em (X, -D·√2, H·√2).
- Câmera a 45 graus, 4 pontos por pixel do mapa. Em mapa grande, de longe (5000): a câmera anda muito e de perto o desenho
  descolaria do mapa.
- A copa é desenhada onde o jogo a mostra, mas fica no alto, por cima do pé do tronco: é isso que põe o personagem atrás da
  copa e na frente do tronco.
- Só cobre o personagem o que também cobre no jogo: `instala.py` lê isso nas camadas 3 e 4 da foto e trata o resto como chão.
  Assim ninguém some atrás de um tronco ou de uma folha que, no original, fica atrás dele.
- Nas fotos de teste, espere o quadro 300: antes de a sala carregar, o motor mostra o mapa simples, sem profundidade.

## Medido em 01/01/2027 (processador, sem placa de vídeo, com a máquina ocupada)

| | Arquivos | Grama e trilha em que o Crono aparece como no original (até 15% de diferença) |
|---|---|---|
| Floresta, ano 1000 (cena 19) | ~8,1 MB | 90% de 1219 lugares |
| Floresta, ano 600 (cena 119) | ~5,6 MB (usa a distância da cena 19) | mesma distância da cena 19 |
| Clareira do portal (cena 20) | ~2,2 MB | 87% de 86 lugares |

Nos lugares que sobram ele quase sempre aparece MAIS do que no original (o contorno da copa é outro). Nenhum lugar dentro da área
visível em que ele aparecia passou a escondê-lo (contado; cenas 19 e 20). Falta: flores e arbustos com a cor própria do ano 600.
