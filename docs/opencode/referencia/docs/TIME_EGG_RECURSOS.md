# Time Egg — recursos complementares aprovados (atualizado 09/12/2026)

Aprovação integral do produtor na pergunta 13: todos os 15 itens, nenhuma exclusão; TE-16 adicionado depois por solicitação expressa (08/12/2026). Em 09/12/2026 foram aprovados TE-17 a TE-26 sem exclusões. TE-27 recuperado da decisão original de 26/11/2026. Total vigente: 27 recursos. Exclusivo da Time Egg. Complementa as 12 decisões de R65_ARQUITETURA.md; não modifica Jerky. Estado inicial: aprovado, implementação e homologação pendentes. Uma função, um controle; interface Abalone simples. Os detalhes de engenharia abaixo são propostas de implementação, não novas preferências explicitamente aprovadas.

| ID | Recurso aprovado | Critério mínimo de aceite |
|---|---|---|
| TE-01 | Salvamento automático e recuperação | Checkpoints seguros, escrita atômica, cópia anterior preservada; recuperação oferecida sem substituir save manual. |
| TE-02 | Salvamento rápido | Ação de salvar/carregar independente dos slots originais; validar integridade e compatibilidade de motor, dados e mods. |
| TE-03 | Mapeamento de controles e gamepads | Detecção e reconexão, remapeamento teclado/gamepad, restauração padrão, navegação Abalone e jogo. |
| TE-04 | Volumes independentes | Música, efeitos e vozes separados; preservar mix original, sincronização e fallback quando não separável de forma fiel. |
| TE-05 | Avanço rápido | Controle único reversível; acelerar sem corromper scripts, saves ou eventos; áudio tratado sem duplicação. |
| TE-06 | Retroceder | Histórico circular limitado, restauração determinística de estado completo e áudio, sem reverter saves persistentes; indicar indisponibilidade em estados inseguros. |
| TE-07 | Capturas de tela | PNG na resolução efetiva de apresentação, sem dados pessoais ou envio automático. |
| TE-08 | Modo fotografia | Pausa segura, ocultação de interface de apresentação quando possível, captura, restauração do estado visual; não avançar lógica. |
| TE-09 | Desempenho automático | Perfil adaptativo, medir custo, degradar somente apresentação, preservar preferência e estabilidade de simulação. |
| TE-10 | Gerenciador de saves e backups | Listar, exportar, importar com validação e backup, recuperação e isolamento Jerky/Time Egg; nunca apagar ou sobrescrever sem confirmação. |
| TE-11 | Acessibilidade | Texto legível e escalável onde suportado, contraste, redução de efeitos luminosos, controles acessíveis; não prometer cobertura antes de testes. |
| TE-12 | Gerenciamento automático de conflitos de mods | Validar dependências, versões, capacidades e IDs; conflitos não solucionáveis sem perda de escolha devem ser explicados; não executar conteúdo arbitrário. |
| TE-13 | Galeria | Desbloquear recursos encontrados durante o jogo; utilizar somente dados extraídos localmente ou arte autorizada. Sem spoilers não desbloqueados. |
| TE-14 | Bestiário | Registrar encontros e informações conhecidas, sem revelar antecipadamente inimigos/atributos; dados locais, não redistribuir acervo comercial. |
| TE-15 | Diário de aventura | Registrar objetivos e eventos reais já alcançados; não inventar progresso, evitar spoilers; persistir por partida. |
| TE-16 | Dramatic Shape Voxel Mod | Modo voxel 3D opcional, adaptado a Chrono Trigger; sem modificar lógica; fallback original; ver TIME_EGG_VOXEL.md. |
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
| TE-27 | Crono falante | Recuperar guia CRONO.md e inserir falas escritas em PT-BR, preservando narrativa e comportamento clássico; ver TIME_EGG_CRONO.md. |

## Ordem técnica proposta
0. Proteger dados: isolar configurações, saves, logs e cache por edição; migração opt-in com backup, não exigir reextração se dados originais válidos forem reutilizáveis em leitura.
1. Consolidar R65 e remover dependências residuais Steam; preservar sincronização aprovada, testar sem mods, corrigir fixtures antigas e licenças.
2. TE-01/02/10: inventário e prova do snapshot nativo completo, gravação segura e recuperação; depois autosave e interface. Não confundir estado de oráculo CTLS com estado nativo CTFS.
3. TE-03/04/09/12: aproveitar configuração e interfaces existentes, áudio separado quando tecnicamente verificável, benchmark de vídeo e resolução segura de conflitos.
4. TE-05/06: temporalidade, snapshot em memória, regressões determinísticas CPU/APU/áudio/combate, limites de RAM. Não habilitar rewind até prova completa.
5. TE-07/08/11: captura, fotografia, acessibilidade; integração com menu de pausa e configurações únicas.
6. TE-13/14/15: um registro de eventos de aventura por partida, a partir de eventos comprovados, para evitar três sistemas paralelos.

## Inventário inicial consultado
- motor/src/settings.h já possui configurações de teclado/gamepad, volume global, mute, vozes e perfis gráficos; não criar duplicatas.
- motor/src/input.h contém leitura de joypad do jogo, distinta do mapeamento de entrada do host.
- motor/src/ct_lake_state.h possui CTLS com CRC e distingue o snapshot nativo CTFS; investigar serialização de jogo nativo antes de produto de saves.
- motor/src/audio.h contém bridge de áudio externo, PCM original/alternativo e funções de estado de áudio. motor/src/sound/external_playback.h contém reprodução externa. A separação de música e efeitos SPC precisa de validação; não confundir APIs existentes com produto homologado.
- motor/src/ct_mod_selection.h e launcher possuem controles de seleção existentes. Reutilizar e ampliar.

## Evidência da bifurcação inicial
Jerky 92660256430d291fd5861259ebe253b02def9501: CI 48203540498 success, artefato 16236348705, SHA256 ZIP 03c360d2e8a40d3e13a1d19edf61f5a6e93dd7811347b00236acfde117d9375b.
Time Egg 0a9751d1b1e4699cbf394cce59bc3074d6261c67: CI 48203557752 success, artefato 16237238981, SHA256 ZIP 4547678133ce030a4dc8951554c8cbed06d37d3efe8d56b3b7aaf2005d352aef.
Jobs verificados: compilação data-free e controle de pixels, montagem e abertura, publicação de artefato. Não prova gameplay, migração R65, separação completa Steam ou recursos TE-01..15. Os binários DEV ainda compartilham caminhos locais; não rodar as duas edições simultaneamente.

7. TE-16: após base gráfica R65, prototipar diorama real, validar integração e compatibilidade com TE-09. Ver TIME_EGG_VOXEL.md.

Atualização de ordem técnica para TE-17..26: TIME_EGG_EXPANSAO.md prevalece nos novos itens e complementa a ordem acima. Fundação 01 permanece primeiro.

TE-27 integra a etapa de tradução e eventos narrativos, após prova de segurança do editor/gancho nativo. Ver TIME_EGG_CRONO.md.

