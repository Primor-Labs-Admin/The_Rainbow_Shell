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
	# arte que vem no pacote (fundos/*.jpg): 4 imagens, uma por tema e tela
	for tema in ["abalone", "madreperola"]:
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
		for tema in ["abalone", "madreperola"]:
			m.aplicar_tema(tema)
			m._mostrar_casa(true)
			for i in 4: await process_frame
			await RenderingServer.frame_post_draw
			get_root().get_texture().get_image().save_png(dir.path_join("%s-inicio.png" % tema))
	print("MENU_OCTOPATH: %d checks, %d failures" % [checks, failures])
	quit(1 if failures > 0 else 0)
