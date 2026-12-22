# Menus no estilo Octopath e interface Time Egg (22/12)

## Layout
- **Abalone e Madrepérola**: opções à esquerda (coluna encostada na borda), itens à direita, caixa de descrição da opção escolhida no pé do painel. Tela inicial com a mesma coluna e arte de destaque.
- **Time Egg**: abas na horizontal no alto, uma folha larga embaixo (Baixo entra na folha, Cima na primeira linha volta às abas, Esquerda/Direita trocam de aba). Paleta índigo e âmbar, moldura de astrolábio. Dentro do jogo, as janelas seguem o estilo Abalone (só o menu tem a aparência própria).
- Navegação (Abalone/Madrepérola): Cima/Baixo na coluna mostram a aba na hora; Direita ou A entram nos itens; Esquerda numa linha sem valor ou B voltam; Q/E e LB/RB trocam de aba mesmo com o cursor nos itens.

## Arte de fundo
`abalone/project/fundos/menu_<tema>.jpg` (ajustes) e `menu_<tema>_inicio.jpg` (tela inicial), 1920x1080, temas `abalone`, `madreperola`, `timeegg`. Um arquivo `.png`/`.jpg` com o mesmo nome em `user://fundos/` (pasta do jogador) vale no lugar do que vem no pacote. Sem arquivo, o menu usa o degradê do tema.

## Agrupamento das opções
Geral (modo, tema, idioma, outros recursos, restaurar) · Tela (janela, imagem, personagens) · Efeitos visuais (câmera/tela ampla, profundidade, desempenho) · Interface (janelas do jogo, retratos, mapa) · Combate (durante a luta, animações e ritmo, balanceamento) · Som (vozes, música e efeitos, instrumentos e sincronização, menu) · Controles · Acessibilidade (luz e movimento, texto) · Salvamentos (seus jogos, cópias automáticas, recuperar, save antigo) · Mods · Sobre.

## Regras entre recursos
- Diorama 3D voxel, Crono falante e menu de combate compacto precisam da "Interface moderna no jogo": ligar um deles liga a interface junto; desligar a interface desliga os três (a mensagem diz o que foi desligado).
- HD-2D e diorama voxel não ficam juntos (o voxel já trocava filtros incompatíveis; o HD-2D recusa ligar com o voxel ativo).

- Mods de pacote: campos opcionais `requer` e `conflita` no `mod.json` (ver docs/MODS.md); o jogo liga/desliga junto e avisa. Provas: `test_mods_relacoes.gd` (19).

## Provas
`test_menu_octopath.gd` (45), `test_menu_organizado.gd` (87), `madreperola/test_launcher.gd` (57), `test_global_ui_theme.gd` (só a falha antiga de atualização offline).
