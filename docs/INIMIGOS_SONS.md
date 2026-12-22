# Sons dos inimigos (Inimigos.trsmod, 22/12/2026)

Grunhidos, rugidos e vozes-efeito dos inimigos, **sintetizados em código** (`tools/inimigos_sintetiza.py`, sem amostra do jogo
nem ElevenLabs). Vão num pacote próprio, `Inimigos.trsmod` (mod `inimigos_sons`), montado por `tools/inimigos_pacote.py`.

- **Motor:** `CtVozInimigo(quadro, id, tipo)` em `motor/src/voz.c`; `battle.c` chama na abertura da ação de um inimigo
  (`a` = ataque comum, `g` = técnica ou golpe forte) e quando um inimigo leva dano (`d`). Só lê o jogo; desligado, o jogo é o mesmo.
- **Grupos:** o id do inimigo (byte 0 do bloco do combatente, o mesmo id da ROM em `CC:6500`) vira um grupo (`CtVozGrupoInimigo`):
  12 famílias (aves, feras, dinos, insetos, diabretes, repteis, mortos, plantas, pedra, humanoides, bestas, robos) e chefes/voz-efeito
  (heckran, nizbel, rusttyrant, gigagaia, zombor, dragontank, blacktyrano, yakra, mudimp, sonofsun, golem, maecerebro, robor, gato).
  Id sem grupo (Lavos, Magus, o trio, etc.) fica em silêncio.
- **Mapa:** `inimigo<TAB><grupo>_<a|g|d><TAB>atraso<TAB>arquivo` (opções do mod: "Golpes fortes e dor" = `eventos_inimigos.txt`, 51 eventos;
  "Todos os ataques e dor" = `eventos_inimigos_todos.txt`, 64 eventos). O lançador (`mods_audio.gd`) aceita os dois nomes.
- **Teste:** `motor/tests/ct_voz_inimigo_test.py` (10 controles, os negativos incluem mapa inválido e opção desligada).
- **Falas** de Magus, Ozzie etc. (ElevenLabs) entram depois como linhas novas no mesmo mapa.
