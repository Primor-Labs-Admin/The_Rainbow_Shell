## Lote 35–36 — 2.5D recuperado e objetos laterais (08/12/2026)
Mods b78fd46: perfis leve/forte exatos do PR55 (head 0d636dfddcfaf33865df0b5f950e1e58f5e2a5b8), sem arte comercial. Contrato profundidade: 11 inteiros, inclinação/escorço/desfoque/foco/faixa/sombra/névoa/RGB/vinheta; centésimos exceto RGB literal; limites 40,40,400,100,50,100,100,255,255,255,100, ao menos um efeito não nulo. Incompatível com interpolação; permitido com escala. Motor c91d54e recupera renderer e hook, seleção explícita, sem presets embutidos. CI 48037280657 success 12 controles; 48037609006 motor success com render sintético e pixels fixos preservados em 1x/2x; ponte 48037608854 success 168, Abalone 48037608834 success 14.
Mods 876ce00: nono mod objetos_laterais (laterais_objetos=visual), exige widescreen, desenho visual apenas de objetos vivos, não substitui o patch histórico widescreen_objetos que amplia criação de objetos. Motor f06c220 neutraliza comportamento lateral sem seleção; preparador neutraliza CT_DEPTH e CT_SIDE herdados. CI 48037879876 success 8 controles novos e 9 mods, artefato 16157351910 e preparador 16156753530. Ponte 48038067989 success 183, Abalone 48038068022 success 14 (artefato 16157363183), CI motor 48038067886 success, 106 controles de apresentação/perfis, render sintético de profundidade, compilação data-free, negativo sem dados, binário 16156757786 e kit 16157642239. CI anterior motor 48037609006 success. Auditoria PRs registrada na frente motor docs/RECUPERACAO_PRS_20261208.md. Sem gameplay, direitos ou homologação visual; 2.5D não equivale a HD real. Próximo: PR52 menus amplos, PR54 áudio, PR53 magias rápidas, sprites HD e regras específicas. Main preservada.

## Lote 29–34 — preparação e sete extensões (08/12/2026)
Mods 0bfc6c0: diagnóstico experimental ExHiROM 8 MiB, CTAS v3 estrito, limpeza de temporários e prova de entrada de diálogo alterada. Não instala CTMD nem certifica tradução; montagem 8 MiB continua bloqueada. 56ed405: temporizacao externa (original/instant/free), opção inicial neutra. e5ba296: neutraliza temporização herdada na extração. CI 48034054726 e 48034174732 success; 27 testes sintéticos, 4 recuperação, 4 expansão de texto, 10 controles temporização; pacote 7 extensões 16156286566, preparador 16155947462. CI 48036133411 pendente de confirmação na última consulta. Motor 2ff26b5/830a6dc/4729ec4/c0604ae/14f6f29: CI 48035643626 success, 100 controles de perfil, 58 CTAS, 18 CTMD, 4 guardas sprites, compilação data-free. Ponte 48034936618 success 156 controles. Abalone 551d41d CI 48036026724 success, 14 controles e abertura assistida Linux com componentes separados. Não há gameplay, dados comerciais, homologação visual ou auditiva, HD, 2.5D, música, magias rápidas e tradução expandida continuam pendentes. Próximo lote: arte e objetos laterais específicos, janelas, recuperar PRs históricos e ampliar capacidades. Main preservada.

# Matriz de compatibilidade de mods — checkpoint Lote 01 (2026-12-07)
Base inventário: AUDITORIA_MODS_20261207.md; estado da infraestrutura: LOTE01_CHECKPOINT.md. Nenhum mod real foi homologado nesta etapa. A situação abaixo distingue evidência histórica e teste novo. Todas as famílias ainda exigem verificação de direitos antes da distribuição.

| Família | Evidência atual | Bloqueio nativo / próximo teste |
|---|---|---|
| Português | Manifestos identificados; copiar e composição testados sinteticamente | Montagem 8 MB, CTMD proveniência, catálogo externo, cenas PT |
| Vozes | Arquivos históricos e mapa identificados | Mapa da pasta instalada, eventos e PCM, aprovação auditiva e direitos |
| Widescreen | PR39 e W1/W2 identificados | W3 e externalização de código específico; quadro e transições |
| Sprites HD | PR43 e H1 identificados | Índices, substituição/render HD e direitos |
| Visual | Manifestos legados identificados | Ajustes core nativos, externalização, interação com PT/wide |
| Filtros | Sete shaders históricos identificados | API de filtros externos e desempenho |
| Menus amplos | PR52 identificado | Recuperação seletiva e contrato de layout |
| Músicas / efeitos | PR54/50/42 identificados | Carregamento alternativo, direitos, mixagem |
| Magias rápidas | PR53 identificado, emulado | Contrato de eventos/regras nativo, regressão de dano |
| Modo 2.5D | PR55 identificado | Externalizar comportamento, campo e oclusão |
| Qualidade de vida | Histórico de saves e propostas identificado | API de regras sem alterar rsave |
| Outros / provas | Inventário preliminar anterior | Excluir fixtures da distribuição, recuperar apenas recursos aprovados |

Combinações de jogo exigidas no prompt mestre (Português+Vozes, wide+sprites, voz+música, etc.) permanecem não executadas. Resultado novo: 13 testes sintéticos de ferramentas Python, incluindo rejeição de sobreposição mesmo sem hash e rollback; 20 controles sintéticos do seletor C na frente motor. Não extrapolar esses resultados a compatibilidade em gameplay. Nenhum novo pacote .trsmod ou ZIP real produzido. Não mesclar as frentes automaticamente.

## Atualização — fatia 02
Português: 111 pares da interface recuperados como catálogo externo (não pacote importável); loader nativo testado. Montagem de jogo ampliada, diálogo, catálogo via gerenciador, voz e demais capacidades ainda pendentes. Infraestrutura CTMD: 14/14 Python, 15/15 Godot isolado; nenhuma compatibilidade real em gameplay inferida. Ver LOTE01_FATIA02.md.

## Fatia 03
Catálogo da interface: importação e seleção externa testadas (25/25 Godot isolado), sem gameplay. Vozes: ferramenta de preparação externa testada sinteticamente; 247 referências existentes, cinco privadas exigem resolução explícita, nenhuma reprodução em jogo testada. Não há autorização de distribuição inferida. Ver LOTE01_FATIA03.md.

## Fatia 04
Vozes: oito mapas externos com 242/247 eventos, cinco pendências privadas documentadas; seleção com patches testada no Godot isolado (33/33) e decodificação/mistura de tons artificiais no C (12/12). Não há teste de vozes históricas em jogo nem direitos verificados. Não publicar como estável. Ver LOTE01_FATIA04.md.

## Fatia 05
Português: composição em memória de imagem expandida e leitura de diálogo artificial testadas; nenhuma sobreposição declarada para os oito mods na combinação fonte=acentos (escolher apenas uma opção de ptbr_quarto). fonte=demo e ptbr_nome colidem em 38 posições, 36 divergentes. Montagem integral, relocação de nomes/descrições e gameplay permanecem pendentes. Ver LOTE01_FATIA05.md.
