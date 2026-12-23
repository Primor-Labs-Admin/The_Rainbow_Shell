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

- Mods de pacote: campos opcionais `requer` e `conflita` no `mod.json` (ver docs/MODS.md); o jogo liga/desliga junto e avisa. Provas: `test_mods_relacoes.gd` (23).

## Fusões e regras dos mods oficiais (22/12)
- **Sons novos** (Som): `golpes_novos` + `orquestra` numa linha: Original / Só golpes / Só orquestra / Tudo. Sem um dos dois instalados, cada um mantém a sua linha. Também deixou de repetir esses dois mods como "ajuste extra" na aba Som.
- Tabela `REGRAS_OFICIAIS` (`mods.gd`): `menus_amplos`, `objetos_laterais`, `regras_cenario` e `regras_sequencias` **requerem** `apresentacao_widescreen` (o jogo recusa iniciar sem ela: `importar_rom.gd`); `magias_rapidas` **conflita** com `temporizacao` (dito na descrição do mod e em `mods_nativo.gd`). `ajustes_mapas` não depende de nada (a checagem dele é à parte).
- `retratos_novos` liga a "Interface moderna no jogo" junto; desligar a interface desliga os retratos.
- Não fundi `magias_rapidas` com `temporizacao`: são incompatíveis entre si, não níveis de uma mesma coisa.
- **Como desfazer**: esvaziar `REGRAS_OFICIAIS`; para a fusão, `_sons_novos_ativo()` devolver `false` (as linhas antigas voltam).

## Provas
`test_menu_octopath.gd` (45), `test_menu_organizado.gd` (87), `madreperola/test_launcher.gd` (57), `test_global_ui_theme.gd` (só a falha antiga de atualização offline).

## Madrepérola com painéis claros (22/12)
Só o menu (ajustes e tela inicial): painéis creme perolado com texto escuro e bronze, combinando com a arte clara de `fundos/menu_madreperola*.jpg`. As janelas dentro do jogo na Madrepérola seguem como antes. Paleta: constantes `CL_*` em `menu.gd`. Para voltar ao escuro, trocar o mapa de `_tema_cor` e `_tema_caixa` pelas cores `Madre.*` (veja o histórico do PR).

## Menu do Y em lista lateral (23/12)
- Com a tela larga e o layout `menus_amplos`, o Y abre a lista das seis opções à esquerda, o cabeçalho (dica da opção,
  tempo e ouro) e um cartão por personagem (figura, nome, nível, EXP e quanto falta, os quatro equipamentos com ícone e
  nome, HP e MP com barras). Desenhado em `motor/src/menu_wide.c` (`renderMainOcto`, `cardOcto`, `headerItemOcto`); as
  posições são do próprio motor, o `menus.txt` do mod só dá as palavras, os ícones e a fonte.
- Missões não aparece (`MISSOES_ABA_PRONTA=false`): o desenho novo só vale com `missoesAba == 0`.
- Cores de cada interface no menu do Y (`ui_abalone.gd`, `y_claro()` / `y_egg()`): Madrepérola = creme perolado, letra
  escura e bronze (as mesmas do launcher); Time Egg = noite índigo e âmbar; Abalone = turquesa de sempre.
- Letras dentro das janelas: cada texto guarda a menor janela que o contém (`_marcar_janela`); a letra lisa encolhe
  até caber em largura e altura e desliza para dentro se ainda passar da borda (`_texto`).
- Sem tela larga (4:3) o Y continua o da ROM, só com as cores novas.
