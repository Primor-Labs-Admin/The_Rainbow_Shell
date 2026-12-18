# R06 — Sombras estáticas e dinâmicas, 1.0.9

Sobre R05 5857b46469732fc4caf076bf295c83aea4f815d3 (CI 50140960028: sucesso). Continuação na mesma branch experimental e PR #20; main e releases intactas.

## Alteração
Cache independente da luz estática do diorama: chave exata por dimensões, tipo e altura de cada célula, altura das copas e direção solar. Uma textura/paleta animada que não altera geometria pode reaproveitar a luz. Base estática restaurada a cada quadro; colunas dos personagens marcam as diagonais afetadas. Cada diagonal é percorrida uma única vez a partir da alteração mais ao sul, com término antecipado quando a sombra converge após a última alteração. Mesma recorrência e aritmética do algoritmo anterior; não acumula sombras de personagens desaparecidos. A câmera, sombras de contato, estilos, estado do jogo e fallback permanecem iguais. O cache de cena R04 continua ativo e CT_TE_VOXEL_CACHE_OFF=1 conserva a referência integral sem caches. Memória adicional máxima: 3.289.644 bytes (~3,14 MiB) no executor.

## Validação local
- test_voxel_sun_cache: 576 quadros com igualdade byte a byte dos campos de ocupação e sombra (534 hits, 42 misses); 6 dimensões de 1x1 a 80x79/79x80, ambos os sentidos de luz, colunas fora de mapa, desaparecimento, 4096 colunas em casos densos, mudanças de altura/copa e geometria.
- Três execuções O2 do benchmark só de construção/sombra para mapas grandes: 142,79 -> 72,39 ms; 124,65 -> 70,28 ms; 125,96 -> 66,36 ms, redução aproximada de 44–49%. Conjunto de 288 quadros grandes por execução, inclui misses, copias e colunas dinâmicas; sem extrapolar para FPS.
- ASan+UBSan (detect_leaks=0 devido ao executor): 576 quadros de sombra, 51 V4, 145 V5, 240 V6, 768 comparações R05, sem divergências.
- CI integral pendente; gameplay com ROM não executado. Priorizar amostras reais nas florestas e transições, latência de desenho, retenção do efeito em mapas animados, comparação de hardware modesto e fallback. Não publicar release nem alterar versão antes de homologação.

Referência conceitual do Dramatic Shape permanece a registrada em R05; nenhum código/dado/arte do ZIP foi incorporado.
