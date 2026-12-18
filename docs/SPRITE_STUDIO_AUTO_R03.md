# Rainbow Sprite Studio — R03 Automação 3D offline

Base: work/anime-hd-sprite-studio-r02, c7a86fcc1c7f658f9d9a34e45e960f5835920974.
Subetapa artística experimental, sem alteração de versão, motor, main, saves,
ROM, release ou ativação de arte alternativa. Nenhum recurso comercial incluído.

## Entrega

- Uma marionete geométrica original, criada por código no Blender, com hierarquia
  de pivôs articulados (não armature/skinning), três poses, materiais coloridos,
  luz de três pontos e câmera ortográfica. Renderização Cycles CPU em background.
- Piso corrigido para cada pose, pivô projetado verificado pela câmera, mesma
  escala em células retangulares, fundo transparente e validação de recorte.
- O orquestrador chama o Blender sem shell, limita tempo, registra log local,
  recusa poses e margens desconhecidas e não sobrescreve pastas.
- PNGs RGBA 2x/4x, atlas, manifesto e GIF usando o empacotador R01 sem alterações.

## Executar

Requer Python com Pillow e Blender 4.x acessível pelo PATH. Usar uma pasta nova.

    python tools/sprite_studio_blender.py tools/sprite_studio_hd_demo.json minha_demo_3d
    python -m unittest discover -s tests -p test_sprite_studio_blender.py -v

Alternativamente informar --blender /caminho/blender. Um diretório de saída de
render falho é mantido para diagnóstico e não reutilizado automaticamente.

## Evidência local

Blender 4.3.2, Cycles CPU, 64 amostras, sem denoiser (a build local não possui OIDN).
Quatro testes passaram, incluindo dois renders reais: 4x com 3 quadros,
2x com célula retangular e âncora não central, alfa e dimensões, poses distintas,
recusa de entrada e preservação de diretório existente. Inspeção visual do atlas
original: silhuetas inteiras, expressão e materiais consistentes, movimento visível.
Não é cel-shading final nem biblioteca de animações; não foi testado no CachyOS
do produtor ou Intel Arc. Não houve teste de integração, gameplay ou build do motor.

## Continuidade

R03 artística seguinte: permitir entrada de modelo original/autorizado com rig e
animações, padronizar vistas e estados, melhorar o acabamento, validar consistência
de identidade e qualidade da animação. A frente genérica do compositor permanece
separada e exige associação confiável, fallback e testes próprios. O atlas de
demonstração não é um recurso jogável nem autorização de substituição.
