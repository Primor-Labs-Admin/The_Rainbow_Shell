# R05 — visibilidade conservadora do diorama voxel (1.0.9)

Base R04: 44a6c75d785e9ca96a17778c1588ed579054d4f4. CI push 50059669558 concluído com sucesso. Branch candidata isolada para não disputar alterações simultâneas na correção de vídeo; main, releases e versão intactas.

Referência fornecida pelo produtor: DramaticShapeVoxelMod-latest-dev.zip (33dea39d52a36641bca9499ad8ad59774ac183ae; SHA-256 264e9d0629bf507e8a9d9d6e9cbc75b304e194afc2ce3133f5abf551a17a6735). Mod de outro motor (Lua/LÖVE), README restringe redistribuição de código após v1.6.0. A técnica genérica de frustum culling inspirou implementação C própria. Nenhum código Lua, dados, texturas, modelos ou scripts do ZIP são incorporados ou redistribuídos. A licença da versão arquivada mencionada em AVISOS_DE_TERCEIROS.md não foi presumida para este ZIP.

## Implementação
- Grupos de 8x8 células; limites conservadores incluem toda a extensão dos blocos verticais, copas deslocadas e base da maquete.
- Teste de planos em coordenadas homogêneas, com margem; só rejeita quando o grupo inteiro não pode afetar a faixa a rasterizar. Não corta por raio em torno do jogador.
- A ordem dos polígonos visíveis e o estado de pintura mantêm-se; sombras são calculadas sobre o cenário completo, incluindo oclusores fora da câmera. Sem mudanças em lógica, colisão, câmera, preferências, saves, fallback, ou cache R04.
- Caminho de referência sem culling disponível para prova diferencial (CtDioRenderInternal). CtDioRender usa o caminho candidato.

## Prova local sem ROM
test_voxel_visibility.c: 768 comparações de RGB, profundidade e buffer de oclusão idênticas, incluindo câmera nas bordas, blocos atravessando grupos, copas e sombras; quatro estilos, oito larguras (256,306,340,358,398,448,522,544), escalas 1 e 2, e 4 faixas de renderização. ASan+UBSan também aprovados com detect_leaks=0 porque LeakSanitizer não opera sob ptrace no executor.
14.557/24.576 grupos rejeitados (59,2%). Medida sintética só de rasterização, uma execução O2: 1168,13 ms referência vs 1127,21 ms candidato, ~3,5% menor (inclui o custo do descarte; não é FPS de gameplay). Não afirmar redução proporcional de GPU/CPU global. Nenhuma mudança gráfica pretendida.

## Pendências
CI integral e pacotes candidatos Linux/Windows; comparar perfil real nas florestas, transições e combates; confirmar reativação após fallback. Cache de geometria e orçamento de construção incremental do mod de referência merecem investigação posterior com o perfil R04. A construção não deve apresentar geometria desatualizada ou colisão inventada. Priorizar custo real da rasterização e luz, antes de novos efeitos. Não promover para main sem autorização.
