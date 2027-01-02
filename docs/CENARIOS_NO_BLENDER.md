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

# O castelo de Guardia (`tools/cenarios/castelo.py`)

Interiores são outra coisa: o mapa é montado em quadros de 16 pixels com poucas peças. Aqui a sala é uma **planta escrita à mão**
com uma caixa de peças em tamanho de mapa (painel em arco, pilastra com tocha, portal, escada, grade, tapete, brasão, armadura,
mesa, cama, caixotes...). Um corredor novo cabe em umas dez linhas:

```python
frente(64, 144, 96, "T", ("A", {"porta": "corredor", "corta": 16}), "T", ("P", {"brasao": 52}))   # tocha, portal, tocha, painel com brasão
lado(32, 172, 64, 140, 92, 2)                                                                     # parede em diagonal, dois painéis
tapete(96, 160, 352, 207)
```

- **Uma planta serve a muitas cenas.** Compare antes os mapas: 38 e 79 são o mapa da 21; 23 e 25, o da 22; 440 e 486 a 489, o da 26.
  A linha `igual 22 23 25` do `cenario.txt` diz isso ao motor: as outras cenas usam as mesmas salas, sem guardar nada de novo.
- **O castelo do ano 600** (120 e 206; 121 a 124; 468 e 480) é a mesma planta com outras cores: o `instala.py` muda o tom da
  pedra e do pano e usa a distância do ano 1000. Só o salão tem distância própria, porque em 600 há dois tronos
  (`castelo.py salao S.exr 16 600` desenha o pedaço, `troca=` põe no lugar). Antes de dizer que dois mapas são iguais, olhe-os inteiros.
- **Cada sala é uma imagem** (`area=X,Y,L,A`), para carregar só o que se vê. A cena 21 é uma só, porque trono e entrada se avistam.
- **O vazio em volta** sai do contorno do mapa, ponto a ponto pela distância, na cor com que o motor cobre o resto da tela.
- **Porta de madeira:** a sala é gravada com ela aberta (`castelo.py SALA SAIDA_ab.exr 16 porta` desenha só o vão) e a fechada é um
  recorte que aparece enquanto o jogo mostra a porta fechada.
- **Setas de saída** (`SAIDAS`): no mapa do jogo, a beira do chão avança 8 pontos onde se sai por baixo. É ali que vai a seta.
- **Conferido em 01/01/2027** (máquina sem placa de vídeo): onde o personagem some, 81 a 96% dos lugares iguais ao original (corredor: 74%,
  diferenças pequenas); porta do corredor abrindo e sendo atravessada; 13 salas antigas idênticas ponto a ponto com o motor novo.
  **Não conferido:** lutas dentro do castelo, as outras portas abrindo, todas as saídas andando, e o Windows com estas salas.
- **A cela** (30) usa o recorte da porta para o baú: `porta` é onde ele fica, `ver` é o ponto do mapa que diz se está fechado.
  **Não conferido:** o baú abrindo em jogo, e a guilhotina que o mapa guarda no canto (ladrilhos copiados por um evento): enquanto ela não
  tiver desenho próprio, não entregue a cela num pacote.
- **Só a sala em que se está é desenhada.** Quem está parado na sala vizinha também não aparece (`CtCenHdElsewhere`); o grupo, a luta e quem
  anda fora de qualquer sala continuam aparecendo.
- **Gravar tudo:** `castelo_grava.py` passa ao `instala.py` os números de cada planta.
- **Ficaram como no original:** 24 (salão de madeira), 27 (tribunal), 28 (ponte) e o castelo do Magus (65 a 73, 343), que usam
  outras peças.
- Limites do motor subiram para isto: 192 áreas e 128 salas (o lançador confere o mesmo limite).

```
python tools/cenarios/castelo.py galeria G.exr 16
python tools/cenarios/castelo.py galeria G_ab.exr 16 porta
python tools/cenarios/instala.py G.exr FOTO441 SALAS 441 castelo_galeria 224 112 5000 4 -208 -104 1,1,1,1,1.05 \
       porta=G_ab.exr,PX,PY,264,96 area=24,8,400,208                    # PX,PY: castelo.vao("galeria")
```

## Mapa-múndi (ano 1000)
O mundo inteiro é renderizado uma vez e guardado como imagens 2D com altura: 25 regiões, 12 MB. O jogo não carrega modelos 3D no mapa.

- `mapa.txt`: `regiao LOC X Y TERRENO.png OBJETOS.png MARCAS.txt [AGUA.png]`, `cor`, `mini X.png` (antes das regiões a que pertence) e `nuvens X.png HASH`. No máximo 32 linhas
  com imagem; o lançador recusa o que fugir disso (`mods.gd`).
- Região por cima de outra: se TODAS as marcas dela batem com o mapa do momento, ela vale inteira (é assim que a floresta da Fiona muda sem emenda). Renderize a variante com
  32 px de folga em volta.
- Passos: `tools/cenarios/mapa_tudo.sh` e `mapa_instala.py` (preenche o chão que ficou no escuro debaixo dos objetos).
- Prova: sempre em jogo, com os sprites HD ligados.

### Minimapa
Fica no canto superior esquerdo, sempre visível no mapa. `CT_MINIMAPA=1` liga no início; com a partida aberta, o lançador manda `mini-on` / `mini-off`. Opção na caixa do Start e em
Configurações (`.minimapa`, ligado de fábrica). No modo Original e na recuperação ele não aparece.

# O ano 600, na ordem da história

**O cânion de Truce** (`tools/cenarios/canion.py`): a clareira do portal (cena 113) e a descida (cena 112). O terreno não é desenhado à mão:

1. `relevo_le.py FOTO LEITURA.npz CONF.png [512 512]` separa chão, paredão e água e acha a altura de cada ponto (no paredão ela cai 1 por pixel;
   no chão não muda; na beira de trás há um degrau que a figura não mostra). Onde a folhagem esconde a beira, risque-a em `CORTES`.
   O mapa 112 tem 512 x 1024, mas só a metade de cima é mapa: a de baixo guarda peças das camadas.
2. `blender -b --factory-startup -P RODA.py -- canion.py 113 LEITURA.npz SAIDA.exr 32` (`NUCLEOS=8` usa mais processador).
3. `instala.py C113.exr FOTO113 SALAS 113 clareira_600 128 129 1600 4 -280 -175 1,1,1,1.08,1 chao=LEITURA113.npz`.
   `chao=` tira de cima do personagem a grama das beiradas: no jogo ela só cobre quem está no andar de baixo.

O 112 leva também `troca=` e `porta=` (separadas por +) para os dois baús: `BAUS=abertos` desenha as tampas viradas, só nos pedaços 440,280 a 980,780 e
1380,1060 a 1560,1240 da imagem; os pontos do mapa que dizem se estão fechados são 104,88 e 280,248, cada um com `,tampa` no fim. Abertos em jogo e conferidos.
O 112 leva também `area=0,0,512,512 passa=300,40,96,50/448,125,16,95/128,285,16,95`: na ponte e nas escadas o personagem anda por cima de peças
que o jogo guarda nas camadas da frente. Os baús só existem fechados: abertos, o jogo volta ao desenho antigo naquele pedacinho.

O relevo da pedra anda na direção da câmera (`empurra`): muda a forma e a sombra, nunca o lugar do ponto na figura.

**A vila de Truce** (`tools/cenarios/vila.py`): as cenas 114 a 118 são o mesmo mapa, com 13 cômodos, e mais 12 cenas das outras vilas de 600 também: desenhado uma vez, vale para as 17.
`vila.py PLANTA exr/PLANTA.exr 32` dentro do Blender, e depois `vila.py grava FOTO114 SALAS` com o Python comum. Usa as peças de castelo.py.

**A catedral de Manoria** (`tools/cenarios/catedral.py`, em andamento): feitas a nave (cena 129), a sala do altar, as duas salinhas ao lado dela e o corredor de cima (cena 131); os comandos estão no começo do arquivo.
Usa as peças de castelo.py e três objetos do Hi3D que ficam fora do Git. Na nave a foto chapada sai preta: instala.py tira a forma da sala das camadas.
- O pacote antigo de teste (1.1.8) não lê o formato `imagem` e, com uma sala assim no `cenario.txt`, recusa o cenário inteiro. Teste com o motor atual.

**O mapa do mundo**: as fotos saem de `mapa_estado.py ROM PASTA - 1 0` (o mundo de 600 com as cores do ano 1000, que é como `mapa_le.py` sabe ler);
depois `mapa_le.py FOTO600 ONDE600.npz CONF.png FOTO1000`, `mapa.py` com `ANO=600` e `mapa_instala.py ... --epoca 600 PARTES ONDE600.npz --epoca-depois 600 PARTES2 ESTADO`.
- As cores da ROM parada enganam: no jogo os telhados de 600 são de barro e vinho, os de Dorino, cinza-arroxeados, e os do castelo, vermelhos.
- PARTES2 guarda o que a história muda: a ponte Zenan consertada (`PONTE=1`, pedaço 224 432 48 96) e o deserto em volta da casa da Fiona (pedaço 352 608 112 96, com o
  ONDE lido de `mapa_estado.py ROM PASTA ESTADO 1 0`) e a gruta do sul ainda tapada, que é o começo da história (`GRUTA=0`, pedaço 512 640 48 48).
  Como cada pedaço só olha as marcas do seu lugar, um ESTADO só pode juntar momentos diferentes da história. ESTADO é o mapa na memória do jogo (`CT_MAPA_ESTADO`, regravado de tempos em tempos: a história o muda depois do primeiro quadro).
- O motor aceita 64 regiões: 24 do ano 1000, 24 do ano 600 e as que a história muda. O lançador confere o mesmo limite (`mods.gd`, 80 linhas com as dos
  minimapas e nuvens) e recusa a pasta inteira se um arquivo não passar: antes de entregar, valide com `mundo_25d_problema`, não só no motor.
- **Quem cobre quem no mapa-múndi**: o motor esconde o personagem atrás do que, no lugar dele, é alto o bastante. Onde o jogo deixa andar "por trás" de casas (a camada de cima do original cobre o personagem, como na vila baixa do porto de Truce), suba as casas e leve-as para o sul na mesma medida (`sul` em `porto()`): o desenho não sai do lugar na tela e a casa passa a ficar na frente. Confira em jogo, original contra redesenho, no mesmo ponto.
