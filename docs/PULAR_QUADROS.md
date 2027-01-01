# Pular quadros (frameskip)

Configurações > Tela > **Pular quadros**. Vale na próxima partida, também no modo Original. O motor recebe `CT_PULAR_QUADROS`.

| Opção | Imagens por segundo | Quando usar |
|---|---|---|
| Automático (padrão) | até 60; pula só quando atrasa | quase sempre |
| Desligado | nunca pula; num PC lento o jogo e o som atrasam | comparar |
| 1, 2, 3 | 30, 20, 15 | PC que engasga mesmo no automático |

A lógica do jogo e o som continuam a 60 passos por segundo. A imagem pulada não é desenhada, inclusive na Dobra Viva.
Nos modos 1 a 3, um PC que ainda atrasa pode pular até 5 seguidas para proteger o som (`motor/src/ct_som_ritmo.h`).
