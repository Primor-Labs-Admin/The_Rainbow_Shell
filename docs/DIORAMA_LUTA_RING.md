# Diorama na luta: queda para 2D por "ring"

Sintoma (Alysson, 19/12): na luta o diorama cai para o 2D e volta, em vez de ficar 3D.

Causa (medida com `CT_TE_NATIVE_VOXEL=1 CT_TE_VOXEL_WHY=2`, save Black Omen slot 2, luta do trono): o bloqueio
`ring` (células do mapa reescritas pelo jogo, `CtFieldSceneRingCells`) valia também na luta. Na luta essas
células são as das janelas e efeitos do próprio combate, que já vão na imagem fixa; a arena 3D não depende delas.

Medida (linha `[voxel-frame]` por quadro de luta):
- antes: 994 quadros de luta, 170 seguidos em 3D e depois ~320 em 2D alternando em trechos de 2 a 36 quadros;
- depois: 994 de 994 em 3D.

Correção: `ring` só bloqueia fora da luta (motor/src/field.c). Novo diagnóstico de teste:
`CT_TE_VOXEL_WHY=2` imprime `[voxel-frame] fN bp= bc= motivo` por quadro de luta.

Ideias do Dramatic Shape Voxel Mod (ChristianSilvermoon; só ideias, nenhum código copiado): decidir 2D/3D da luta
na entrada e não alternar por quadro; desenhar efeitos por cima do 3D em vez de recuar para 2D.

## Estilo Miniatura: o desfoque poupa os bonecos
Ideia do mod original (a lente desfoca o mundo e não os sujeitos). `CtDioView.fig` marca os pixels dos bonecos; no
`CtDioFrameFinish` o desfoque (tilt) guarda uma cópia nítida e devolve os pixels dos bonecos. Só vale com tilt (estilo 1);
os estilos padrão não mudam (sem tilt a máscara nem é escrita). Prova: `test_voxel_diorama_v6` 247/0 (ASan+UBSan) com
controle negativo (sem a máscara o desfoque alcança o boneco), contagem > 0 de pixels mascarados e nada fora da máscara muda;
v5 145/0 e v4 51/0.
