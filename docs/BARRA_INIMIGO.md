# Barra de vida dos inimigos

Opção em Configurações > Combate, com três valores: Desligado (padrão), Sempre e "Com ? até derrotar". Não aparece no modo Original. Vale na próxima partida e precisa da interface do Abalone.

- Cada inimigo em campo ganha duas linhas embaixo dele, no padrão pedido pelo usuário (referência: Final Fantasy VII Rebirth; desenho próprio). Vale para todas as lutas, inclusive chefes.
- Linha grossa: a vida que resta, em amarelo-claro. O trecho que acabou de perder fica vermelho-escuro por meio segundo e se esvazia.
- Linha fina laranja: quanto falta para o inimigo agir (o contador `$AFAB` contra a carga `$B158`, com pressa e lentidão). Na referência essa linha é o atordoamento, que o Chrono Trigger não tem.
- Nome: aparece em cima da barra de quem está na mira, traduzido pela tabela de nomes do jogo. Com vários alvos, aparece em todos, sem piscar com a mão. A faixa que o jogo abre com esse nome deixa de aparecer enquanto a opção está ligada; as outras mensagens continuam nela. Com o item que lê a vida dos inimigos, os números que a faixa mostrava vão ao lado do nome. Quem o jogo não nomeia fica sem nome.
- A barra some junto com o inimigo: sem vida, escondido ou saindo de campo.
- Ela fica atrás dos painéis da luta e tem o mesmo desenho em todos os temas.
- É só imagem: lê a vida (bloco `$5FAD + n*$80`, bytes 3 e 5) e não escreve nada na luta.

## Com ? até derrotar

- Quem nunca foi derrotado neste jogo tem a barra com um "?" no lugar da vida. O nome na mira e a linha laranja continuam; o vermelho do golpe não aparece, para não dar pista.
- Derrotado o primeiro, os outros da mesma espécie passam a mostrar a vida na mesma luta. Inimigos com nome igual contam como um só.
- O item que lê a vida dos inimigos mostra a vida mesmo de quem nunca foi derrotado.
- A lista fica com cada save, em `inimigos_derrotados.bin`, na pasta dos saves; o save do jogo não muda. O motor a grava em todo salvamento (menu, pausa e checkpoints), com qualquer valor da opção, inclusive no modo Original.
- New Game+ começa de um save, então leva a lista dele. Um jogo novo começa sem ninguém. Saves feitos antes desta versão, ou em outro programa, também começam sem ninguém.
- Fugir depois de derrotar um inimigo conta. Derrota sem salvar volta ao que estava no save, como o resto do jogo.

Código: `motor/src/ct_derrotados.h` (o arquivo), `battleFoeMark` em `battle.c` e `fieldDerrotados` em `field.c`.

Caminho: `.barra_inimigo` e `.barra_inimigo_derrotados` nas preferências, `TRS_BARRA_INIMIGO` 1 ou 2 para o motor, `foeBars` em `motor/src/ct_ui_b.c`, registro de barra tipo 3 (`docs/TUI1.md`) e `_barra_inimigo` em `ui_abalone.gd`.
