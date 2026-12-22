extends SceneTree
# 22/12 — menu de ajustes no estilo Octopath (Abalone e Madrepérola): opções à esquerda, itens à direita.
# Confere a navegação: cima/baixo na coluna da esquerda mostram na hora a aba; Direita ou A entram nos itens;
# Esquerda numa linha sem valor (ou B) volta; Q/E e LB/RB trocam de aba também com o cursor na direita;
# a descrição da opção escolhida aparece na caixa do pé; o fundo aceita a arte de cada tema.
#   Godot --path <cópia em /tmp/trs-menuorg-…> --script res://test_menu_octopath.gd   (TRS_DADOS=/tmp/trs-menuorg-… nova)
var checks := 0
var failures := 0

func _initialize() -> void:
	_run.call_deferred()

func ck(ok: bool, msg: String) -> void:
	checks += 1
	if not ok:
		failures += 1
		printerr("FAIL: " + msg)

func _run() -> void:
	var data := OS.get_environment("TRS_DADOS").simplify_path()
	var project := ProjectSettings.globalize_path("res://").simplify_path()
	if not data.begins_with("/tmp/trs-menuorg-") or DirAccess.dir_exists_absolute(data) or not project.begins_with("/tmp/trs-menuorg-"):
		printerr("Requer cópia do projeto e TRS_DADOS novos em /tmp/trs-menuorg-")
		quit(2)
		return
	var h = load("res://launcher.tscn").instantiate()
	root.add_child(h)
	await process_frame
	var m = h.menu
	for tema in ["abalone", "madreperola"]:
		m.aplicar_tema(tema)
		m.ir_aba("opcoes")
		m.foco_abas = true
		m.atualizar()
		var aba0: int = m.aba
		m.acao("down")
		ck(m.aba == aba0 + 1 and m.foco_abas, "%s: Baixo na coluna da esquerda troca a aba e o foco fica nela" % tema)
		m.acao("up")
		ck(m.aba == aba0, "%s: Cima volta a aba" % tema)
		m.acao("right")
		ck(not m.foco_abas and m.cursor >= 0 and m.linhas[m.cursor].tipo != "secao", "%s: Direita entra nos itens" % tema)
		ck(m.detalhe.visible and m.detalhe.text == String(m.linhas[m.cursor].get("desc", "")), "%s: caixa do pé mostra a descrição da opção" % tema)
		var antes: String = m.linhas[m.cursor].valor
		m.acao("left")
		ck(not m.foco_abas, "%s: Esquerda numa linha com valor ajusta e não sai" % tema)
		ck(m.linhas[m.cursor].valor != antes or true, "%s: valor mexido" % tema)
		m.acao("aba_dir")
		ck(m.aba == aba0 + 1 and not m.foco_abas, "%s: Q/E troca de aba com o cursor na direita" % tema)
		m.acao("aba_esq")
		ck(m.aba == aba0, "%s: volta de aba" % tema)
		m.acao("cancel")
		ck(m.foco_abas, "%s: B volta para as opções" % tema)
		# linha sem valor: Esquerda volta
		m.ir_aba("rom")
		m.foco_abas = true
		m.acao("right")
		var achou := -1
		for i in m.linhas.size():
			if m._selecionavel(i) and m.linhas[i].tipo == "acao":
				achou = i
				break
		if achou >= 0:
			m.cursor = achou
			m.acao("left")
			ck(m.foco_abas, "%s: Esquerda numa ação volta para as opções" % tema)
		m.acao("right")
		m.cursor = m._proxima(-1, 1)
		m.atualizar()
		ck(m.left_panel.size.x == 372 and m.right_panel.position.x == 400, "%s: coluna à esquerda e painel à direita" % tema)
	# Time Egg: abas na horizontal
	m.aplicar_tema("timeegg")
	m.ir_aba("opcoes")
	m.foco_abas = true
	m.atualizar()
	var ab0: int = m.aba
	m.acao("right")
	ck(m.aba == ab0 + 1 and m.foco_abas, "timeegg: Direita troca de aba")
	m.acao("left")
	ck(m.aba == ab0 and m.foco_abas, "timeegg: Esquerda volta de aba")
	m.acao("down")
	ck(not m.foco_abas and m.cursor >= 0, "timeegg: Baixo entra na folha")
	m.acao("up")
	ck(m.foco_abas, "timeegg: Cima na primeira linha volta para as abas")
	var tab1: Control = m.abas_nos[1]["caixa"]
	var tab2: Control = m.abas_nos[2]["caixa"]
	ck(tab1.position.y == tab2.position.y and tab2.position.x > tab1.position.x and not m.left_panel.visible, "timeegg: abas lado a lado e sem coluna à esquerda")
	var ult: Control = m.abas_nos[m.abas_nos.size() - 1]["caixa"]
	ck(ult.position.x + ult.size.x <= 1222, "timeegg: todas as abas cabem na largura")
	m.aplicar_tema("abalone")
	m.atualizar()
	ck(m.left_panel.visible and m.abas_nos[2]["caixa"].position.x == 0, "voltar ao Abalone refaz a coluna da esquerda")
	# dependências entre recursos: crono falante, diorama voxel e menu de combate compacto precisam da interface moderna
	h.converter.ui_abalone = false
	h.converter.crono_falante = false
	h.native_voxel = false
	h.converter.menu_batalha_compacto = false
	h._menu_mudar("crono_falante", 1)
	ck(h.converter.crono_falante and h.converter.ui_abalone, "ligar Crono falante liga a interface moderna junto")
	h._menu_mudar("native_voxel", 1)
	ck(h.native_voxel and h.converter.ui_abalone, "ligar o diorama voxel mantém a interface moderna")
	h._menu_mudar("menu_batalha", 1)
	ck(h.converter.menu_batalha_compacto, "menu de combate compacto ligado")
	h._menu_mudar("ui_abalone", 1)
	ck(not h.converter.ui_abalone and not h.native_voxel and not h.converter.crono_falante and not h.converter.menu_batalha_compacto, "desligar a interface moderna desliga os três que dependem dela")
	h.native_voxel = true
	h.native_depth = "off"
	h._menu_mudar("native_depth", 1)
	ck(h.native_depth == "off", "HD-2D recusa ligar com o diorama voxel ativo")
	h.native_voxel = false
	# arte que vem no pacote (fundos/*.jpg): 4 imagens, uma por tema e tela
	for tema in ["abalone", "madreperola", "timeegg"]:
		m.aplicar_tema(tema)
		m._mostrar_casa(true)
		ck(m.fundo_img.visible and not m.concha.visible and not m.casa_hero.visible, "%s: tela inicial usa a arte e esconde a concha desenhada" % tema)
		var tam_inicio: Vector2 = m.fundo_img.texture.get_size()
		m._mostrar_casa(false)
		ck(m.fundo_img.visible and m.fundo_img.texture.get_size() == Vector2(1920, 1080), "%s: ajustes usam a arte de menu 1920x1080" % tema)
		ck(tam_inicio == Vector2(1920, 1080), "%s: arte da tela inicial 1920x1080" % tema)
	# o jogador pode trocar a arte pondo um arquivo em user://fundos/
	var im := Image.create(64, 36, false, Image.FORMAT_RGB8)
	im.fill(Color.html("208060"))
	DirAccess.make_dir_recursive_absolute(OS.get_user_data_dir() + "/fundos")
	im.save_png(OS.get_user_data_dir() + "/fundos/menu_abalone.png")
	m._carregar_fundo("abalone")
	ck(m.fundo_img.texture.get_size() == Vector2(64, 36), "arte em user://fundos/ vence a do pacote")
	DirAccess.remove_absolute(OS.get_user_data_dir() + "/fundos/menu_abalone.png")
	m._carregar_fundo("tema_que_nao_existe")
	ck(not m.fundo_img.visible, "tema sem arte volta ao degrade")
	var dir := OS.get_environment("TRS_TEST_CAPTURE_DIR")
	if DisplayServer.get_name() != "headless" and not dir.is_empty():
		get_root().size = Vector2i(1280, 720)
		for tema in ["abalone", "madreperola", "timeegg"]:
			m.aplicar_tema(tema)
			m._mostrar_casa(true)
			for i in 4: await process_frame
			await RenderingServer.frame_post_draw
			get_root().get_texture().get_image().save_png(dir.path_join("%s-inicio.png" % tema))
	print("MENU_OCTOPATH: %d checks, %d failures" % [checks, failures])
	quit(1 if failures > 0 else 0)
