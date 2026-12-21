# Diorama V7: o que fica em pé e o que fica deitado (21/12/2026)

Pedido do produtor: o voxel devia escolher quais elementos do cenário ficam em pé e quais ficam deitados, como o
mod de voxel do Pokémon faz. Do mod só veio a ideia (perfil por estrutura); nenhum código foi copiado.

## Antes (V6)

Tudo o que flutua sobre o chão (camada de prioridade do cenário: copas de árvore, bandeiras, toldos) virava uma
placa deitada numa altura só. Numa floresta, onde as copas ocupam mais que o chão, a regra antiga ainda pintava
as copas no próprio chão.

## Agora (V7, `CtDioStyle.stand`)

Em `CtDioBuildScene`, cada coluna de células flutuantes é classificada:

| Fica em pé | Continua deitado |
| --- | --- |
| coluna de até 8 células (`CT_DIO_STAND_ROWS`) sobre chão livre | coluna mais funda (teto por onde se anda) |
| a beirada da copa (célula de chão com um pouco da arte, ao norte ou ao lado) | o que pende de parede, de sebe ou da borda da sala |
| | a beirada de um terraço (bloco logo ao sul) |
| | arco ou portão pequeno (até 32 células) cujas pernas terminam 2+ células abaixo do topo |
| | tudo o que está no anel de mundo continuado fora da sala |

O que fica em pé vira um cartão de frente para a câmera, plantado no pé da coluna (a borda da frente da antiga
placa), com laterais de 10 texels onde a coluna vizinha não está tão ao sul, e projeta sombra comprida para o
noroeste (sol no sudeste). Os cartões são desenhados antes do chão, para o chão escondido falhar logo no teste de
profundidade.

## Liga e desliga

- Padrão: **ligado** nos três estilos V6 (`CtDioStylePreset` 0/1/2), escolha do produtor em 21/12/2026. O V5
  (estilo 3, "Maquete") não usa.
- Motor: `CT_TE_VOXEL_EMPE=0` desliga.
- Desligado, a imagem é byte a byte a do R04/V6 (`tests/rainbow/voxel_raster_controls.sh`).

## Provas (nuvem, 21/12)

- `tests/rainbow/test_voxel_diorama_v7.c`: 48 verificações, cada regra com controle negativo; 6/6 mutações das
  regras (sul livre, arco pequeno, parede ao norte, limite de 8, anel, beirada sem arte) detectadas.
- `test_voxel_visibility.c` ganhou o estilo com V7 ligado: 960 comparações iguais com e sem o recorte.
- V4 51/0, V5 145/0, V6 247/0, live 53/0, surface, actors, sun cache 576 quadros, diferencial R04 + 8/8 controles.
- Custo (73 quadros reais da bancada local, 1 núcleo, escala 2, mínimo de 7 rodadas): média igual (0,96 a 0,99
  do V6); florestas com muitas copas em pé de 2% a 6% mais caras; áreas sem copas em pé iguais. No jogo (4 núcleos,
  floresta de Guardia) a média do desenho foi de 4,6 para 5,0 ms.

## Limites conhecidos

- A parte de cima de muitas copas está na camada de baixo do cenário (não na de prioridade): ela continua deitada
  atrás do cartão, e o topo do cartão sai reto.
- Copas na borda de baixo da tela, perto da câmera, ficam grandes.
- Personagem atrás de uma copa em pé aparece só pela silhueta (como atrás da placa no V6).
