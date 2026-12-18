# R02 — Varredura geral e desempenho (17/12/2026)
Versão 1.0.9 preservada; branch fix/1.0.9-video-regressions-r01. Main c3b9c9b2 permanece intocada.

## Alterações candidatas
- 4e3de1d: 2.5D evita raios de bloom sem contribuição luminosa e duas passagens de cópia quando desfoque = 0.
- f5f84ae: voxel aceita recortes alinhados que cabem tanto no canvas quanto na colisão, com strides independentes. Rejeita wrap ou geometria ausente. Escala adaptativa usa CtTePerf existente; escala explícita, capturas e benchmark permanecem determinísticos. HD-2D sem interpolação usa adaptação quando não há opt-out.
- 8e14ad4, b9ce966: testes sintéticos persistentes de equivalência RGB e recortes independentes.
- f941e16: CI da branch, build de ambos os sistemas e auditoria estrutural dos quatro pacotes distribuídos (Extensoes, Idioma, Vozes, Widescreen) sem ROM.
- Este commit alinha preferência do launcher para novas instalações e mantém false explícito. Sem mudança de saves, release ou versão.

## Estado e limites
CI inicial 50051878850 enfileirado no momento da consulta; verificar CI do HEAD posterior. Não houve compilação local integral (sandbox sem resolução DNS do GitHub), nem gameplay. Não há medição de ganho de FPS no J4125.
A redução de escala não reduz todos os custos: o 2.5D calcula iluminação no tamanho original, e o voxel ainda reconstrói cena, ring e sombras por quadro. Não remover gates de efeitos originais sem reprodução.
Próximos passos: revisar resultados CI, corrigir falhas, perfis por etapa (prep/bands/finish/SDL upload, 2.5D luz/blur/projeção), medir p50/p95/p99 e frames > 16,7/33,3/50 ms com áudio e controle; investigar combinação de filtros, transições, saves e mods em jogo. Confirmar floresta e plataformas do vídeo com CT_TE_VOXEL_WHY=1 e CT_WIDE_WHY=1. Recriar regressão persistente de técnicas triplas. Homologar as quatro proporções e hardware modesto antes de promover.
