# Missões (side quests) e chefes secretos · Quests and secret bosses

*Português primeiro · English below*

**Estado: rascunho de conteúdo e de formato. O motor ainda não lê este formato** (etapa B do plano). Nada aqui altera o
jogo: o conteúdo é texto próprio e referências por nome; **nenhum byte, texto ou dado do jogo**. Plano completo,
viabilidade e riscos: `PLANO_SIDE_QUESTS.md` (pasta de arquivos do projeto).

## O que há

`quests/pilotos/` traz sete missões em português do Brasil:

| Missão | Era | Tipo | Resumo |
|---|---|---|---|
| O Caldo da Dona Zenaide | 1000 d.C. | pequena | Pimenta-de-orvalho e sal-de-pedra para a cozinheira de Truce. |
| As Páginas da Sentinela | 600 d.C. | exploração | Três páginas de diário em três mapas. |
| Carta para Quem Ficar | 1000 e 2300 d.C. | cruza eras | Levar uma carta de Truce até uma descendente no futuro. |
| **A Lanterna de Truce** | **1999 d.C.** | **completa, 5 etapas, chefe** | Três cacos de lente, montagem, o Saqueador da torre, acender a lanterna. |
| O Eco do Guarda | 600 d.C. | chefe secreto | Depois das Páginas. |
| A Panela Sem Fundo | 1000 d.C. | chefe secreto | Depois do Caldo. |
| O Remetente | 2300 d.C. | chefe secreto | Depois da Carta. |

Cada missão é um `*.quest.json`; os textos ficam em `textos/pt-BR.json` (chaves), os itens novos em `itens.json`.

## Formato `trs-quest/1`

- `id`, `titulo` (chave de texto), `era`, `requer` (`historia_minima`, `missoes`, `flags_de`), `segredo` (opcional).
- `locais[]`: `local` (nome simbólico que o motor resolverá) e `atores[]` (`id`, `sprite`, `x`, `y`, `olha`, `script`).
- `flags[]`: nomes (o motor mapeará para bits reservados); `itens[]`; `scripts{}`; `recompensas[]`; `diario`.
- Verbos permitidos em `scripts`: `falar`, `escolher` (`sim`/`nao`), `flag`, `se_flag` (`entao`/`senao`), `se_tem`
  (itens ou `{item,qtd}`), `dar_item`, `tirar_item`, `som`, `lutar` (`base`, `ajustes`, `regras`, `vitoria`), `diario`.
- Falas: até 6 linhas, linhas separadas por `|`, até 52 letras por linha. Nome de item: até 11 letras.
- Chefe secreto: usa um **grupo de inimigos que o jogo já tem** (`base`) com `ajustes` (`hp_x`, `ataque_x`, `defesa_x`,
  de 0,25 a 8); não cria inimigo novo.

Marcadores `A_DEFINIR_…` e `A_CONFERIR_…` são escolhas que dependem do estudo no motor (sprite existente, efeito-base de
item, grupo de inimigos, ponto exato da história, local). Aparecem como pendências no validador.

## Validar

```sh
python3 -I tools/trsquest.py validar quests/pilotos            # erros; lista as pendências
python3 -I tools/trsquest.py validar quests/pilotos --estrito  # pendência também falha
python3 -I tests/trsquest_teste.py
```

---

## English

**Status: content and format draft. The engine does not read this format yet.** Nothing here changes the game; the
content is original text and name references, with **no byte, text or data from the game**.

`quests/pilotos/` holds seven Brazilian-Portuguese quests: three pilots (Dona Zenaide's soup, the Sentinel's pages, a
letter across eras), a **full 1999 A.D. quest** ("The Lantern of Truce": five steps and a boss) and three **secret
boss** quests that unlock after the pilots. Format `trs-quest/1` as listed above; validate with
`python3 -I tools/trsquest.py validar quests/pilotos`. `A_DEFINIR_` markers are choices that depend on the engine study
(existing sprite, base item effect, existing enemy group, exact story point, location) and show up as pending items.
