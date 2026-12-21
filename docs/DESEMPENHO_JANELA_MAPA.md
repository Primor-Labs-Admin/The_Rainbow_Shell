# Desempenho com tela larga, 2.5D e voxel: o mapa só onde a tela está (21/12/2026)

Relato do produtor: com tela larga, 2.5D e voxel ligados juntos, janelas travam ao abrir, o quadro cai e há
travadas; desligando qualquer um, melhora.

## Causa medida

`CtFieldSceneBake` (scene.c) recompunha o mapa **inteiro** — até 64×64 metatiles, 1024×1024 px, doze vezes a
tela 16:9 de 398×224 — a cada tile animado, ciclo de paleta, rolagem de camada própria ou cópia de tiles. Em
salas com nuvens, névoa ou água isso é quase todo quadro. Além disso, a cada bake as seis imagens de camada
(`CtFieldSceneLayers`) eram refeitas para o teste de "céu escondido" da tela larga (`fieldHiddenBg`).

Perfil (perf, 2 núcleos, Death Peak loc 246, 2D): bake 69% do quadro (draw_layer 58%), camadas 15%.

## Correção

- `CtFieldSceneBakeWindow`: a re-bake compõe só a janela que a tela usa (tela + 64 px de cada lado, 48 em
  cima e embaixo), no lugar, nos buffers da última bake (canvas, máscara de prioridade, cobertura, níveis,
  telas principal/secundária, camada de movimento). O campo refaz a janela quando a tela sai dela.
  Bake inteira continua: na luta, nas sondas/dumps, e com `CT_NO_WINBAKE=1`. Com o voxel a janela é a sala
  inteira (a máscara de rolagem que o diorama lê) mais a tela.
- Camadas só são redesenhadas quando tiles, chips, paleta ou chips retidos mudam (chave de 64 bits);
  `fieldHiddenBg` guarda a resposta por essa chave e pelos deslocamentos.
- Cópias de tiles do script e do streamer entram na bake única do quadro.
- Quadro atrasado que o ritmo pula não desenha 2.5D nem voxel (ninguém o vê).
- O quadro nativo do Abalone não passa mais pela janela SDL invisível (upload/desenho/present).
- Abalone: o registro de interface (TUI1) só é relido e redesenhado quando o conteúdo muda.

## Prova de imagem idêntica

`tools/te_quadros_prova.py` roda a mesma rota quadro a quadro (motor embutido, `--walkpipe`, sem ritmo) e
grava o hash de cada quadro apresentado. Com e sem `CT_NO_WINBAKE=1`: 15 salas × 2D / 2.5D / 4:3 / voxel
(16:9), 1.700 quadros cada, **60 de 60 iguais**.

## Medida em tempo real (te_host, 2 núcleos, rota de 15 s, esperas > 25 ms somadas nas 15 salas)

| modo  | antes | depois |
|-------|------:|-------:|
| 2D    |   802 |      6 |
| 2.5D  |   875 |     10 |
| voxel |   925 |    216 |

Death Peak: 20 → 60 q/s (2D), 15 → 60 (2.5D), 20 → 60 (voxel). O que resta no voxel (sala 214 e Monte Woe
393) é o próprio rasterizador do diorama (`CtDioTri`, >50% do quadro com 2 núcleos); ele já divide o trabalho
pelos núcleos que houver.
