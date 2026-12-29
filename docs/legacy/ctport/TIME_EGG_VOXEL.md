# TE-16 — Dramatic Shape Voxel Mod — 08/12/2026

Decisão do produtor: adicionar o Dramatic Shape Voxel Mod às opções da Time Egg. Exclusivo desta edição; Jerky e main preservadas. Estado: aprovado no escopo, implementação pendente.

> **Atualização 11/12/2026 (Ordem 3):** implementado no jogo como "Diorama voxel (experimental)" em Configurações →
> Vídeo, desligado por padrão. Código próprio (`motor/src/ct_voxel_diorama.h`, nada importado do Dramatic Shape): a
> cena do campo vira caixas 3D a partir da colisão do mapa, câmera em perspectiva, sprites em pé com sombra, recuo ao
> 2D em batalha, menus, mapa-múndi e cenas especiais. Estilo escolhido pelo produtor: "Maquete". Estado: integrado e
> testado pelo Claude, aguardando a homologação do produtor no PC dele. Detalhes e provas:
> `docs/time-egg/ORDEM3-RELATORIO.md`.

> **Atualização 12/12/2026 (V5, identidade própria):** pedido do produtor: o diorama desligava nas batalhas e parecia
> o HD-2D. Refeito como maquete sobre uma base recortada, céu/estúdio ao fundo, sol com sombras projetadas, bonecos em
> blocos, 2x a resolução em vários núcleos, e continua em 3D nas lutas. Inspirado no Dramatic Shape Voxel Mod (MIT),
> sem código copiado. Detalhes e provas: `docs/time-egg/DIORAMA-V5.md`.

## Referência técnica e licença
O projeto original é para Pokémon Gen 1 Recomp, em Lua, API própria, e não um mod pronto para Chrono Trigger. Referência arquivada: https://github.com/ChristianSilvermoon/DramaticShapeVoxelMod-Archive/tree/c6b38f8d4427f5908fdb58294512871040f9bda9 ; commit inspecionado c6b38f8d4427f5908fdb58294512871040f9bda9, manifesto 1.5.4, LICENSE MIT, copyright 2026 DramaticShape. O arquivo se apresenta como preservação até v1.6.0; não confundir com o manifesto efetivamente consultado. Antes de reutilizar código, auditar proveniência e licença por arquivo, preservar avisos MIT. O fork https://github.com/scottcandy34/DramaticShapeVoxelMod-latest informa restrição de redistribuição após v1.6.0: não importar código dessas versões sem autorização. Não copiar dados/arte, ROMs, DLLs de VR ou modelos Pokémon. Nenhuma dependência Steam. Nenhum código externo foi incorporado neste commit.

## Comportamento proposto
- Opção gráfica única: "Modo Voxel" ligado/desligado, inicialmente desligado; referência Dramatic Shape nos créditos. Alternativa ao modo 2.5D existente (não empilhar dois renderizadores espaciais). Widescreen compatível se validado. Configurações automáticas, sem múltiplos controles técnicos.
- Diorama tridimensional real, extrusão seletiva dos tiles, câmera inclinada, profundidade/oclusão correta, personagens e objetos com representação volumétrica ou sprites orientados, sombras e iluminação, água e tilt-shift opcionais conforme desempenho. Não confundir com simples perspectiva pós-processada.
- Renderização baseada nos dados locais legítimos de Chrono Trigger; nada de substituir lógica, colisões, movimento, scripts, eventos ou sincronização de áudio. Menus e textos intactos; cenas ou batalhas sem suporte retornam ao desenho original sem falhar.
- Primeiro protótipo: mapa de campo sintético (sem dados comerciais), altura e máscara por tile, câmera/projeção e z-buffer, personagens com oclusão, testes de determinismo. Depois adaptar aos pontos de integração em motor/src/field.c, fieldnative.c, present.c, present_vk.c, scene_art.c, vis25d.c e battle.c conforme auditoria. Não pressupor API equivalente a Pokémon.
- Validar GPU modesta, fallback 2D, proporções, sombras e camadas, transparências e composição de UI, transições, mapas, batalhas e sequências; medir tempo por quadro. Integração após base de apresentação R65, com TE-09 desempenho automático. Suporte a packs externos de geometria/material só após contrato validado. Não prometer primeira pessoa/VR: não foram solicitados.

## Aceite
Controle único e reversível em Abalone e menu em jogo quando seguro, opção ausente ou explicitamente indisponível até implementação, render real 3D em fixture e jogo local, fallback íntegro, sem alteração em saves/lógica/áudio, sem regressão em 2D, compatibilidade e licenças verificadas. Testes de código não executados neste registro documental.
