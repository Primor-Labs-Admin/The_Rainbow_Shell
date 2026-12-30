## R40D4d4 / R40D4e1 — fronteiras de memória, prova temporal e composição HD integrada (08/12/2026)
Base motor f883078a, mods 01b01229, main 4eac42cd. Compilações integrais anteriores 48126726060 e 48127105534 concluídas success. Commit 94bcda70: invalida candidatos nas fronteiras de mundo, batalha, menu, warp e cold reset; guardas adicionais nas cópias de scripts/flags da VM e registros de HDMA. Ledger tem revisão monotônica (zero após esgotamento; reset não reutiliza revisão); quadro de diagnóstico tem serial de captura e revisão, zerados no CtMotBegin e nas capturas não elegíveis. CtHdBindAuditedSnapshot recusa captura antiga, ausência de serial, alteração da revisão durante a prova; continua exigindo cinco pré-condições de cobertura integral. Os dez novos guardas são uma auditoria parcial, não prova global. CI 48130450492, 48130450267, 48130450414, 48130450306 e 48130450249 success: logs 7.901.208 verificações ledger, 132.868 diagnósticas, 24+14+10 guardas, 3.334 CTIX, 44 provas independentes. Commit 4174d6b2: ct_hd_audited_render.h liga CTIX revalidado, prova independente, captura real CtFieldRasterNativeCapture e CtHdApplyNative, sincronicamente; rejeita captura que não reproduz integralmente o baseline, limpa bindings após uso, conserva imagem original em falha. Teste integrado 2x/4x com arte e fonte sintéticas, substitui somente pixel autorizado e compara todos os demais; recusa ausência de cobertura, serial antigo, catálogo adulterado, baseline divergente, captura curta e escrita posterior. CI 48130795226 success, log 207.988 controles da captura nativa (inclui controles anteriores). CI integrais 48130450264 e 48130795330 em andamento na última consulta. Limites: nenhuma conexão ao loop de produção, sem carregador de recursos reais no motor, sem prova integral de aliases/escritores/contextos ou fonte original imutável em execução, sem gameplay/arte comercial; Abalone mantém HD bloqueado. O caminho experimental opera em t=256, brilho/efeitos e visibilidade sujeitos à captura conservadora; custo de revalidação e memória não medidos. Próximo R40D4e2: carregador local limitado com verificação de hashes e posse imutável dos buffers, desacoplado de autorização; paralelo à auditoria restante, não declarar HD operacional nem habilitar flags por teste sintético. R39D/R41/R42 pendentes. Motor/mods separados e main intacta.

## R40D4d — rastreabilidade de sprites HD e prova independente (08/12/2026)
Base R40D4c: motor 75e11cc4, mods 01b01229, main 4eac42cd. CI integral R40D4c 48124773800 concluído success. Motor 90dbcb9b: CtTransferFlatUnknown invalida somente bytes físicos da página 7F, inclusive escrita de mesmo valor; recusa origem BUS cruzando banco; instrumenta escrita de variáveis, poke, retorno, história, destino, estágio e OAM. Motor e23a2dbc: ct_hd_origin_proof.h, CtHdBindAuditedSnapshot exige cobertura integral WRAM/VRAM, contexto vivo, fonte original local e CGRAM viva, reconstrói projeção de fila, confere identidade registrada, flip, bytes da fonte original, índice 4bpp e RGB555. Não há chamador de produção que ateste esses requisitos; flags são pré-condições internas do host, não autenticação nem prova automática de cobertura. Motor 547aaf0e: instrumenta 68 atribuições diretas adicionais e 18 escritas por aliases de move.c, mais guardas em aritmética, leitura, legendas e registros auxiliares, com revisão de censo literal e teste das funções reais de variáveis. Sem alterações intencionais aos bytes gravados nem ativação de mod; observador continua opt-in. CI 48126425008, 48126424995, 48126425002, 48126725877, 48127105137 e 48127105155 success. Logs: 8.781.827 controles de transferência, 7.901.205 do ledger, 24 guardas anteriores + 14 novos e censo direto, 3.334 controles CTIX e 38 de prova independente (escopo sintético). Rotinas reais com dados sintéticos provaram invalidação mesmo com byte idêntico e preservação dos valores escritos. CI integral dos dois commits mais recentes 48126726060 e 48127105534 em andamento na conferência. Limites: aliases restantes, outros módulos, contexto/paleta e transições ainda sem cobertura integral; verificador não está conectado ao renderer, não há leitura de fontes reais autorizadas nem prova visual/gameplay. Próximo R40D4d4: auditar aliases e fronteiras de contexto/transferência restantes, restringir prova a escopo comprovado; depois revalidar/carregar recursos externos e integrar apresentação com fallback original (R40D4e). Não atestar flags sem prova. R39D/R41/R42 pendentes. Main e frente mods preservadas; nenhuma ROM/arte comercial publicada.

# CTIX v1 — índice externo de sprites de apresentação

Contrato experimental do motor, importação Abalone testada em R40D4c; ainda sem autorização de produção. Nenhuma arte ou identificação específica compilada. O índice é gerado externamente e acompanha atlas RGBA decodificados pelo importador futuro. O pacote não concede autorização.

## Wire format

Inteiros u32 little-endian. Cabeçalho de 20 bytes: magic CTIX (4), versão 1, fator 2 ou 4, número de registros (1–262144), número de atlas (1–1024). Sem trailing bytes. Registro fixo 32 bytes:

| Offset | Campo |
|---|---|
| 0 | tipo: 1 BUS, 2 PACKET |
| 1 | paleta OBJ 0–7 |
| 2 | índice de cor 1–15 |
| 3 | reservado zero |
| 4 | fonte BUS C00000–FFFFE0 sem cruzamento de banco, ou offset de pacote comprimido <400000 hex |
| 8 | offset descomprimido alinhado 32, <=65504; zero em BUS |
| 12 | índice do atlas |
| 16 | x lógico do tile 8×8 |
| 20 | y lógico do tile 8×8 |
| 24 | RGB original esperado (3 bytes) |
| 27–31 | reservado zero |

Ordenação estrita por (tipo, fonte, offset, paleta, índice); duplicidade recusa todo catálogo, mesmo se os destinos coincidem. Atlas RGBA tightly packed, dimensões múltiplas de fator, máximo 8192 por eixo, 128 MiB total decodificado, tiles completos dentro da folha. O parser opera em memória imutável, não lê caminhos, PNGs ou ZIPs. A integração futura deve validar seleção, hashes, limites de descompressão e origem dos arquivos antes de expor buffers ao parser.

## Autorização

CtHdIndexOpen valida estrutura. CtHdIndexLookup localiza candidato exato, não identifica por igualdade de bytes. CtHdIndexBind exige callback do host que comprove independentemente origem física e fidelidade de paleta naquela instância e quadro. Um pacote jamais pode fornecer esse callback. Callback ausente, inválido ou que recusa = zero autorização. Diagnóstico atual é insuficiente; a implementação de produção continua desligada. Não usar o callback sintético dos testes no jogo.

O contrato não altera o framebuffer 1x; a ponte CtHdApplyNative preserva baseline se não houver binding autorizado. Habilitação real depende da auditoria de fontes e validação com dados locais autorizados. Nenhum arquivo extraído de ROM deve ser distribuído.
