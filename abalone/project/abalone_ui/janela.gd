extends RefCounted
## Abalone: laca azul com um filete de concha (raden). Sem janelas no menu: as letras ficam sobre a cena, com uma sombra
## lisa atrás; a escolha é uma linha dourada. Só desenho: os retângulos são os dos registros do motor (ui_abalone.gd).
## `u` = pixels da tela por pixel do jogo.
const Icones = preload("res://icones_interface.gd")
const ABISSO := Color("101b2b")      # painéis
const OURO := Color("e2c68d")        # seleção
const PEROLA := Color("ebf0f4")      # texto
const VERDE := Color("70d4c1")       # indicadores
const APAGADO := Color("9babba")
const CORES := {0: PEROLA, 1: APAGADO, 2: OURO, 3: VERDE, 4: PEROLA, 5: Color("f2917f"), 6: Color("e8a0a0")}
const FONTE_TITULO := "res://abalone_ui/Marcellus-Regular.ttf"
const FONTE_TEXTO := "res://abalone_ui/Rosario.ttf"


static func _tira(ci: CanvasItem, a: Vector2, b: Vector2, c1: Color, c2: Color, alto: float) -> void:
	ci.draw_polygon(PackedVector2Array([a, b, b + Vector2(0, alto), a + Vector2(0, alto)]), PackedColorArray([c1, c2, c2, c1]))


## O filete de concha: um trecho da tira, `de` até `de + tam`, deitado ou em pé.
static func filete(ci: CanvasItem, r: Rect2, op: float) -> void:
	var t := Icones.arte("abalone_nacar")
	if t == null:
		ci.draw_rect(r, Color(PEROLA, 0.6 * op))
		return
	var ts := t.get_size()
	if r.size.x >= r.size.y:
		var k := minf(r.size.x * 0.9, ts.x)
		ci.draw_texture_rect_region(t, r, Rect2(fposmod(r.position.x * 0.37, ts.x - k + 1.0), 10.0, k, 34.0), Color(1, 1, 1, op))
	else:
		var k := minf(r.size.y * 0.9, ts.x)
		ci.draw_set_transform(Vector2(r.end.x, r.position.y), PI * 0.5, Vector2.ONE)
		ci.draw_texture_rect_region(t, Rect2(0, 0, r.size.y, r.size.x), Rect2(fposmod(r.position.y * 0.37, ts.x - k + 1.0), 10.0, k, 34.0), Color(1, 1, 1, op))
		ci.draw_set_transform(Vector2.ZERO, 0.0, Vector2.ONE)


## Sombra lisa que se desfaz nos dois lados: apoio das letras sobre a cena, sem borda.
static func sombra(ci: CanvasItem, r: Rect2, op: float, u: float) -> void:
	var f := minf(u * 14.0, r.size.x * 0.25)
	var x := [r.position.x - f * 0.5, r.position.x + f * 0.5, r.end.x - f * 0.5, r.end.x + f * 0.5]
	var y := [r.position.y - u * 3.0, r.position.y + u * 5.0, r.end.y - u * 5.0, r.end.y + u * 3.0]
	var pts := PackedVector2Array()
	var cores := PackedColorArray()
	for j in 4: for i in 4:
		pts.append(Vector2(x[i], y[j]))
		cores.append(Color(ABISSO, op if i in [1, 2] and j in [1, 2] else 0.0))
	var idx := PackedInt32Array()
	for j in 3: for i in 3:
		var q := j * 4 + i
		if (i + j) % 2 == 0: idx.append_array([q, q + 1, q + 5, q, q + 5, q + 4])      # (a diagonal vai do centro para fora)
		else: idx.append_array([q + 1, q + 5, q + 4, q + 1, q + 4, q])
	RenderingServer.canvas_item_add_triangle_array(ci.get_canvas_item(), idx, pts, cores)


static func laca(ci: CanvasItem, r: Rect2, op: float, u: float) -> void:
	ci.draw_rect(Rect2(r.position + Vector2(0, u * 0.7), r.size), Color(0, 0, 0, 0.22 * op))
	ci.draw_rect(r, Color(ABISSO, op))


static func escolhida(ci: CanvasItem, r: Rect2, u: float) -> void:
	var l := maxf(u * 0.45, 1.5)
	_tira(ci, r.position, Vector2(r.end.x, r.position.y), Color(OURO, 0.24), Color(OURO, 0.02), r.size.y)
	_tira(ci, Vector2(r.position.x, r.end.y - l), Vector2(r.end.x, r.end.y - l), Color(OURO, 1.0), Color(OURO, 0.10), l)


## `menu` = tela de menu cheio (sobre a cena); fora dele, as janelas do campo e da luta, com a transparência do jogador.
static func painel(ci: CanvasItem, r: Rect2, tipo: int, op: float, u: float, menu: bool) -> void:
	var fio := maxf(u * 0.9, 2.0)
	match tipo:
		4: escolhida(ci, r, u)
		5:      # lugar e época: só o nome, entre dois traços curtos
			sombra(ci, r.grow_individual(-u * 6.0, 0, -u * 6.0, 0), 0.78 * op, u)
			var m := r.get_center().x
			filete(ci, Rect2(m - u * 13.0, r.end.y - fio, u * 26.0, fio), op)
		3:
			if menu:    # a legenda ao pé da tela
				_degrau(ci, r, 0.88)
			else:
				laca(ci, r, 0.86 * op, u)
				filete(ci, Rect2(r.position, Vector2(fio, r.size.y)), op)
		1:      # diálogo: laca com o filete embutido no alto
			laca(ci, r, 0.88 * op, u)
			filete(ci, Rect2(r.position, Vector2(r.size.x, fio)), op)
		2:
			laca(ci, r, 0.86 * op, u)
			filete(ci, Rect2(r.position, Vector2(fio, r.size.y)), op)
		_:
			if menu: sombra(ci, r, 0.72, u)
			else:
				laca(ci, r, 0.86 * op, u)
				if r.size.y >= u * 24.0: filete(ci, Rect2(r.position, Vector2(r.size.x, fio)), op)


# A faixa da legenda: nasce transparente em cima e fecha embaixo, por toda a largura da janela.
static func _degrau(ci: CanvasItem, r: Rect2, op: float) -> void:
	var a := r.position - Vector2(0, r.size.y * 0.35)
	var m := r.position.y + r.size.y * 0.30
	ci.draw_polygon(PackedVector2Array([a, Vector2(r.end.x, a.y), Vector2(r.end.x, m), Vector2(r.position.x, m)]),
		PackedColorArray([Color(ABISSO, 0), Color(ABISSO, 0), Color(ABISSO, op), Color(ABISSO, op)]))
	ci.draw_rect(Rect2(r.position.x, m, r.size.x, r.end.y - m), Color(ABISSO, op))


static func divisor(ci: CanvasItem, r: Rect2, u: float) -> void:
	_tira(ci, r.position, Vector2(r.end.x, r.position.y), Color(APAGADO, 0.55), Color(APAGADO, 0.10), maxf(u * 0.25, 1.0))


## Marca da escolha: uma ponta fina dourada.
static func marca(ci: CanvasItem, o: Vector2, s: Vector2, esc: float, espelho := false) -> void:
	var d := -1.0 if espelho else 1.0
	var p := PackedVector2Array([o + Vector2(3.4 - 2.0 * d, 4.0 - 2.7 * esc) * s, o + Vector2(3.4 + 2.0 * d, 4.0) * s, o + Vector2(3.4 - 2.0 * d, 4.0 + 2.7 * esc) * s])
	ci.draw_polyline(p, Color(0, 0, 0, 0.55), s.y * 1.7, true)
	ci.draw_polyline(p, OURO, s.y * 0.9, true)


static func rolagem(ci: CanvasItem, c: Vector2, u: float, sobe: bool) -> void:
	var d := -1.0 if sobe else 1.0
	var p := PackedVector2Array([c + Vector2(-3.0, -2.0 * d) * u, c + Vector2(0, 0.3 * d) * u, c + Vector2(3.0, -2.0 * d) * u])
	ci.draw_polyline(p, Color(0, 0, 0, 0.5), u * 1.6, true)
	ci.draw_polyline(p, OURO, u * 0.8, true)


## Alvo da luta: um losango vazado de luz sobre o alvo, que respira. `p` = a ponta.
static func alvo(ci: CanvasItem, p: Vector2, u: float, pulso: float) -> void:
	var o := p - Vector2(u * (9.0 + 2.0 * pulso), 0)
	var q := PackedVector2Array([o + Vector2(-5, -6) * u, o + Vector2(7, 0) * u, o + Vector2(-5, 6) * u, o + Vector2(-2, 0) * u, o + Vector2(-5, -6) * u])
	ci.draw_polyline(q, Color(ABISSO, 0.95), u * 2.6, true)
	ci.draw_colored_polygon(q.slice(0, 4), OURO.lerp(PEROLA, pulso * 0.8))


static func cor_barra(tipo: int, k: float) -> Color:
	match tipo:
		1: return Color("8fb6e0")
		2: return OURO if k >= 1.0 else VERDE
		_: return CORES[5] if k < 0.25 else VERDE


static func barra(ci: CanvasItem, r: Rect2, tipo: int, k: float) -> void:
	ci.draw_rect(r, Color(0, 0, 0, 0.55))
	if k > 0.0: ci.draw_rect(Rect2(r.position, Vector2(maxf(r.size.x * k, 1.0), r.size.y)), cor_barra(tipo, k))
