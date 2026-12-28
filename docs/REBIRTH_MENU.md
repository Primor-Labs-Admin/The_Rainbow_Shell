# Menu do tema Rebirth

Todo o desenho é vetorial e próprio; nenhuma imagem de outro jogo entra no projeto. Abalone e Madrepérola não mudam.

## O que muda

Em tela larga (a versão 4:3 está mais abaixo):

- **Janela inteira**: o menu é montado na largura da janela, até 544 pontos por 224 (cerca de 2,43:1), e não na da imagem do jogo. O app publica o formato da área de apresentação em `ui-janela`, na sessão integrada: nove bytes, `TRSJ1` e a largura × 1000 ÷ altura em quatro algarismos (1000 a 6000), regravado quando a janela muda. O motor o lê em `CtTeUiJanela` e alarga a página em `CtMenuWideFill`. Só vale no Rebirth; sem o registro, o menu fica na largura da imagem. O campo e a luta continuam na proporção escolhida.
- **Quadrados** (`rebirth/luzes.gd`): com o rosto de alguém no título, saem dele doze quadrados em fio, cada um maior e mais girado, até ficar em losango. Abrem em menos de um segundo e ficam parados, por trás dos painéis; nas outras páginas ficam as órbitas.
- **Faixa lateral** (`_lateral` e `corte`, em `rebirth/menu.gd`): o azul clareia até um corte inclinado e, por fora dele, sobra uma fatia transparente que estreita no meio e abre embaixo. A pausa e a tela inicial usam a mesma.
- **Luzes** (`rebirth/luzes.gd`): as órbitas e estrelas atrás do título, as órbitas dentro da linha escolhida de qualquer lista e o feixe da opção escolhida (a cada 2 segundos o ícone acende, o feixe clareia e um aro sai dele, cresce e some) se movem numa camada à parte, entre os painéis e as letras. Com efeitos reduzidos ficam paradas; fora do menu não gastam nada. Painéis próprios da página: 10 feixe, 11 mostrador do título, 12 medalhão, 13 disco da ação, 14 etiqueta de duas pontas, 15 faixa do nome, 16 disco preto de uma peça, 17 arco de luz, 18 linha azul, 19 tecla, 20 ponto, 21 ponto aceso. Ícones: 5B frasco, 5C chave, 5D usar, 5E ordenar, 5F equipar, 7C técnica, 7D ajustes, 7E grupo, 7F salvar. O rosto redondo é `E800 | lado << 4 | 8 se aceso | personagem`.
- **Peças**: a faixa lateral é azul cheia, com corte inclinado à direita e losangos em fio; a etiqueta preta que nasce em x = 0 sai reta da borda da janela, com ponta só à direita e um fio que a repete. Os sete atributos, ataque, defesa, tempo e ouro têm ícones vetoriais (códigos 50 a 5A). A tela inicial, a pausa e o mapa usam as mesmas peças.
- **Menu principal**: faixa azul à esquerda com as opções em lista vertical, cada uma com um losango; a escolhida mostra o próprio ícone num aro, sobre um feixe de luz que nasce na borda da janela. Atrás do título, um mostrador aceso e o traço que vem da borda. O grupo de pé na cena com um cartão por personagem, e o rodapé com a dica, o tempo e o ouro. Numa janela mais larga que a imagem, a faixa e o rodapé seguem até a borda esquerda. Equipar mostra os atributos do personagem e Itens mostra a prévia da bolsa.
- **Títulos**: em "Menu principal", a primeira letra fica no meio do círculo, na coluna dos ícones das opções; Equipar, Itens, Técnicas, Ajustes, Grupo e Salvar (e Carregar) têm o ícone da opção num medalhão ao lado do nome.
- **Etiquetas da lateral**: nascem na borda da janela; se a janela é mais larga que a imagem (4:3), ficam junto do conteúdo, com os cantos cortados, em vez de se esticar até a borda.
- **Troca de personagem**: em Equipar (nas quatro peças) e em Técnicas (na lista), L e R passam para o personagem anterior e o seguinte, com a volta. Sob o nome ficam os dois botões e um ponto por personagem, o da página aceso. Em Equipar a troca é a do jogo; em Técnicas só existe neste tema e mantém a aba (se estiver vazia, vai para a próxima com técnicas). Na lista de peças, onde L e R viram a página como no jogo, e na escolha do alvo, ficam só os pontos.
- **Itens**: o título "Inventário" (`menu.rebirth.inventario`) ao lado de um medalhão com o frasco; abaixo, as duas ações do jogo, Usar/Mover e Ordenar, cada uma com um ícone (a escolhida num disco azul); a lista sob a etiqueta "Itens", em linhas prateadas com o ícone do tipo à esquerda e a quantidade em azul. À direita, o medalhão, o nome do item e a descrição. O jogo não tem abas de categoria, então a página não as tem. Ao usar um item a página continua a mesma: o alvo é marcado no grupo, o número recuperado aparece sobre ele e o PV muda ali.

- **Equipar**: três passos, com os atributos sempre no mesmo lugar, embaixo à esquerda. Primeiro, o grupo inteiro em lista, cada um com o rosto num disco (sem os retratos, um losango); o escolhido fica sobre o feixe de luz. Depois, o rosto e o nome no título, a etiqueta com o tipo da peça e as quatro peças vestidas em discos. Nos dois, as peças também aparecem num arco de luz ao lado do personagem. Ao abrir uma peça, a lista das que servem, quatro por vez, e à direita o nome, a descrição e a peça em uso. Cada atributo que mudaria mostra o valor atual e o novo: azul quando sobe, lilás quando desce. A Loja usa a mesma página para equipar.
- **Técnicas**: o grupo em lista, igual ao de Equipar, com as técnicas de quem está escolhido embaixo e o personagem grande ao lado. Dentro, o rosto e o nome no título, as três abas (Simples, Duplas, Triplas; só neste tema, esquerda e direita trocam de aba também com a lista aberta, e a aba vazia é pulada) e as técnicas em linhas azuis, com a estrela nas mágicas e o custo em MP; à direita, o nome, a descrição, quem executa e quanto cada um gasta. A que falta aprender fica numa faixa escura.

Com a reserva disponível, a lista de personagens rola de três em três linhas visíveis, com barra lateral.

- **Grupo**: os três do grupo em linhas altas, com PV, PM, ataque e defesa, e o grupo de pé ao lado. Quem foi escolhido para a troca fica aceso numa faixa escura; quem a história prende no grupo fica apagado. A troca com a reserva (a tela que o jogo abre à parte) usa duas colunas, "No grupo" e "Reserva", com todos os reservas à vista e o personagem apontado grande à direita. No app ela abre com o botão L sozinho (tecla D no teclado padrão), no mapa ou num lugar em que se pode andar, depois do ponto da história em que o jogo libera a troca; o Y do jogo original aqui abre o menu.
- **Salvar e Carregar**: os três jogos salvos à esquerda, com capítulo, líder, nível e data. À direita, a época, o tempo, o ouro, quantas vezes foi salvo e o grupo guardado naquele jogo, com PV e PM de lá. A pergunta antes de substituir ocupa o lugar do grupo. Carregar tem também "Novo Jogo". Com as páginas de saves ligadas, esquerda e direita trocam de página, que aparece ao lado do título.

- **Loja**: "Comprar", "Vender" e "Equipar o grupo" no alto, com a lista embaixo (já à vista antes de abrir). O que o ouro não paga fica numa faixa escura. À direita, nome, descrição, quantos há na bolsa e quantos estão equipados. Um equipamento mostra o ataque e a defesa de cada personagem antes e depois; os demais itens mostram o grupo. A quantidade tem painel próprio, com preço, total e o ouro que sobra. "Equipar o grupo" usa a página Equipar. Só nesta disposição, cima e baixo percorrem os personagens dali, e cima no primeiro volta para "Comprar" ou "Vender".

- **Ajustes**: uma lista com os onze ajustes do jogo e o valor de cada um. Cima e baixo escolhem, esquerda e direita mudam (A = direita). À direita ficam a explicação do ajuste e o mapa dos botões. Em Controles, A abre a troca de botões (o antigo e o novo aparecem lado a lado até confirmar) e esquerda volta ao padrão. Os valores são os da máquina original, gravados no mesmo lugar (`CtMenuConfigFrameList`).
- **Modo de batalha e Nome** (telas de um jogo novo; a do nome também quando alguém entra no grupo): o modo é uma lista de duas opções com a explicação embaixo; o nome tem cinco casas, a instrução e o teclado do jogo. Ao lado fica a imagem do personagem ou, sem ela, o retrato do jogo. As letras não passam pela tradução.
- **Minimapa** (`rebirth/mapa.gd`): um mostrador redondo no alto à direita, com o jogador no centro e o norte em cima. F7 amplia para o mapa inteiro e, de novo, esconde. Aparece o terreno de verdade (terra, mar, estradas, cidades) por onde o jogador passou e três áreas à volta, menos do que a tela original mostra dali; o resto fica sob uma névoa cheia. O app o desenha a partir do registro 6 do TUI1; nos outros temas o motor continua pintando o dele no quadro.

No menu 4:3, as páginas são as mesmas, em versão estreita: o quadro do menu passa a ter 298 × 224 pontos quadrados (4:3) e volta a 256 × 224 no jogo. As listas ficam mais curtas e o grupo aparece empilhado, com uma figura pequena ao lado de cada cartão. Em Equipar não há figura, em Grupo só aparece a de quem está apontado, em Itens some a categoria, e na Loja o nome em ciano marca quem já usa a peça. As páginas do Rebirth não dependem mais do mod `menus_amplos`; sem ele, os nomes das opções são os do próprio motor.

### Cartão do personagem

Medalhão com o nível, nome sobre um fio de luz, PV e PM com o valor atual claro e o máximo apagado, e a experiência atual sobre a do próximo nível. O anel azul do medalhão enche do alto, no sentido do relógio, com a experiência ganha dentro do nível; o que falta fica apagado. Em volta, duas órbitas com pontos brancos giram devagar em sentidos opostos (16 s e 11 s por volta); são uma camada própria (`rebirth/orbitas.gd`), que só trabalha com um medalhão na tela. O escolhido tem o nome aceso e o losango no fio. Em Itens, e onde falta largura, o cartão encolhe; em Itens ele fica só com nível, nome, PV e PM. "Líder" e "nível de arma" da referência não existem no jogo e ficaram de fora.

### Descrições e rolagem

No Rebirth, a descrição de itens, equipamentos, técnicas, ajustes e loja aparece inteira, sem ser digitada letra a letra. Digitada, ela só casava com a tradução na última letra, e o inglês era visto antes. Ao rolar além da última linha de Itens, a página larga continua na tela durante o deslize do jogo. Os outros temas mantêm o comportamento original.

## Controles

Na lista vertical, cima e baixo percorrem as opções; esquerda e direita continuam valendo. Com a aba Missões ligada (`MISSOES_ABA_PRONTA`, em `importar_rom.gd`; hoje desligada), o Diário de Aventura é a última linha da lista e abre com "baixo" a partir de Salvar. Desligada, a linha não aparece e "baixo" em Salvar volta para Equipar. Nos outros temas nada muda.

## Imagens dos personagens

O menu do Rebirth usa figuras de corpo inteiro próprias do tema, em `abalone/project/rebirth/corpo/`, no lugar dos sprites. Valem com ou sem o mod "Retratos e figuras novos", e a chave dele no app não as desliga; as figuras do mod não aparecem no Rebirth. Os rostos continuam vindo do mod, ou do próprio jogo sem ele. Nos outros temas nada muda.

São sete imagens geradas por IA, fornecidas pelo usuário (os originais trazem a assinatura C2PA da OpenAI), recortadas rente ao desenho e gravadas em WebP com transparência. Não vêm da ROM.

Figuras e rostos são reduzidos para os pixels da tela, e não para os do canvas, que tem uns 720 de altura e é esticado pela janela (`nitidez`, em `personagens.gd`). A figura nunca passa do tamanho do arquivo, e tudo é refeito quando a janela muda de tamanho.

Cada arquivo tem a altura do próprio desenho; a estatura vem de `ESTATURA` e o ponto do chão, no meio dos pés, de `PES`, em `personagens.gd`. Cada figura é lida no primeiro uso (cerca de 30 ms cada). O app informa ao motor quais tem (`TRS_UI_PERSONAGENS`), o motor deixa de pintar aqueles sprites e pede a figura num registro de ícone: `altura << 8 | 0x80 | personagem`, com os pés no ponto. Quem não tem arquivo fica com o sprite do jogo. O motor só considera que o app tem rostos quando os retratos do mod estão ligados (`TRS_UI_RETRATOS`); senão entrega os do jogo.

## Onde está

- `motor/src/menu_wide.c`: `rebirthMain`, `rebirthEquip`, `rebirthItem`, `rebirthTech`, `rebirthForm`, `rebirthSaves`, `rebirthShop` e `rbParty`, usados quando `CtMenuWideRebirth` responde 1.
- `motor/src/field.c`: cima e baixo na lista, o acesso ao diário e os dados do alvo do item.
- `abalone/project/rebirth/menu.gd`: o desenho. `ui_abalone.gd` só encaminha.
- `abalone/project/rebirth/personagens.gd`: leitura e desenho das imagens.
- `abalone/project/rebirth/test_menu.gd`: os testes.

## O que não foi feito

Matéria, líder do grupo, folios e dificuldade não existem no Chrono Trigger e não foram inventados. A janela original de alvo também mostra ataque e defesa de cada um; a nova não mostra. As transições do jogo ao entrar e sair das peças (cerca de 0,4 s sem ler o controle) continuam correndo por baixo: a página nova já aparece no destino.

## Tela inicial do app

No Rebirth, a tela inicial, a de Jogar e as Configurações do app usam a mesma linguagem do menu do jogo: faixa azul lateral, etiquetas pretas, linhas prateadas, vidro e mostrador ao fundo (`rebirth/inicio.gd`, um cenário atrás dos controles de `menu.gd`). Conteúdo, posições e comandos são os de sempre, em qualquer proporção. Com as figuras do mod "Retratos e figuras novos", Marle, Crono e Lucca ficam no lugar do emblema; sem elas, o emblema continua. Com uma partida pausada, a cena fica livre.

## Janelas do app e placas do mapa
`rebirth/janela.gd` dá ao Rebirth as janelas que o app desenha por conta própria: a pausa vira a coluna azul da esquerda, com ícones; confirmações, estados e erros viram uma janela azul com botões de pontas redondas; o recado de captura, o avanço rápido e a tela de início da partida seguem as mesmas peças. O conteúdo e os comandos continuam em `painel_abalone.gd`. No mapa, o nome do lugar e a época ficam sem caixa, com um fio que esmaece.

A pausa tem o título com a engrenagem num medalhão e as órbitas em volta, e a opção escolhida leva o feixe com o pulso do menu do jogo, no lugar da barra (`Cena`, em `rebirth/janela.gd`). Os diálogos são uma janela azul funda, com um losango no alto ("!" ou, nos estados, o ícone de salvar ou carregar), o texto no meio e os botões de pontas redondas um embaixo do outro; se o texto for longo demais para isso, ficam lado a lado. No menu do app, o título tem o círculo de "Menu principal", e o feixe marca a opção da tela inicial e a categoria aberta nas Configurações (`rebirth/inicio.gd`). Com efeitos reduzidos, tudo fica parado.

O fundo da tela inicial é `fundos/menu_rebirth_inicio.jpg`, pelo mesmo caminho dos outros temas (um arquivo de mesmo nome em `user://fundos/` o substitui). As Configurações continuam sem arte e, com a partida pausada, o que aparece atrás é a cena do jogo. Sem o arquivo, voltam as figuras dos personagens ou o emblema.

A tela de Jogar e as listas dela (jogos salvos, importar, exportar) usam a coluna azul do menu do jogo: letra clara sem faixa, um ícone por opção e o feixe com o aro na escolhida, em vez das linhas prateadas.

## Rostos nas linhas
Com o mod "Retratos e figuras novos", o rosto do personagem aparece esmaecido na ponta direita da linha dele em Grupo, e num disco em Equipar e Técnicas, e no cabeçalho dos comandos e das listas da luta. O motor pede o rosto por um ícone (`E000 | altura << 4 | 8 numa etiqueta de pontas | personagem`) e `rebirth/personagens.gd` faz o recorte. Na troca com a reserva, as linhas ficam mais altas e o MP desce para baixo do HP.

Sem o mod, ou com ele desligado, os rostos são os retratos do próprio jogo, ampliados em pixels nítidos. O motor grava os sete, uma vez, no arquivo `rostos` da pasta da sessão (`TRF1` e depois 48×48 RGB de cada um), e o app o apaga ao fechar a partida.

## Idioma
As palavras próprias do tema estão em português no código, com a chave da tabela de textos do jogo. Com o jogo em inglês (nenhuma tabela de textos e a interface do motor fora do português), elas saem da lista `kRbEn` de `menu_wide.c`; vale também para os rótulos do mod `menus_amplos`, que só existem em português. No app, a tradução inglesa está em `interface_language.gd`.

O elemento do personagem aparece num selo redondo em todos os cartões (embaixo do MP nos que têm EXP, sobre o medalhão do nível nos demais) e nas linhas de Grupo e da troca com a reserva: raio (Crono), água (Marle e Frog), fogo (Lucca) e sombra (Magus). Robo e Ayla não têm, como na placa do jogo. O motor pede o ícone `0x78` + elemento e `rebirth/menu.gd` desenha.

## Mapa-múndi
No Rebirth, o mapa mantém os pixels do jogo e ganha acabamento na resolução da tela: nuvens de borda macia com sombra no chão, brilho em movimento no mar, e uma luz que deixa florestas e vilas um pouco mais fundas e os campos mais quentes. O motor (`owCeuMontar`, em `field.c`) deixa as nuvens translúcidas fora do quadro e manda junto um plano que diz onde há nuvem, água e luz (formato em `TUI1.md`); `rebirth/mundo.gd` lê, `filtros_video.gd` desenha, com qualquer filtro de imagem. A névoa de 600 d.C. não faz sombra. Zeal e 2300 d.C. não têm brilho de água. Com a interpolação de quadros ou o diorama 2.5D ligados, ou durante o mosaico da transição, vale o desenho do jogo.
