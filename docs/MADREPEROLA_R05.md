# Madrepérola R05 — combate e HUD (15/12/2026)
Base R04 06cf1608 (CI 49537976434 success), distribuição 1.0.8. Branch design/madreperola-r05. Main, Jerky, ctport e release preservados.

- TUI1: tema compartilhado também em CT_UI_BATTLE. Painéis compactos com opacidade derivada do registro, foco dourado, texto perolado, indicadores semânticos HP/MP/ATB (HP crítico aviso, MP violeta, ATB cheio ouro e carregando prata), largura exata da fração no novo tema. Alvo: retículo procedural na âncora nativa. Nenhum estado ou lista inferidos do texto, nenhum comando criado pelo Godot. A lógica de alvo em ct_ui_b.c permanece intacta: moldura com nome confirmado e cursor independente, cancelamento restaura lista, confirmação remove moldura. Clássico TUI1 e Abalone mantêm geometria e caminho original.
- Fallback TBH1: tema sincronizado em cartões, barras, seleção e textos; protocolo e regras de visibilidade preservados. A emissão nativa recusa seleção de alvo, técnicas e itens no TBH1, portanto não inventa estados. TUI1 continua prioritário no host.
- Testes: regressões R02/R03/R04, TUI1 original, teste C nativo compacto/clássico e TBH1, exportação de sete quadros TUI1 pelo código real com WRAM e tabela ROM artificiais, 32 comparativos (7 estados + TBH1, quatro proporções), invariância dos registros, reversão pixel a pixel, brilho e fallback. Arena sintética, sem gameplay. Não confundir com captura real do jogo.
- R04 mantém campo/título fora da cobertura. Fonte final, escala interna, hardware físico, Windows e aviso ObjectDB R03 ainda pendentes.

Próximo R06: diálogos, campo, mapa e exploração, mantendo estados e brilho; validar texto PT/EN e cenas de transição. R07 acabamento audiovisual, R08 homologação e distribuição.

## Estado recuperado na R06
CI 49543117570 do commit 0942b9b1 ainda em execução na consulta de 15/12/2026: todas as regressões e etapa de C nativo/exportação concluídas com sucesso; renderização R05 ainda em execução, logs completos indisponíveis (404 BlobNotFound). Não declarar os 32 comparativos aprovados até confirmar. A execução anterior 49542843976 falhou no exportador por token hexadecimal, corrigido em 0942b9b1. R06 inclui limite de tempo explícito e mantém a prova R05 separada para não esconder falhas.
