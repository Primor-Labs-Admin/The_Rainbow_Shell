# Menu do Rainbow Shell reorganizado (21/12)

Pedido do produtor: agrupar e renomear as funções do menu (Configurações) para ficar mais fácil de usar, nas duas
interfaces (Abalone e Madrepérola) e nos dois idiomas. As duas interfaces desenham o mesmo menu (`menu.gd` +
`launcher_nativo.gd::_menu_linhas`), então a mudança vale para as duas de uma vez.

## Abas (antes → agora)

| Antes | Agora | O que tem |
|---|---|---|
| Idioma (+ "Modo de jogo" repetido em todas as abas) | **Geral** | Modo de jogo, Restaurar configuração recomendada · Tema da interface · Idioma (menus, telas do jogo, diálogos e vozes juntos), Crono falante |
| Vídeo (17 linhas misturadas) | **Tela** | Janela: modo de exibição, proporção, VSync, Tela ampla · Imagem: filtro, resolução interna, movimentos suaves, recorte |
| — | **Efeitos visuais** | Profundidade 2.5D (HD-2D), Diorama 3D voxel · Desempenho: ajuste automático + aviso de combinações pesadas |
| — | **Interface** | Interface moderna no jogo, Menu de combate, Retratos · Mapa: Minimapa (vinha de Salvamentos) · mods de janelas |
| Jogabilidade | **Combate** | Cursor segue quem está pronto, Ataque automático, velocidade das magias |
| Som | **Som** | Vozes · Música e efeitos (a sincronização de som, que estava em Jogabilidade, veio para cá) |
| Controle + Teclado | **Controles** | "Configurar: Teclado/Controle" troca o dispositivo na mesma aba · Atalhos (F10, F12, navegação) |
| Acessibilidade | **Acessibilidade** | igual |
| Salvamentos | **Salvamentos** | Seus jogos · Cópias automáticas · Recuperar um save |
| Recursos | **Mods** | Instalar · Remover · Ajuda |
| Sobre | **Sobre** | igual |

- Títulos de grupo dentro das abas: linhas `tipo: "secao"` (letra menor, cor de destaque, nunca recebem o cursor).
- Ids antigos continuam valendo: `idioma` abre Geral, `teclado`/`gamepad` abrem Controles já no dispositivo certo
  (`menu.gd::ALIAS_ABAS`, `launcher_nativo.gd::_aba_alias`). Os grupos 0–4 mantêm os números; 5 = Efeitos visuais,
  6 = Interface (`GRUPO_ABA`).
- Nenhuma preferência gravada mudou de nome: só a posição e o rótulo das linhas.
- Nomes trocados: Interface Abalone no jogo → Interface moderna no jogo (vale também no tema Madrepérola);
  Profundidade e iluminação → Profundidade 2.5D; Diorama voxel → Diorama 3D voxel; Desempenho adaptativo → Ajuste
  automático de desempenho; Cursor vai para quem ficou pronto → Cursor segue quem está pronto; Slots → Jogos;
  Restaurar perfil recomendado → Restaurar configuração recomendada; Recursos → Mods.

## Provas

`abalone/project/test_menu_organizado.gd` (cópia em `/tmp/trs-menuorg-…`, com Xvfb grava capturas em
`TRS_TEST_CAPTURE_DIR`): ordem das abas, ids antigos, cada opção em uma aba só e nenhuma perdida, títulos sem cursor,
última aba acima de "‹ Início", e nenhum nome, valor ou descrição em português com a interface em inglês.
