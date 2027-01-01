# Som sem engasgo na casa do Crono e no mapa (01/01/2027)

Relato do produtor: o som engasga muito, sobretudo nas primeiras cenas (casa do Crono) e no mapa-múndi.

## Causa

O som sai do mesmo laço que desenha a imagem, um bloco por quadro. Essas são as cenas que a Dobra Viva (1.1.9) desenha em 3D.
Medido com a arte do pacote 1.1.9, fora do jogo (só as rotinas de desenho), 16:9, nuvem de 4 núcleos, **sem placa de vídeo**:

| O quê | Medida |
|---|---|
| Sala 3D ainda não lida quando a tela clareia: o jogo e o som paravam à espera (`CtCen25Draw`) | 0,93 a 1,15 s |
| Andar no quarto do Crono, só o desenho da sala | média 14 ms, pior 19 ms |
| Andar no térreo da casa do Crono, só o desenho da sala | média 22 ms, pior 31 ms |
| Mapa-múndi em 3D, só o desenho | média 16,7 ms, pior 22,7 ms |

O quadro inteiro tem 16,7 ms. Com placa de vídeo os números são outros (não medidos aqui).

## Correção

- **Salas:** lidas em fila por um leitor de prioridade baixa (antes, até três ao mesmo tempo, disputando os núcleos). Enquanto a
  sala não chega, ela aparece na versão plana; o jogo não espera. Os dois andares da casa do Crono são pedidos ao abrir o motor.
- **Antes do som:** arte dos personagens, cenários e a placa de vídeo são abertos antes de a música começar, não no primeiro uso.
- **O som antes da imagem** (`motor/src/ct_som_ritmo.h`): com a fila de som mais curta do que um desenho leva, até 5 imagens
  seguidas são puladas (antes, no máximo 1). O tempo do jogo não muda; a imagem fica menos fluida em PC que não dá conta.
- **Folga:** começa em 4 quadros (67 ms; eram 3) e cresce um a cada vez que a fila seca por atraso do desenho, até 8 (133 ms).
  `CT_SOM_FOLGA=N` fixa o valor; 0 volta ao comportamento antigo.

## Prova

- `motor/tests/ct_som_ritmo_test.c` (relógio simulado, 1 minuto por caso): buracos no som por minuto, antes e agora: desenho de
  35 a 45 ms, 387 e 0; de 55 a 65 ms, 973 e 0; mapa com picos de 60 ms, 1 e 0. Em PC folgado nada muda.
- Primeiro quadro claro de uma sala ainda não lida: de cerca de 1 s para 0 ms (a sala chega cerca de 1 s depois).
- **Não provado em jogo:** sem ROM nesta sessão. Falta ouvir a casa do Crono e o mapa no PC do produtor. Se ainda engasgar,
  a linha `[ritmo-motor]` de `inicializacao.log` diz quanto cada quadro levou.
- Launcher (Godot 4.4.1, sem tela): `test_ui_abalone.gd` 222 conferências, 3 falhas; `test_menu_organizado.gd` 89, 3 falhas. Todas já
  existem na `main` (053c9f8). O pacote de Windows não foi compilado aqui.
