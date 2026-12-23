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
