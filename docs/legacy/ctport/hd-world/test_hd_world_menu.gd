extends SceneTree
# HD-World no menu principal: entrada própria, página que liga e desliga, aviso de desenvolvimento, português e inglês.
# Instala o pacote de verdade (HD-World.trsmod) numa pasta nova; nada do jogo é usado. Rodar: tests/hd_world.sh
const Language = preload("res://interface_language.gd")
const Bridge = preload("res://mods_nativo.gd")
var checks := 0
var failures := 0

func ck(ok: bool, label: String) -> void:
	checks += 1
	if not ok:
		failures += 1
		printerr("FAIL: " + label)

func _init() -> void:
	call_deferred("run")

func abrir(m) -> void:
	m._mostrar_casa(true)
	for i in m.CASA.size():
		if m.CASA[i].id == "hd_world":
			m.casa_cursor = i
	m.atualizar()

func foto(nome: String) -> void:
	var dir := OS.get_environment("TRS_TEST_CAPTURE_DIR")
	if DisplayServer.get_name() == "headless" or dir.is_empty(): return
	for i in 5: await process_frame
	await RenderingServer.frame_post_draw
	root.get_texture().get_image().save_png(dir.path_join(nome + ".png"))

func run() -> void:
	root.size = Vector2i(1280, 720)
	var h = load("res://launcher.tscn").instantiate()
	root.add_child(h)
	await process_frame
	var m = h.menu
	# ---- sem o módulo: a entrada existe e só explica
	abrir(m)
	ck(m.casa_titulo.text == "HD-World" and m.casa_desc.text.contains("Em desenvolvimento"), "menu principal avisa que está em desenvolvimento")
	m.acao("accept")
	ck(m.play_screen and not m.na_casa and h.play_mode == "hd_world", "abre a página do HD-World")
	ck(m.linhas.map(func(r): return r.id) == ["hd_world_info", "hd_world_aviso", "play_back"], "sem o módulo: não instalado " + str(m.linhas.map(func(r): return r.id)))
	m.acao("cancel")
	ck(m.na_casa and h.play_mode == "main", "B volta ao menu principal")
	# ---- com o módulo instalado
	h._menu_ativar("instalar_todos")
	for i in 30: await process_frame
	ck(h.packages.size() == 1, "pacote instalado " + str(h.status_raw) + str(h.errors))
	ck(h.choices.get("hd_world", "original") == "original", "nasce desligado")
	abrir(m); m.acao("accept")
	ck(m.linhas[0].id == "mod:hd_world" and m.linhas[0].valor == "Desligado" and m.linhas[0].tipo == "escolha", "linha de ligar, desligada")
	ck(m.linhas[0].desc.contains("Em desenvolvimento") and m.linhas[1].id == "hd_world_aviso", "aviso na página")
	m.cursor = 0; m.acao("accept")
	ck(h.choices.get("hd_world") == "ligado" and m.linhas[0].valor == "Ligado", "liga")
	var plano: Dictionary = Bridge.planejar(h.mods, h.choices, h.root, h.data)
	ck(String(plano.get("env", {}).get("CT_CENARIO_HD", "")).ends_with("hd_world/cenario_hd"), "ligado: o motor recebe a pasta " + str(plano.get("erro", "")))
	for tab in ["geral", "opcoes", "visual", "interface", "combate", "audio", "acessibilidade"]:
		ck(not h._menu_linhas(tab).any(func(r): return r.id == "mod:hd_world"), "não se repete em " + tab)
	for tema in ["abalone", "madreperola", "timeegg", "rebirth"]:
		m.aplicar_tema(tema)
		abrir(m); await foto(tema + "-inicio")
		for i in range(1, m.CASA.size()):
			ck(m.casa_nos[i].caixa.position.y >= m.casa_nos[i-1].caixa.position.y + m.casa_nos[i-1].caixa.size.y, "%s: linha %d sem sobreposição" % [tema, i])
		m.acao("accept"); m.cursor = 0; m.atualizar(); await foto(tema + "-pagina")
	m.aplicar_tema("abalone")
	Language.apply("en")
	abrir(m)
	ck(Language.compose(m.CASA[2].desc).begins_with("In development"), "inglês no menu principal")
	await foto("ingles-inicio")
	m.acao("accept"); m.cursor = 0; m.atualizar(); await foto("ingles-pagina")
	for r in m.linhas:
		for k in ["nome", "valor", "desc"]:
			for ruim in ["desenvolvimento", "Desligad", "Ligado", "partida", "Voltar", "Cenários"]:
				ck(not String(r[k]).contains(ruim), "sem inglês: " + String(r[k]))
	Language.apply("pt")
	# ---- desliga, e a escolha fica guardada
	m.cursor = 0; m.acao("accept")
	ck(h.choices.get("hd_world", "original") == "original", "desliga")
	plano = Bridge.planejar(h.mods, h.choices, h.root, h.data)
	ck(plano.get("env", {}).get("CT_CENARIO_HD", "x") == "", "desligado: motor sem pasta")
	m.cursor = 0; m.acao("accept")
	h._menu_ativar("play_back")
	ck(m.na_casa, "Voltar leva ao menu principal")
	var h2 = load("res://launcher.tscn").instantiate()
	root.add_child(h2)
	await process_frame
	ck(h2.choices.get("hd_world") == "ligado", "a escolha continua ao abrir de novo")
	print("hd_world_menu: %d testes, %d falhas" % [checks, failures])
	quit(1 if failures else 0)
