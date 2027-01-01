# Cenários feitos no Blender e entregues como imagem

O caminho para cenários novos desde 01/01/2027 (floresta de Guardia, cena 19). O Blender desenha direto a cor e a distância
que o motor lê (`imagem`, em `cenario_25d.h`). Não há peças 3D para converter nem para carregar no jogo.

## Passo a passo

1. **Foto do mapa, só na máquina de quem faz.** Compile o motor com `-DCEN_FOTO` e rode a cena com `CT_CEN_FOTO=NOME`: saem
   `NOME_0.ppm` (o mapa plano) e `NOME_1` a `NOME_4` (as camadas; magenta = vazio). São imagens do jogo: **não vão para o Git
   nem para o pacote**.
2. **O roteiro do cenário** (`tools/cenarios/floresta.py`) lê nas camadas ONDE fica cada coisa e monta tudo com arte
   própria: troncos, copas, arbustos, pedras, trilhas, flores. As peças comuns (câmera, luz, materiais, plantas) estão em
   `tools/cenarios/comum.py`.
3. **Desenhar:** `python tools/cenarios/floresta.py FOTO SAIDA.exr 24` (Python com `bpy` 5.3, numpy, scipy, Pillow e OpenEXR).
   Para testar um pedaço, some quatro números de 0 a 1 (esquerda, alto, direita, baixo).
4. **Instalar:** `python tools/cenarios/instala.py SAIDA.exr FOTO PASTA_DAS_SALAS 19 floresta 384 385 5000 4 -470 -430`.
   Do mapa do jogo só ficam os códigos de conferência de cada bloco. Outra época com o mesmo mapa usa o mesmo desenho com
   outro tom e a mesma distância.
5. **Jogar e comparar** com o original nos mesmos pontos: quem passa atrás e na frente de quê.

## Medidas que têm de bater

- Um ponto do jogo (X, D, H), que o mapa plano mostra em (X, D - H), fica no Blender em (X, -D·√2, H·√2).
- Câmera a 45 graus, 4 pontos por pixel do mapa. Em mapa grande, de longe (5000): a câmera anda muito e de perto o desenho
  descolaria do mapa.
- A copa é desenhada onde o jogo a mostra, mas fica no alto, por cima do pé do tronco: é isso que põe o personagem atrás da
  copa e na frente do tronco.
