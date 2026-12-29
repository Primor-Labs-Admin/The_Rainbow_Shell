# Time Egg — segunda expansão de escopo aprovada (09/12/2026)

O produtor aprovou expressamente os dez itens da proposta em TIME_EGG_REFERENCIAS.md, sem exclusões. Identificadores TE-17 a TE-26. Total consolidado: 12 decisões R65 e 26 recursos complementares (38 decisões de escopo, não 38 sistemas independentes). Exclusivamente Time Egg; Jerky e main preservadas. Estado: aprovado, implementação pendente.

| ID | Recurso | Critério mínimo proposto |
|---|---|---|
| TE-17 | Menu interno moderno | Tema alternativo Abalone em resolução de saída; preservar comandos, regras, formação, equipamentos, lojas, técnicas, saves e menu clássico; teclado/gamepad e proporções aprovadas. |
| TE-18 | HUD de combate moderno | HP/MP/ATB, seleção, ícones e informações provenientes do estado real; preservar turnos, ações, timing e legibilidade; alternativa clássica. |
| TE-19 | Biblioteca ampliada de filtros | Seletor único de estilos; avaliar MMPX, ScaleFX, xBR/xBRZ, CRT, NTSC e LCD; licença por algoritmo, benchmark, fallback e compatibilidade com R65-02, TE-09, TE-16; sem dependência RetroArch. |
| TE-20 | Suporte a cinemáticas | Reprodução opcional de arquivos externos autorizados, incluindo abertura; validar codecs, áudio, sincronismo, pular e fallback original; sem incorporar filmes comerciais. |
| TE-21 | Minimapa e mapa interativo | Mapa com posição e lugares descobertos, por era, a partir de dados reais; não revelar áreas ainda não visitadas; não alterar navegação ou colisões. |
| TE-22 | Conquistas locais | Eventos verificáveis, persistência local por perfil/partida conforme regra, sem Steam, rede obrigatória ou telemetria; sem spoilers. |
| TE-23 | Registro de finais | Registrar finais efetivamente alcançados, integrar à galeria TE-13; manter finais desconhecidos ocultos; validar gatilhos originais. |
| TE-24 | Inventário inteligente | Categorias, ordenação visual e comparação de equipamento; reutilizar comandos originais; não modificar índices de inventário, quantidades ou regras de uso. |
| TE-25 | Retratos HD | Suporte nativo a pacotes artísticos externos autorizados, conforme R65-09; associação de personagem validada, fallback original, sem redistribuir retratos comerciais. |
| TE-26 | Auditoria de correções comunitárias | Inventariar patches, verificar licença e reproduzir defeito no motor nativo; portar somente correção demonstrada com regressão antes/depois; mudanças narrativas e rebalanceamento continuam mods externos, não aprovação automática de hacks. |

## Organização técnica proposta
- Fundação 01 continua primeiro: isolar saves, preferências, logs e cache por edição; preservar dados e migração segura. Nenhum novo recurso deve bloquear a abertura do jogo clássico.
- Auditoria TE-26 começa na fundação e acompanha toda a evolução. Não incluir patch comunitário sem licença e prova de necessidade; não tratar pesquisa de mods de conteúdo como aprovação de sua incorporação.
- Apresentação R65: TE-19 junto a R65-02/TE-09; protótipo voxel TE-16 após pipeline validado. Não duplicar cadeias de filtros.
- Interface: contrato de estado e ações do menu original antes de TE-17, TE-18, TE-24 e TE-25; integrar TE-03/11 e configurações R65-11. Menu e HUD modernos opcionais. Preservar identidade Abalone. Validação de equivalência da lógica antes de substituir qualquer tela.
- Registro unificado de eventos de aventura: TE-13, TE-14, TE-15, TE-21, TE-22 e TE-23; versionar e persistir sem spoilers, sem rede obrigatória; compartilhar infraestrutura sem fundir opções do jogador.
- TE-20 integra-se ao pipeline de áudio/vídeo e galeria; arquivos externos autorizados, fallback original; validar entrada/saída de cinematográfica e sincronização.
- Demais TE-01..16 preservados integralmente, incluindo salvamentos, controle temporal, acessibilidade e desempenho.

Critérios de engenharia e ordem acima são propostas técnicas, não novas preferências aprovadas. Licenças de código, traduções, dublagens e recursos gráficos ainda exigem validação. Nenhuma ROM, dados comerciais extraídos, credenciais ou arquivos temporários. Nenhum código/asset externo importado. Este commit documental não executa testes de gameplay nem comprova implementação. Próximo passo autorizado: Fundação 01.
