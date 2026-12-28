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
- **Teste:** `motor/tests/ct_voz_inimigo_test.py` (10 controles de base + os de chefes, os negativos incluem mapa inválido e opção desligada).
- **Falas dos chefes (23/12/2026):** 35 falas em português (ElevenLabs, aprovadas pelo produtor) de Magus, Ozzie, Slash, Flea, Azala, Zeal e
  Dalton, em `vozes/` dentro do `Inimigos.trsmod` (montado por `tools/inimigos_pacote.py SAIDA PASTA_DAS_VOZES`; os mp3 estão em `vozes/inimigos_sons/vozes/` desde 25/12/2026). Grupos por id da ROM em `voz.c` (Magus F9/FA, Ozzie A6-A8, Slash 9D/9E/A5/BA, Flea 9F/A0/BB/F0, Azala 9A, Zeal 25/B0,
  Dalton A1/A2). Ação nova `<grupo>_m` = derrota (gancho no som de morte do inimigo, `battle.c`). Quando uma ação tem várias falas
  (ataque), toca uma por vez, em rodízio. O Magus não tem fala de derrota (5 falas: 4 ataques e dano).
  Testado automaticamente (`ct_voz_inimigo_test.py`: 18 ids, dano e derrota, rodízio alternando, negativos). **Não provado em luta real**:
  os saves da bancada abrem antes dos chefes e o caminho até eles não foi percorrido; o gancho de derrota também só foi provado no teste direto.
  As falas de ataque tocam em qualquer golpe do chefe (o gancho só distingue ataque comum de técnica, não qual técnica).
- **Mais vozes (24/12/2026):** 20 falas em português (ElevenLabs) de Yakra, Masa, Mune, Gato, Mãe Cérebro (com efeito frio de ffmpeg), Spekkio
  e Johnny, no mesmo `vozes/` do `Inimigos.trsmod` (`NOVOS` em `tools/inimigos_pacote.py`). Grupos novos em `voz.c`: masa 97, mune 98,
  masamune 99, spekkio E0-E5, johnny F4 (saiu de "robos"). Yakra, Gato e Mãe Cérebro alternam a fala com o som sintetizado do grupo. Sem fala de
  derrota para eles. Pacote: 147 eventos em "Todos" (limite 512). Mesma ressalva: não provado em luta real, só em teste direto.
- **Dor variada dos chefes (26/12/2026):** 56 reações novas em português (ElevenLabs, as mesmas vozes de cada chefe), 4 para cada um dos 14
  chefes com fala (`vozes/inimigos_sons/vozes/<Chefe>_Dor1..4_voz.mp3`), no lugar dos dois gemidos, que eram a mesma gravação em velocidades
  diferentes. A Mãe Cérebro leva o mesmo efeito frio. A dor passou de rodízio a sorteio
  (`CtVozInimigo`, sorteio próprio da voz, nunca o do jogo), sem repetir a última fala do grupo; ataque segue em rodízio. Cada chefe tem 2 vezes
  caladas em vez de 3: no pior caso (diálogo das duplas + "Todos") o mapa somado fica em 503 dos 512 eventos aceitos. Quem passar disso perde
  todas as vozes, então conte antes de acrescentar. Os mapas em `vozes/inimigos_sons/` são a versão válida; `tools/inimigos_pacote.py` ainda
  gera os mapas antigos. Conferido em teste direto do sorteio (nenhuma repetição seguida); falta conferir em luta real.
- **Vozes novas de Spekkio, Gato, Masa e Mune (26/12/2026):** vozes próprias (ElevenLabs, aprovadas pelo produtor) em todas as falas dos quatro.
  Antes o Spekkio usava a mesma voz do Dalton. Fundidos (`masamune`), os irmãos falam juntos: `Masamune_*_voz.mp3` sobrepõe as duas vozes, mais
  graves (-3 semitons, com uma camada uma oitava abaixo) e com reverberação. Pior caso do mapa somado: 502 dos 512 eventos.
- **Falas dos chefes em inglês (27/12/2026):** 78 arquivos em `vozes/inimigos_sons/vozes_en/`, com o mesmo nome da fala em português (ElevenLabs,
  as mesmas vozes, 14 gravações, uma por personagem, cortadas; a Mãe Cérebro leva o efeito frio e `Masamune_*` a mesma fusão). Cobrem ataque, derrota
  e as dores com palavras; gemidos, risos e grunhidos servem aos dois idiomas (lista em `mods_audio.gd`, `fala_em_portugues`). Os mapas não mudam:
  com o jogo em inglês, `mods_nativo.gd` troca cada fala pela de `vozes_en/`, e sem gravação em inglês a fala não toca. Texto conferido por
  transcrição automática; falta ouvir em luta real. Flow: "ctport chefes: falas em INGLÊS" (`wOMNFy2gSXmHEtD8GQmx`).
