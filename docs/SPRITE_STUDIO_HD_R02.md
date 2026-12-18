# Rainbow Sprite Studio — R02: observação do quadro emitido

Branch experimental derivada da R01, que por sua vez deriva da candidata 1.1.0.
Não ativa sprites HD, não modifica o seletor de imagem, não muda versão nem release.

## Problema encontrado

O campo desenha o OAM que o motor realmente emitiu, não a pose que o script
acabou de solicitar. O template pode chegar ao OAM em outro pass da fila de animação.
O tag de movimento existente tem fallback para o quadro solicitado quando não
há template conhecido; esse fallback não é adequado para identificar arte HD.

## Implementação

- `motor/src/ct_hd_frame_audit.h`: coletor diagnóstico C, sem heap.
- `move.c`: ponto de observação após a cópia real dos registros OAM principal
  e alto em `ctOamStage2Copy`; início/fim no `CtAnimDrawPass`.
- A identidade diagnóstica local combina instância (índice do objeto), quadro
  emitido (`g_ctAnimShown`, exigindo `g_ctAnimShownOk`), índice da peça,
  cardinalidade da classe, posição bruta, dimensão, prioridade e âncora 9-bit.
- O coletor exige contexto idêntico, todos os índices esperados de cada
  instância, mesmo quadro/âncora, slots exclusivos e igualdade com o espelho
  OAM final. Se algum registro for inconsistente, recusa o pass inteiro.
- Não confunde duas instâncias de uma mesma pose, não apresenta quadros ainda
  solicitados, não altera pixels, WRAM, VRAM, regras, timing nem saves.
- Diagnóstico desligado por padrão. Saída local no stderr, sem rede, sem
  gravação automática de arquivos, limitado aos primeiros 600 passes por processo.

## Como testar com a instalação local do produtor

Compile a branch experimental pelo processo normal do projeto.
Com a sua instalação e dados próprios, rode o executável de campo com os
argumentos habituais de sua instalação (não altere a ROM):

    CT_HD_FRAME_TRACE=1 ./TheRainbowShell --assets /caminho/ct_assets.dat 2> quadros_hd.log

No Windows PowerShell, ajuste `$env:CT_HD_FRAME_TRACE = "1"` antes da execução.
Sem a variável, a observação não é coletada.

Linhas `[hd-frame]` mostram peças candidatas do pass, seguidas por
`[hd-frame-end]`. Linhas `[hd-frame-rejected]` indicam um pass não aceito.
Não publique logs, dados locais ou imagens extraídas.

## Testes locais sem ROM

    cc -std=c11 -Wall -Wextra -Werror -pedantic motor/tests/test_hd_frame_audit.c -o /tmp/test_hd_frame_audit
    /tmp/test_hd_frame_audit
    cc -std=c11 -Wall -Wextra -Werror -ffunction-sections -fdata-sections -Wl,--gc-sections motor/tests/test_hd_frame_emission.c -o /tmp/test_hd_emission
    /tmp/test_hd_emission

O primeiro cobre 13 cenários sintéticos: objetos distintos, mudança de quadro,
limpeza de pass, peça faltante, duplicidade, quadro misto, template ausente,
alteração do OAM principal/alto, contexto errado, aborto, classe de 24 peças
e limite de serial (há verificações combinadas). O segundo executa a função
real de emissão, compara a WRAM completa (128 KiB) com coleta ligada/desligada,
confere que o quadro mostrado 7 vence o solicitado 9 e recusa template
desconhecido/grupo alto incorreto. Ambos passaram localmente; o primeiro também
rodou sob ASan/UBSan (detecção de leaks desativada por restrição do executor).
O arquivo move.c foi verificado com cc -fsyntax-only; não foi compilado/linkado
o aplicativo completo, nem executada partida real.

## O que ainda falta para R03

O pass de emissão não prova a identidade final do recurso: a instância de
campo pode ser reutilizada, o identificador de quadro pode ser compartilhado,
e os registros podem ser sobrescritos por outro escritor. Também não comprova
visibilidade, máscara, prioridade final, cor ou origem dos tiles. A âncora é
bruta de tela, não a posição física para um atlas. Não é medição do tempo de
exibição (pass de emissão não é frame de apresentação). Combate, overworld,
voxel e fallback de folhas não foram instrumentados.

R03.1 deve medir cobertura real de emissão e projetar uma associação
independente entre identidade de recurso e instância+template efetivamente exibido,
comparando com a captura do compositor e o ledger de origem. Depois implementar
composição de quadros RGBA, ancoragem estável, prioridade e oclusão usando
arte sintética própria. Nenhuma autorização de substituição vem do diagnóstico,
de um hash, de um mod, ou de uma variável de ambiente. Persistindo incerteza,
manter exatamente a imagem do motor existente.
