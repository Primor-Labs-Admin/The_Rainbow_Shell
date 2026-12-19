# Missões como aba do menu do Y, diário em português e diário sobre o menu

Pedido do Alysson (18/12 e 19/12): (1) textos em inglês que apareciam com o menu em português no diário de aventura,
(2) Missões como aba do menu do Y entre Grupo e Salvar, nas interfaces Abalone e Madrepérola, (3) conferir o menu do Y que
aparecia por baixo do diário e o quadro preto depois dele.

## 1. Diário na língua do jogo
- Causa: o pacote do diário (TJR2, `motor/src/ct_te_journal.h`) levava os nomes do capítulo e da época direto do carregador da
  ROM (inglês) e cortava tudo que não era ASCII. Com o jogo em português o diário mostrava o capítulo em inglês e
  "Época (nome original)".
- Agora `fieldDiaryNames` (field.c) passa pelas tabelas do pacote Idioma (as mesmas da tela de Carregar:
  `CtUiDCapitulo*`, `CtUiDEra*`); sem tabela, o inglês do jogo. O pacote leva UTF-8 inteiro (corta entre caracteres) e o
  Godot lê com `get_string_from_utf8`. A linha da época segue a língua da interface ("Época: …" / "Era: …").
- Testes: `motor/tests/ct_te_journal_test.c` (UTF-8, corte, controle negativo com o cabeçalho antigo) e
  `abalone/project/test_diario_idioma.gd`; ambos no passo "Adventure diary chapter and era names…" da CI.

## 2. A aba Missões (`motor/src/ct_ui_missoes.h`)
- A fita do menu do Y ganha a sétima aba, entre Grupo e Salvar, **só** com `TRS_UI_MISSOES=1` (o launcher pede quando a
  interface Abalone está ligada; exige `TRS_UI_ABALONE=1`). Interface original e modo clássico: seis abas, como antes.
- Missões é posição do **cursor**, nunca valor da opção da ROM (`$0411`): em Missões a opção da ROM fica a de origem (4
  vindo de Grupo, 5 vindo de Salvar). Grupo → Missões → Grupo e Salvar → Missões → Salvar não mexem na RAM do jogo.
  Atravessar Missões (Grupo → Salvar) faz exatamente o passo 4 ↔ 5 da própria ROM, com os construtores dela.
- **A** em Missões abre o diário pelo caminho de sempre (`journal-view` + `pause-kind` M); **B** volta à fita, com o cursor
  ainda em Missões. O botão "↓ Missões" do canto some quando a aba existe (`missoes_na_fita`).
- A prévia (o que aparece com o cursor em Missões) mostra o título, o capítulo e a época atuais (nas tabelas do Idioma) e
  "A: abrir"; nos menus amplos a mesma coisa (`CtMenuSetMissoesInfo`). Textos novos por `CtTextoSistema` com PT/EN de reserva
  (`menu.missoes`, `menu.missoes.diario`, `menu.missoes.abrir`, `menu.missoes.dica`, `menu.icone.missoes`).
- Ícone: pergaminho, códigos 0x36 (normal) e 0x3E (escolhido) em `icones_interface.gd` (Abalone, Madrepérola e retrô);
  nos menus amplos, arte própria 16×16 nas cores do layout. O formato do `menus.txt` não mudou.

## 3. Diário aberto a partir do menu do Y
- O painel do diário é translúcido (87%) e a partida pausada ficava por baixo: o menu do Y (ícones da fita no alto, "Tempo" e
  ouro embaixo) aparecia fraco atravessando o diário. Agora o launcher esconde o quadro parado e os registros do Abalone
  enquanto o diário está aberto (`launcher_nativo.gd`, ramo `pause-kind` M) e os mostra de novo ao sair por Start ou Home.
- O quadro preto depois do diário **não** vem do diário: é o escurecimento próprio do jogo ao fechar o menu (B na fita),
  medido no motor com e sem passar pelo diário (mesmos 0,4 s de quadros escuros nos dois casos).

## 4. A lista de capítulos (fatia da história principal)
- Antes a coluna "Missões principais" só mostrava o capítulo atual; "Secundárias" e "Concluídas" eram texto fixo. Agora o motor
  publica, junto com o diário, o arquivo `journal-chapters` (`TJC1 <atual>` e os nomes dos capítulos 0..atual, um por linha,
  na língua do jogador, pelas tabelas do Idioma): `fieldDiaryChapters` em field.c, com o índice do capítulo calculado pela mesma
  tabela de limiares que a tela de Carregar usa (`CtMenuLoaderChapterIndex`). O diário mostra o capítulo atual como "Em andamento"
  e os anteriores em "Concluídas", o mais recente primeiro.
- **Nunca um capítulo adiante**: o arquivo só leva até o atual, e o Godot recusa a lista inteira se tiver nome a mais, a menos,
  cabeçalho diferente ou nome vazio (`parse_chapters`); recusada = o texto fixo de antes. "Secundárias: Nenhuma cadastrada"
  continua verdadeiro: missões novas (NPC, item, gatilho) dependem da camada de missão do plano de side quests.
- O objetivo atual segue vindo das 32 regras do catálogo (27 passos da história, 35 lugares); onde não há regra o diário diz
  "Objetivo ainda não verificado para esta etapa". Cobrir mais lugares é trabalho à parte.
- Prova: `test_diario_capitulos.gd` (12 verificações; trocando uma condição do analisador o teste falha); no motor real, cinco saves de
  momentos diferentes da história (capítulos 1, 12, 16, 18 e 24) e português e inglês: a lista cresce com a história, termina no
  capítulo do diário e nunca passa dele.

## Provas (sem dados do jogo na CI)
- `motor/tests/ct_ui_missoes_test.c`: 14 verificações da lógica (uma volta completa pelas sete abas nos dois sentidos, opção da
  ROM intocada, passo 4 ↔ 5 só ao atravessar, mapas inversos) e dois controles do pedido; mutando uma linha de
  `CtMissoesPasso` o teste falha (7 de 7).
- `tests/ui_abalone_prova.sh` (208 verificações): ícones 0x36/0x3E nos três estilos, TRS_UI_MISSOES nos cinco cenários do
  launcher (ligado só com a interface Abalone) e o diário sobre o menu e sobre outro quadro = a mesma imagem (controle
  negativo: com o quadro à mostra as imagens diferem).
- Na bancada privada (motor real, save com o menu do Y): português e inglês, Abalone e menus amplos 16:9; as sete abas na
  ordem, A abre o diário (journal-view 624 B, pausa M), B volta com Missões ainda no cursor, A de novo abre outra vez,
  Missões → Salvar → A abre a tela de salvar; sem `TRS_UI_MISSOES` a fita tem seis abas e a tela do Grupo é idêntica.

## Limites
- Só visto no motor real com o save da bancada e no Abalone desenhando as sessões gravadas; nenhuma partida longa jogada por
  uma pessoa. A fita clássica (sem Abalone) não ganha a aba.
- A prévia mostra capítulo e época; o objetivo atual continua só dentro do diário (é calculado no Godot, `te15_regras.gd`).
