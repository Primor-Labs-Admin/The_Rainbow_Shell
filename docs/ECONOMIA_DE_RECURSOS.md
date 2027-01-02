# Economia de recursos: processo obrigatório daqui em diante

**Decisão do produtor em 01/01/2027.** Vale para todo chat ou agente que crie ou mude arte, salas 3D, sons ou pacote.

## A regra

1. **Sala 3D é fonte, não é o que se entrega.** Modela-se em 3D, confere-se, e a sala vai para o pacote como **imagem pronta**:
   uma com a cor e outra com a distância de cada ponto. O jogo não carrega as peças 3D dela.
2. **Toda arte nova entra compactada** (WebP; sons em MP3, menos os que repetem). Nada de PNG ou WAV grande no pacote.
3. **Guarde sempre a fonte** (3D, PNG, WAV): a conversão não tem volta e o pacote não serve de fonte. A arte não vai para o Git público; pode ser guardada no `ctport` privado (`CONTINUIDADE_OFICIAL.md`).
4. **Meça antes e depois** (carga, quadro, memória, tamanho) e **compare com o 3D** antes de entregar. Diga o que não foi testado.
5. **Economia não muda o jogo:** regras, colisão, saves e modo Original iguais. Se o visual piorar de modo visível, a sala volta
   ao 3D e o produtor decide.

O único vídeo do projeto é a abertura do jogo novo (`introducao.ogv`).

## O que já foi feito

| Etapa | Resultado | Registro |
|---|---|---|
| Som sem engasgo | o produtor confirmou no Linux | `AUDIO_SEM_ENGASGO.md` |
| Arte e sons compactados | pacote Linux 831 -> 233 MB | `PACOTE_COMPACTO.md` |
| Personagens que sumiam e setas de saída | 18 salas acertadas | `SALAS_SUMICOS_E_SAIDAS.md` |
| 26 das 26 salas em imagem | nas 15 primeiras: carga 193 -> 31 ms, memória 28 -> 8 MB por sala (médias); pasta das salas 261 -> 60 MB | `SALAS_EM_IMAGEM_PROVA.md` |
| Floresta de Guardia (cenas 19, 20 e 119) no Blender, já como imagem | ~16 MB; memória de pico no nível de uma sala comum (1.053 contra 1.006 MB do processo todo) | `CENARIOS_NO_BLENDER.md` |
| Castelo de Guardia (20 salas, 22 cenas, dois anos) no Blender, já como imagem | ~12 MB; memória de pico 1.020 a 1.059 MB (processo todo), no nível da floresta | `CENARIOS_NO_BLENDER.md` |

Medidas feitas sem placa de vídeo. O produtor aprovou o processo; o teste dele com as 15 salas numa placa real ainda não foi relatado.

**Todas as 26 salas estão em imagem.** As que têm partes que mudam (porta, baú, cama, bandeiras, cortina) levam um recorte por
estado, feito sozinho pelo `tools/sala_em_imagem.py`.

## Passo a passo

Precisa de gcc, SDL2 e Python 3 com Pillow e numpy. `ARTE_ORIGINAL` = os módulos `dobra_viva` e `sprites_hd` com a arte inteira (os
do pacote 1.1.9 completo, em `mods/.installed`). Trabalhe sempre em cópia.

```bash
# 1. compactar a arte e acertar as salas (sons: ver PACOTE_COMPACTO.md)
python3 tools/compacta_pacote.py arte ARTE_ORIGINAL prontos
python3 tools/corrige_salas.py prontos/dobra_viva/mundo_25d/salas
# 2. guardar a cópia 3D para comparar
cp -r prontos prontos_3d
# 3. compilar o gravador e trocar as salas por imagens
gcc -O3 -DNDEBUG -DCT_ARTE_COMPACTA -I motor/src -I motor/webp $(sdl2-config --cflags) motor/tools/sala_imagem.c motor/src/{cenario_hd,cenario_gpu,mapa_25d,sprite_png,sprite_hd,viagem_3d,vis25d}.c motor/webp/src/*/*.c $(sdl2-config --libs) -lm -ldl -o sala_imagem
python3 -I tools/sala_em_imagem.py ./sala_imagem prontos/dobra_viva/mundo_25d/salas
# 4. montar o pacote
TRS_PRONTOS=prontos bash scripts/te_pacote_final.sh SAIDA MOTOR SDL GODOT mods
```

Motor e arte vão juntos: um motor sem a linha `imagem` recusa essas salas e mostra o desenho plano.

### Sala nova ou alterada

1. Faça a sala em 3D no formato de `motor/src/cenario_25d.h`, com `semluz`, ou desenhe direto no Blender
   (`CENARIOS_NO_BLENDER.md`). Ponha `apoio` nos objetos em cima de móveis e `saida` onde
   a saída não se vê (`tools/corrige_salas.py`).
2. Descubra a câmera: com a sala ainda em 3D, rode o jogo com `CT_CENARIO_HD_LOG=1` e o personagem em cima, no meio e embaixo; o log diz
   `camera em X, Y`. Se não muda, use esse ponto. Se muda, o meio do caminho.
3. Acrescente a sala em `CAMERA`, em `tools/sala_em_imagem.py`, e converta.
4. Compare com o 3D, com os mesmos comandos nas duas: quem passa na frente de quem, falas, setas, entrada e saída. Com a câmera parada a
   diferença de cobertura tem de ser zero; com ela andando muda só o ângulo.
5. Rode `motor/tests/ct_sala_saida_test.c`, atualize as listas e as medidas deste documento e registre o que não foi testado.

## Cuidados aprendidos

- Não converta o que já é imagem: parta sempre da cópia 3D.
- A imagem é gravada na escala 4, a que o jogo usa, e com a câmera a 520, sem giro. Se um dia isso mudar, grave de novo.
- Câmera que anda perde um pouco da profundidade. Mais visível na cozinha da Lucca (até uns 10% no tamanho).
- Sala com muita coisa fora da tela gera imagem grande: a ferramenta corta os lados que a câmera não alcança (`LADO`).
