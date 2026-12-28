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
- Desligar a "Interface moderna no jogo" pede confirmação e diz o que cai junto; o diálogo abre em "Manter ligada". Ligar não pergunta.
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

## Menu do Y em lista lateral (23/12, 1.1.5)

Referência do Alysson ("Menu principal (botão Y)"), elemento por elemento:

| Elemento da referência | Como está |
|---|---|
| Moldura ornamentada, pérolas nos cantos, botão X | Painel de tipo 6 (TUI1): o Abalone desenha a moldura com as cores de cada interface (Abalone turquesa, Madrepérola creme/bronze, Time Egg índigo/âmbar). O X é enfeite (B fecha). |
| Lista à esquerda, ícone por item, separadores | Seis opções do jogo (Equipar, Itens, Técnicas, Ajustes, Grupo, Salvar) com o ícone de cada uma e divisores (painel tipo 7). |
| Barra de cima: local, relógio, ouro | Época do jogo (nome da época em português/inglês), relógio e moeda com o ouro. |
| Três cartões com retrato grande | Retrato ilustrado (módulo `retratos_novos`) ou, sem ele, o boneco do jogo numa moldura. |
| Nome, LV, classe | Nome do jogo, Nv, classe própria do menu (Espadachim, Curandeira, Inventora, Autômato, Cavaleiro, Guerreira, Mago). |
| Barra de EXP | Só quando a tabela de níveis do jogo está disponível ao motor; sem ela, o número do EXP. |
| Fileira de ícones de equipamento | Quatro caixas (arma, elmo, armadura, acessório) com o ícone do tipo. |
| Barras de HP e MP | Como na referência. |
| Diário / Mapa-múndi / Atributos | Não existem no jogo e não foram inventados; Missões e o Diário de Aventura foram **removidos do código**. |

O layout (texto, fonte própria e seis ícones) está **embutido no motor** (`menu_wide_builtin.c`, gerado por
`tools/gen_menu_builtin.py`), então vale sem nenhum mod, com a interface Abalone ligada; `TRS_MENU_OCTO=0` volta ao menu
da ROM. Em 4:3 (256 px) os cartões viram três linhas (retrato à esquerda; nome, nível, classe, HP e MP); EXP e
equipamento ficam em Equipar. Letras maiores que a janela encolhem para caber (`_marcar_janela` em `ui_abalone.gd`).

## Time Egg dentro do jogo (24/12)

O Time Egg tem as próprias janelas em todas as telas do jogo; antes, só trocava as cores do desenho do Abalone.
`abalone/project/timeegg/janela.gd` desenha placas de latão de cantos cortados, mostrador e régua de astrolábio, o ovo de
âmbar, ponteiros de relógio (menu e alvo da luta), setas de rolagem, barras com a marca de cada quarto, aro dos retratos
e a moldura da pausa e das confirmações. O painel antigo de combate (`battle_hud.gd`) usa as mesmas peças.

- Só desenho: letras, cursores e barras ficam no mesmo lugar do Abalone (`timeegg/test_janela.gd` compara os dois).
- `Temas.no_jogo("timeegg")` agora devolve `timeegg`; `com_design` continua só com Madrepérola e Rebirth.
- O app grava `TRST1E` em `ui-theme`; o motor usa a paleta do tema no minimapa e na barra de rolagem dos Itens.
  Um motor mais antigo ignora o `E` e segue com as cores com que abriu.
