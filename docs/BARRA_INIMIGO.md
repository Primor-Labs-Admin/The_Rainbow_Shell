# Barra de vida dos inimigos

Opção em Configurações > Combate, desligada por padrão. Não aparece no modo Original. Vale na próxima partida e precisa da interface do Abalone.

- Cada inimigo em campo ganha uma barra vermelha embaixo dele, com a parte da vida que resta. Vale para todas as lutas, inclusive chefes.
- A barra some junto com o inimigo: sem vida, escondido ou saindo de campo.
- Ela fica atrás dos painéis da luta e tem o mesmo desenho em todos os temas.
- É só imagem: lê a vida (bloco `$5FAD + n*$80`, bytes 3 e 5) e não escreve nada na luta.

Caminho: `.barra_inimigo` nas preferências, `TRS_BARRA_INIMIGO=1` para o motor, `foeBars` em `motor/src/ct_ui_b.c`, registro de barra tipo 3 (`docs/TUI1.md`) e `_barra_inimigo` em `ui_abalone.gd`.
