extends RefCounted
## Janelas do app no tema Rebirth (pausa, confirmações, avisos): as mesmas peças do menu do jogo. painel_abalone.gd
## continua dono do conteúdo e dos comandos; aqui só muda a roupa, e `vestir(n, false)` a devolve como era.
const D = preload("res://rebirth/design.gd")
const Menu = preload("res://rebirth/menu.gd")
const Combate = preload("res://rebirth/combate.gd")
const U := 720.0 / 224.0                 # um pixel do jogo na tela do app
const APAGADO := Color("#8FA6C4")
const CORPO := Color("#DCE8F5")
const RECUO_ICONE := 62.0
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
	if escolhida: Menu.painel(f, r, 4, U)
	elif not b.has_meta("icone"): Menu.painel(f, r, 6 if b.disabled else 2, U)
	if b.has_meta("icone"):
		var o := Vector2(20.0, (r.size.y - 26.0) * 0.5)
		if b.disabled: Menu._icone(f, b.get_meta("icone"), o, 26.0 / 24.0, Color(APAGADO, 0.5))
		else: Menu.icone(f, b.get_meta("icone"), o, 26.0, escolhida)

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
			Menu.brilho(c, r.grow(70.0), Color(0, 0.01, 0.04, 0.75))
			c.draw_rect(r, Menu.BASE)
			Menu.painel(c, r, 0, U)
			var dica := c.get_child(0).get_child(-1) as Control
			var y := r.size.y - c.get_theme_stylebox("panel").content_margin_bottom - dica.get_combined_minimum_size().y - 9.0
			Menu.painel(c, Rect2(1, y, r.size.x - 2.0, r.size.y - y - 1.0), 3, U)

static func veu(c: Control, opacidade: float) -> void:
	var r := Rect2(Vector2.ZERO, c.size)
	c.draw_rect(r, Color(0.02, 0.05, 0.11, opacidade * 0.84))
	Menu._mostrador(c, r.position + r.size * Vector2(0.66, 0.48), r.size.y * 0.41, U, Color(0.80, 0.90, 1.0, 0.10))

static func fio(c: Control) -> void:
	D.draw_fade_line(c, Vector2(0, c.size.y * 0.5), c.size.x, 1.5, Color(D.PEARL, 0.55))

static func cor_letra(b: Button, escolhida: bool) -> Color:
	return Color.WHITE if escolhida else (CORPO if b.has_meta("icone") else Menu.TINTA)

## Chamado por aplicar_start depois das cores comuns do tema, em cada nó.
static func vestir(n: Control, sim: bool) -> void:
	n.set_meta("start_rebirth", sim)
	var f := n.get_node_or_null(FUNDO) as Control
	if f != null: f.visible = sim
	if n is Button and n.has_meta("start_botao"):
		n.alignment = HORIZONTAL_ALIGNMENT_CENTER if sim and not n.has_meta("icone") else HORIZONTAL_ALIGNMENT_LEFT
	if not sim: return
	if n is PanelContainer and n.has_meta("janela"):
		var st := n.get_theme_stylebox("panel").duplicate() as StyleBoxFlat
		st.draw_center = false
		st.set_border_width_all(0)
		st.shadow_size = 0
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
