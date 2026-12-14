# Abalone: nomeação (Epoch / personagens), 1.0.8

Gravação do produtor (2,488 s): tela de nomeação de Epoch, setas de edição apontando à direita; na saída, retrato da nave sobre menu de formação. O renderer de $0D publica registros diretos TUI1, mas o fade genérico restaurava CtUiMRestore sem salvar os registros de $0D. A correção isola o modal e redesenha seus registros durante o fade, preserva chroma key e aplica o brilho ao host. A zero, não há registros nem retrato. O seletor ATB também deixa de misturar registros. Células de nome e teclado são literais (sem tradução ou aglutinação), cursor vertical aponta à letra e não há cursor sobre a instrução modal. Não altera lógica de digitação, limites, SRAM, timing ou modo clássico.

Teste novo: `bash tests/name_ui_prova.sh /caminho/TheRainbowShell` (sem ROM), 8 IDs, 16 brilhos, inspeção dos registros TUI1 e ausência de menu anterior. A reprodução completa na cena real precisa de homologação com dados locais do jogador. CI verifica a compilação e o novo teste. Versão e release preservadas.

Correção independente da CI Windows: execução 49262885340 mostrou erro GCC 10 em battle.c:23380, declaração imediatamente após o label iterAfterSweep. Adicionado statement vazio C11, sem mudança de fluxo.
