# Proporção da Lucca nos Personagens em HD

**Decisão do produtor em 02/01/2027:** nos cenários, a Lucca parecia maior que o Crono e a Marle. Cabeça **18% menor** e tronco
**28% mais estreito**. Pernas e sombra ficaram 12% mais estreitas. O teste com 40% no tronco foi achado exagerado.

Quadros de andar, em pixels da arte (altura do topo da cabeça aos pés; largura com braços):

| | Altura | Tronco |
|---|---|---|
| Lucca antes | 143 | 52,5 |
| Lucca depois | 132 | 38,75 |
| Marle | 130 | 32,5 |
| Crono | 125,5 | 40,5 |

São 119 desenhos em 9 folhas: `lucca`, `feira_iguais`, `feira_10` a `feira_14`, `feira_27` e `feira_28`.

## Como refazer

```bash
python3 tools/lucca_proporcao.py ARTE_ORIGINAL/sprites_hd/personagens_hd SAIDA
```

Depois copie as 9 folhas de `SAIDA` por cima das de `sprites_hd/personagens_hd`, antes de montar o pacote. A ferramenta só aceita a
arte original da 1.2.0 e recusa a já ajustada. As folhas prontas ficam no acervo privado, fora do Git público.

## Estado

- Conferido: o resultado é igual, pixel a pixel, ao pacote entregue ao produtor; nada muda fora dos quadros da Lucca.
- Não testado dentro do jogo.
- Em poses de perna levantada o pé erguido fica um pouco fino; em algumas de braço levantado ou pistola há pequenas falhas.
- **A release 1.2.0 publicada ainda tem a Lucca antiga.** A mudança entra na próxima montagem do pacote.
