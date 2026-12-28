# Barra de vida dos inimigos

Opção em Configurações > Combate, desligada por padrão. Não aparece no modo Original. Vale na próxima partida e precisa da interface do Abalone.

- Cada inimigo em campo ganha duas linhas embaixo dele, no padrão pedido pelo usuário (referência: Final Fantasy VII Rebirth; desenho próprio). Vale para todas as lutas, inclusive chefes.
- Linha grossa: a vida que resta, em amarelo-claro. O trecho que acabou de perder fica vermelho-escuro por meio segundo e se esvazia.
- Linha fina laranja: quanto falta para o inimigo agir (o contador `$AFAB` contra a carga `$B158`, com pressa e lentidão). Na referência essa linha é o atordoamento, que o Chrono Trigger não tem.
- Nome: aparece em cima da barra de quem está na mira, traduzido pela tabela de nomes do jogo. Com vários alvos, aparece em todos, sem piscar com a mão. A faixa que o jogo abre com esse nome deixa de aparecer enquanto a opção está ligada; as outras mensagens continuam nela. Com o item que lê a vida dos inimigos, os números que a faixa mostrava vão ao lado do nome. Quem o jogo não nomeia fica sem nome.
- A barra some junto com o inimigo: sem vida, escondido ou saindo de campo.
- Ela fica atrás dos painéis da luta e tem o mesmo desenho em todos os temas.
- É só imagem: lê a vida (bloco `$5FAD + n*$80`, bytes 3 e 5) e não escreve nada na luta.

Caminho: `.barra_inimigo` nas preferências, `TRS_BARRA_INIMIGO=1` para o motor, `foeBars` em `motor/src/ct_ui_b.c`, registro de barra tipo 3 (`docs/TUI1.md`) e `_barra_inimigo` em `ui_abalone.gd`.
