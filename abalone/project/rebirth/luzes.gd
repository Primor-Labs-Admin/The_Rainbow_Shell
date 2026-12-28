extends Control
## O que se move atrás das letras do menu Rebirth: as órbitas do mostrador do título, as da linha escolhida e os fios de
## luz do feixe. Camada à parte, sobre os painéis e sob o texto: a cada quadro só ela é redesenhada. Sem nada disso na
## tela, não gasta nada; com efeitos reduzidos, fica desenhada e parada.
const CLARO := Color(0.80, 0.90, 1.0)

var pecas: Array = []            # [tipo do painel, retângulo, unidade, onde as órbitas podem aparecer]
var parado := false

func _init() -> void:
	name = "LuzesRebirth"
	mouse_filter = Control.MOUSE_FILTER_IGNORE
	set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	set_process(false)

func mostrar(novas: Array, quieto := false) -> void:
	if novas.is_empty() and pecas.is_empty(): return
	pecas = novas
	parado = quieto
	set_process(not pecas.is_empty() and not parado)
	queue_redraw()

func _process(_dt: float) -> void:
	if is_visible_in_tree(): queue_redraw()

## Do quadro para as peças: linha escolhida (4), feixe (10), mostrador do título (11) e o primeiro disco de ícone (12).
static func do_quadro(recs: Array, s: Vector2, borda: float) -> Array:
	var out: Array = []
	var disco := false
	var area := Rect2()                              # a faixa azul, da borda da janela até a primeira janela ou etiqueta
	for r in recs:
		if int(r["t"]) != 1 or int(r["a"]) not in [0, 1, 5, 14]: continue
		var q := Rect2(Vector2(r["x"], r["y"]) * s, Vector2(r["w"], r["h"]) * s)
		if int(r["a"]) == 1: area = Rect2(minf(borda, q.position.x), q.position.y, q.end.x - minf(borda, q.position.x) - 20.0 * s.y, q.size.y)
		elif q.position.x < area.end.x and q.position.y < area.end.y: area.size.y = maxf(q.position.y - area.position.y, 0.0)
	for r in recs:
		if int(r["t"]) != 1 or int(r["a"]) not in [4, 10, 11, 12]: continue
		if int(r["a"]) == 12:
			if disco: continue                       # o da descrição não leva órbitas
			disco = true
		var q := Rect2(Vector2(r["x"], r["y"]) * s, Vector2(r["w"], r["h"]) * s)
		if int(r["a"]) == 10 and borda < q.position.x: q = Rect2(borda, q.position.y, q.end.x - borda, q.size.y)
		out.append([int(r["a"]), q, s.y, area])
	return out

func _draw() -> void:
	var t := 0.0 if parado else fmod(Time.get_ticks_msec() / 1000.0, 3600.0)
	for p in pecas:
		match p[0]:
			4: _linha(p[1], p[2], t)
			10: _feixe(p[1], p[2], t)
			_: _ceu(p[1].get_center(), p[2], t, p[3])

# Órbitas largas em volta do título, com pequenos astros, e um pó de estrelas que cintila.
func _ceu(c: Vector2, u: float, t: float, area: Rect2) -> void:
	if area.size.x <= 0.0 or area.size.y <= 0.0: return
	var forma := PackedVector2Array([area.position, Vector2(area.end.x, area.position.y), area.end, Vector2(area.position.x, area.end.y)])
	var fio := maxf(u * 0.3, 1.0)
	for o in [[21.0, 40.0, 0.3, 3.9, 0.30], [33.0, -64.0, 1.2, 4.4, 0.24], [47.0, 90.0, 4.0, 4.9, 0.18], [62.0, -120.0, 5.2, 3.6, 0.13]]:
		var a: float = o[2] + TAU * t / float(o[1])
		var raio: float = o[0] * u
		var arco := PackedVector2Array()
		for i in 73: arco.append(c + Vector2.from_angle(a + float(o[3]) * i / 72.0) * raio)
		for trecho in Geometry2D.intersect_polyline_with_polygon(arco, forma): draw_polyline(trecho, Color(CLARO, o[4]), fio, true)
		for k in 2:
			var p := c + Vector2.from_angle(a + float(o[3]) * (0.25 + 0.55 * k)) * raio
			if not area.grow(-3.0 * u).has_point(p): continue
			draw_arc(p, u * (1.6 + k), 0, TAU, 24, Color(CLARO, o[4] * 1.4), fio, true)
			draw_circle(p, u * 0.6, Color(CLARO, o[4] * 1.8), true, -1.0, true)
	for i in 34:
		var v := Vector2.from_angle(i * 2.399963) * sqrt((i + 0.5) / 34.0) * 58.0 * u
		if not area.has_point(c + v): continue
		var brilha := 0.5 + 0.5 * sin(t * (0.7 + 0.05 * (i % 9)) + i * 1.7)
		draw_circle(c + v, u * (0.22 + 0.10 * (i % 3)), Color(CLARO, (0.10 + 0.50 * brilha) * (1.0 - v.length() / (66.0 * u))), true, -1.0, true)

# Pedaços de órbita que atravessam a linha escolhida, sem sair dela, e um clarão que vai e volta na ponta.
func _linha(r: Rect2, u: float, t: float) -> void:
	var forma := PackedVector2Array([r.position, Vector2(r.end.x, r.position.y), r.end, Vector2(r.position.x, r.end.y)])
	var fio := maxf(u * 0.25, 1.0)
	for o in [[0.30, 1.9, 34.0, 26.0, 0.30], [0.62, -1.3, 26.0, -34.0, 0.34], [0.90, 1.6, 30.0, 42.0, 0.26]]:
		var c := r.position + Vector2(r.size.x * o[0] + sin(TAU * t / 23.0 + o[2]) * 5.0 * u, r.size.y * 0.5 + r.size.y * o[1])
		var raio: float = o[2] * u
		var pts := PackedVector2Array()
		for i in 65: pts.append(c + Vector2.from_angle(TAU * i / 64.0) * raio)
		for trecho in Geometry2D.intersect_polyline_with_polygon(pts, forma): draw_polyline(trecho, Color(CLARO, o[4]), fio, true)
		for k in 9:
			var p := c + Vector2.from_angle(TAU * (k / 9.0 + t / float(o[3]))) * raio
			if not r.grow(-u * 1.3).has_point(p): continue
			draw_arc(p, u * 1.2, 0, TAU, 20, Color(CLARO, 0.55), fio, true)
			draw_circle(p, u * 0.4, Color(CLARO, 0.8), true, -1.0, true)
	var x := r.position.x + r.size.x * fposmod(t / 4.5, 1.6)      # um reflexo que cruza a linha e descansa
	for lado in [-1.0, 1.0]:
		var de := clampf(x, r.position.x, r.end.x)
		var ate := clampf(x + lado * 22.0 * u, r.position.x, r.end.x)
		if absf(ate - de) < 1.0: continue
		var forte := Color(0.55, 0.78, 1.0, 0.22)
		draw_polygon(PackedVector2Array([Vector2(de, r.position.y), Vector2(ate, r.position.y), Vector2(ate, r.end.y), Vector2(de, r.end.y)]),
			PackedColorArray([forte, Color(forte, 0.0), Color(forte, 0.0), forte]))

# Dois fios de luz que ondulam ao longo do feixe.
func _feixe(r: Rect2, u: float, t: float) -> void:
	for k in 2:
		var pts := PackedVector2Array()
		var cores := PackedColorArray()
		for i in 33:
			var f := i / 32.0
			pts.append(Vector2(r.position.x + r.size.x * f, r.get_center().y + sin(f * (5.0 + 2.0 * k) - t * (0.9 + 0.35 * k) + k * 2.1) * r.size.y * 0.30))
			cores.append(Color(CLARO, 0.42 * (1.0 - f) * (0.75 + 0.25 * sin(t * 1.3 + k))))
		draw_polyline_colors(pts, cores, maxf(u * 0.35, 1.0), true)
