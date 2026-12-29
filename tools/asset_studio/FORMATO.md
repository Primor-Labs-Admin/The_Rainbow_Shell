# Formatos de dados

## Entrada: `rainbow.json` (`rainbow-source` 1)

    {"format":"rainbow-source","version":1,"namespace":"meu_jogo","gaps":["o que a fonte não tem"],
     "entities":[{"id":"heroi","name":"Herói","category":"01_Personagens",
       "palettes":{"noite":[[0,0,0],[20,20,60]]},
       "animations":[{"name":"andar","activity":"Exploracao/Caminhada","orientation":"frente",
         "frames":[{"file":"a.png","anchor":[12,31],"offset":[0,0],"duration_ms":140},
                   {"layers":[{"file":"corpo.png","x":-8,"y":-24,"z":0,"flip_h":false,"name":"corpo"}],
                    "anchor":[8,24]}]}]}]}

Caminhos são relativos à pasta e não podem sair dela. `category` e `activity` ausentes ficam não classificadas.
Quadros iguais (mesmos campos, exceto duração) são compartilhados entre animações. Também é aceito o layout
`trs-frame-layout/1` do Rainbow Sprite Studio (`importar layout.json --folha arte.png`).

## Catálogo

    catalog.json            entidades, animações, quadros, imagens, versões HD, correções manuais, fontes
    images/<sha256>.png     cópias endereçadas pelo conteúdo (paleta e transparência preservadas)
    edicao/x{2,4,8}/<quadro>/doc.json, camada_N.png, imagem.png, historico/
    edicao/x{2,4,8}/_linhas/<animação>.json     linha do tempo de trabalho

Identificadores: `<fonte>:<entidade>:<quadro|animação>`, determinísticos. Correções manuais ficam em `overrides` e
sobrevivem a uma reimportação. Confiança: `confirmada`, `manual`, `provavel`, `desconhecida`.

## Saídas

- `20_Metadados/manifesto.json` e `.csv`: id, entidade, categoria, atividade, animações, índice, dimensões,
  orientação, âncora, deslocamento, duração, paleta, transparência, origem, SHA-256 e confiança.
- `rainbow-grid` 1: por escala, tamanho lógico e físico, âncora lógica e escalada, duração, estado e retângulo na
  spritesheet.
- `rainbow-replacement` 1: id, SHA-256 original e substituto, fator, âncora, versão e estado
  (`runtime_compatible: false`).

## Produção (3.0)

### Identidade
Recurso = imagem de quadro única. `id = "r-" + SHA-256 dos pixels (24 hex)`. Quadros idênticos dividem um só
documento de edição e contam uma vez. `identidades` grava `rainbow-identity/1`: id, categoria, entidade, medidas
lógicas, quadros (âncora, deslocamento, orientação, camadas e ordem, origem), animações, SHA-256 e versões X2/X4/X8.

### producao/
`registro.json` (`rainbow-production/1`): recibos, pacotes, eventos, histórico diário. `revisao`: contador que o painel
observa. `lixeira/`: versões excluídas.

### Estados
`nao_iniciado → em_edicao / gerado_ia → aguardando_revisao → aprovado → testado → integrado`, e `erro`.
`testado`: recibo `carregador`. `integrado`: recibo `jogo` (**nenhum programa emite este recibo hoje**).
Um recibo só vale para o SHA-256 exato da arte; mudar a arte o derruba. Abrir o editor sem mudar pixels não conta.
Eventos no mesmo dia contam revisões (`aprovado`, `rejeitado`). Porcentagens: uma casa, arredondadas para baixo.

### Pacote (.trsmod, `trsmod/1`)
```
pacote.json
<mod>/mod.json          opções: off, x2, x4, x8 ("sprites_alt": "alt" — o jogo atual aceita e IGNORA)
<mod>/alt/indice.json   rainbow-alt/1
<mod>/alt/indice.txt    CTALT1: id, escala, largura e altura lógicas, âncora x e y, arquivo, SHA-256 (separados por TAB)
<mod>/alt/x<N>_<id>.png PNG indexado, índice 0 transparente, até 255 cores, tamanho = lógico × N
```
Só entra arte aprovada. Ampliação pura do original é recusada (seria cópia). O pacote não nasce dentro de um git.

### Carregador do motor (`motor/src/ct_alt.[ch]`)
Valida nome, SHA-256 e tamanho; escala 1, ausente, inválido ou disputado por dois mods = original; na tela o recurso
ocupa sempre `lógico × ampliação`, qualquer que seja a escala da arte. Ativar/desativar = o hospedeiro passar ou não a
pasta do mod. **Não está ligado ao laço de desenho do jogo** e não faz parte do CMake: falta o motor saber qual quadro
(identificador) está sendo montado (etapas H2/H4 de `docs/SPRITES_HD.md`).

### Assistente
`filtros`: algoritmos determinísticos, não são IA. `comfyui`: só 127.0.0.1; o fluxo é um JSON em formato API com os
marcadores `{{entrada}} {{mascara}} {{prompt}} {{seed}} {{denoise}}`. Nenhum fluxo nem modelo vem junto.
