# R65 — decisões de arquitetura aprovadas pelo produtor — 08/12/2026

Especificação, não release implementada. Base motor R64: a7412b5eda80606037b98b505e764d292436b329; base mods: 306a18a7e8be392a1b719bce11f6504ce4c47b5a. Para R65, substitui a regra anterior de manter todas as melhorias externas. Preservar histórico e distribuição R64 até migração validada. Uma função, um controle. Nenhuma dependência Steam, nenhuma margem Steam.

| Nº | Opção | Decisão |
|---|---|---|
| 01 | B | Widescreen nativo, botão único para câmera, mapas, cenários, objetos, menus, sequências e batalhas compatíveis; adaptação automática ao monitor sem deformação. |
| 02 | B | Filtros nativos em um seletor de estilos com parâmetros automáticos. Referências: Original, Pixel HD, HD suavizado, TV de tubo, TV analógica e Cinematográfico; novos algoritmos sujeitos a viabilidade e licença. |
| 03 | B | Modo 2.5D nativo independente, botão único de perspectiva, profundidade, sombras e atmosfera. |
| 04 | B | Transparência nativa: um controle de intensidade para diálogo e combate, preservando textos e ícones. |
| 05 | B | Movimentos suaves: interpolação nativa opcional, sem mudar velocidade/lógica/sincronização de áudio; gerenciar compatibilidade com 2.5D. |
| 06 | B | Animações rápidas e magias: melhorias nativas opcionais agrupadas, sem mudar atributos, danos, dificuldade ou sincronização. |
| 07 | C | Tradução da interface e jogo nativas, seletor único de idioma; conteúdo condicionado à auditoria de direitos de distribuição. |
| 08 | C | Vozes nativas, botão único para personagens e técnicas individuais/combinadas; preservar sincronização aprovada; conteúdo condicionado à autorização de distribuição. |
| 09 | B | Suporte nativo a sprites/texturas alternativos; arte em mods externos, fallback original. |
| 10 | B | Suporte nativo a músicas alternativas, transições, loops, volumes e sincronização; áudio alternativo em mods externos, fallback original. |
| 11 | B | Configuração sincronizada no Abalone e durante o jogo; aplicação imediata quando segura, indicação de reinício quando necessário. |
| 12 | B | Primeira execução modernizada; restaurar visual/experiência original com um botão. Segunda pergunta numerada 11 corresponde à decisão 12. |

## Padrões iniciais aprovados
Idioma automático conforme sistema, widescreen ligado, vozes ligadas quando disponíveis e autorizadas, Pixel HD, transparência 50%, movimentos suaves ligados, 2.5D e animações rápidas desligados, resolução automática, tela cheia ligada, sprites e trilha originais. Fallback seguro e indicação honesta de recursos indisponíveis.

## Esclarecimento sobre extensibilidade (resposta à pergunta do produtor)
Dublagem nativa é padrão, não exclusiva. A arquitetura deverá aceitar dublagens alternativas de terceiros em .trsmod, reutilizando o sistema nativo de eventos e sincronização. Proposta técnica: seletor de dublagem com Desligada, Padrão e pacotes instalados; apenas um conjunto de voz ativo por vez; validar IDs, cobertura e recursos; fallback para voz padrão autorizada quando disponível, ou silêncio sem duplicação. Idioma de textos e vozes podem ser independentes. Distribuir apenas conteúdo autorizado. Esta é uma especificação técnica de extensibilidade, não uma funcionalidade já implementada.

## Migração e critérios de aceite
Preservar pasta fixa mods e seleção múltipla R60; suporte a pacotes artísticos, dublagens alternativas e expansões. Não retirar módulos da distribuição externa até equivalência funcional validada, preferências migradas e teste sem mods. Não apagar acervo histórico. Sem ROM comercial, dados comerciais extraídos, credenciais ou conteúdo sem licença. Tradução/voz sem autorização demonstrada não podem ser embutidas; manter carregamento local/externo até regularização.
Ordem técnica proposta: fechar pendências R64 e eliminar dependência residual Steam; configuração central e migração; portar perfis e testar widescreen, filtros, transparência, interpolação, 2.5D, animações; auditoria de licença e integração de idioma/voz; suporte a mods e menu em jogo; validação Linux, regressões, saves, áudio e jogo real com dados legítimos locais, proporções 4:3, 16:9, 16:10, 21:9. Resolver ou informar incompatibilidades 2.5D/interpolação. Não declarar testes não realizados.

## Extensão aprovada da Time Egg
Pergunta 13: todos os 15 recursos adicionais aprovados. Ver TIME_EGG_RECURSOS.md. Nenhuma alteração automática na Jerky.

## TE-16 — Dramatic Shape Voxel Mod
Aprovado como opção gráfica independente da Time Egg; adaptação técnica e validação pendentes. Ver TIME_EGG_VOXEL.md. Total de 16 recursos adicionais.

## Aprovação TE-17 a TE-26 (09/12/2026)
Total vigente: 26 recursos complementares, 12 decisões de arquitetura. Ver TIME_EGG_EXPANSAO.md e TIME_EGG_RECURSOS.md. Implementação pendente; Jerky preservada.

## TE-27 — Crono falante (09/12/2026)
Decisão histórica recuperada de CRONO.md, falas de texto durante a narrativa em PT-BR, não dublagem narrativa. Total vigente 27 recursos complementares. Ver TIME_EGG_CRONO.md.
