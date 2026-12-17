# R03 — Correção de integração e continuidade da varredura

Versão 1.0.9, branch fix/1.0.9-video-regressions-r01; main c3b9c9b2 preservada.

CI 50053128102 (f629e334): test passou, visual/Linux/Windows falharam.
Evidências: 48 comparações RGB exatas de 2.5D; voxel V5 145, V6 91, live 53, 8 larguras 408; atualizador 26, UI global 32; 10 testes Python. Benchmark sintético do voxel a 398x224, mapa 64x64, no runner, médias 2,518–2,816 ms e piores 3,068–3,339 ms. Não extrapolar ao gameplay/J4125.

555bc6c: corrigido uso de battleCompose antes da declaração, mantendo máscara live restrita à exploração; testes do launcher contam ações visíveis e exigem botão oculto quando indisponível; Python aceita apenas mapa.ctme declarado, validando formato v1/v2, limites, duplicatas, opções e caminhos. Três pacotes passaram na auditoria original; Widescreen foi recusado por divergência de contrato CTME, não por confirmação de arquivo corrompido. Não substituir os quatro arquivos distribuídos.

Este lote também evita média redundante na saída voxel 1x e recria teste persistente do iterador real de técnicas, com fixtures sintéticas e timeout, sem tabelas do jogo. Verificar CI do HEAD; testes novos ainda não executados nesta sessão. Compilação, gameplay e homologação física continuam pendentes. Próximo: medir custos de preparação e desenho de voxel, cache de geometria com invalidação comprovada, perfis 2.5D e transições, validar floresta e plataforma reais.
