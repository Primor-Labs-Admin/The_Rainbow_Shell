extends RefCounted
## Janelas do app no tema Rebirth (pausa, confirmações, avisos): as mesmas peças do menu do jogo. painel_abalone.gd
## continua dono do conteúdo e dos comandos; aqui só muda a roupa, e `vestir(n, false)` a devolve como era.
const D = preload("res://rebirth/design.gd")
const Menu = preload("res://rebirth/menu.gd")
const Combate = preload("res://rebirth/combate.gd")
const Luzes = preload("res://rebirth/luzes.gd")
const U := 720.0 / 224.0                 # um pixel do jogo na tela do app
const APAGADO := Color("#8FA6C4")
const CORPO := Color("#DCE8F5")
const ROTULO_BOTAO := Color("#C3C9D4")
const RECUO_ICONE := 62.0
const LADO_ICONE := 9.0 * U              # como nas opções do menu do jogo
const MEDALHA := 18.0 * U
const RECUO_TITULO := 74.0
const FUNDO := "FundoRebirth"

static func ativo(c: Control) -> bool:
	return c.get_meta("start_rebirth", false)

## Desenho atrás de um botão ou rótulo: num nó filho, porque o do próprio nó sairia por cima da letra.
static func atras(n: Control, tipo: String) -> void:
	var f := Control.new()
	f.name = FUNDO
	f.show_behind_parent = true
	f.mouse_filter = Control.MOUSE_FILTER_IGNORE
	f.visible = false
	n.add_child(f)
	f.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	n.draw.connect(f.queue_redraw)
	f.draw.connect(_desenhar_atras.bind(f, n, tipo))

static func _desenhar_atras(f: Control, n: Control, tipo: String) -> void:
	var r := Rect2(Vector2.ZERO, f.size)
	match tipo:
		"tela": Menu.fundo(f, r)
		"etiqueta": Menu.painel(f, r.grow_individual(18, 3, 18, 3), 5, U)
		"linha": _linha(f, n as Button, r)

static func _linha(f: Control, b: Button, r: Rect2) -> void:
	var escolhida: bool = not b.disabled and (b.has_focus() or b.get_meta("escolhido", false))
	if not b.has_meta("icone"):
		_pilula(f, r.grow_individual(0, -3, 0, -3), escolhida, b.disabled)
		return
	var o := Vector2(20.0, (r.size.y - 26.0) * 0.5)      # o feixe da escolhida é da Cena, atrás de todas
	if escolhida: Menu.opcao(f, b.get_meta("icone"), o + Vector2.ONE * (26.0 - LADO_ICONE) * 0.5, LADO_ICONE, true)
	elif b.disabled: Menu._icone(f, b.get_meta("icone"), o, 26.0 / 24.0, Color(APAGADO, 0.5))
	else: Menu.icone(f, b.get_meta("icone"), o, 26.0, false)

## Botão de um diálogo: pontas redondas; o escolhido é azul, com o contorno aceso e uma estrela em cada ponta.
static func _pilula(f: CanvasItem, r: Rect2, escolhida: bool, apagado: bool) -> void:
	var raio := r.size.y * 0.5
	var pts := PackedVector2Array()
	for i in 17: pts.append(Vector2(r.end.x - raio, r.get_center().y) + Vector2.from_angle(-PI * 0.5 + PI * i / 16.0) * raio)
	for i in 17: pts.append(Vector2(r.position.x + raio, r.get_center().y) + Vector2.from_angle(PI * 0.5 + PI * i / 16.0) * raio)
	var volta := pts.duplicate()
	volta.append(pts[0])
	if not escolhida:
		Combate._poli(f, pts, Color(0.30, 0.34, 0.44, 0.30 if apagado else 0.62))
		f.draw_polyline(volta, Color(0.72, 0.76, 0.84, 0.30 if apagado else 0.85), 2.0, true)
		return
	for halo in [[12.0, 0.10], [7.0, 0.20], [4.0, 0.35]]: f.draw_polyline(volta, Color(0.25, 0.45, 1.0, halo[1]), halo[0], true)
	Combate._poli(f, pts, Color("#1C2A9E"))
	var dentro := r.grow_individual(-raio, -2, -raio, -2)
	Combate._coluna(f, dentro, [Color(0.09, 0.13, 0.52, 0.9), Color(0.13, 0.20, 0.72, 0.9), Color(0.09, 0.13, 0.52, 0.9)])
	f.draw_polyline(volta, Color(0.86, 0.93, 1.0, 0.98), 2.4, true)
	for x in [dentro.position.x, dentro.end.x]:
		for y in [r.position.y, r.end.y]: f.draw_circle(Vector2(x, y), 3.0, Color.WHITE, true, -1.0, true)
	for x in [r.position.x, r.end.x]:
		var c := Vector2(x, r.get_center().y)
		Menu.brilho(f, Rect2(c - Vector2(30, 30), Vector2(60, 60)), Color(0.35, 0.62, 1.0, 0.95))
		var estrela := PackedVector2Array([c + Vector2(-16, 0), c + Vector2(0, -8), c + Vector2(16, 0), c + Vector2(0, 8)])
		Combate._poli(f, estrela, Color(0.20, 0.42, 0.98))
		estrela.append(estrela[0])
		f.draw_polyline(estrela, Color(0.88, 0.95, 1.0, 0.95), 1.6, true)
		Combate._poli(f, PackedVector2Array([c + Vector2(-8, 0), c + Vector2(0, -3), c + Vector2(8, 0), c + Vector2(0, 3)]), Color.WHITE)

## Fundo de um painel, segundo o tipo: "coluna" (pausa), "aviso" (recado no canto) ou janela.
static func painel(c: Control) -> void:
	var r := Rect2(Vector2.ZERO, c.size)
	match String(c.get_meta("janela", "")):
		"coluna":
			var alto := c.get_viewport_rect().size.y
			Menu.painel(c, Rect2(-c.position, Vector2(c.position.x + c.size.x + 90.0, alto)), 1, U)
		"aviso":
			Combate._faixa(c, r, [Color(0.01, 0.03, 0.07, 0.92), Color(0.01, 0.03, 0.07, 0.80), Color(0.01, 0.03, 0.07, 0.0)])
			D.draw_fade_line(c, Vector2(0, r.end.y), r.size.x, 2.0, Color(D.PEARL, 0.85))
		_:
			_dialogo(c, r)

## Janela de um diálogo: azul fundo, arcos em fio, um enfeite em cada canto e, no alto, um losango no meio de um traço.
const TOPO := 88.0                       # o espaço do losango, acima do título
static func _dialogo(c: Control, r: Rect2) -> void:
	Menu.brilho(c, r.grow(70.0), Color(0, 0.01, 0.04, 0.75))
	Combate._coluna(c, r, [Color("#0D1848"), Color("#101F58"), Color("#152A6C")])
	var forma := PackedVector2Array([r.position, Vector2(r.end.x, r.position.y), r.end, Vector2(r.position.x, r.end.y)])
	var fio_ := Color(0.62, 0.78, 1.0, 0.13)
	for a in [[0.5, 0.36, 1.0], [0.5, 0.47, 0.7], [0.5, 0.50, 0.7], [0.83, 0.07, 1.0], [0.83, 0.10, 0.7], [0.10, 0.04, 1.4]]:
		var pts := PackedVector2Array()
		for i in 97: pts.append(Vector2(r.size.x * a[0], r.size.y * 0.52) + Vector2.from_angle(TAU * i / 96.0) * r.size.x * a[1])
		for trecho in Geometry2D.intersect_polyline_with_polygon(pts, forma): c.draw_polyline(trecho, Color(fio_, fio_.a * a[2]), 1.5, true)
	c.draw_rect(r, Color("#2746B0"), false, 3.0, true)
	for x in [r.position.x + 15.0, r.end.x - 15.0]:
		for y in [r.position.y + 15.0, r.end.y - 15.0]:
			c.draw_arc(Vector2(x, y), 5.0, 0, TAU, 24, Color(0.55, 0.72, 1.0, 0.55), 1.4, true)
			c.draw_circle(Vector2(x, y), 2.0, Color(0.70, 0.84, 1.0, 0.75), true, -1.0, true)
	var m := Vector2(r.get_center().x, r.position.y + 48.0)
	var luz := Color(0.80, 0.89, 1.0, 0.95)
	for d in [-1.0, 1.0]:
		c.draw_line(m + Vector2(d * 34.0, 0), m + Vector2(d * r.size.x * 0.37, 0), Color(luz, 0.75), 1.6, true)
		Combate._losango(c, m + Vector2(d * r.size.x * 0.37, 0), 4.0, luz)
		Combate._losango(c, m + Vector2(d * 30.0, 0), 6.0, luz)
	Combate._losango(c, m, 28.0, luz)
	Combate._losango(c, m, 26.0, Color(0, 0, 0.01))
	if c.has_meta("icone"): Menu._icone(c, c.get_meta("icone"), m - Vector2.ONE * 11.0, 22.0 / 24.0, Color.WHITE)
	else:
		Combate._poli(c, PackedVector2Array([m + Vector2(-2.8, -12), m + Vector2(2.8, -12), m + Vector2(1.5, 4), m + Vector2(-1.5, 4)]), Color.WHITE)
		c.draw_circle(m + Vector2(0, 9), 2.5, Color.WHITE, true, -1.0, true)

## O que muda de lugar num diálogo: texto no meio e um botão embaixo do outro.
static func vestir_dialogo(d, sim: bool) -> void:
	var meio := HORIZONTAL_ALIGNMENT_CENTER if sim else HORIZONTAL_ALIGNMENT_LEFT
	d._titulo.horizontal_alignment = meio
	d._corpo.horizontal_alignment = meio
	d._fio.visible = not sim
	d._linha.vertical = sim
	for b in d.botoes:
		b.custom_minimum_size.x = 460.0 if sim else 220.0
		b.size_flags_horizontal = Control.SIZE_SHRINK_CENTER if sim else Control.SIZE_FILL
	d._dica.alignment = BoxContainer.ALIGNMENT_CENTER if sim else BoxContainer.ALIGNMENT_BEGIN
	if not d._dica.has_meta("fixa"): (d._dica.get_child(3) as Label).text = "↑ ↓" if sim else "← →"

static func botoes_lado_a_lado(d) -> void:
	d._linha.vertical = false
	for b in d.botoes: b.custom_minimum_size.x = 120.0

## O que fica atrás da coluna da pausa: o medalhão do título, o feixe da opção escolhida e as luzes que se movem.
class Cena extends Control:
	var painel: Control
	var botoes: Array
	var luzes := Luzes.new()
	var _visto := []
	func _init(p: Control, b: Array) -> void:
		painel = p
		botoes = b
		name = FUNDO
		show_behind_parent = true
		mouse_filter = Control.MOUSE_FILTER_IGNORE
		visible = false
		add_child(luzes)
	func disco() -> Rect2:
		return Rect2(0, ((get_parent() as Control).size.y - 12.0 - MEDALHA) * 0.5, MEDALHA, MEDALHA)
	func escolhido() -> Button:
		for b in botoes:
			if b.has_focus() and not b.disabled: return b
		return null
	func feixe() -> Rect2:
		var b := escolhido()
		if b == null: return Rect2()
		var o := b.global_position - global_position
		return Rect2(-global_position.x, o.y + b.size.y * 0.5 - 5.5 * U, painel.global_position.x + painel.size.x + 80.0, 11.0 * U)
	func _process(_dt: float) -> void:
		if not is_visible_in_tree(): return
		var f := feixe()
		var agora := [f, disco(), global_position, painel.get_meta("quieto", false)]
		if agora == _visto: return
		_visto = agora
		queue_redraw()
		var primeiro: Control = botoes[0]
		var ceu := Rect2(-global_position, Vector2(painel.global_position.x + painel.size.x, primeiro.global_position.y - 6.0))
		var pecas := [[12, disco(), U, ceu]]
		if f.size.x > 0.0: pecas.append([10, f, U, Rect2(painel.get_child(0).global_position.x - global_position.x + 20.0 + (26.0 - LADO_ICONE) * 0.5, f.get_center().y - LADO_ICONE * 0.5, LADO_ICONE, LADO_ICONE)])
		luzes.mostrar(pecas, agora[3])
	func _draw() -> void:
		var d := disco()
		Menu.medalha(self, d, U)
		Menu._icone(self, 3, d.get_center() - Vector2.ONE * 4.2 * U, 8.4 * U / 24.0, Color.WHITE)
		var f := feixe()
		if f.size.x > 0.0: Menu.painel(self, f, 10, U)

static func veu(c: Control, opacidade: float) -> void:
	var r := Rect2(Vector2.ZERO, c.size)
	c.draw_rect(r, Color(0.02, 0.05, 0.11, opacidade * 0.84))
	Menu._mostrador(c, r.position + r.size * Vector2(0.66, 0.48), r.size.y * 0.41, U, Color(0.80, 0.90, 1.0, 0.10))

static func fio(c: Control) -> void:
	D.draw_fade_line(c, Vector2(0, c.size.y * 0.5), c.size.x, 1.5, Color(D.PEARL, 0.55))

static func cor_letra(b: Button, escolhida: bool) -> Color:
	return Color.WHITE if escolhida else (CORPO if b.has_meta("icone") else ROTULO_BOTAO)

## Chamado por aplicar_start depois das cores comuns do tema, em cada nó.
static func vestir(n: Control, sim: bool) -> void:
	n.set_meta("start_rebirth", sim)
	var f := n.get_node_or_null(FUNDO) as Control
	if f != null: f.visible = sim
	if n is Button and n.has_meta("start_botao"):
		n.alignment = HORIZONTAL_ALIGNMENT_CENTER if sim and not n.has_meta("icone") else HORIZONTAL_ALIGNMENT_LEFT
	if n.has_meta("sem_rebirth"): n.visible = not sim
	if n.has_meta("medalha"):
		var folga := StyleBoxEmpty.new()     # o título fica ao lado do medalhão
		folga.content_margin_left = RECUO_TITULO
		folga.content_margin_top = 8
		folga.content_margin_bottom = 20
		if sim: n.add_theme_stylebox_override("normal", folga)
		else: n.remove_theme_stylebox_override("normal")
	if not sim: return
	if n is PanelContainer and n.has_meta("janela"):
		var st := n.get_theme_stylebox("panel").duplicate() as StyleBoxFlat
		st.draw_center = false
		st.set_border_width_all(0)
		st.shadow_size = 0
		if n.get_meta("janela") == "modal": st.content_margin_top = TOPO
		n.add_theme_stylebox_override("panel", st)
	elif n is Label:
		n.add_theme_color_override("font_color", Color.WHITE if n.has_meta("start_title_base") else CORPO)
	elif n is Button and n.has_meta("start_botao"):
		for k in ["normal", "disabled", "hover", "focus", "pressed", "hover_pressed"]:
			var vazio := StyleBoxEmpty.new()
			vazio.content_margin_left = RECUO_ICONE if n.has_meta("icone") else 22.0
			vazio.content_margin_right = 0.0 if n.has_meta("icone") else 22.0
			vazio.content_margin_top = 8
			vazio.content_margin_bottom = 8
			n.add_theme_stylebox_override(k, vazio)
		n.add_theme_color_override("font_color", cor_letra(n, false))
		n.add_theme_color_override("font_disabled_color", Color(APAGADO, 0.6))

## Nome de lugar e época sobre a cena: sem caixa, um sopro de sombra e um fio que esmaece, como a fala.
static func placa(ci: CanvasItem, r: Rect2, u: float, centrada: bool, op: float) -> void:
	var g := r.grow_individual(r.size.x * 0.12 if centrada else 0.0, 0, r.size.x * 0.12, 0)
	var s := Color(0.01, 0.02, 0.06, 0.62 * op)
	Combate._faixa(ci, g, [Color(s, 0.0), s, s, Color(s, 0.0)] if centrada else [s, Color(s, 0.50 * op), Color(s, 0.0)])
	var fio_ := maxf(u * 0.45, 1.5)
	var y := g.end.y - fio_
	if centrada:
		for k in [[fio_ * 0.8, Color(0, 0, 0, 0.6 * op)], [0.0, Color(D.PEARL, 0.95 * op)]]:       # sombra e fio
			Combate._faixa(ci, Rect2(g.position.x, y + k[0], g.size.x, fio_), [Color(k[1], 0.0), k[1], k[1], Color(k[1], 0.0)])
		Combate._losango(ci, Vector2(g.get_center().x, y + fio_ * 0.5), u * 1.5, Color(D.PEARL, op))
	else:
		D.draw_fade_line(ci, Vector2(g.position.x, y + fio_ * 0.8), g.size.x, fio_, Color(0, 0, 0, 0.6 * op))
		D.draw_fade_line(ci, Vector2(g.position.x, y), g.size.x, fio_, Color(D.PEARL, 0.95 * op))
		Combate._losango(ci, Vector2(g.position.x + u * 1.5, y), u * 1.5, Color(D.PEARL, op))
