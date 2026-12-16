# Madrepérola — decisão e Design System R02 (2026-12-15)

## Decisão de direção artística
O produtor aprovou o conceito evoluído da Abalone e renomeou-o **Madrepérola** (substitui "Abalone Signature"). Identificador interno `madreperola`. Abalone atual e apresentação clássica permanecem independentes e inalteradas. Não confundir tema com modo de jogo. Não mudar a versão 1.0.8 nem a release v1.08.

R01: fantasia, viagem temporal, bronze envelhecido e nácar iridescente; fundos #10151E/#202F42, bronze #9C784B, ouro #D4B77C, verde #60B5AB, violeta #897BAF, texto #E6DFD1/#A9B3C1. Ornamentos concentrados nas bordas; combate compacto; sem copiar arte de outros jogos. Tipografia de títulos serifada, funcional legível em PT-BR e EN. Uma função por controle, respeitar acessibilidade, redução de efeitos e opacidade existente.

## R02 — entrega
Base pública de distribuição The_Rainbow_Shell, main 747b983c8b39c30310dab41d758bf27ef72ce1ad, CI push 49266110184 success (base somente). Branch isolada design/madreperola-r02. Nenhuma alteração em arquivos existentes. Não altera ctport, Jerky, main, TUI1, saves, entrada, mods, idiomas ou lógica. Sem ROM/arte comercial e sem novos binários.

- `abalone/project/madreperola/design.gd`: tokens, Theme/StyleBox, estados, foco visível, escala 1–1.5, opacidade de painel, 11 ícones SVG gerados em memória e cache limitado, moldura iridescente, cursor alvo, barras HP/MP/ATB e contraste.
- `preview.gd` e `preview.tscn`: laboratório isolado de controles, com textos sintéticos bilíngues; não são menu real, nem cena do jogo.
- `test_design.gd`: testes automáticos de paleta, contraste, controle negativo, estados, opacidade, escala, ícones, cache e montagem do laboratório; captura gráfica opcional de 4 proporções.
- CI própria em branch de design; não publica release. Resultado deve ser consultado pelo SHA da entrega.

Godot 4.4.1, a mesma versão da CI existente. Fonte funcional padrão Godot; fonte serifada dependente das fontes instaladas, fallback do Godot; seleção final de fonte livre e portável pendente. Sem shader animado ou textura externa nesta fundação. Não confundir com implementação de toda a identidade: fundo texturizado, botões lapidados, ornamentos detalhados, animação e assinatura sonora permanecem para refinamento.

## Testar
Na raiz do repo:
```sh
godot --headless --path abalone/project --script res://madreperola/test_design.gd
godot --path abalone/project res://madreperola/preview.tscn
godot --path abalone/project --script res://madreperola/test_design.gd -- --capture
```
Capturas em user://, sintéticas. Não constituem gameplay ou homologação artística. Não substituir release anterior. Não houve execução local Godot nesta sessão; a execução CI remota abaixo confirmou o código.

## Próximo lote — R03
Auditar menu.gd/launcher_nativo.gd, criar preferência de tema (Abalone padrão até homologação, Madrepérola opt-in), integração sem duplicar lógica, preservar fluxo, idioma, efeitos reduzidos, navegação e saves. Comparar ambos na mesma tela. R04 menus internos; R05 HUD/combate com seleção independente de alvo; R06 diálogo/mapa; R07 refinamento audiovisual; R08 homologação Linux/Windows e distribuição. Não alterar TUI1 sem necessidade justificada; usar a documentação docs/TUI1.md e docs/COMPACT_TARGET_SELECTION.md.


## Evidência consolidada — 15/12/2026
Commit de código caa1c40b408cee6cb7ecfb32937dc489c3ec8a50. CI [49525847058](https://github.com/Primor-Labs-Admin/The_Rainbow_Shell/actions/runs/49525847058): concluída, success. Job 152477038856: Godot 4.4.1 headless, 38 verificações, 0 falhas; Xvfb com software GL, 50 verificações (incluem as 38 anteriores), 0 falhas; quatro capturas 960×720, 1280×720, 1280×800, 1680×720, dimensões verificadas. [Artefato ZIP 16870544350](https://github.com/Primor-Labs-Admin/The_Rainbow_Shell/actions/runs/49525847058/artifacts/16870544350), 140782 bytes. Avisos do ambiente virtual: VSync não suportado, ALSA indisponível com fallback dummy, depreciação de ações Node. Não houve teste de áudio, gameplay, Windows, integração de tema com launcher/TUI1, inspeção visual humana ou medição de desempenho. Contraste calculado independentemente a partir dos tokens publicados: seis pares 6.40–13.80:1; controle negativo 1:1. Main verificada intacta em 747b983c. Este registro é documental; não muda o código testado nem a release.
