# Nomes originais (29/12/2026)

Sugestão de um espectador do YouTube: traduzir só textos e descrições, mantendo os nomes de magias, itens, habilidades e cidades como no original.

- **Onde liga:** Geral › Idioma › "Nomes originais" (só aparece com o jogo em português). Padrão desligado; grava `.nomes_originais`. Vale na próxima partida.
- **O que muda:** o launcher exporta `CT_TEXTO_MANTER=ITEM,TECNICA,INIMIGO,LUGAR`. O motor (`motor/src/texto_jogo.c`) pula essas categorias ao ler a tabela TRSTXT/1 do pacote Idioma, então os nomes saem como o jogo escreve (inglês). Descrições, menus, mensagens de combate, capítulos e eras seguem em português.
- **Inimigos:** incluídos junto com os nomes (nostalgia). Para tirar, basta editar a lista em `importar_rom.gd`.
- **Limite conhecido:** os diálogos (módulo `idioma_ptbr_nativo`) são texto corrido já traduzido; nomes citados dentro das falas continuam em português. Mudar isso exige regerar o catálogo de diálogos.
- **Prova:** `motor/tests/ct_texto_manter_test.c TABELA` (compilar com `texto_jogo.c` e 4 funções vazias, ver cabeçalho do teste); `test_ui_abalone.gd` e `test_menu_organizado.gd`. Não testado em jogo real (sem ROM neste ambiente).
