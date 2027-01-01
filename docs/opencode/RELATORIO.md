# Relatório de execução OpenCode

Estado inicial: aguardando execução local. A auditoria e as referências já foram preparadas no GitHub. Nenhuma implementação do agente nem teste novo foi observado nesta etapa. Registrar cada lote com SHA, comandos e saídas, limitações e critérios pendentes.

## Barra de vida dos inimigos (28/12/2026, branch `feat/barra-inimigo-e-descricao`)

Opção nova, desligada por padrão: uma barra com a vida que resta embaixo de cada inimigo (`docs/BARRA_INIMIGO.md`).

- Teste sintético: `ct_ui_batalha_compacta_test.c`, modo `inimigos`, 6 verificações sem falhas; modos clássico e compacto e `ct_ui_batalha_classica_test.c` sem falhas. Os dois arquivos não ligavam por faltar um substituto de `CtTextoJogoTroca`, incluído agora. O modo `rebirth` tem 2 falhas nas listas de técnicas, iguais com o código anterior.
- Launcher, em cópia isolada: `test_interface_language` 64, `test_menu_organizado` 86, `test_menu_octopath` 53, sem falhas.
- Luta automática de 2500 quadros: desligada, registro e 81 imagens idênticos aos do motor anterior; ligada, idênticos aos da mesma luta com a interface e sem a opção.
- Posição: em 311 quadros com inimigo em movimento, a barra ficou sempre centrada na sombra dele.
- Gameplay pelo launcher no macOS, em cópia dos dados, com vida dos inimigos aumentada só no motor de teste: a barra baixa com os golpes e some na derrota, nos temas Rebirth e Abalone, a 60 quadros por segundo.
- Sem teste: chefes, inimigos voadores ou muito grandes, Windows e Linux. Aprovação humana pendente.
- Próximo lote: ajustes depois do teste do usuário.

## Barra dos inimigos no padrão pedido e nome do alvo (28/12/2026, branch `feat/barra-inimigo-e-descricao`)

A pedido do usuário, com duas imagens de referência: vida clara, trecho perdido em vermelho-escuro, segunda linha laranja e nome em quem está na mira (`docs/BARRA_INIMIGO.md`).

- Teste sintético: modo `inimigos`, 15 verificações sem falhas; clássico, compacto e `ct_ui_batalha_classica_test.c` sem falhas; `rebirth` com as mesmas 2 falhas antigas.
- Launcher, em cópia isolada: 64, 86 e 53 verificações, sem falhas.
- Luta automática de 2500 quadros: desligada e ligada, registro e 81 imagens iguais aos de antes.
- Correção no launcher: a interface da luta chegava um ou dois quadros antes da imagem e só o último registro era guardado; com algo mudando em todo quadro, o desenho atrasava. Agora há uma fila curta (`espera`, em `ui_abalone.gd`). Medido numa luta: interface no quadro certo de 48% para 95% das vezes, maior atraso de 8 para 2 quadros. Prova sintética da fila com o ui 1, 2 e 3 quadros à frente: 0 fora com o código novo, quase todos fora com o antigo.
- `test_ui_abalone.gd` ganhou a prova da fila, mas a suíte não rodou aqui: ela depende do Pillow, que não está instalado.
- Gameplay pelo launcher no macOS, em cópia dos dados e com vida dos inimigos aumentada só no motor de teste: temas Rebirth e Abalone, 60 quadros por segundo.
- Sem teste: chefes, inimigos voadores ou muito grandes, mira em vários alvos no jogo, Windows e Linux. Aprovação humana pendente.
- Próximo lote: ajustes depois do teste do usuário.

## Nome do alvo só na barra (28/12/2026, branch `feat/barra-inimigo-e-descricao`)

A pedido do usuário, com a barra dos inimigos ligada a faixa de mensagens não repete o nome do alvo. Os números de vida que ela mostra com o item próprio passam para o lado do nome.

- Teste sintético: modo `inimigos`, 16 verificações sem falhas; os outros modos como antes.
- Luta automática de 2500 quadros: desligada e ligada, registro e 81 imagens iguais aos de antes.
- Gameplay pelo launcher no macOS, tema Rebirth, em cópia dos dados: a faixa não aparece na mira nem no golpe.
- Sem teste no jogo: o item que lê a vida. Aprovação humana pendente.
- Próximo lote: ajustes depois do teste do usuário.

## Descrição da técnica sob a lista, no tema Rebirth (28/12/2026, branch `feat/barra-inimigo-e-descricao`)

A pedido do usuário, com imagem de referência: a descrição fica embaixo do menu de técnicas (`docs/REBIRTH_COMBATE.md`). Vale também para itens e durante a mira.

- Defeito reproduzido: ao mudar o menu de lugar (botão Y do jogo), o jogo fecha a janela da descrição e só a escreve de novo quando a mão anda. O texto agora vem da tabela de descrições, não da janela.
- Teste sintético: modo `rebirth` com 23 verificações sem falhas (lista em cima e embaixo, texto longo em duas linhas). As 2 falhas antigas eram do teste, que simulava uma lista de técnicas vazia; corrigido. Clássico, compacto, `inimigos` e `ct_ui_batalha_classica_test.c` sem falhas.
- Launcher, em cópia isolada: 64, 86 e 53 verificações, sem falhas.
- Luta automática de 2500 quadros, com a interface desligada e com o tema Rebirth: registro e 81 imagens iguais aos do motor antigo.
- Gameplay pelo launcher no macOS, em cópia dos dados, 60 quadros por segundo: técnicas, técnica dupla, itens e mira, com o menu em cima e embaixo.
- Sem mudança nos outros temas, onde a descrição continua na faixa do jogo. Sem teste: Windows e Linux. Aprovação humana pendente.
- Próximo lote: ajustes depois do teste do usuário.

## Lista de seis linhas de volta ao pé da tela, no tema Rebirth (28/12/2026, branch `feat/barra-inimigo-e-descricao`)

O usuário apontou, com imagem, que o menu de técnicas embaixo tinha subido demais. Foi causado pelo lote anterior: a lista passou a começar acima da linha 100, e o launcher usava esse limite para decidir se o menu está em cima ou embaixo, então a encolhia na direção do topo.

- Correção em `abalone/project/rebirth/combate.gd`: o limite passou para a linha 60, e a área que se inclina agora inclui a segunda linha da descrição. O motor não mudou.
- `rebirth/test_combate.gd`: 42 verificações sem falhas, com 3 novas para este caso. Launcher, em cópia isolada: 64, 86 e 53 verificações, sem falhas.
- Gameplay pelo launcher no macOS, em cópia dos dados, a 60 quadros por segundo: técnicas, técnicas duplas, itens e mira, nas duas posições do menu. A descrição em duas linhas foi vista com um texto longo posto só na cópia.
- Aprovação humana pendente. Próximo lote: ajustes depois do teste do usuário.

## Preparo do pull request (28/12/2026, branch `feat/barra-inimigo-e-descricao`)

Os lotes acima, mais a janela integrada no macOS e o inglês dos avisos do launcher, foram reunidos numa branch nova a partir da `main` em `81230db`. Ficou de fora o combate de ação, que tinha sido testado e desfeito.

- Motor compilado do zero no macOS a partir desta branch.
- Testes sintéticos da luta: clássico 6, compacto 59, `rebirth` 23, `inimigos` 16 e cursor clássico 16, sem falhas.
- Launcher, em cópia isolada: `rebirth/test_combate` 42, `test_interface_language` 64, `test_menu_organizado` 86, `test_menu_octopath` 53 e `test_vozes_ingles` 57, sem falhas.
- Luta automática de 2500 quadros: registro e 80 imagens iguais aos do motor anterior, com a opção desligada e com o tema Rebirth e a barra ligada.
- Gameplay pelo launcher no macOS, em cópia dos dados, a 60 quadros por segundo.
- Aprovação humana: o usuário testou no macOS os lotes da barra e da descrição e pediu o pull request.
- Sem teste: Windows, Linux, chefes, inimigos voadores ou muito grandes. `test_ui_abalone.gd` não rodou, por falta da biblioteca Pillow.
- Próximo lote: revisão do pull request.

## Barra dos inimigos com "?" até derrotar (28/12/2026, branch `work/main-atual`)

A pedido do usuário, a opção da barra passa a ter três valores: Desligado, Sempre e "Com ? até derrotar" (`docs/BARRA_INIMIGO.md`). A lista dos derrotados acompanha cada save e o New Game+.

- Teste sintético: `ct_ui_batalha_compacta_test.c`, modo novo `derrotados`, 6 verificações; `ct_derrotados_test.c`, novo, 15 (save copiado, arquivo estragado, arquivo cheio, atalho). Clássico 6, compacto 59, `rebirth` 23, `inimigos` 16 e cursor clássico 16. Sem falhas.
- Launcher, em cópia isolada: `test_interface_language` 66, `rebirth/test_combate` 42, `test_menu_organizado` 86 e `test_menu_octopath` 53, sem falhas.
- Luta automática de 2500 quadros: registro e 80 imagens iguais aos do motor anterior, com a opção desligada e com o valor novo.
- Gameplay pelo launcher no macOS, em cópia dos dados: inimigo novo com "?", vida à mostra nos outros depois da primeira derrota, salvamento pela pausa e pelo menu do jogo, e save da pausa recarregado com o inimigo já conhecido na luta seguinte.
- New Game+ não foi jogado: a conclusão vem do código, onde o único caminho de carga de um save é o que lê a lista.
- Sem teste: Windows, Linux e chefes. Aprovação humana pendente.
- Próximo lote: ajustes depois do teste do usuário.

## Equipe e botão do menu na exploração, no tema Rebirth (28/12/2026, branch `work/main-atual`)

A pedido do usuário, com imagens de referência (`docs/REBIRTH_EXPLORACAO.md`): parado, aparecem a vida e a magia da equipe e o botão do menu; andando, somem. Os cartões são retos, sem inclinação, também a pedido.

- Teste sintético: `ct_ui_batalha_compacta_test.c`, modo novo `equipe`, 8 verificações; os outros modos (6, 59, 23, 16 e 6) sem falhas.
- Launcher, em cópia isolada: `rebirth/test_campo` (novo) 14, `rebirth/test_mapa` 25, `rebirth/test_combate` 42, `rebirth/test_dialogo` 17, `test_interface_language` 66, `test_menu_organizado` 86 e `test_menu_octopath` 53, sem falhas.
- Luta automática de 2500 quadros, com a interface desligada e com o tema Rebirth: registro e 80 imagens iguais aos do motor anterior.
- Gameplay pelo launcher no macOS, em cópia dos dados: mapa-múndi e floresta, parado e andando, abertura e fechamento do menu, e entrada em luta. A troca do rótulo para o do controle foi vista com um evento simulado, sem controle físico.
- Sem teste: diálogo e cena ao vivo (a condição é a mesma que impede o menu de abrir), Época em voo, Windows e Linux. Aprovação humana pendente.
- Próximo lote: ajustes depois do teste do usuário.

## Painel "Membros" com a lista aberta, no tema Rebirth (28/12/2026, branch `work/main-atual`)

A pedido do usuário, com imagem de referência: ao abrir técnicas ou itens na luta, a equipe ganha um painel prateado com o título Membros, como o da lista (`docs/REBIRTH_COMBATE.md`).

- Teste sintético: `ct_ui_batalha_compacta_test.c`, modo `rebirth` com 28 verificações (5 novas); os outros modos (6, 59, 16, 6 e 8) e o cursor clássico (16) sem falhas.
- Launcher, em cópia isolada: `rebirth/test_combate` 43, `rebirth/test_campo` 14, `test_menu_organizado` 86 e `test_menu_octopath` 53, sem falhas.
- Luta automática de 2500 quadros, com a interface desligada e com o tema Rebirth: registro e 80 imagens iguais aos do motor anterior.
- Gameplay pelo launcher no macOS, em cópia dos dados: técnicas com o menu em cima e itens com o menu embaixo.
- Sem teste: o título em inglês ao vivo, Windows e Linux. Aprovação humana pendente.
- Próximo lote: ajustes depois do teste do usuário.

## Troca de personagem sobre a lista, no tema Rebirth (28/12/2026, branch `work/main-atual`)

A pedido do usuário, com imagem de referência: rostos dos vizinhos em cima do menu da luta, com as setas, e esquerda/direita trocando de personagem também dentro das listas (`docs/REBIRTH_COMBATE.md`).

- Muda o controle, só neste tema: dentro das listas, esquerda e direita deixam de ser um segundo cima e baixo quando há outro membro pronto.
- Teste sintético: `ct_ui_batalha_compacta_test.c`, modo `rebirth` com 41 verificações (13 novas); os outros modos (6, 59, 16, 6 e 8) e o cursor clássico (16) sem falhas.
- Launcher, em cópia isolada: `rebirth/test_combate` 44, `rebirth/test_campo` 14, `rebirth/test_menu` 25, `test_menu_organizado` 86 e `test_menu_octopath` 53, sem falhas.
- Luta automática de 2500 quadros, com a interface desligada e com o tema Rebirth: registro e 80 imagens iguais aos do motor anterior.
- Gameplay pelo launcher no macOS, em cópia dos dados: troca nos comandos, nos itens e nas técnicas, com o menu em cima e embaixo. Na troca dentro dos itens, a lista ficou desenhada nos 50 quadros observados.
- Sem teste: equipe de dois, membro ainda não pronto ao vivo (só sintético), controle físico, Windows e Linux. Aprovação humana pendente.
- Próximo lote: ajustes depois do teste do usuário.

## Troca de personagem só nos comandos, no tema Rebirth (28/12/2026, branch `work/main-atual`)

A pedido do usuário, a troca do lote anterior fica só no menu de comandos. Nas listas de técnicas e de itens, esquerda e direita voltam à regra do jogo, e os rostos dos vizinhos não aparecem. O código que trocava de personagem dentro das listas foi retirado: `motor/src/battle.c` e `battle.h` voltam a ser os de antes.

- Teste sintético: `ct_ui_batalha_compacta_test.c`, modo `rebirth` com 37 verificações; os outros modos (6, 59, 16, 6 e 8) e o cursor clássico (16) sem falhas.
- Luta automática de 2500 quadros, com a interface desligada e com o tema Rebirth: registro e 80 imagens iguais aos do motor anterior.
- Gameplay pelo launcher no macOS, em cópia dos dados: troca nos comandos; nos itens e nas técnicas a seta não troca de personagem.
- Sem teste: controle físico, Windows e Linux. Aprovação humana pendente.
- Próximo lote: ajustes depois do teste do usuário.

## Nome da técnica sobre quem a usa, no tema Rebirth (28/12/2026, branch `work/main-atual`)

A pedido do usuário, com imagens de referência: o nome aparece em cima do personagem, em azul, e dos inimigos, em vermelho (`docs/REBIRTH_COMBATE.md`). A letra foi reduzida depois que o usuário a achou grande.

- Teste sintético: `ct_ui_batalha_compacta_test.c`, modos `rebirth` 52 e `compacto` 61 (os outros temas recusam o nome); os demais modos (6, 16, 6 e 8) e o cursor clássico (16) sem falhas.
- Launcher, em cópia isolada: `rebirth/test_combate` 46, `rebirth/test_campo` 14, `rebirth/test_menu` 25, `test_menu_organizado` 86 e `test_menu_octopath` 53, sem falhas.
- Luta automática de 2500 quadros, com a interface desligada e com o tema Rebirth: registro e 80 imagens iguais aos do motor anterior. Nessa luta ninguém usa técnica.
- Gameplay pelo launcher no macOS, em cópia dos dados: três técnicas simples e uma dupla.
- Inimigos: os da floresta não têm técnica com nome. O vermelho foi visto numa cópia do motor, fora do projeto, que os obriga a anunciar um nome do jogo durante o ataque comum. Falta ver um inimigo que use técnica por conta própria.
- Sem teste: técnica tripla, chefes, contra-ataques com nome, inglês ao vivo, Windows e Linux. Aprovação humana pendente.
- Próximo lote: ajustes depois do teste do usuário.

## Linha escolhida em movimento, no tema Rebirth (28/12/2026, branch `work/main-atual`)

A pedido do usuário, com imagem de referência: o fundo azul da linha escolhida no menu da luta ganha ondas, faíscas e luz na ponta esquerda (`docs/REBIRTH_COMBATE.md`). Desenho próprio; o motor não mudou.

- Launcher, em cópia isolada: `rebirth/test_combate` 50 (4 novas), `rebirth/test_campo` 14, `rebirth/test_menu` 25, `rebirth/test_dialogo` 17, `test_global_ui_theme` 40, `test_interface_language` 66, `test_menu_organizado` 86 e `test_menu_octopath` 53, sem falhas.
- Gameplay pelo launcher no macOS, em cópia dos dados: comandos e lista de técnicas. Em 4 segundos de cada, 93,5 quadros por segundo com o movimento e 95,5 sem ele.
- Sem teste: máquina lenta, Windows e Linux. Aprovação humana pendente.
- Próximo lote: ajustes depois do teste do usuário.

## Ganhos da luta empilhados à direita, no tema Rebirth (28/12/2026, branch `work/main-atual`)

A pedido do usuário, com imagem de referência: experiência, dinheiro, itens, nível e técnica aprendida ficam em linhas empilhadas à direita, com ícone, em vez de passar uma por vez na faixa (`docs/REBIRTH_COMBATE.md`). Só no tema Rebirth.

- Teste sintético em C: classico 6, compacto 63, rebirth 61, inimigos 16, derrotados 6, equipe 8, cursor_classico 16, sem falhas.
- Luta fixa até a vitória (inimigos com 1 de HP), motor anterior contra o novo, no Original: 100 imagens do motor, nenhuma diferente, e registro da luta idêntico (ritmo das linhas e prêmio). Correção: a mesma comparação foi anunciada também para o Rebirth, mas o tema não estava ligado nela; a que vale está na seção seguinte.
- Launcher, em cópia isolada: `rebirth/test_combate` 51 (1 nova), `rebirth/test_campo` 14, `rebirth/test_menu` 25, `rebirth/test_dialogo` 17, `test_global_ui_theme` 40, `test_interface_language` 66, `test_menu_organizado` 86 e `test_menu_octopath` 53, sem falhas.
- Gameplay pelo launcher no macOS, em cópia dos dados: uma vitória com experiência, dinheiro e item; as linhas seguem no campo e somem.
- Sem gameplay: nível, técnica aprendida e pontos de técnica (só o teste sintético), chefes, inglês, Windows e Linux. Aprovação humana pendente.
- Próximo lote: ajustes depois do teste do usuário.

## Ganhos da luta mais rápidos e sem botão, no tema Rebirth (28/12/2026, branch `work/main-atual`)

A pedido do usuário: as linhas entram sozinhas, em sequência, e a pilha some antes. O fim da luta fica mais curto, só no tema Rebirth.

- Teste sintético em C: classico 6, compacto 63, rebirth 63, inimigos 16, derrotados 6, equipe 8, cursor_classico 16, sem falhas.
- Luta fixa até a vitória, sem apertar nada no fim. No Original, motor anterior contra o novo: 100 imagens iguais e registro idêntico (194 quadros por linha). No Rebirth, com o tema forçado em duas cópias descartáveis do motor: tudo igual até a vitória, depois 12 quadros por linha em vez de 194, com o mesmo prêmio e a mesma posição do sorteio. As 20 imagens diferentes, de 100, são desse trecho encurtado.
- Limite das comparações anteriores: as lutas fixas "Rebirth" dos lotes de hoje rodaram sem o tema ligado no motor, então só provam o Original.
- Gameplay pelo launcher no macOS, em cópia dos dados: três linhas em 0,4 segundo; pilha na tela por 2,5 segundos no total.
- Teste do usuário em 28/12/2026: subir de nível, aprovado.
- Comparação refeita com o tema ligado (cópia descartável do motor, barra dos inimigos em 2, luta de 2500 quadros contra o motor antigo no Original): registro da luta idêntico. 78 das 80 imagens diferem, sempre da metade de cima; na que foi aberta, só o menu do jogo e os cantos em volta de quem age, que nesse tema o Abalone desenha.
- Sem gameplay: técnica aprendida e pontos de técnica (só o teste sintético), chefes, inglês, Windows e Linux.
- Próximo lote: ajustes depois do teste do usuário.

## Palavra "Menu" do tamanho dos nomes, no tema Rebirth (28/12/2026, branch `work/main-atual`)

A pedido do usuário: com o jogador parado, a palavra "Menu" usa a mesma letra dos nomes da equipe (5,0 em vez de 7,0), e a faixa do botão tem a altura de um cartão (`rebirth/campo.gd`).

- Launcher, em cópia isolada: `rebirth/test_campo` 14, `rebirth/test_combate` 51, `rebirth/test_menu` 25 e `rebirth/test_dialogo` 17, sem falhas.
- Gameplay pelo launcher no macOS, em cópia dos dados: parado no mapa-múndi. Aprovação humana pendente.
- Próximo lote: ajustes depois do teste do usuário.

## Barra de ação brilhando, no tema Rebirth (28/12/2026, branch `work/main-atual`)

A pedido do usuário, com imagem de referência: uma luz atravessa a barra de ação dos cartões da equipe, e o cartão de quem age ganha um clarão leve (`docs/REBIRTH_COMBATE.md`). Desenho próprio; o motor não mudou.

- Launcher, em cópia isolada: `rebirth/test_combate` 57, `rebirth/test_campo` 14, `rebirth/test_menu` 25, `rebirth/test_dialogo` 17, `test_global_ui_theme` 40, `test_menu_organizado` 86 e `test_menu_octopath` 53, sem falhas.
- Gameplay pelo launcher no macOS, em cópia dos dados: três barras cheias. 93 quadros por segundo com e sem o movimento; o processamento por quadro foi de 20,6 para 23,3 ms.
- Sem teste: a barra enchendo não foi capturada; máquina lenta, Windows e Linux. Aprovação humana pendente.
- Próximo lote: ajustes depois do teste do usuário.

## Brilho no meio da barra e painel Membros mais estreito, no tema Rebirth (28/12/2026, branch `work/main-atual`)

A pedido do usuário: o brilho da barra de ação pulsa no meio, em vez de atravessar de ponta a ponta, e o clarão que atravessava o cartão de quem age saiu. No painel Membros, a sobra branca à direita dos cartões cai de 8 para 2 pixels do jogo (`RB_RIM`, em `ct_ui_b.c`).

- Teste sintético em C: classico 6, compacto 63, rebirth 63, inimigos 16, derrotados 6, equipe 8, cursor_classico 16, sem falhas.
- Launcher, em cópia isolada: `rebirth/test_combate` 57, `rebirth/test_campo` 14, `rebirth/test_menu` 25, `rebirth/test_dialogo` 17, `test_global_ui_theme` 40, `test_interface_language` 66, `test_menu_organizado` 86 e `test_menu_octopath` 53, sem falhas.
- Gameplay pelo launcher no macOS, em cópia dos dados: barra cheia e enchendo, comandos e lista de técnicas. 97,5 quadros por segundo com o movimento e 93,8 sem ele: a diferença é variação da medida.
- Sem teste: máquina lenta, Windows e Linux. Aprovação humana pendente.
- Próximo lote: ajustes depois do teste do usuário.

## Borda do painel Membros igual à da lista, no tema Rebirth (28/12/2026, branch `work/main-atual`)

A pedido do usuário: a sobra branca à direita dos cartões passa de 2 para 4 pixels do jogo, a mesma que a lista tem à esquerda (`RB_RIM`, em `ct_ui_b.c`).

- Teste sintético em C: classico 6, compacto 63, rebirth 63, inimigos 16, derrotados 6 e equipe 8, sem falhas.
- Gameplay pelo launcher no macOS, em cópia dos dados: na captura da lista de técnicas, as duas bordas medem o mesmo. Aprovação humana pendente.
- Próximo lote: ajustes depois do teste do usuário.

## Brilho da barra de ação mais forte, no tema Rebirth (28/12/2026, branch `work/main-atual`)

O usuário não via o brilho. A animação rodava, mas o meio da barra já era ciano quase branco: na captura, o pulso ia só de (169, 247, 255) a (235, 255, 255). Agora a barra cheia tem um azul fechado de base, o meio vai do azul ao branco, e um clarão passa da barra em cima e embaixo, só no meio (`_acao` e `_halo`, em `rebirth/combate.gd`). O motor não mudou.

- Launcher, em cópia isolada: `rebirth/test_combate` 60 (3 novas: a diferença do pulso se vê, as pontas não piscam, o clarão apaga por inteiro), `rebirth/test_campo` 14, `rebirth/test_menu` 25, `rebirth/test_dialogo` 17, `test_global_ui_theme` 40, `test_interface_language` 66, `test_menu_organizado` 86 e `test_menu_octopath` 53, sem falhas.
- Gameplay pelo launcher no macOS, em cópia dos dados: em seis capturas, o meio foi de (33, 156, 221) a (235, 253, 254). 70 quadros por segundo com e sem o movimento, com os testes do launcher rodando ao mesmo tempo.
- Sem teste: máquina lenta, Windows e Linux. Aprovação humana pendente.
- Próximo lote: ajustes depois do teste do usuário.

## Junção da main 1.1.7 (28/12/2026, branch `feat/rebirth-barra-de-acao`)

A pedido do usuário. Um conflito, em `_redesenhar` (`abalone/project/ui_abalone.gd`): ficaram o esmaecer da entrada, da 1.1.7, e a condição de animação desta branch.

- Compilação: motor no macOS, sem erros.
- Teste sintético em C: classico 6, compacto 63 (com `TRS_UI_THEME=madreperola`; sem o tema falha em 29, igual na main), rebirth 63, abalone 60, timeegg 60, inimigos 16, derrotados 6, equipe 8 e `ct_ui_menu_novo_test` 18, 1 e 2, sem falhas.
- Launcher, em cópia isolada: `rebirth/test_combate` 60, `rebirth/test_campo` 14, `rebirth/test_menu` 25, `rebirth/test_dialogo` 17, `rebirth/test_mapa` 25, `rebirth/test_mundo` 23, `rebirth/test_janela` 14, `rebirth/test_inicio` 13, `test_global_ui_theme` 40, `test_interface_language` 66, `test_menu_organizado` 85, `test_menu_octopath` 53, `test_vozes_ingles` 73, `test_personagens_hd` 16, `test_retratos` 38 e `test_dev0513` 48, sem falhas.
- Gameplay pelo launcher no macOS, em cópia dos dados: uma luta no tema Rebirth, sem erros de script, com o brilho e a borda do painel Membros no lugar.
- Sem teste: `test_ui_abalone` (precisa do Pillow, que não está instalado), as interfaces novas da 1.1.7 no jogo, Windows e Linux. Aprovação humana pendente.
- Próximo lote: ajustes depois do teste do usuário.

## Menu do Rebirth na janela inteira (28/12/2026, branch `work/main-atual`)

A pedido do usuário, só no tema Rebirth: o menu ocupa a janela toda, e a faixa azul, as etiquetas pretas e os atributos ficaram mais próximos da referência. Detalhes em `docs/REBIRTH_MENU.md`.

- Compilação: motor no macOS, sem erros.
- Teste sintético em C: `ct_te_janela_test` 10 (novo: só o registro exato é aceito), sem falhas.
- Launcher, em cópia isolada: `rebirth/test_menu` 26 (com a etiqueta na borda e os códigos de ícone), `test_global_ui_theme` 41 (com `ui-janela` publicado e apagado), `rebirth/test_combate` 60, `rebirth/test_campo` 14, `rebirth/test_dialogo` 17, `test_interface_language` 66, `test_menu_organizado` 85, `test_menu_octopath` 53, `rebirth/test_mapa` 25, `rebirth/test_mundo` 23, `rebirth/test_janela` 14, `rebirth/test_inicio` 13, `test_vozes_ingles` 73, `test_personagens_hd` 16, `test_retratos` 38 e `test_dev0513` 48, sem falhas. `test_ui_abalone` não roda aqui (precisa do Pillow).
- Gameplay pelo launcher no macOS, em cópia dos dados: em janela 2,39:1 o quadro do menu passou de 398 para 534 pontos, nas seis opções e com volta ao menu em todas; em 16:9 continua 398 e no menu 4:3, 298. A mudança de proporção com o menu aberto vale na hora. No Abalone o quadro segue em 398. Uma luta no Rebirth, sem erros de script.
- Sem teste: Loja, Dar nome e a tela de formação e modo de batalha no jogo; Madrepérola e Time Egg ao vivo; Windows e Linux. Aprovação humana pendente.
- Próximo lote: ajustes depois do teste do usuário.

## Itens e título do menu do Rebirth (28/12/2026, branch `feat/rebirth-barra-de-acao`)

A pedido do usuário, só no tema Rebirth: a página de Itens com título "Inventário" e medalhão, ações com ícone, etiqueta e linhas com ícone do tipo; no menu principal, o mostrador e o traço do título e o feixe da opção escolhida. A linha escolhida ganhou órbitas em movimento em todas as listas. Detalhes em `docs/REBIRTH_MENU.md`.

- Compilação: motor no macOS, sem erros.
- Launcher, em cópia isolada: `rebirth/test_menu` 34 (8 novas), `rebirth/test_combate` 60, `rebirth/test_campo` 14, `rebirth/test_dialogo` 17, `rebirth/test_mapa` 25, `rebirth/test_mundo` 23, `rebirth/test_janela` 14, `rebirth/test_inicio` 13, `test_global_ui_theme` 41, `test_interface_language` 66, `test_menu_organizado` 85, `test_menu_octopath` 53, `test_vozes_ingles` 73, `test_personagens_hd` 16, `test_retratos` 38 e `test_dev0513` 48, sem falhas. `test_ui_abalone` não roda aqui (precisa do Pillow).
- Gameplay pelo launcher no macOS, em cópia dos dados: menu principal, Itens (lista, rolagem, ações e alvo no grupo) e Equipar em janela 2,39:1; menu principal e Itens no menu 4:3; pausa e tela inicial. Sem erros de script. Na página de Itens, 95 quadros por segundo com as luzes e 94 sem elas.
- Sem teste: o ícone de chave num item-chave, Loja no jogo, Windows e Linux. Aprovação humana pendente.
- Próximo lote: ajustes depois do teste do usuário.

## Pulso da opção escolhida e dica sem botão, no menu do Rebirth (28/12/2026, branch `feat/rebirth-barra-de-acao`)

A pedido do usuário, só no tema Rebirth: a opção escolhida do menu principal pulsa a cada 2 segundos (`rebirth/luzes.gd`), e a dica do rodapé mostra só a descrição, sem o "A:" (`rbHint`, em `menu_wide.c`). Os textos dos outros temas não mudam.

- Compilação: motor no macOS, sem erros.
- Launcher, em cópia isolada: `rebirth/test_menu` 36 (2 novas), `rebirth/test_combate` 60, `rebirth/test_campo` 14, `rebirth/test_dialogo` 17, `rebirth/test_mapa` 25, `rebirth/test_mundo` 23, `rebirth/test_janela` 14, `rebirth/test_inicio` 13, `test_global_ui_theme` 41, `test_interface_language` 66, `test_menu_organizado` 85, `test_menu_octopath` 53, `test_vozes_ingles` 73, `test_personagens_hd` 16, `test_retratos` 38 e `test_dev0513` 48, sem falhas.
- Gameplay pelo launcher no macOS, em cópia dos dados: doze capturas seguidas do pulso, e as seis dicas sem o botão. Sem erros de script.
- Sem teste: o jogo em inglês, Windows e Linux. Aprovação humana pendente.
- Próximo lote: ajustes depois do teste do usuário.

## Página de Equipar do Rebirth (28/12/2026, branch `feat/rebirth-barra-de-acao`)

A pedido do usuário, só no tema Rebirth: a página de Equipar refeita em três passos (personagem, peça, troca), com rostos redondos, feixe de luz com pulso, peças num arco de luz e os atributos fixos embaixo à esquerda. Detalhes em `docs/REBIRTH_MENU.md`.

- Compilação: motor no macOS, sem erros.
- Launcher, em cópia isolada: `rebirth/test_menu` 42 (6 novas), `rebirth/test_combate` 60, `rebirth/test_campo` 14, `rebirth/test_dialogo` 17, `rebirth/test_mapa` 25, `rebirth/test_mundo` 23, `rebirth/test_janela` 14, `rebirth/test_inicio` 13, `test_global_ui_theme` 41, `test_interface_language` 66, `test_menu_organizado` 85, `test_menu_octopath` 53, `test_vozes_ingles` 73, `test_personagens_hd` 16, `test_retratos` 38 e `test_dev0513` 48, sem falhas.
- Gameplay pelo launcher no macOS, em cópia dos dados: os três passos em 2,39:1, 16:9 e 4:3, e as quatro peças. Sem erros de script. De 84 a 91 quadros por segundo; na tela das peças, 91 com as luzes e 86 sem elas.
- Sem teste: lista com mais de quatro peças (o jogo salvo não tem), grupo com mais de três personagens, equipar pela Loja, o jogo em inglês, sem os retratos, Windows e Linux. Aprovação humana pendente.
- Próximo lote: ajustes depois do teste do usuário.

## Borda transparente da faixa lateral e título alinhado, no menu do Rebirth (28/12/2026, branch `feat/rebirth-barra-de-acao`)

A pedido do usuário, só no tema Rebirth: a faixa azul clareia até a borda, com uma fatia transparente por fora, e o círculo do título fica na coluna dos losangos das opções.

- Compilação: motor no macOS, sem erros.
- Launcher, em cópia isolada: `rebirth/test_menu` 47 (5 novas), `rebirth/test_combate` 60, `rebirth/test_campo` 14, `rebirth/test_dialogo` 17, `rebirth/test_mapa` 25, `rebirth/test_mundo` 23, `rebirth/test_janela` 14, `rebirth/test_inicio` 13, `test_global_ui_theme` 41, `test_interface_language` 66, `test_menu_organizado` 85, `test_menu_octopath` 53, `test_vozes_ingles` 73, `test_personagens_hd` 16, `test_retratos` 38 e `test_dev0513` 48, sem falhas.
- Gameplay pelo launcher no macOS, em cópia dos dados: menu principal, Equipar, Itens, Técnicas e pausa em 2,39:1. Sem erros de script; 93 e 94 quadros por segundo.
- Sem teste: a borda nova em 16:9 e 4:3, Windows e Linux. Aprovação humana pendente.
- Próximo lote: ajustes depois do teste do usuário.

## Quadrados do retrato e página de Técnicas do Rebirth (28/12/2026, branch `feat/rebirth-barra-de-acao`)

A pedido do usuário, só no tema Rebirth: ao escolher um personagem em Equipar ou Técnicas, quadrados em fio saem do retrato; a página de Técnicas foi refeita no molde da de Equipar. Detalhes em `docs/REBIRTH_MENU.md`.

- Compilação: motor no macOS, sem erros.
- Launcher, em cópia isolada: `rebirth/test_menu` 62 (15 novas), `rebirth/test_combate` 60, `rebirth/test_campo` 14, `rebirth/test_dialogo` 17, `rebirth/test_mapa` 25, `rebirth/test_mundo` 23, `rebirth/test_janela` 14, `rebirth/test_inicio` 13, `test_global_ui_theme` 41, `test_interface_language` 66, `test_menu_organizado` 85, `test_menu_octopath` 53, `test_vozes_ingles` 73, `test_personagens_hd` 16, `test_retratos` 38 e `test_dev0513` 48, sem falhas.
- Gameplay pelo launcher no macOS, em cópia dos dados: Equipar e Técnicas em 2,39:1 e 4:3, com a escolha do personagem, as abas e a escolha de quem recebe a técnica. Sem erros de script; 85 quadros por segundo.
- Sem teste: técnica ainda não aprendida, 16:9, o jogo em inglês, sem os retratos, Windows e Linux. Aprovação humana pendente.
- Próximo lote: ajustes depois do teste do usuário.

## Troca de aba com a lista de técnicas aberta, no Rebirth (28/12/2026, branch `feat/rebirth-barra-de-acao`)

A pedido do usuário, só no tema Rebirth: esquerda e direita trocam entre Simples, Duplas e Triplas também dentro da lista (`field.c`). No jogo original, e nos outros temas, isso só vale na escolha do personagem.

- Compilação: motor no macOS, sem erros.
- Launcher, em cópia isolada: as 16 suítes do lote anterior, com os mesmos números, sem falhas (antes da última linha mudada em `field.c`, que restringe a troca ao Rebirth).
- Gameplay pelo launcher no macOS, em cópia dos dados: no Rebirth, a volta completa pelas três abas nos dois sentidos, a lista de Duplas rolando e a entrada em Triplas. No Abalone, a aba não muda dentro da lista, como antes.
- Sem teste: aba vazia, Time Egg, Madrepérola, Windows e Linux. Aprovação humana pendente.
- Próximo lote: ajustes depois do teste do usuário.

## Título alinhado ao círculo e medalhões de Ajustes, Grupo e Salvar no Rebirth (28/12/2026, branch `feat/rebirth-barra-de-acao`)

A pedido do usuário, só no tema Rebirth: a primeira letra de "Menu principal" fica no centro do círculo, e as três páginas que faltavam ganharam o medalhão com o ícone da opção.

- Compilação: motor no macOS, sem erros.
- Launcher, em cópia isolada: as mesmas 16 suítes do lote anterior, com os mesmos números, sem falhas.
- Gameplay pelo launcher no macOS, em cópia dos dados: menu principal, Ajustes, Grupo e Salvar em 2,39:1 e 4:3, sem erros de script.
- Sem teste: a página Carregar e a troca com a reserva (usam o mesmo título), 16:9, o jogo em inglês, Windows e Linux. Aprovação humana pendente.
- Próximo lote: ajustes depois do teste do usuário.

## Troca de personagem com L e R nas páginas do Rebirth (28/12/2026, branch `feat/rebirth-barra-de-acao`)

A pedido do usuário, só no tema Rebirth: L e R trocam o personagem também na lista de Técnicas (`field.c`), e as páginas Equipar e Técnicas mostram os botões e um ponto por personagem sob o nome.

- Compilação: motor no macOS, sem erros.
- Launcher, em cópia isolada: as mesmas 16 suítes do lote anterior, com os mesmos números, sem falhas.
- Gameplay pelo launcher no macOS, em cópia dos dados: a volta completa nos dois sentidos com três personagens (2,39:1 e 4:3) e com sete (2,39:1), nas duas páginas; a aba é mantida e, ao voltar, a lista marca o personagem certo. No Abalone, R não troca nada em Técnicas, como antes. Sem erros de script.
- Sem teste: a página de equipar da loja (mesmo desenho), aba vazia, botões remapeados, 16:9, Windows e Linux. Aprovação humana pendente.
- Próximo lote: ajustes depois do teste do usuário.

## Etiqueta preta em 4:3 no menu do Rebirth (28/12/2026, branch `feat/rebirth-barra-de-acao`)

O usuário apontou que, em 4:3, a etiqueta preta ("Arma", "Atributos") virava uma faixa até a borda da janela. Agora ela fica junto do conteúdo. As letras L e R também ficaram no centro das teclas.

- Compilação: motor no macOS, sem erros.
- Launcher, em cópia isolada: `rebirth/test_menu` 63 (1 nova; uma verificação que exigia a faixa até a borda foi trocada) e as outras 15 suítes do lote anterior, com os mesmos números, sem falhas.
- Gameplay pelo launcher no macOS, em cópia dos dados: menu principal e Equipar em 4:3 e em 2,39:1, sem erros de script.
- Sem teste: 16:9, a escolha do modo de batalha (usa a mesma etiqueta), Windows e Linux. Aprovação humana pendente.
- Próximo lote: ajustes depois do teste do usuário.

## Pausa, diálogos e menu do app no Rebirth (28/12/2026, branch `feat/rebirth-barra-de-acao`)

A pedido do usuário, só no tema Rebirth: o que foi feito no menu do jogo (medalhão, órbitas e feixe com pulso) passou para a pausa e para o menu do app, e os diálogos foram refeitos. Detalhes em `docs/REBIRTH_MENU.md`.

- Só o launcher mudou; o motor é o mesmo.
- Launcher, em cópia isolada: `rebirth/test_janela` 21 (7 novas; duas expectativas de cor trocadas), `rebirth/test_inicio` 15 (2 novas) e as outras 14 suítes do lote anterior, com os mesmos números, sem falhas. `test_estado_pausa` 68, sem falhas.
- Uso pelo launcher no macOS, em cópia dos dados: pausa real com Start, Salvar estado, Encerrar partida, menu do app e Configurações, na janela larga; e em 4:3 com o texto em 125%. No Abalone, pausa, diálogo e menu aparecem como antes. Sem erros de script.
- Sem teste: `test_ui_abalone` (precisa de sessões gravadas que não estão aqui), Madrepérola e Time Egg em uso, a tela de Jogar, controle, inglês, Windows e Linux. Aprovação humana pendente.
- Próximo lote: ajustes depois do teste do usuário.

## Arte da tela inicial no Rebirth (28/12/2026, branch `feat/rebirth-barra-de-acao`)

A pedido do usuário, a tela inicial do app no tema Rebirth ganhou a arte que ele forneceu, no lugar das três figuras: `fundos/menu_rebirth_inicio.jpg`, 1938x811. É imagem gerada: o arquivo original traz a assinatura C2PA da OpenAI. Não vem da ROM nem de material comercial.

- Só o launcher mudou. Configurações, partida pausada e os outros temas ficam como estavam.
- Launcher, em cópia isolada: `rebirth/test_inicio` 19 (4 novas) e as outras 15 suítes do lote anterior, com os mesmos números, sem falhas.
- Capturas no macOS em 2,39:1, 16:9 e 4:3, e com a partida pausada. Em 4:3 o corte deixa a Lucca quase toda fora.
- Sem teste: pacote exportado, Windows e Linux. Aprovação humana pendente.
- Próximo lote: ajustes depois do teste do usuário.

## Tela de Jogar no Rebirth e confirmação da interface moderna (28/12/2026, branch `feat/rebirth-barra-de-acao`)

A pedido do usuário. No Rebirth, a tela de Jogar passou a usar o feixe, os ícones e a letra clara do menu do jogo. Em todos os temas, desligar a "Interface moderna no jogo" agora pede confirmação: a opção tinha sido desligada sem querer e o tema sumiu de dentro da partida.

- Em todos os temas, o texto à direita na tela de Jogar diminui a letra quando não cabe; antes saía da caixa.
- Só o launcher mudou.
- Launcher, em cópia isolada: `rebirth/test_inicio` 25 (6 novas), `test_menu_octopath` 55 (2 novas) e as outras 15 suítes, com os mesmos números, sem falhas (17 no total, com `test_estado_pausa`).
- Capturas no macOS: Jogar, jogos salvos, importar e o diálogo, com texto em 100% e 125%, no Rebirth; Jogar e o diálogo na Madrepérola.
- Sem teste: `test_ui_abalone` (ajustado à confirmação, mas precisa de sessões gravadas que não estão aqui), Time Egg em uso, inglês em uso, controle, Windows e Linux. Aprovação humana pendente.
- Próximo lote: ajustes depois do teste do usuário.

## Junção da main `929fcac` (28/12/2026, branch `feat/rebirth-barra-de-acao`)

A pedido do usuário, para o PR #140. Um conflito, em `atualizar` (`abalone/project/menu.gd`): ficaram a largura das linhas da `main` (792 e 1112) e a do valor na tela de Jogar desta branch.

- Compilação: motor no macOS, sem erros.
- Teste sintético em C: `ct_te_janela_test` 10 e `ct_ui_menu_novo_test` 18, 1 e 2, sem falhas.
- Launcher, em cópia isolada: as 17 suítes do lote anterior, com os mesmos números, menos `rebirth/test_mundo`, que na `main` passou a 29, sem falhas.
- Uso pelo launcher no macOS, em cópia dos dados: Equipar, pausa, Salvar estado, menu do app e Configurações no Rebirth, sem erros de script.
- Sem teste: o modo sem placa de vídeo e o F3, que vieram da `main`, Windows e Linux. Aprovação humana pendente.
- Próximo lote: revisão do PR #140.

## Figuras próprias do tema Rebirth (28/12/2026, branch `feat/rebirth-barra-de-acao`)

A pedido do usuário, só no tema Rebirth: as sete figuras de corpo inteiro que ele forneceu entram no tema (`rebirth/corpo/`) e valem com o mod "Retratos e figuras novos" ligado ou desligado. São imagens geradas: os originais trazem a assinatura C2PA da OpenAI. Os rostos não mudaram.

- Compilação: motor no macOS, sem erros.
- Teste sintético em C: `ct_ui_falante_test` 16 e, no modo novo `figuras`, 2 (com as figuras do tema e sem o mod, os rostos do jogo continuam); ele não ligava por falta de um substituto, acrescentado aqui. `ct_ui_batalha_compacta_test`: classico 6, compacto 63, rebirth 63, abalone 60, timeegg 60, inimigos 16, derrotados 6 e equipe 8. `ct_te_janela_test` 10, `ct_ui_menu_novo_test` 18, 1 e 2. Sem falhas.
- Launcher, em cópia isolada: `rebirth/test_menu` 77 (as verificações da figura do mod deram lugar às do tema) e as outras 16 suítes, com os mesmos números, sem falhas.
- Gameplay pelo launcher no macOS, em cópia dos dados: menu principal e Equipar com o mod ligado e desligado, em 2,39:1 e em 4:3; Grupo e a troca com a reserva, com Ayla e Frog entrando no grupo. Sem erros de script. Em 4:3, a capa do Frog passa um pouco da borda direita da janela.
- Numa captura da troca, a janela saiu preta por dois quadros do roteiro; o mesmo roteiro, repetido duas vezes, não mostrou isso. Causa não encontrada.
- Sem teste: Frog e Magus lado a lado, a Loja, Windows e Linux. Aprovação humana pendente.
- Próximo lote: ajustes depois do teste do usuário.

## Figuras e rostos nítidos em janela grande, no Rebirth (28/12/2026, branch `feat/rebirth-barra-de-acao`)

O usuário apontou que a figura perdia qualidade no jogo. Causa: ela era reduzida para a medida do canvas (406 pixels de altura) e a janela, de 2794, a esticava quase 4 vezes. Agora figuras e rostos saem na resolução da tela.

- Só o launcher mudou.
- Launcher, em cópia isolada: `rebirth/test_menu` 79 (2 novas) e as outras 16 suítes, com os mesmos números, sem falhas.
- Gameplay pelo launcher no macOS, em cópia dos dados, em 6674x2794: a figura do Crono passou de 406 para 1493 pixels, o arquivo inteiro. Menu principal, Equipar e Grupo comparados com a versão anterior. O pior quadro ao abrir Grupo levou 64 ms. Ao mudar a janela para 1600x900, a figura foi refeita com 508.
- Sem teste: os rostos na luta, os rostos da Abalone e do Time Egg, que ainda usam a medida do canvas, Windows e Linux. Aprovação humana pendente.
- Próximo lote: ajustes depois do teste do usuário.

## Retratos nítidos em janela grande na Abalone, na Madrepérola e no Time Egg (28/12/2026, branch `feat/rebirth-barra-de-acao`)

A pedido do usuário: a correção do lote anterior nos outros temas. Retratos e figuras do mod, e os retratos do jogo sem ele, saem na resolução da tela (`_arte_tex` e `_rosto_tema`, em `ui_abalone.gd`). O recorte em disco e o do pé desfeito passaram a trabalhar nos bytes (`_recorte`).

- Só o launcher mudou. Posição e tamanho são os mesmos.
- Launcher, em cópia isolada: `test_retratos` 40 (2 novas) e as outras 16 suítes, com os mesmos números, sem falhas. O recorte novo foi comparado com o antigo em seis tamanhos: a transparência difere no máximo 1 em 255.
- Gameplay pelo launcher no macOS, em cópia dos dados, em 6674x2794: o retrato do mod passou de 238 para 384 pixels na Madrepérola e de 125 para 384 no Time Egg; 384 é o tamanho do arquivo. Sem o mod, Abalone e Time Egg com os retratos do jogo. O pior quadro ao abrir uma página levou 58 ms.
- Sem teste: `test_ui_abalone` (precisa de sessões gravadas que não estão aqui), loja, Dar nome, telas de salvar, Windows e Linux. Os ícones desses temas ainda usam a medida do canvas. Aprovação humana pendente.
- Próximo lote: ajustes depois do teste do usuário.

## Retratos do tema Rebirth embutidos (30/12/2026, branch `work/main-atual`)

A pedido do usuário, só no tema Rebirth: os oito retratos quadrados que ele forneceu (crono, marle, lucca, robo, frog, ayla, magus e epoch) entram no tema (`rebirth/rosto/`, WebP 384×384) e passam a ser o padrão, sem precisar do mod "Retratos e figuras novos". Prioridade: mod do jogador (quando ligado) sobre o tema, e o tema sobre o retrato do jogo. São imagens geradas pelo usuário.

Mudanças: `retratos.gd` ganhou `carregar_tema()` (lê os WebP embutidos — rostos de `rebirth/rosto/` e figuras de `rebirth/corpo/` — com os cantos arredondados, a cópia pequena do rostinho e as figuras, como `carregar()` do mod; o teto de 1024 px vale só para o rosto quadrado, pois as figuras de corpo são altas). `importar_rom.gd`: sem o mod, no tema Rebirth com a interface moderna, `retratos_imagens` vem de `carregar_tema()`, o que liga `TRS_UI_RETRATOS=1` e o motor passa a mandar o registro 6. `rebirth/personagens.gd`: as faces de batalha (`_rosto`) usam o rosto embutido do tema quando não há mod. Correção: `launcher_nativo.gd` passava a pasta de mods a `personagens.carregar()` sempre, então os rostos do mod instalado eram lidos mesmo com a opção desligada (as faces saíam do mod, não do tema); agora só passa a pasta com "Retratos e figuras novos" ligado.

- Compilação: motor no macOS (`TheRainbowShell`), sem erros.
- Teste em Godot (headless): `test_retratos` 40 checks, 0 falhas. `rebirth/test_menu` 84 checks, 5 falhas — as cinco ("pés na borda de baixo") são pré-existentes: aparecem igual no baseline sem estas mudanças (verificado com `git stash`), ligadas ao desenho das figuras de corpo fora da árvore de cena no headless, não aos rostos.
- Prova própria de `carregar_tema` (headless): 23 chaves (rosto:0–7, rostinho:0–7, corpo:0–6), 0 falhas; cada rosto quadrado, rostinho 128 px.
- Gameplay pelo launcher no macOS, em cópia dos dados, tema Rebirth sem o mod: a tela de Grupo mostra os retratos novos (Lucca de cabelo roxo, etc.), batendo com as figuras de corpo. Confirmado pelo usuário.
- Sem teste: faces de batalha (lista de técnica, faixa do nome, disco), os outros temas, Windows e Linux. O recorte do rosto (`ROSTO`/`OLHOS`) foi afinado para o enquadramento antigo; com os retratos novos pode pedir ajuste. Aprovação humana: tela de Grupo confirmada pelo usuário; o resto pendente.
- Próximo lote: figura do personagem na tela de equipamento (ajuste #18/#19).

## Cartão do personagem: HP/MP como o Menu Principal (30/12/2026, branch `work/main-atual`)

A pedido do usuário: nas telas de detalhe (Equipar, Técnicas, Status) a barra de HP/MP do cartão esticava pela largura toda e passava por cima da figura; o mesmo personagem ficava diferente da visão geral do Menu Principal, onde o cartão é estreito e a barra curta.

Causa, no motor: `rbCard` (`motor/src/menu_wide.c`) desenhava a tira e o gauge de HP/MP com a largura inteira do cartão (`tw`). Num cartão largo (detalhe, `w` grande) a barra ficava comprida; num estreito (visão geral) ficava curta. Correção: a tira/gauge de HP/MP agora é limitada a caber os números (`off + 43`), como no Menu Principal; o nome e a linha de EXP seguem usando a largura cheia. Só encurta quando passaria do limite, então os cartões estreitos da visão geral não mudam.

- Um arquivo: `motor/src/menu_wide.c`. Motor recompilado no macOS (`TheRainbowShell`), sem erros.
- Antes tentou-se cortar a barra no GDScript (`ui_abalone.gd`/`rebirth/personagens.gd`); ficou irregular e foi revertido — esses arquivos voltaram ao commit anterior (sem diff).
- Teste em Godot (headless): `rebirth/test_menu` 84 checks, 5 falhas (as mesmas pré-existentes dos "pés na borda de baixo"); `ui_abalone.gd` e `rebirth/personagens.gd` compilam.
- Gameplay pelo launcher no macOS, tema Rebirth, save local: o detalhe de Equipar e a troca de arma mostram HP/MP como pills curtos, terminando antes da figura (print enviado ao usuário). Técnicas usa o mesmo `rbCard` limitado. Confirmado pelo usuário.
- Observação: nomes/descrições de itens saíram em inglês no teste porque o motor de teste usa os dados da ROM base, sem o mod de texto PT-BR; não é mudança desta branch.
- Próximo lote: ajustes depois do teste do usuário.

## Cabeçalho de item/equipamento/técnica: título centrado no banner (30/12/2026, branch `work/main-atual`)

A pedido do usuário: o nome no cabeçalho (medalhão + banner escuro, ex. "Bolt Sword") nas telas de item, equipamento e técnica não ficava centrado verticalmente no banner.

Causa e medição: o banner `RB_NAME` tem 14 px de altura (y=9..23, centro 16) e o nome era desenhado em y=12 (equipamento, via `rbWorn`) ou y=11 (item/técnica). Medindo o pixel de uma captura do jogo (brilho por linha, banner vs texto), o centro visual do texto cai em `y + 4,87` em unidades do motor; portanto o valor que centra é y ≈ 11,13. Em y=12 o texto ficava ~0,9 abaixo do centro (baixo). Correção: o nome passa a y=11 nos três cabeçalhos (`motor/src/menu_wide.c`, `rbL1` de item/técnica e o `cy` do `rbWorn` do equipamento), com o banner mantido em 14 px. Centro do texto ≈ 15,87, praticamente no meio.

- Um arquivo: `motor/src/menu_wide.c`. Motor recompilado no macOS (`TheRainbowShell`), sem erros.
- Tentativas intermediárias (descer o texto, encurtar o banner para 13) pioraram e foram descartadas; a decisão veio da medição de pixel, não de palpite.
- Gameplay pelo launcher no macOS, tema Rebirth: cabeçalho de equipamento ("Bolt Sword") com o título centrado. Confirmado pelo usuário ("ficou perfeito").
- Sem teste: os cabeçalhos de item e técnica (mesma mudança, mesmo valor) e os outros temas; aprovação humana só do equipamento.
- Próximo lote: figura do personagem na tela de equipamento (#18/#19).

## Menu Rebirth: cenário do observatório atrás do grupo (30/12/2026, branch `work/main-atual`)

A pedido do produtor: pôr uma arte de fundo (observatório, piso com círculos) atrás do grupo no Menu principal do Rebirth, no lugar do fundo desenhado (mostradores de relógio), simulando que os personagens estão de pé no cenário.

- O fundo do menu do jogo vem de `ui_abalone.gd::_fundo_menu` → `MenuRebirth.fundo` (rebirth/menu.gd). Agora `fundo(ci, r, com_arte)` desenha a arte cobrindo o retângulo (cover-fit, centrada) quando há arquivo; sem arquivo, mantém o fundo desenhado. Só o menu do jogo passa `com_arte=true`; título e janelas de app (pausa/diálogos) seguem o fundo desenhado.
- `rebirth/design.gd::menu_fundo_texture(ultrawide)` carrega `fundos/menu_rebirth.{jpg,png}` ou, em janela ultrawide, `fundos/menu_rebirth_ultrawide.{jpg,png}` (user:// troca a do pacote), com cache; ultrawide sem arte cai na 16:9. A escolha é por proporção: `r.size.x > r.size.y * 2.1`.
- Assets: `fundos/menu_rebirth.jpg` (1920×1080, 16:9) e `fundos/menu_rebirth_ultrawide.jpg` (2580×1080, 21:9), gerados das artes do produtor. Arte própria/gerada pelo produtor, não de outro jogo.
- Compila limpo (design.gd, menu.gd, ui_abalone.gd); `rebirth/test_menu` 84 checks, 5 falhas (as mesmas pré-existentes dos "pés na borda", sem regressão).
- Gameplay no macOS (janela 16:9): a arte aparece atrás do grupo no Menu principal, pés no piso, menu e números HP/MP legíveis (print enviado ao produtor). A seleção ultrawide não foi testada ao vivo (sem janela 21:9); a 16:9 está confirmada.
- Próximo lote: a definir.

## Menu Rebirth: cenário por tela + transição com fade e zoom (30/12/2026, branch `work/main-atual`)

A pedido do produtor: cada tela do menu Rebirth com seu cenário, e uma transição ao trocar de tela.

- Motor avisa a tela ao host: novo `CT_UI_ARTE_FUNDO` (ct_ui.h); `CtMenuWideRender` emite `CtUiMArte(…, CT_UI_ARTE_FUNDO, s->screen, 0)` na entrada do menu Rebirth (menu_wide.c). Não desenha arte — é só a dica da cena.
- Host (`ui_abalone.gd`): `_cena_fundo()` lê a dica (t==6, a==2, v1=screen) e mapeia 1→"equip", 3→"tecnicas", resto→padrão; o registro-dica não é desenhado como arte. `design.gd::menu_fundo_texture(ultrawide, cena)` carrega `fundos/menu_rebirth[_cena][_ultrawide].{jpg,png}`, com cache e fallback (cena→padrão, ultrawide→16:9).
- Transição (crossfade + zoom), em `_process`/`_fundo_menu`: ao mudar de tela, o cenário antigo esmaece (escala 1.0→1.06) e o novo entra (zoom 1.10→1.0), ambos ancorados no lado da cena — Equipar/padrão à esquerda, Técnicas à direita (`_pivo_cena`). Curva suave (smoothstep), 0,28s. Fora do menu não anima.
- Assets: `menu_rebirth_equip.jpg`/`_ultrawide` e `menu_rebirth_tecnicas.jpg`/`_ultrawide` (16:9 1920×1080, ultrawide ~2580×1080), das artes do produtor.
- Compila limpo (design.gd, menu.gd, ui_abalone.gd); motor builda; `rebirth/test_menu` 84 checks, 5 falhas (as mesmas pré-existentes dos "pés na borda", sem regressão).
- Validação ao vivo: o menu principal com o observatório foi confirmado em print; Equipar, Técnicas e a transição NÃO foram validados ao vivo (daqui não dá pra navegar no jogo: a tecla cai no terminal/editor com 2 processos Godot). Pendente o teste do produtor.
- Observado (bug separado, não desta leva): trocar o grupo no menu Grupo não troca os sprites no overworld — os dados em 0x2980 mudam, mas o gráfico dos personagens não recarrega (só a tela de troca de ponto-de-save recarrega). Fica como próxima tarefa.
- Próximo lote: investigar o reload de sprite do Grupo (field.c), com proposta e teste do produtor.

## HUD de batalha Rebirth: barras com profundidade, rastro de dano e poeira de estrelas (30/12/2026, branch `work/main-atual`)

A pedido do produtor (referência FF7R, em vetor próprio): enriquecer os cartões da equipe na batalha, que estavam simples.

- Barras de HP/MP com profundidade (`combate.gd::_vidro`): sombra solta, trilho em degradê, enchimento, brilho de vidro no topo, sombra interna embaixo e contorno. Mais grossas (altura 1→2 no motor). Só na batalha (`rico`); o menu mantém a barra lisa de antes (menu usa `MenuRebirth.painel`, renderizador à parte).
- Rastro de dano no HP: barra vermelha que fica onde o HP estava e esvazia até o novo valor. Reusa a drenagem já existente do rastro de inimigo (`g_foe`, FB_HOLD/FB_DRAIN), espelhada para a equipe (`g_partyHp`, PB_HOLD=30, PB_DRAIN=45). O motor emite o HP por `CtUiHpGauge` (novo), que grava o rastro em `r->b`; o host desenha a banda.
- Números de HP/MP junto do rótulo (à esquerda), campo de 3 dígitos no HP (máx 999) e 2 no MP.
- Poeira de estrelas no fundo azul do cartão ativo (`combate.gd::_pontos`): pontinhos miúdos que derivam devagar para a direita, sobem/descem de leve e cintilam, somem nas pontas. Só na batalha. Sem a linha de varredura.
- Sem ATB segmentado (decisão do produtor).
- Compila (motor + GDScript); `rebirth/test_combate` 60 checks, 5 falhas e `rebirth/test_menu` 84 checks, 5 falhas — as mesmas pré-existentes (retrato / pés na borda), confirmadas por stash, sem regressão.
- Validação ao vivo: produtor aprovou em print (barras, rastro, pontinhos e menu intacto).
- Próximo lote: bug do Grupo (reload de sprite no overworld, field.c).

## HUD de batalha Rebirth: rótulo de acerto crítico e números com sombra (30/12/2026, branch `work/main-atual`)

A pedido do produtor (referência FF7R): mostrar "Crítico/Critical" sobre o número quando o dano é crítico, e os números de dano em branco com sombra.

- Motor marca o acerto crítico no popup de dano (`CtFxPopup.crit`, de `h->actCrit` — crítico de físico de PC, battle_crit.md) em `battleSpawnPopup`. Quando crítico, `field.c` emite o número com um marcador (`CtUiBattlePopup` kind 3, cor LOW) e um rótulo "Crítico/Critical" acima (`CtUiBattleCritico`, cor WARN), com a palavra traduzida pelo motor (PT/EN).
- Só no tema Rebirth: o host Rebirth (`_numero_rebirth` + `combate.gd::critico`) desenha o rótulo; os temas claros (`_numero_claro`) descartam o registro WARN. O Original usa os números-sprite da ROM, intacto.
- Números de dano e "Errou" em branco com sombra preta (antes vermelho/cinza); "Errou" menor que os números. O rótulo "Crítico" usa a mesma sombra e tamanho reduzido; o número crítico é igual ao dano normal (branco+sombra).
- Compila (motor + GDScript); `rebirth/test_combate` 60 checks, 5 falhas pré-existentes (retrato), sem regressão.
- Validação ao vivo: produtor aprovou em print (crítico 550 com "Crítico" branco e sombra).
- Próximo lote: bug do Grupo (reload de sprite no overworld, field.c).

## Rebirth: fonte própria tipo Optima (Marcellus) (30/12/2026, branch `work/main-atual`)

A pedido do produtor (FF7R usa algo parecido com Optima): dar ao Rebirth uma fonte própria, como os outros temas já têm.

- `_fonte()` passa a carregar Marcellus (`res://abalone_ui/Marcellus-Regular.ttf`) quando o tema é Rebirth, com algarismos alinhados e de largura igual (lnum/tnum) e fallback na fonte padrão. Vale em menu, diálogo, mapa e HUD de batalha.
- Marcellus é OFL e já estava no repositório (tema Abalone); nada de fonte comercial. As .ttf da Optima enviadas (comercial, Linotype) não foram usadas nem copiadas.
- Compila (GDScript); motor não muda.
- Validação ao vivo: produtor aprovou em jogo.
- Próximo lote: bug do Grupo (reload de sprite no overworld, field.c).

## Limpeza: rastro de dano sai do motor para o host Rebirth (30/12/2026, branch `work/main-atual`)

A pedido do produtor (não sujar o motor com coisas do Rebirth): mover para o `rebirth/` o que era específico do tema.

- Rastro de dano do HP removido do motor (`g_partyHp`, `PB_HOLD/PB_DRAIN`, `CtUiHpGauge` def+decl). Passou a ser do host: `ui_abalone.gd::_rastro_dano` guarda a fração de pouco atrás por assento (chave = y do card), segura e drena, e `combate.gd` desenha a banda. O motor volta a emitir o HP por `CtUiGauge` simples.
- Marcador de número crítico (kind 3 / cor LOW) removido: era código morto desde que o número crítico voltou ao estilo de dano normal; ninguém lia `r["b"] == 6`.
- Provado por grep que o removido era só do Rebirth ou morto: `CtUiHpGauge` sem chamadores; os outros layouts (`fixedCards`, `compactCards`) sempre usaram `CtUiGauge`; nenhum leitor de `b==6`. Original, Abalone, Madrepérola e Time Egg: intocados.
- Permanece no motor por ser estado/i18n genérico (não "Rebirth"): o flag de crítico (`actCrit`) e a palavra "Crítico/Critical" (como o "Miss", via `sis`), já que o host não tem i18n em jogo; o layout por-tema `rebirthCards` (pré-existente).
- Validação: motor e GDScript compilam; `rebirth/test_combate` 60 checks, 5 falhas pré-existentes (retrato), sem regressão. Produtor aprovou a separação e o commit. É refactor sem mudança visual pretendida; a confirmação ao vivo (levar dano para ver a barra vermelha animar) ainda depende do F5 do produtor.
- Próximo lote: bug do Grupo (reload de sprite no overworld, field.c).

## Loja: aba selecionada no formato hexagonal, sem o retângulo (30/12/2026, branch `work/main-atual`)

O produtor pediu para tirar o retângulo azul da aba escolhida da loja e manter o efeito azul no mesmo formato do botão preto.

- Motor (`menu_wide.c`): novo kind Rebirth `RB_TAB_ON = 22` ("aba selecionada"), ao lado dos kinds Rebirth já existentes (RB_BEAM..RB_DOT_ON). Em `rebirthShop` a aba ligada passa a emitir `RB_TAB_ON` em vez de `CT_UI_P_SELECT`; o motor só diz "esta aba está selecionada", o host decide a aparência.
- Host (`rebirth/menu.gd`): kind 22 desenha a mesma etiqueta hexagonal da aba (função `_etiqueta_sel`), agora preenchida em azul com degradê vertical, halo e borda clara, em vez do retângulo. O `CT_UI_P_SELECT` genérico (linhas da lista, etc.) não muda.
- Só afeta as abas da loja (Comprar / Vender / Equipar o grupo). Nenhum outro tema é tocado.
- Validação: `menu.gd` compila (`--check-only` limpo), motor builda. Confirmação visual ao vivo (loja) depende do F5 do produtor.
- Próximo lote: bug do Grupo (reload de sprite no overworld, field.c).

## Exploração: HUD não sobe mais no worldmap (30/12/2026, branch `work/main-atual`)

O produtor notou que a barra de HP e o botão Menu ficavam mais para cima no worldmap do que no mapa normal.

- Causa: a HUD de campo (`rebirth/campo.gd`) ancorava a base num y fixo de 205 px de jogo. O worldmap tem 240 linhas (o motor manda `logH=240`, em `present.c`/`world.c`), o campo normal tem 224. Com a imagem preenchendo a tela, 205 é uma fração menor de 240 do que de 224, então a HUD subia ~16 px no worldmap.
- Correção: a base passa a acompanhar a altura do quadro — `_base() = altura - RECUO` (RECUO = 19 = 224 - 205). No campo (224) continua 205; no worldmap (240) vira 221, mantendo a mesma distância da borda de baixo nos dois. Só o host muda; o motor não.
- `linha_livre` ganhou um parâmetro `base_y` com padrão `BASE`, para o teste seguir valendo e o caso real passar a base dinâmica.
- Validação: `campo.gd` compila; `rebirth/test_campo` 16 verificações, 0 falhas (2 novas cobrindo a base em 224 e em 240). Confirmação ao vivo (comparar worldmap e campo) depende do F5 do produtor.
- Próximo lote: bug do Grupo (reload de sprite no overworld, field.c).

## Worldmap: o placard do ano ("1000 d.C.") acima do botão Menu (30/12/2026, branch `work/main-atual`)

O produtor pediu que o "1000 d.C." fique acima do botão Menu, não abaixo.

- Causa: `rebirth/campo.gd::linha_livre` subia o botão Menu para cima de qualquer painel do canto de baixo à esquerda (incluindo o placard do ano, que o motor emite como um CT_UI_P_BANNER em y ~184). Resultado: Menu acima do ano.
- Correção: o botão só sobe quando o painel desce até a altura dele (`y >= base - 13`). O placard do ano fica em y ~184, mais alto que a base (221 no worldmap), então não empurra: o botão fica na base e o ano acima. O nome de um lugar, que desce até a altura do botão, continua subindo o botão para não se sobrepor.
- Validação: `campo.gd` compila; `rebirth/test_campo` 18 verificações, 0 falhas (2 novas: o placard do ano não empurra; um nome de lugar baixo ainda empurra). Confirmação ao vivo depende do F5 do produtor.
- Próximo lote: bug do Grupo (reload de sprite no overworld, field.c).

## Worldmap: o botão Menu desce para baixo do placard do ano (correção de rumo, 30/12/2026, branch `work/main-atual`)

A tentativa anterior (placard acima do Menu) não mudou nada em jogo. Investigando a fundo o motor: o quadro do worldmap **também tem 224 linhas** (todo caminho de `hostUpload` usa `CAMH = 224`; o `logH` é sempre 224, campo e mundo). Ou seja, a hipótese de "o mundo tem 240 linhas" estava errada, e o fix de "base segue a altura" (commit `2730456`) é defensivo e não tinha efeito (224 = 224). O ajuste de limiar do `linha_livre` (commit `b6b2b7e`) também não mudou o caso do placard.

Causa real: o placard do ano é um `CT_UI_P_BANNER` no canto de baixo à esquerda (y ~192, altura ~16-18), e `linha_livre` subia o botão Menu para cima dele. Como a base (205) cai dentro do placard, para o ano ficar acima o botão tem de ir para BAIXO do placard.

- Correção: `linha_livre` passa a DESCER o botão para logo abaixo do painel do canto (o painel — "1000 d.C." ou o nome de um lugar — fica acima do botão). Só sobe o botão se o painel for até o fundo e não houver espaço embaixo. No campo normal (sem placard) o botão fica na base, como antes.
- Nota honesta: o commit `2730456` (base segue a altura) fica como código defensivo, sem efeito hoje; a afirmação daquele relatório de que corrigia a HUD "subindo" no worldmap não se confirmou — a altura é 224 nos dois. O que estava alto era só o botão Menu (subido pelo `linha_livre`), agora resolvido.
- Validação: `campo.gd` compila; `rebirth/test_campo` 18 verificações, 0 falhas (cobrem: botão na base sem painel; painel no canto desce o botão para 219; painel bem acima não mexe; painel à direita não mexe; painel até o fundo sobe o botão). Confirmação ao vivo depende do F5 do produtor.
- Próximo lote: bug do Grupo (reload de sprite no overworld, field.c).

## Worldmap: revertido para o estado original, a pedido do produtor (30/12/2026, branch `work/main-atual`)

O produtor pediu para desfazer as alterações do worldmap e deixar como estava. `rebirth/campo.gd` e `rebirth/test_campo.gd` foram restaurados ao estado anterior (commit `6418f9e`), desfazendo os três ajustes (`2730456` base segue altura, `b6b2b7e` limiar do placard, `967541c` botão abaixo do placard). O botão Menu volta a subir para cima do placard do ano, como era antes.

- Validação: `rebirth/test_campo` 14 verificações, 0 falhas (volta ao conjunto original).
- Próximo lote: bug do Grupo (reload de sprite no overworld, field.c).

## Descrições de equipamento e técnica em português (30/12/2026, branch `work/main-atual`)

O produtor relatou que, com a tradução selecionada via mod, os nomes de itens e técnicas aparecem em português, mas as descrições de equipamentos e técnicas continuam em inglês.

- Causa: a tradução é por tabela do jogador (TRSTXT/1, `CtTextoJogo`), carregada pelo mod em `CT_TEXTO_JOGO`. Os NOMES já consultavam essa tabela por id (`CtTextoJogo(CT_TXT_ITEM/TECNICA, id)`, em `ct_ui_b.c` e `field.c`). As DESCRIÇÕES, porém, só passavam por `mDesc` em `menu.c`, que lê o texto do ROM (inglês) via `CtRomViewMenuDesc`/`ctItemDesc`/`ctTechDesc` e nunca consultava a tabela do jogador. O mapa inglês→PT que cobriria as descrições só é montado em build `CT_DATAFREE` (macro `TJ_TABELAS`), que não é o build normal — mas as respostas por id da tabela valem em qualquer build.
- Correção (`motor/src/menu.c`): novo helper `mDescPt(kind, id)` devolve a descrição traduzida (UTF-8) por id (`CT_TXT_DESC_ITEM`/`CT_TXT_DESC_TECNICA`), ou NULL se o mod não traduziu aquele id. Os três getters que alimentam os temas (`CtMenuDescText` para técnica, `mItemDesc` para a loja/itens e `CtMenuEquipDesc` para equipamento) passam a consultar `mDescPt` primeiro e só caem no texto do ROM quando não há tradução. A escrita é cópia direta do UTF-8, sem o decode VWF byte a byte (que corromperia acentos).
- Validação: `python3 motor/tools/build.py TheRainbowShell` compila (menu.c recompilado, binário atualizado). `build/TheRainbowShell.exe --assets ct_assets.dat --desctest` sem `CT_TEXTO_JOGO` mantém o inglês do ROM (regressão `menu-item-descriptions-from-rom` intacta: "Restores 50 HP", "Speed +1"). Com um TRSTXT sintético (`DESC_ITEM 0xBD` e `0x95`), os ids traduzidos saem em português ("Cura o veneno do grupo", "Força +2…" com acentos UTF-8 preservados) e os ids não traduzidos (0x96/0x98) seguem no inglês do ROM — fallback correto, sem regressão. Não foi usado dado real de mod; o fixture é sintético e fica fora do Git. Confirmação ao vivo depende do F5 do produtor com o mod de tradução ativo.
- Próximo lote: bug do Grupo (reload de sprite no overworld, field.c).

## Nomes de itens e técnicas em português no menu Abalone/Rebirth (30/12/2026, branch `work/main-atual`)

Correção do diagnóstico anterior: as capturas do produtor (menu de técnicas e tela de equipamento no tema Rebirth, com Idioma = Português e "Nomes originais" = Desligado) mostram que **os nomes também saíam em inglês** (Cyclone, Slash, Wood Sword, Hide Cap…), não só as descrições. Os rótulos da interface (Ataque, Simples, Custo) estão em português porque são traduzidos pelo host (`interface_language.gd`, TranslationServer) — isso é independente da tabela de texto do jogo do motor.

- Causa: no build normal (sem `CT_DATAFREE`), a única via de tradução de nomes/descrições de item e técnica é por id (`CtTextoJogo`), como o próprio motor documenta ("the by-id answers still work"). A batalha e o campo já usavam por id (`CtUiBattlePartySkill`, `field.c`), mas o menu (`CtMenuItemName`/`CtMenuTechName`) só decodificava o nome do ROM (inglês) e nunca consultava a tabela do jogador.
- Correção (`motor/src/menu.c`): `CtMenuItemName` passa a preferir `CtTextoJogo(CT_TXT_ITEM, id)` e `CtMenuTechName` a preferir `CtTextoJogo(CT_TXT_TECNICA, id)`, caindo no nome do ROM quando não há tradução. Quando "Nomes originais" está ligado, o host define `CT_TEXTO_MANTER=ITEM,TECNICA,INIMIGO,LUGAR`, o loader pula essas categorias e o por id devolve NULL — ou seja, os nomes voltam ao original em inglês, exatamente como a opção promete. Junto com o lote anterior (descrições), todo o texto de item/técnica do menu passa a usar a tabela do jogador.
- Dependência: a tabela só carrega se o mod de tradução (idioma_textos_jogo) estiver ativo — é ele que define `CT_TEXTO_JOGO` (`mods_nativo.gd`). Com o mod ativo, o motor carrega a tabela e o por id responde.
- Validação: `python3 motor/tools/build.py TheRainbowShell` compila. `--desctest` sem `CT_TEXTO_JOGO` mantém o inglês do ROM (regressão intacta) e com a tabela devolve o português. Um TRSTXT sintético com linhas `ITEM`, `TECNICA`, `DESC_ITEM` e `DESC_TECNICA` carrega as quatro categorias ("4 textos do jogo carregados, 0 recusadas") — o mesmo `g_txt`/`CtTextoJogo` que `CtMenuItemName`/`CtMenuTechName` agora consultam. Não foi usado dado real de mod; fixture sintético fora do Git. Confirmação ao vivo depende do F5 do produtor com o mod de tradução ligado; se ainda sair em inglês, o mod não está ativando `CT_TEXTO_JOGO` e o próximo passo é o host (ativação do mod), não o motor.
- Próximo lote: bug do Grupo (reload de sprite no overworld, field.c).

## Acentos nos nomes traduzidos do menu Rebirth (30/12/2026, branch `work/main-atual`)

Com o motor rebuildado, o produtor viu a descrição "Restaura 50 HP" em português (a tradução por id funcionou), mas o nome do item saiu como "TÃ´nico" — mojibake de "Tônico". O `ô` (UTF-8 0xC3 0xB4) foi desenhado byte a byte.

- Causa: os nomes do menu wide são emitidos por `rbL1`, que chama `toLatin1(s, game=1)`. O modo `game=1` trata a string como texto do ROM (códigos CT), não UTF-8: os bytes 0xC0+ do UTF-8 eram copiados crus e depois reexpandidos por `uiUtf8`, virando dois glifos (Ã + ´). As descrições não sofrem porque passam por `CtUiDescLine`, que anda por caractere UTF-8 inteiro.
- Correção (`motor/src/menu_wide.c`, `rbL1`): se a string tem algum byte 0xC0+ (lead de UTF-8), ela vai pelo caminho `game=0`, que decodifica UTF-8. O texto do ROM nunca tem bytes 0xC0+ (o `mMapName` só emite ASCII e os códigos CT 0x80-0x9F), então nomes em inglês seguem idênticos; só os nomes traduzidos trocam de caminho.
- Validação: prova isolada com as mesmas `toLatin1`/`uiUtf8`/`rbL1`: "Tônico" (UTF-8) sai "Tônico" (bytes 54 C3 B4 6E 69 63 6F, sem mojibake), "Tonic" (ASCII do ROM) sai inalterado e "Força +2" preserva o acento. Binário do jogo (`build/motor`, CT_DATAFREE) e o de dev (`motor/build`) recompilados. Confirmação ao vivo depende do F5 do produtor.
- Próximo lote: bug do Grupo (reload de sprite no overworld, field.c).

## Cenário da tela de Ajustes no Rebirth (30/12/2026, branch `work/main-atual`)

O produtor pediu, como já havia sido feito para Equipamento e Técnicas, um cenário de fundo próprio para a tela de Ajustes no tema Rebirth, com a arte que ele forneceu (o emblema do relógio sobre azul claro, versões 16:9 e ultrawide).

- Como funciona: o motor emite a dica da cena (`CtUiMArte(..., CT_UI_ARTE_FUNDO, s->screen, 0)` em `menu_wide.c`), e o host (`ui_abalone.gd::_cena_fundo`) traduz o número da tela em um nome de cenário, carregado por `rebirth/design.gd::menu_fundo_texture` de `fundos/menu_rebirth_<cena>[_ultrawide].jpg`. A tela de Ajustes é a `screen 4` (tabela `page[]` do `menu_wide.c`: índice 4 = `rebirthConfig`).
- Mudança (host, sem motor): `_cena_fundo` passa a mapear `4 -> "ajustes"`. Dois fundos novos, convertidos da arte do produtor (webp) para JPG nas mesmas dimensões dos outros cenários: `fundos/menu_rebirth_ajustes.jpg` (1920x1080) e `fundos/menu_rebirth_ajustes_ultrawide.jpg` (2580x1088), com os `.import` gerados pelo Godot. O zoom da transição fica no padrão (à esquerda), como Equipar.
- Validação: `ui_abalone.gd` compila (`--check-only`, exit 0); `rebirth/test_menu` 84 verificações, 5 falhas — as mesmas 5 pré-existentes de "pés na borda de baixo" (figuras do corpo), nenhuma nova. Confirmação ao vivo depende do F5 do produtor.
- Próximo lote: bug do Grupo (reload de sprite no overworld, field.c).
