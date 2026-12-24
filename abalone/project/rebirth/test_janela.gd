extends SceneTree
# Pausa, confirmações e avisos do app no Rebirth: outra roupa, mesmos comandos, e a volta ao Abalone sem rastro. Sem ROM.
const Janela = preload("res://rebirth/janela.gd")
var falhas := 0
var checks := 0
func ck(ok: bool, nome: String) -> void:
	checks += 1
	if not ok:
		falhas += 1
		printerr("FAIL: " + nome)
func _initialize() -> void:
	run.call_deferred()
func tema(h, id: String) -> void:
	h.tema_visual = id
	h._tema_aplicar_global()
func retrato(n: Node) -> Array:
	var out := []
	if n is Label: out.append([n.text, n.get_theme_color("font_color"), n.get_theme_font_size("font_size"), n.material, n.material.get_shader_parameter("largura") if n.material is ShaderMaterial else 0])
	elif n is Button: out.append([n.text, n.alignment, n.get_theme_color("font_color"), n.get_theme_color("font_disabled_color"), n.get_theme_stylebox("normal"), n.get_theme_stylebox("focus")])
	elif n is PanelContainer: out.append([n.get_theme_stylebox("panel"), n.custom_minimum_size, n.anchor_left, n.grow_horizontal])
	elif n is Control and n.name == Janela.FUNDO: out.append(n.visible)
	for c in n.get_children(): out.append_array(retrato(c))
	return out
func run() -> void:
	if not OS.get_environment("TRS_DADOS").contains("/trs-menu-"):
		quit(2); return
	var h = load("res://launcher_nativo.gd").new()
	root.add_child(h)
	await process_frame
	tema(h, "rebirth"); tema(h, "abalone")
	var pausa: PanelContainer = h.start_pause_panel
	var antes := retrato(pausa)
	var b: Array = h.start_pause_buttons
	ck(not Janela.ativo(pausa) and not b[0].get_node(NodePath(Janela.FUNDO)).visible, "Abalone sem a roupa do Rebirth")
	tema(h, "rebirth")
	h._start_pause_show()
	await process_frame
	ck(Janela.ativo(pausa) and Janela.ativo(h.start_pause_veu), "pausa e véu no Rebirth")
	ck(pausa.position.x < 60.0 and pausa.anchor_left == 0.0, "pausa na coluna da esquerda")
	ck(not (pausa.get_theme_stylebox("panel") as StyleBoxFlat).draw_center, "sem a caixa preta")
	ck((pausa.get_child(0).get_child(0) as Label).text == "Pausa", "título como os do menu")
	ck(b.all(func(x): return x.has_meta("icone") and x.get_node(NodePath(Janela.FUNDO)).visible), "ícone em cada opção")
	ck(b[0].has_focus() and b[0].text == "Continuar" and b[6].get_index() < b[2].get_index(), "ordem e foco iguais")
	h._embed_confirm_exit(false)
	var d = h.embed_dialog
	ck(Janela.ativo(d.painel) and d.botoes[0].alignment == HORIZONTAL_ALIGNMENT_CENTER, "confirmação no Rebirth")
	ck(d.botoes[0].get_theme_color("font_color") == Color.WHITE and d.botoes[1].get_theme_color("font_color") == Janela.Menu.TINTA, "escolhida branca, outra escura")
	d.escolher(1)
	ck(d.botoes[1].get_theme_color("font_color") == Color.WHITE and d.botoes[0].get_theme_color("font_color") == Janela.Menu.TINTA, "a escolha muda as letras")
	tema(h, "madreperola")
	ck(not Janela.ativo(d.painel) and d.foco == 1 and (d.painel.get_theme_stylebox("panel") as StyleBoxFlat).draw_center, "Madrepérola com a caixa dela")
	d.canceled.emit()
	tema(h, "rebirth")
	h._captura_avisar("Teste")
	ck(Janela.ativo(h.captura_aviso) and h.embed_loading.get_node(NodePath(Janela.FUNDO)).visible and h.fast_status.get_node(NodePath(Janela.FUNDO)).visible, "avisos no Rebirth")
	tema(h, "abalone")
	ck(retrato(pausa) == antes, "a pausa do Abalone volta igual")
	ck(not h.embed_loading.get_node(NodePath(Janela.FUNDO)).visible and not Janela.ativo(h.captura_aviso), "avisos do Abalone de volta")
	h.queue_free()
	await process_frame
	print("REBIRTH_JANELA: %d checks, %d failures" % [checks, falhas])
	quit(1 if falhas else 0)
