# Combate no tema Rebirth

Os desenhos são vetores próprios; nenhuma imagem de outro jogo entra no projeto.

## Arranjo

Com o menu de combate compacto (o padrão) e o tema Rebirth, o motor publica a luta em outro lugar da tela (`CtUiBattleRebirth`, em `motor/src/ct_ui_b.c`):

- Equipe embaixo, à direita: um cartão por combatente. O de quem escolhe fica azul e salta 8 pontos para a esquerda. Nome, HP e MP com número sobre barra fina; embaixo, a barra de ATB, que acende quando cheia, com PRONTO ou o custo de MP ao lado.
- Lista embaixo, à esquerda: faixa clara com o nome, uma caixa escura por linha, a escolhida em azul, e a dica sobre um fio que esmaece. Os submenus de técnicas e itens usam o mesmo lugar, num painel prateado único: título à esquerda, MP de quem escolhe à direita (técnicas), uma linha escura por entrada e a escolhida em azul, saltando para fora. O custo de MP aparece só na técnica escolhida, a única cujo custo o jogo mostra.
- As listas de técnicas e de itens mostram até seis linhas (`RB_ROWS`), com setas quando há mais. O jogo continua com a janela dele, de três: o desenho lê a lista inteira e o cursor na memória da luta e mantém uma janela própria, que só anda quando o cursor sairia dela. L/R nos itens continua pulando de três em três.
- Ao lado de cada técnica dupla ou tripla, os rostos de quem participa, com quem escolhe primeiro. Vêm de `retratos_novos/retratos/rosto/` (o mesmo mod das figuras do menu); escurecem quando a técnica não pode ser usada. Sem o mod, valem os retratos do próprio jogo. O motor só diz quem participa (`rebirthFaces`); o recorte e o desenho são de `rebirth/personagens.gd`.
- Embaixo da lista de técnicas ou de itens, a descrição da linha escolhida, em até duas linhas, com o menu em cima ou embaixo; na mira ela continua sob a ação. O motor lê o texto na tabela do jogo (`rebirthNote`), não na janela de mensagens: essa o jogo fecha quando o jogador muda o menu de lugar. A janela deixa de mostrar a descrição da técnica neste tema.
- Com a lista de técnicas ou de itens aberta, a equipe ganha o mesmo painel prateado, com o título Membros (Members em inglês) à direita, e os três cartões se alinham sobre ele (painel 9 do TUI1). Nos comandos e na mira, volta ao fio com losangos.
- Em cima dos comandos, a troca de personagem: à esquerda e à direita, o rosto de quem vem com a seta daquele lado; no meio, o nome de quem escolhe e um ponto por membro. Quem ainda não pode agir aparece escuro e sem a seta. Sem retratos, ou com um só membro, a troca não aparece. Ela mostra o que as setas já faziam no jogo original: nas listas de técnicas e de itens e na mira, onde elas fazem outra coisa, não aparece.
- Nome da técnica em cima de quem a usa, por pouco mais de um segundo e meio: luz azul na equipe, vermelha nos inimigos. Numa técnica dupla ou tripla, aparece sobre todos os que participam. O nome segue a figura, sobe com ela num salto e desvia dos painéis. O jogo original não mostra o nome das técnicas da equipe; o das técnicas dos inimigos sai da faixa do alto e vem para cá. Continuam na faixa as falas, os avisos e os nomes com mais de 30 letras. Técnica que o jogo não nomeia fica sem nome (`CtUiBattleSkill`, em `motor/src/ct_ui_b.c`).
- No fim da luta, o que ela rendeu fica empilhado à direita, uma linha para cada mensagem do jogo (experiência, pontos de técnica, dinheiro, itens, nível, técnica aprendida), com ícone. As linhas entram sozinhas, uma a cada 12 quadros (36 quando a mensagem tem som próprio: nível e técnica), sem esperar botão; a faixa de mensagem não abre. A pilha some um segundo e meio depois da última linha, mais dez quadros por linha, ou na hora se uma fala abrir na exploração. Mostra até sete linhas, as mais novas. Com isso o fim da luta é mais curto do que nos outros temas; o que se ganha é o mesmo (`CtUiBattleReward`, em `ct_ui_b.c`; `battleResultsTick`, em `battle.c`).
- A linha escolhida se move: a luz na ponta esquerda respira, duas ondas finas correm para a direita e algumas faíscas sobem e se apagam. É desenho do Abalone (`_correnteza`, em `rebirth/combate.gd`), sem nada do motor. Com "Reduzir efeitos luminosos" ligado, fica parada.
- Nos cartões da equipe, uma luz pulsa no meio da barra de ação, sem chegar às pontas: quando está cheia, o meio vai do azul ao branco e um clarão passa da barra; enquanto enche, a luz é fraca. O cartão de quem age tem a borda direita acesa. Também fica parado com "Reduzir efeitos luminosos" (`_luz` e `_clarao`, em `rebirth/combate.gd`).
- Durante a mira, fica só a ação escolhida (o nome da técnica ou do item, quando há).
- Quando o jogo põe a faixa de combate em cima, os dois grupos também vão para cima.

O tema é lido do registro `ui-theme` da sessão (`TRST1A`, `TRST1M`, `TRST1R`), portanto a troca durante a luta vale na hora. O launcher precisa do motor desta versão; com o anterior, o arranjo continua o compacto comum.

`abalone/project/rebirth/combate.gd` desenha: inclinação dos dois grupos, cartões, barras, mira, marca sobre quem escolhe e números (vermelho para dano, verde para cura). Os dois grupos e a janela de mensagem aparecem a 75% do arranjo do motor, presos aos cantos (`ESCALA`); mira e números mantêm o tamanho. Com o menu clássico, a faixa larga continua no lugar e só o desenho muda.

## O que ficou de fora

Limite, pressão e atordoamento, sinergia, atalhos e barra de HP do inimigo não existem nas regras do Chrono Trigger ou não são publicados pelo motor. Não foram inventados. O ATB tem um só segmento, porque o jogo só tem uma carga.

## Diferença conhecida

Ao escolher o alvo de um item que abre a janela da equipe (Tonic, por exemplo), o motor guarda o nível da lista em `$A86B` e zera `$95DB`. Por isso Abalone e Madrepérola mostram "Attack" nessa mira. O Rebirth lê `$A86B` e mostra o item. Os outros temas não foram alterados.
