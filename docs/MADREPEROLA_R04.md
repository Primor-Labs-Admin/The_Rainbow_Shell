# Madrepérola R04 — menus internos TUI1 (15/12/2026)

Base 1.0.8, R03 8ecf6a30 (CI 49531397262 success). Branch design/madreperola-r04. Main, Jerky, releases e ctport preservados. R03 evidência recuperada em MADREPEROLA_R03.md nesta descendente.

- Preferência única interface-tema.json aplicada na criação e na mudança ao menu real e ao renderer interno. Seletor renomeado Tema da interface / Interface theme. Clássico (TUI1 desligado) permanece caminho original. Nenhum novo estado de jogo, comando, migração ou alteração de C.
- TUI1 tela 1: fundo procedural, painéis e realces do DS R02, cores semânticas (desabilitado, aumento, aviso e redução), títulos grandes serifados, cursor direcional e rolagem, barras e ícones sem trocar seus significados. Geometria, alinhamento, largura, espaçamento, fontes de células densas e camada de arte preservados. Opacidade segue registros (mínimo herdado 35%); brilho aplicado nas duas camadas existentes. Escala de acessibilidade ainda exclusiva do launcher, não aumentar célula fixa sem prova de legibilidade. Sem animações novas.
- Cobertura: qualquer menu cheio identificado como CT_UI_MENU. Inventário, equipamento, técnicas, lojas, formação e salvamento têm fixtures sintéticas representativas; não há prova de todas as rotas reais nem de que toda loja/overlay é tela 1. Campo, combate, títulos e modais host fora de R04, permanecem Abalone. Não inferir tipo por texto traduzido.
- Testes: regressão TUI1 original, launcher/tema persistente, 24 comparativos sintéticos (seis layouts × quatro proporções), reversão pixel a pixel, integridade dos registros, escopo negativo, fade e fallback. Consultar CI do commit; sem inspeção humana, gameplay, Windows ou medição de desempenho.
- Pendência R03: aviso ObjectDB no encerramento do teste; não afirmar correção sem diagnóstico.

Próximo R05: combate e HUD, incluindo seleção de alvo independente, manter semântica HP/MP/ATB e regras; comparação da mesma fixture, regressão de cancelamento/confirmar e brilho. R06 diálogos/exploração; R07 refinamento; R08 homologação e distribuição.
