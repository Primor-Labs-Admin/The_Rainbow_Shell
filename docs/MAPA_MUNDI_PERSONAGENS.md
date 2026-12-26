# Personagens novos no mapa-múndi (em preparação, desligado)

O motor sabe trocar os bonecos do grupo no mapa-múndi por arte nova com 4 vezes mais detalhe (`motor/src/sprite_mundo.{h,c}`).
Muda só a imagem: posição, colisão e regras continuam as do jogo.

- **Desligado por padrão.** Só funciona com a variável `CT_SPRITES_MUNDO=<pasta>`. Nenhum menu, lançador ou pacote a define.
- **Quando ligar:** depois que os sete personagens estiverem prontos e aprovados (decisão do produtor, 26/12/2026).
- **Pasta:** `mundo.txt` e folhas PNG RGBA de 8 bits; o formato está no topo de `sprite_mundo.h`. A arte não está no repositório.
- **Recusa inteira:** qualquer linha errada, ou personagem sem as quatro direções parado e andando, deixa os bonecos do jogo.
- **Por personagem:** quem não tem arte na pasta continua com o boneco do jogo.

| Personagem | Arte |
|---|---|
| Crono | aprovada pelo produtor em 26/12/2026 |
| Marle, Lucca, Robo, Frog, Ayla, Magus | a fazer |

## Testes
- `motor/tests/ct_sprite_mundo_test.py EXE`: 11 casos com folha sintética (desligado, animação, recusas).
- Desligado, comparado ao motor anterior: 156 quadros do mapa-múndi idênticos (256 e 398 pixels de largura, dois pontos de partida).
- Não testado: jogo completo com o recurso ligado, Windows.
