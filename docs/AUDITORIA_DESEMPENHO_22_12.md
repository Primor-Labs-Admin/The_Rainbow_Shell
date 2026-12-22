# Auditoria de desempenho dos mods e do código (22/12/2026)

Pedido do produtor: análise profunda dos mods e do código, achar falhas que reduzam desempenho, melhorar, sugerir
melhorias ou substituições. Base: `main` em `e5ccf2b` (depois dos PRs 53 e 55 de desempenho da janela do mapa).

## Como foi medido

- Máquina: nuvem de desenvolvimento, 4 núcleos reais (conferido: 4 fios somam o mesmo tempo de 1), motor Release
  (`-O3`) sem a ROM no pacote, dados extraídos da ROM do próprio produtor (nunca no Git).
- Cenas: os 18 arquivos de save × 3 espaços do repositório privado, 17 cenas com o voxel desenhando, tela 16:9
  (398 px), escala 2.
- Ferramentas já existentes: `CT_TE_VOXEL_PROFILE=1` (preparo / desenho / acabamento por 120 quadros),
  `tools/te_quadros_prova.py` (hash de cada quadro apresentado, sem ritmo), `tests/rainbow/voxel_raster_controls.sh`.
  Medidas extras (contadores, relógios, amostragem com gdb, getenv) foram feitas em cópias descartáveis do código.

## O que foi achado (medido)

| Área | Achado | Custo medido | Ação |
|---|---|---|---|
| `scene.c` `draw_layer` (todo o desenho do mapa, 2D, 2.5D e voxel) | o laço por pixel relia os ponteiros de recorte, de pulo, de nível e de máscara a cada pixel (o compilador não os guarda: o quadro é `uint8_t`) | refeitura da janela do mapa 4,6–4,9 ms | **corrigido**: caminho rápido por canto de 8x8; 3,8–3,9 ms (−20%) |
| Voxel, rasterizador (`CtDioTri`) | domina o desenho (34 de 56 amostras ocupadas no Monte Woe); sobreposição de pixels quase nula (escreve 1,02× o quadro final) | 4–6 ms por quadro, 4 fios, escala 2 | **nada a ganhar sem mudar a imagem** (ver "Tentado e descartado") |
| Voxel, fios | 8 faixas em 4 fios dão 2,3× (faixa de 448 linhas, 10,3 ms em 1 fio; 4,4 ms em 4); cada faixa repete ~17% do trabalho de geometria | já bom | sugestão abaixo |
| Voxel, cache da cena | os erros do cache são só de cor (a névoa que rola muda 1360 de 2048 células); cada um custa ~1,3 ms (cópia do anel) e acontece em ~1 de cada 4 quadros no Monte Woe | ~0,3 ms por quadro em média | sugestão abaixo |
| Voxel, preparo | 0,8 ms (cena 0,4 + sol 0,3), sem pico | ok | nenhuma |
| `getenv` por quadro | ~80 chamadas por quadro (as quentes: `TRS_SESSION_DIR`, `TRS_EMBEDDED`, `CT_TE_VOXEL_*`) | ~0,01 ms | nenhuma, só ruído |
| 2.5D (`vis25d.c`, mod modo_25d) | já em fios e afinado nos R04 a R06 | +3 a 5 ms por quadro sobre o 2D | nenhuma |

Tempo para rodar 2.460 quadros sem ritmo (1.500 parados + 960 andando), 16:9, 4 núcleos; em tempo real seriam 41 s:

| modo | save Epoch espaço 2 (sala 380) | save Futuro espaço 3 (sala 214) | save Epoch espaço 3 (Monte Woe, 393) |
|---|---:|---:|---:|
| 2D | 9,2 s | 14,3 s | 15,4 s |
| 2.5D leve | 16,0 s | 21,2 s | 27,1 s |
| 2.5D luz | 15,6 s | 22,6 s | 27,8 s |
| voxel | 28,3 s | 30,9 s | 38,5 s |
| voxel + 2.5D leve | 20,7 s | 24,9 s | 34,2 s |

Leitura: o voxel no Monte Woe gasta 94% do tempo de um quadro de 60 Hz num PC de 4 núcleos, sem folga para
Godot e som. Com 1 ou 2 núcleos o voxel em escala 2 (10 a 13 ms só de desenho em 1 fio) não segura 60 quadros: a
escala adaptativa (`CT_TE_ADAPTIVE`) é o que protege, e deve ficar ligada.

## O que foi mudado

`motor/src/scene.c`: caminho rápido em `draw_layer` para o canto de 8x8 inteiro dentro da tela, em camada sem
deslocamento por linha. Mesmos testes, na mesma ordem, sobre os mesmos valores; só deixam de ser relidos por pixel
os ponteiros que não mudam. Camadas com deslocamento por linha e cantos na borda seguem o caminho de antes.

Prova de imagem idêntica (`tools/te_quadros_prova.py`, sem ritmo, escala adaptativa desligada, hash de cada quadro):
motor de `main` contra o motor novo, 2D, 2.5D leve e voxel, 23 pares sala × modo (2.300 a 2.930 quadros cada, de
470 a 2.650 imagens diferentes por par, incluindo a luta contra Lavos e o Black Omen): **23 de 23 iguais**.
Não há controle negativo próprio para esta mudança (só o fato de cada par ter centenas de imagens diferentes entre
si); um teste de unidade de `draw_layer` isolado não existe no repositório.

## Tentado e descartado (não está no PR)

- **Corte da faixa de pixels por linha em `CtDioTri`** (só testar de onde o triângulo pode cobrir; o laço usa
  3 de cada 1 pixel do retângulo). Exato (600 mil triângulos aleatórios e extremos iguais ao R04, controle negativo
  detectado, `voxel_raster_controls.sh` com sanitizadores passou) e −31% no micro teste sintético, mas no motor com
  salas reais ficou entre −4% e +4%: o custo está no sombreamento por pixel, não no teste de cobertura. Descartado.

## Sugestões (não feitas; nenhuma muda o visual)

1. **Mais fios no voxel em PCs grandes.** `fieldVoxelThreads()` limita a 4 fios (3 num PC de 4 núcleos). Medido
   aqui, 4 fios em vez de 3: desenho 4,1 ms em vez de 5,4 ms (−23%) na sala 380. Em máquinas de 8 núcleos ou mais
   subir o limite para 6 deve render mais; **não foi medido** (esta nuvem só tem 4 núcleos), por isso não foi feito.
2. **Cache de cena por célula.** Quando só a cor muda (névoa, água, lanterna), refazer só as células que mudaram
   em vez de copiar o anel inteiro: tira ~1,3 ms dos quadros que erram o cache (~25% dos quadros no Monte Woe).
3. **Investigar voxel + 2.5D**: ligados juntos saíram mais baratos que o voxel sozinho (20,7 contra 28,3 s). Pode
   ser que um dos dois não desenhe quando os dois são pedidos; o log `[visual-resumo]` diz. Se for, o PC do produtor
   não está vendo as duas coisas juntas quando acha que está.
4. **Substituição possível, só depois de decidir o visual**: o voxel é caro porque desenha cada célula do mapa em
   3D. Uma versão que agrupe células iguais (chão liso, parede reta) em um polígono só reduziria a geometria, mas
   muda quase nada de imagem e o custo está no pixel, não no polígono (achado acima): ganho esperado pequeno.
5. **Medir no PC do produtor**: `CT_TE_VOXEL_PROFILE=1` e `grep voxel-profile` no `motor.log`, e os `[ritmo-motor]`
   que o PR 55 já grava. Sem esse número, qualquer ganho acima é de uma máquina de nuvem.

## Mais núcleos no voxel (22/12)

O limite fixo de 4 fios do voxel agora depende da máquina: até 7 núcleos lógicos, 4 (como antes, medido);
8 a 15, até 6; 16 ou mais, até 8. Sempre sobra um núcleo para o jogo e o som (fios = núcleos − 1, limitado ao teto).
A imagem não muda: os fios só dividem as linhas do mesmo quadro, e `test_voxel_diorama_v5` e `_v6` já provam que
qualquer divisão em faixas (qualquer número, qualquer ordem) dá os mesmos bytes.
Ajuste/medição: `CT_TE_VOXEL_THREADS=N` (1 a 8) força o número; `CT_TE_VOXEL_PROFILE=1` imprime `threads=` e o
tempo de desenho por 120 quadros em `motor.log`. Para conferir no PC do produtor, comparar `draw_ms` com
`CT_TE_VOXEL_THREADS=4` e `=6`/`=8` na mesma sala (o SDL conta núcleos lógicos: 8 lógicos podem ser 4 físicos, então o ganho pode ser pequeno).
Nesta nuvem (4 núcleos) o novo teto não é exercido, por isso não há medida de ganho aqui.
