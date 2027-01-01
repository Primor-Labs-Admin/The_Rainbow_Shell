# Limite de imagens

Configurações > Tela > **Limite de imagens**. Vale na próxima partida, também no modo Original. Substitui a opção Pular quadros; o
valor guardado em `video.json` (`pular`) e a variável do motor (`CT_PULAR_QUADROS`) são os mesmos, e a escolha antiga continua valendo.

| Opção | `pular` | O que faz | Janela |
|---|---|---|---|
| Automático (padrão) | `auto` | até 60 imagens por segundo; pula só quando o PC atrasa | até 120 |
| 60 | `0` | nunca pula; num PC lento o jogo e o som atrasam | até 120 |
| 30, 20, 15 | `1`, `2`, `3` | desenha 1 imagem a cada 2, 3 ou 4 passos | até 60 |

A lógica do jogo e o som continuam a 60 passos por segundo. A imagem pulada não é desenhada, inclusive na Dobra Viva.
De 30 para baixo, um PC que ainda atrasa pode pular até 5 seguidas para proteger o som (`motor/src/ct_som_ritmo.h`).
Um efeito que pisca a cada quadro pode sumir ou ficar fixo de 30 para baixo; isso ainda não foi conferido no jogo.

**Janela:** é quantas vezes o launcher redesenha a tela (`Engine.max_fps`). Antes não havia limite: com a sincronização vertical
desligada, redesenhava o máximo que a placa aguentasse. O teto é o dobro das imagens do motor, porque os dois relógios não batem
juntos.
