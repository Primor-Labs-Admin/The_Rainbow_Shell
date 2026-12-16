# Roadmap experimental — auditoria R01, 16/12/2026

Base integrada: 7c8a87333d83b50b606027b79521e3e784df428d (funcional 70ab48f9, CI 49769531587 4/4, versão 1.0.9). Main e releases congeladas. Repositório histórico ctport 68b60a76fcdf354a622d48ca0a7fb88539a29270. Produto único; TE e R65 são IDs históricos, não edições.

Fontes: ctport docs/R65_ARQUITETURA.md, docs/TIME_EGG_RECURSOS.md, docs/TIME_EGG_EXPANSAO.md, docs/time-egg/DEV09-MANIFESTO.md e DEV09-AUDITORIA.md, docs/CRONO.md, docs/time-egg/TE27-FALAS.md e TE27-CAPITULO1.md, narrativa/crono/roteiro.json, docs/PLANO.md. Bíblia antiga claude/ctport-biblia.md referida no PLANO não localizada no HEAD nem na busca Drive; decisões vigentes recuperadas dos documentos acima. Não declarar auditoria exaustiva de branches sem verificação local.

## Matriz conservadora do estado
I=integrado com evidência anterior ou código atual; P=parcial/experimental; N=não localizado no runtime consultado, investigar antes de implementar. I não implica homologação integral no hardware do produtor.

| ID | Estado | Trabalho residual |
|---|---|---|
| TE01 | P | Checkpoint ao abrir tela nativa de salvar; autosave integral depende de serialização equivalente. |
| TE02 | P | F6 restrito, três estados Start com datas e backups; quickload irrestrito não aprovado. |
| TE03 | I | Gamepads, remapeamento, reconexão, teste físico. |
| TE04 | P | Ganhos de áudio externo/vozes; separação SPC original ainda não demonstrada. |
| TE05 | P | Avanço rápido limitado, validar áudio e batalha. |
| TE06 | N/P | Rewind de laboratório; não ativar sem snapshot integral. |
| TE07 | I | F12 PNG do host, verificar situações reais. |
| TE08 | I | Fotografia F10, validar transições e controles. |
| TE09 | P | Escala adaptativa restrita a perfis compatíveis. |
| TE10 | I | 9 slots nativos, 3 estados Start, backups e datas; homologar restauração. |
| TE11 | I/P | Escala 100/115/125, redução efeitos; ampliar contraste e cobertura acessível. |
| TE12 | I/P | Conflitos/mods e ciclo R17; verificar dependências e versões. |
| TE13 | N | Galeria de recursos encontrados, sem spoilers. |
| TE14 | N | Bestiário com encontros confirmados. |
| TE15 | P | TJR2, 32 regras, UI diário; secundárias/concluídas estáticas, persistência por partida ausente. |
| TE16 | I/P | Diorama Maquete integrado experimental, fallback e performance a homologar. |
| TE17 | I | Menus Abalone/Madrepérola, validar densidade e gameplay. |
| TE18 | I | HUD e alvo compacto, validar gameplay. |
| TE19 | P | Filtros xBR/CRT/NTSC/cinema/MMPX etc.; avaliar ScaleFX e xBRZ/licenças, benchmarks. |
| TE20 | N | Cinemáticas externas autorizadas, codecs, skip, fallback. |
| TE21 | P | Minimapa por descoberta com troca de tema ao vivo; mapa interativo por era pendente. |
| TE22 | N | Conquistas locais por eventos provados. |
| TE23 | N | Finais reais registrados, sem antecipação. |
| TE24 | N | Categorias, ordenação visual e comparação, sem alterar índices originais. |
| TE25 | N/P | Suporte retratos HD autorizado, fallback; auditar integração existente. |
| TE26 | P | Pesquisa histórica; portar apenas correções licenciadas reproduzidas com regressão. |
| TE27 | P | 24 IDs concretos em ct_crono_proofs e no catálogo histórico vs 25 alegados; roteiro 107 candidatos. Verificar catálogo efetivo no pacote, não presumir 83 falas automaticamente aprovadas. |
 
R65-01/02/04/05/07/08/10/11/12: bases integradas, com cobertura e homologação incompletas. R65-03 profundidade, R65-06 magias rápidas, R65-09 sprites alternativos permanecem experimentais/parciais. R65-07: inglês da UI independente de tradução do jogo; nomes longos e localização PT-BR em toda a campanha ainda requerem auditoria. R65-10: suporte trilhas externas e fallback SPC, não presumir acervo licenciado. Manter configuração única e independência Steam.

## Expansões futuras aprovadas para pesquisa/infraestrutura
DEV09 manifesto: novos mapas/eventos declarativos .trsmod, entrada/saída isolada da campanha, tiles/sprites gerados localmente, vozes e história guiadas pelo produtor; nomes longos e Frog arcaico; vetorização/volume procedural com revisão humana. PLANO Meta 3 registra propostas históricas: convidados de outros jogos, classes/JP, novas técnicas e duplas, equipamento visível, missões em quatro eras, final alternativo ligado a Chrono Cross, dungeon secreta. Não ativar nem produzir conteúdo comercial dessas propostas sem reconfirmar decisões criativas, direitos e segurança. Não descartar do backlog.

## Ordem de execução
R01: auditoria real do catálogo Crono/pacote, diário e fixtures; entregar correções demonstradas, ampliar diário original (TE15) com estado verificável e sem spoilers. R02: ampliar Crono capítulo a capítulo, provar âncoras e preparar textos para aprovação. R03: registro compartilhado de eventos e estado por partida, sidequests originais registradas no diário; só após prova de identidade/rollback. R04: infraestrutura de expansões opcionais declarativas com cenário sintético e entrada/saída segura, não escrever trama final sem aprovação. R05: bestiário, galeria, conquistas e finais (TE13/14/22/23). R06: mapa interativo e inventário inteligente (TE21/24). R07: cinemáticas, retratos HD, filtros, nomes longos, acessibilidade, correções comunitárias. R08: investigação de serialização e rewind com testes diferenciais, sem ativar por aparência. Prioridade do produtor: Crono, menu de missões, sidequests. Trabalhar em lotes menores, com regressões, checkpoints e evidências.
