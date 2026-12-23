# Laboratório de sprites: usar um sprite seu no lugar de um do jogo

`tools/sprite_lab.py servir --dados PASTA_DE_DADOS` abre uma tela local (http://127.0.0.1:8765/, só no seu computador).

1. Escolha uma imagem oficial do banco (folhas extraídas da SUA ROM em `PASTA_DE_DADOS/sprites/folhas`).
2. Arraste a região a trocar (blocos de 8x8) ou deixe a folha toda.
3. Envie seu PNG. A prévia mostra antes e depois, já com as cores ajustadas à paleta oficial (cor 0 = transparente,
   pixels com menos de 50% de opacidade ficam transparentes; modos: caber, esticar, exato).
4. **Usar novo sprite**: a troca é registrada em `PASTA_DE_DADOS/sprites_lab/trocas.json` (arte enviada em `enviados/`)
   e o mod `meus_sprites` é regravado em `PASTA_DE_DADOS/mods/meus_sprites` (mesmo formato de `ctsprites.py mod`).
   Ligue-o na aba Mods (opção "Ligado"); desligado, o jogo fica como o original. "Desfazer" remove uma troca.

Trocas na mesma folha se somam em ordem. A paleta ainda não muda por mod, por isso as cores do seu sprite são aproximadas.
Também em linha de comando: `usar`, `trocas`, `desfazer`, `folhas`. Só biblioteca padrão do Python. Só o motor nativo recebe a troca.
Nada do jogo vai para o repositório. Teste sintético: `python3 -I tests/test_sprite_lab.py` (10 casos, sem arte do jogo).
Não testado: o carregamento do mod pelo Godot/motor com dados reais (precisa da ROM do jogador).

## Ver a animação (vários sprites, originais e alterados)
Na parte de baixo da página, **Ver a animação**: filtre pelo nome, marque quantos sprites quiser do banco e cada um ganha um
cartão com o movimento (parado, andando, correndo, outros), a direção (frente, costas, esquerda, direita) e dois quadros
lado a lado: **original** e **com suas trocas** (✎ marca os alterados; "só os alterados" filtra). Os quadros vêm da montagem
real do jogo (a mesma de `CtComposeSprite`) e tocam na ordem e com as esperas do próprio jogo (60 por segundo; um controle
de velocidade e um botão Pausar). Depois de "Usar novo sprite" ou "Desfazer" os cartões se refazem. Os quadros ficam
só na tela do navegador; nada é gravado. Limite: toca as animações que o jogo define para o sprite, não uma ordem livre.
Conferido com a ROM real: os blocos do sprite no jogo são iguais aos da folha extraída (5 sprites testados) e o ciclo de
andar do Crono e da Marle sai com 6 quadros de 7 esperas.
