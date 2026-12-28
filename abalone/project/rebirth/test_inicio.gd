extends SceneTree
# A tela inicial do Rebirth: o cenário só existe nele, a navegação é a mesma e a volta ao Abalone não deixa rastro. Sem ROM.
const Inicio = preload("res://rebirth/inicio.gd")
var falhas := 0
var checks := 0
func ck(ok: bool, nome: String) -> void:
	checks += 1
	if not ok:
		falhas += 1
		printerr("FAIL: " + nome)
func _initialize() -> void:
	run.call_deferred()
func cores(m) -> Array:
	var out := []
	for no in m.linhas_nos:
		for k in ["nome", "valor", "descricao"]:
			out.append([no[k].get_theme_color("font_color"), no[k].get_theme_color("font_shadow_color")])
	for e in m._tema_base:
		if e.has("color"): out.append(e["node"].get_theme_color("font_color"))
		if e.has("style"): out.append((e["node"].get_theme_stylebox("panel") as StyleBoxFlat).bg_color)
	return out
func tema(h, id: String) -> void:
	h.tema_visual = id
	h._tema_aplicar_global()
func run() -> void:
	if not OS.get_environment("TRS_DADOS").contains("/trs-menu-"):
		quit(2); return
	var h = load("res://launcher_nativo.gd").new()
	root.add_child(h)
	await process_frame
	var m = h.menu
	tema(h, "abalone")
	m.abrir_inicio(); m.ir_aba("opcoes"); m.foco_abas = false; m.atualizar()
	var antes := cores(m)
	ck(not m.inicio_rebirth.visible, "Abalone sem o cenário")
	tema(h, "rebirth")
	await process_frame
	ck(m.inicio_rebirth.visible, "Rebirth com o cenário")
	ck(m.inicio_rebirth.get_index() < m.palco.get_index(), "cenário atrás dos textos")
	ck(m.left_panel.get_theme_stylebox("panel").bg_color.a == 0.0, "o painel antigo some")
	ck(m.linhas_nos[m.cursor]["nome"].get_theme_color("font_color") == Color(m.D.PEARL, 1.0), "escolhida em branco")
	var outra := -1
	for i in m.linhas.size():
		if i != m.cursor and m.linhas[i].get("tipo", "") != "info": outra = i
	ck(outra >= 0 and m.linhas_nos[outra]["nome"].get_theme_color("font_color") == Inicio.Menu.TINTA, "as outras em letra escura")
	m.abrir_inicio()
	m.acao("down"); m.atualizar()
	ck(m.casa_cursor == 1 and m.casa_titulo.text == "Configurações", "baixo leva a Configurações")
	m.inicio_rebirth._process(0.0)
	ck(m.inicio_rebirth.luzes.pecas.map(func(p): return p[0]) == [11, 10], "órbitas no título e feixe na opção")
	ck(m.inicio_rebirth._feixe().has_point(m.inicio_rebirth._caixa(1).get_center()), "o feixe fica na opção escolhida")
	ck(m.fundo_img.visible and m.fundo_img.texture.get_size() == Vector2(1938, 811) and not m.concha.visible and not m.casa_hero.visible and not m.rodape.visible, "a arte na tela inicial, sem o emblema")
	m.definir_cena_visivel(true)
	ck(not m.fundo_img.visible and not m.concha.visible, "partida pausada: a cena, não a arte")
	m.definir_cena_visivel(false)
	ck(m.fundo_img.visible, "sem a cena, a arte volta")
	m.ir_aba("opcoes")
	ck(not m.fundo_img.visible, "configurações sem a arte")
	m.abrir_inicio()
	m.fundo_img.texture = null; h.ui_abalone.personagens.corpos = "res://nada"; m.rebirth_emblema()
	ck(not m.inicio_rebirth.com_elenco() and m.concha.visible and m.casa_hero.visible, "sem arte e sem figuras, o emblema")
	var img := Image.create_empty(32, 64, false, Image.FORMAT_RGBA8)
	img.fill_rect(Rect2i(8, 0, 16, 64), Color.RED)
	for i in 3: h.ui_abalone.personagens._imagens[i] = img
	m.inicio_rebirth._process(0.0)
	ck(m.inicio_rebirth.com_elenco() and not m.concha.visible and not m.casa_hero.visible, "com figuras, sem o emblema")
	m.definir_cena_visivel(true)
	ck(not m.concha.visible, "partida pausada: nada sobre a cena")
	m.definir_cena_visivel(false)
	m.ir_aba("opcoes"); m.foco_abas = false; m.atualizar()
	m.abrir_jogar(false); h.play_ready = true; h.play_mode = "srm_files"; m.cursor = -1; m.atualizar()
	for i in 3: await process_frame
	m.inicio_rebirth._process(0.0)
	var linha: Control = m.linhas_nos[m.cursor]["caixa"]
	ck(absf(m.inicio_rebirth._feixe().get_center().y - linha.get_global_rect().get_center().y) < 1.0 and m.inicio_rebirth.luzes.pecas.size() == 2, "Jogar: o feixe fica na opção escolhida")
	ck(m.category_label.visible and not m.desc.visible and linha.get_theme_stylebox("panel").content_margin_left == 46.0, "Jogar: etiqueta no alto e lugar para o ícone")
	var alt: float = m.play_context.get_theme_font("font").get_height(15) * 9.0 + 30.0   # nove linhas no corpo 15
	m.play_context.text = "linha\n".repeat(8) + "linha"; m._caber(m.play_context, alt)
	await process_frame
	ck(m.play_context.get_theme_font_size("font_size") < 19 and m.play_context.get_minimum_size().y <= alt, "texto longo: letra menor, dentro da caixa")
	m.play_context.text = "curto"; m._caber(m.play_context, alt)
	ck(m.play_context.get_theme_font_size("font_size") == 19, "texto curto: letra de sempre")
	tema(h, "madreperola"); m.atualizar()
	ck(m.desc.visible and not m.category_label.visible and m.lista_scroll.position.x == 54.0 and m.linhas_nos[0]["caixa"].get_theme_stylebox("panel").content_margin_left != 46.0, "Jogar na Madrepérola como antes")
	tema(h, "rebirth"); h.play_mode = "main"
	m.ir_aba("opcoes"); m.foco_abas = false; m.atualizar()
	ck(m.category_label.text == "CATEGORIAS" and m.desc.visible, "Configurações com a etiqueta delas")
	tema(h, "abalone")
	ck(not m.inicio_rebirth.visible and m.concha.visible != m.fundo_img.visible and m.casa_hero.visible == m.concha.visible, "Abalone de volta")   # a arte de fundo dele, ou o emblema
	m.abrir_inicio(); m.ir_aba("opcoes"); m.foco_abas = false; m.atualizar()   # (a casa escondida só se refaz ao aparecer)
	ck(cores(m) == antes, "as cores do Abalone voltam iguais")
	tema(h, "madreperola")
	ck(not m.inicio_rebirth.visible and m.left_panel.get_theme_stylebox("panel").bg_color.a > 0.0, "Madrepérola com os painéis dela")
	h.queue_free()
	await process_frame
	print("REBIRTH_INICIO: %d checks, %d failures" % [checks, falhas])
	quit(1 if falhas else 0)
