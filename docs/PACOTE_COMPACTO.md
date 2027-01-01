# Pacote menor (01/01/2027)

Pedido do produtor: o pacote da 1.1.9 (Linux, 831 MB) está grande demais. Medido nele: 623 MB eram imagens PNG, 53 MB sons de
golpes em WAV e 30 MB vídeos hoje desligados. Não havia ROM, save nem arquivo repetido de peso.

## O que mudou

| Parte | Antes | Depois | Como |
|---|---|---|---|
| Imagens (198) | 622,7 MB | 86,3 MB | WebP no lugar do PNG |
| Sons de golpes (317 de 379) | 53,2 MB | 10,6 MB | MP3 de 192 kbps |
| Vídeos | 30 MB | 27 MB | só a abertura do jogo novo (`introducao.ogv`); os outros ficam fora do pacote enquanto `cinematicas := false` |

- **Salas 3D, portal e viagem:** WebP qualidade 95. Nos 20 atlas das casas, também metade da largura e da altura: eles tinham de
  9,6 a 17 pontos por pixel do jogo, e uma tela 1080p mostra 4,8. Em 4K a madeira e o tapete perdem um pouco do grão.
  Os atlas da feira, da oficina da Lucca e do quarto 1 da pousada já eram menos densos e ficam no tamanho original.
- **Todas as outras imagens:** sem perdas, ponto por ponto (a ferramenta confere). Na arte plana das salas só não se guardam as
  cores dos pontos totalmente transparentes, que o motor não olha. No mapa-múndi o alfa é a altura: lá tudo fica igual.
- **Sons que repetem (62):** seguem em WAV, para a emenda do laço não mudar.
- **Textos dos módulos:** continuam citando `X.png` e `X.wav`. Sem esse arquivo, motor e launcher leem `X.webp` e `X.mp3`; havendo os
  dois, vale o antigo. Mods já feitos em PNG e WAV funcionam como antes.

Pacotes montados em 01/01/2027, sem publicar: Linux 233 MB (.tar.gz, antes 831), Windows 251 MB (.zip). No disco, no Linux,
462 MB ao extrair e 505 MB depois da primeira abertura: o que mais pesa agora são as peças das salas 3D em texto.

## Onde

- Motor: `CtPngReadRgba` e `CtArteTem` (`motor/src/sprite_png.c`), `loadTrack` (`motor/src/sound/external_playback.c`), libwebp só
  decodificador em `motor/webp/`. Ligado por `CT_ARTE_COMPACTA`, só no alvo `TheRainbowShell`.
- Launcher: `arquivo_irmao` em `abalone/project/mods.gd`.
- Ferramenta: `tools/compacta_pacote.py`. A arte original não é alterada; guarde-a, pois o pacote não serve de fonte.

## Gerar o pacote

```bash
python3 tools/compacta_pacote.py arte ARTE_ORIGINAL prontos
python3 tools/compacta_pacote.py sons Vozes_original.trsmod vozes
(cd vozes && python3 -I ../tools/trsmod.py empacotar voz_crono voz_marle voz_lucca voz_robo voz_frog voz_ayla voz_magus voz_duplas golpes_novos -o ../mods/Vozes.trsmod --nome Vozes --versao R14.25)
python3 tools/corrige_salas.py prontos/dobra_viva/mundo_25d/salas   # docs/SALAS_SUMICOS_E_SAIDAS.md
python3 -I tools/sala_em_imagem.py GRAVADOR prontos/dobra_viva/mundo_25d/salas   # obrigatório: docs/ECONOMIA_DE_RECURSOS.md
TRS_PRONTOS=prontos bash scripts/te_pacote_final.sh SAIDA MOTOR SDL GODOT mods
```

O hash do `Vozes.trsmod` novo vai em `PLAY_BUNDLED` (`launcher_nativo.gd`) e o anterior em `VOZES_ANTERIORES`.

## Prova

- As 26 salas desenhadas pelo motor (CPU, 1120 linhas, duas posições de câmera), antigas contra novas: de 38,8 a 57,5 dB; diferença
  média de até 1,5 em 255. Leitura de uma sala: de 724 para 212 ms em média.
- As outras 172 imagens lidas pelo motor: 167 iguais; portal 36,5 dB, viagem 40,4 a 40,6 dB.
- Os 379 sons lidos pelo motor: 366 com o tamanho exato; em 13 o MP3 passa do fim original por menos de 1 ms. Sinal sobre erro: média
  de 38,1 dB, pior 17,5 dB (golpe `9C`, para ouvir no jogo).
- `motor/tests/ct_arte_compacta_test.c` e `abalone/project/test_arte_compacta.gd` (aceita o formato novo e recusa arquivo que falta).
- Pacote do Linux extraído e aberto numa tela virtual: o launcher instala os recursos e chega à tela inicial. Provas do launcher:
  `test_ui_abalone.gd` 222 conferências, 3 falhas; `test_menu_organizado.gd` 89, 3 falhas: as mesmas de antes desta mudança.
- **Não provado:** pacote do Windows aberto no Windows; jogo com ROM, placa de vídeo de verdade e som de verdade.
