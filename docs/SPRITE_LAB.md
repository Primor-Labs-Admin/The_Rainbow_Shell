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

## No aplicativo
Em **Configurações > Mods > Criar > Laboratório de sprites** o launcher inicia `sprite_lab.py servir --abrir` (fica
no kit ao lado de `primeira_execucao.py`) e abre o navegador. Precisa dos sprites já extraídos (importar a ROM antes).
O mod gerado fica na pasta de mods do launcher, chega desligado e é ligado na mesma lista de Mods.

## Prova com dados reais (nuvem, ROM do repositório privado, nada do jogo no repositório)
- Importação da ROM e motor compilado (CT_DATAFREE+CT_SO_JOGO); save "futuro" do repositório privado, 700 quadros.
- Troca da folha `crono` pelo laboratório (xadrez de teste): `aplicadas ... 1 de mods, 88008 bytes diferentes`;
  o quadro muda em 968 px, só na área do Crono (208,95)-(223,158). Sem `CT_SPRITES_MODS` o quadro é o mesmo do jogo sem mod.
- `Mods.scan` + `sprites_mods` do Godot 4.7.2: mod aceito sem erros; opção Original devolve vazio, Ligado devolve a pasta.
- Não rodado: clique real no launcher (janela) e abrir o navegador. A folha inteira esticada vira uma mancha: escolha a
  região do quadro do personagem (blocos de 8x8) e envie um sprite do tamanho dela.

## Ver a animação (vários sprites, originais e alterados)
Na parte de baixo da página, **Ver a animação**: filtre pelo nome, marque quantos sprites quiser do banco e cada um ganha um
cartão com o movimento (parado, andando, correndo, outros), a direção (frente, costas, esquerda, direita) e dois quadros
lado a lado: **original** e **com suas trocas** (✎ marca os alterados; "só os alterados" filtra). Os quadros vêm da montagem
real do jogo (a mesma de `CtComposeSprite`) e tocam na ordem e com as esperas do próprio jogo (60 por segundo; um controle
de velocidade e um botão Pausar). Depois de "Usar novo sprite" ou "Desfazer" os cartões se refazem. Os quadros ficam
só na tela do navegador; nada é gravado. Limite: toca as animações que o jogo define para o sprite, não uma ordem livre.
Conferido com a ROM real: os blocos do sprite no jogo são iguais aos da folha extraída (5 sprites testados) e o ciclo de
andar do Crono e da Marle sai com 6 quadros de 7 esperas.
