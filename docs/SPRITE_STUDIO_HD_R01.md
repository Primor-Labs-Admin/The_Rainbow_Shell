# Rainbow Sprite Studio — R01 (offline, experimental)

O primeiro estágio é separar a produção artística da apresentação nativa. A ferramenta
trabalha com arte própria/licenciada e um layout explícito; não contém nem extrai arte,
ROM ou dados do jogo. O piloto usa três quadros de teste sintéticos, não personagens comerciais.

## Executar no Linux ou Windows

Python 3.10+ e Pillow (ambiente virtual recomendado). Nenhuma API paga.
Na raiz do repositório, com Pillow instalado:

    python tools/sprite_studio_hd.py templates tools/sprite_studio_hd_demo.json trabalho_hd

Abra os PNG transparentes de `trabalho_hd/frames` em seu editor. O guia separado marca
cada célula e o pivô. Desenhe arte original/licenciada em cada célula, sem cortar, alterar
a resolução ou deslocar o pivô. O editor deve salvar RGBA, não PNG indexado. Para arte
já organizada em uma folha HD de mesmas dimensões:

    python tools/sprite_studio_hd.py split tools/sprite_studio_hd_demo.json minha_arte.png quadros_hd

Depois de editar todos os quadros:

    python tools/sprite_studio_hd.py pack tools/sprite_studio_hd_demo.json trabalho_hd/frames resultado_hd

Use caminhos novos para a saída. O programa nunca sobrescreve uma pasta existente.
O resultado contém atlas.png, preview.gif (pivôs alinhados) e manifest.json, incluindo
hash SHA-256, retângulos originais e físicos, duração, âncora e caixa alfa de cada quadro.
O GIF possui a resolução temporal do formato GIF (10 ms); o manifesto conserva os valores.
Alinhamento do pivô é geométrico; a consistência anatômica e visual exige revisão humana.

## Layout

- size: dimensões lógicas do atlas.
- factor: 2 ou 4; dimensões físicas = dimensões lógicas × fator.
- frames: retângulos [x,y,w,h] sem sobreposição, identificador único e seguro,
  anchor [x,y] relativa ao retângulo (pode ficar fora) e duration_ms.
- O layout demo é inventado e não corresponde a IDs de jogo reais.
- Sem detecção automática a partir de folhas coloridas, fundo magenta ou imagens
  compostas; metadados devem vir de fonte autorizada e ser conferidos.
- Nenhuma reamostragem. Rejeita quadros faltantes, vazios, totalmente opacos ou
  com dimensões erradas. Orçamento de memória limitado. Não transforma RGB em RGBA.

## Integração posterior (R02+)

A branch candidata já inclui `ct_hd_index.h`, `ct_hd_local.h`,
`ct_hd_audited_render.h` e validação CTIX no launcher. Atualmente o protocolo é
baseado em tiles 8×8/origem e aceita fatores 2 e 4; não autoriza substituições por
quadro completo. O manifesto desta ferramenta NÃO é CTIX, não é mod instalável,
não fornece autorização e não altera o renderizador. O modo HD completo continua desligado.
Não prometer silhuetas novas com o compositor atual: ele só consegue substituir
pixels cuja origem e prioridade foram comprovadas.

R02: estabelecer identificação independente de instancia + quadro + fase
de animação e testar cobertura integral de desenho no motor com arte sintética.
R03: projetar compositor por quadros RGBA com prioridade/oclusão e pontos de
ancoragem; preservar lógica, colisões e tempo; fallback exato ao render atual.
R04: integrar configuração reversível, sem mudar preferência padrão; validar
widescreen, efeitos de luz, 2.5D, voxel, combate e transições separadamente.
R05: produção em escala de recursos artísticos próprios/licenciados com homologação
de poses e animações; validar desempenho em Linux/Windows antes de considerar release.

## Testes

    python -m unittest discover -s tests -p test_sprite_studio_hd.py -v

R01: 8 testes locais com Pillow 13.0.0: round trip sem alterar pixels, separação,
âncoras/durações, sobreposição, ID duplicado, escala inválida, tamanho incorreto,
quadros opacos e vazios (ver casos no arquivo). Nenhuma partida física foi testada.
