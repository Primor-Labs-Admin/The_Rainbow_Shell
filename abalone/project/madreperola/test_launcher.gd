extends SceneTree
const DS = preload("res://madreperola/design.gd")
const Host = preload("res://launcher_nativo.gd")
var checks := 0
var failures := 0
func _initialize() -> void:
	_run.call_deferred()
func ck(ok: bool, msg: String) -> void:
	checks += 1
	if not ok:
		failures += 1
		printerr("FAIL: " + msg)
func settle() -> void:
	await process_frame
	await process_frame
	await RenderingServer.frame_post_draw
	await RenderingServer.frame_post_draw
func shot() -> Image:
	await settle()
	return root.get_texture().get_image()
func _run() -> void:
	var data := OS.get_environment("TRS_DADOS").simplify_path()
	var project := ProjectSettings.globalize_path("res://").simplify_path()
	if DisplayServer.get_name() == "headless" or not project.begins_with("/tmp/trs-madre-") or not data.begins_with("/tmp/trs-madre-") or DirAccess.dir_exists_absolute(project.path_join("../../mods").simplify_path()):
		printerr("Require fresh isolated /tmp/trs-madre- project and data with display")
		quit(2)
		return
	DirAccess.make_dir_recursive_absolute(data)
	var f := FileAccess.open(data.path_join("video.json"), FileAccess.WRITE)
	f.store_string('{"versao":1,"mode":"window","ratio":"auto","vsync":false}')
	f.close()
	f = FileAccess.open(data.path_join("abalone_acessibilidade.json"), FileAccess.WRITE)
	f.store_string('{"versao":1,"reduzir_efeitos":true,"escala_texto":100}')
	f.close()
	var host = load("res://launcher.tscn").instantiate()
	root.add_child(host)
	await settle()
	var menu = host.menu
	ck(host.tema_visual == "abalone" and menu.tema_visual == "abalone", "legacy default")
	ck(menu.na_casa and menu.visible, "real launcher home")
	ck(menu.base_fundo.color == menu.FUNDO_ESCURO, "classic background")
	menu.acao("down")
	ck(menu.casa_cursor == 1, "navigation")
	menu.acao("accept")
	ck(menu.aba == menu.indice_aba("geral") and not menu.na_casa, "settings via navigation (opens Geral)")
	menu.acao("accept")
	var index := -1
	for j in menu.linhas.size():
		if menu.linhas[j].id == "tema_visual": index = j
	# 21/12: Geral = [título] Modo de jogo, [título] Tema; títulos de grupo não recebem o cursor
	var real_ids: Array = menu.linhas.filter(func(r): return r.tipo != "secao").map(func(r): return r.id)
	ck(real_ids.slice(0, 2) == ["game_mode", "tema_visual"], "single theme selector after game mode")
	menu.acao("down")
	ck(menu.cursor == index and not menu.foco_abas, "theme focused")
	var before_choice: Dictionary = host.choices.duplicate(true)
	var original_mode: String = host.game_mode
	var selected_node: Control = menu.linhas_nos[index]["caixa"]
	menu.acao("right")
	ck(host.tema_visual == "madreperola" and menu.tema_visual == "madreperola" and host.ui_abalone.tema_visual == "madreperola" and host.battle_hud.tema_visual == "madreperola", "live change and TUI1 sync")
	ck(menu.base_fundo.color == menu.CL_FUNDO, "real theme background (painéis claros, 22/12)")
	ck(menu.cursor == index and menu.linhas_nos[index]["caixa"] == selected_node, "selection/node retained")
	ck(host.game_mode == original_mode and host.choices == before_choice, "game and mods unchanged")
	var fresh = Host.new()
	fresh.data = data
	fresh._tema_carregar()
	ck(fresh.tema_visual == "madreperola", "fresh host preference")
	fresh.free()
	menu.acao("left")
	ck(menu.tema_visual == "abalone" and host.ui_abalone.tema_visual == "abalone" and host.battle_hud.tema_visual == "abalone" and menu.base_fundo.color == menu.FUNDO_ESCURO, "reversible and TUI1 sync")
	for mode in ["original", "rainbow_shell"]:
		host.game_mode = mode
		var rows: Array = host._menu_linhas("geral")
		ck(rows.filter(func(row): return row.id == "tema_visual").size() == 1, "one selector in " + mode)
	host.game_mode = original_mode
	var catalog = preload("res://interface_language.gd")
	catalog.apply("en")
	ck(String(TranslationServer.translate("Tema da interface")) == "Interface theme", "English catalog")
	catalog.apply("pt")
	menu.atualizar()
	var capture_dir := OS.get_environment("MADRE_CAPTURES")
	DirAccess.make_dir_recursive_absolute(capture_dir)
	for dims in [Vector2i(960,720), Vector2i(1280,720), Vector2i(1280,800), Vector2i(1680,720)]:
		root.size = dims
		for page in ["home", "settings"]:
			if page == "home":
				menu.abrir_inicio()
			else:
				menu.ir_aba("opcoes")
				menu.acao("accept")
				menu.acao("down")
			var suffix := "%s_%dx%d" % [page,dims.x,dims.y]
			var a: Image = await shot()
			host._menu_mudar("tema_visual",1)
			var b: Image = await shot()
			ck(menu.tema_visual == "madreperola", "theme on " + suffix)
			ck(a.get_size() == dims and b.get_size() == dims, "dimensions " + suffix)
			ck(a.get_data() != b.get_data(), "distinct rendering " + suffix)
			var pair := Image.create(dims.x*2,dims.y,false,a.get_format())
			pair.blit_rect(a,Rect2i(Vector2i.ZERO,dims),Vector2i.ZERO)
			pair.blit_rect(b,Rect2i(Vector2i.ZERO,dims),Vector2i(dims.x,0))
			ck(pair.save_png(capture_dir.path_join("comparison_"+suffix+".png")) == OK,"comparison " + suffix)
			host._menu_mudar("tema_visual",-1)
			var c: Image = await shot()
			ck(c.get_data() == a.get_data(), "pixel-exact classic restoration " + suffix)
	var bad := FileAccess.open(data.path_join(Host.TEMA_ARQUIVO),FileAccess.WRITE)
	bad.store_string('{"versao":1,"tema":"invalid"}')
	bad.close()
	host._tema_carregar()
	ck(host.tema_visual == "abalone", "invalid preference fallback")
	host.menu_music.stop()
	await create_timer(0.35).timeout
	host.queue_free()
	await create_timer(0.25).timeout
	print("MADRE_R03 checks=",checks," failures=",failures)
	quit(0 if checks > 45 and failures == 0 else 1)
