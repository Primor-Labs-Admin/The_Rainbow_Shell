extends RefCounted
## As janelas do Time Egg dentro do jogo: placas de latão de cantos cortados sobre a noite índigo, com a graduação de um
## astrolábio, o ovo de âmbar e ponteiros de relógio. Só desenho: os retângulos são os mesmos dos registros do motor
## (ui_abalone.gd) e nada aqui muda o lugar de letra, cursor ou barra. `u` = pixels da tela por pixel do jogo.
const NOITE := Color("0a0d24")
const MAR := Color("111a45")
const VIOLETA := Color("261b4e")
const AMBAR := Color("f0b84a")
const OURO := Color("ffd98a")
const LATAO := Color("a9793c")
const TEXTO := Color("f7f0e0")
const LILAS := Color("c6c2e2")
const CEU := Color("8fa6ea")
const JADE := Color("7fd3b0")
const ALERTA := Color("ff7d6b")


static func corte(rect: Rect2, u: float) -> float:
	return minf(maxf(u * 3.2, 3.0), minf(rect.size.x, rect.size.y) * 0.28)


## Os oito cantos da placa, em ordem.
static func contorno(r: Rect2, c: float) -> PackedVector2Array:
	var a := r.position
	var b := r.end
	return PackedVector2Array([Vector2(a.x + c, a.y), Vector2(b.x - c, a.y), Vector2(b.x, a.y + c), Vector2(b.x, b.y - c),
		Vector2(b.x - c, b.y), Vector2(a.x + c, b.y), Vector2(a.x, b.y - c), Vector2(a.x, a.y + c)])


static func _fechar(p: PackedVector2Array) -> PackedVector2Array:
	var q := p.duplicate()
	q.append(p[0])
	return q


## Placa: degradê de cima para baixo e o aro de latão.
static func placa(ci: CanvasItem, r: Rect2, c: float, cima: Color, baixo: Color, aro: Color, larg: float) -> void:
	var p := contorno(r, c)
	var cores := PackedColorArray()
	for q in p: cores.append(cima.lerp(baixo, clampf((q.y - r.position.y) / maxf(r.size.y, 1.0), 0.0, 1.0)))
	ci.draw_polygon(p, cores)
	if larg > 0.0: ci.draw_polyline(_fechar(p), aro, larg, true)


static func losango(ci: CanvasItem, c: Vector2, r: float, cor: Color) -> void:
	if r < 0.5: return
	ci.draw_colored_polygon(PackedVector2Array([c + Vector2(-r, 0), c + Vector2(0, -r), c + Vector2(r, 0), c + Vector2(0, r)]), cor)


## Graduação reta (a régua do astrolábio): traços do lado `dentro`, o quinto mais comprido.
static func graduacao(ci: CanvasItem, de: Vector2, ate: Vector2, dentro: Vector2, passo: float, compr: float, cor: Color, larg: float) -> void:
	var n := int(de.distance_to(ate) / maxf(passo, 2.0))
	if n < 2: return
	var pts := PackedVector2Array()
	for i in n + 1:
		var p := de.lerp(ate, float(i) / float(n))
		pts.append(p)
		pts.append(p + dentro * compr * (1.0 if i % 5 == 0 else 0.5))
	ci.draw_multiline(pts, cor, larg)


## Quarto de mostrador no canto da janela: dois arcos e os traços das horas. `sx`, `sy` = para que lado fica o miolo.
static func mostrador(ci: CanvasItem, canto: Vector2, sx: float, sy: float, raio: float, cor: Color, larg: float) -> void:
	var ini := 0.0 if sx > 0.0 and sy > 0.0 else (PI * 0.5 if sx < 0.0 and sy > 0.0 else (PI if sx < 0.0 else PI * 1.5))
	ci.draw_arc(canto, raio, ini, ini + PI * 0.5, 24, cor, larg, true)
	ci.draw_arc(canto, raio * 0.80, ini, ini + PI * 0.5, 24, Color(cor, cor.a * 0.7), larg, true)
	var pts := PackedVector2Array()
	for i in range(1, 9):
		var d := Vector2.from_angle(ini + PI * 0.5 * float(i) / 9.0)
		pts.append(canto + d * raio * 0.80)
		pts.append(canto + d * raio * (1.0 if i % 3 == 0 else 0.90))
	ci.draw_multiline(pts, cor, larg)


## O ovo do tempo, em âmbar facetado, com o anel que passa na frente. `h` = altura.
static func ovo(ci: CanvasItem, c: Vector2, h: float, op: float = 1.0) -> void:
	var p := PackedVector2Array()
	var cores := PackedColorArray()
	for i in 24:
		var a := TAU * float(i) / 24.0
		var y := -cos(a)                                 # -1 em cima (a ponta fina), 1 embaixo
		var v := Vector2(sin(a) * 0.37 * (1.0 + 0.16 * y), y * 0.5) * h
		p.append(c + v)
		cores.append(Color(Color("fff0b8").lerp(Color("c9741f"), clampf(0.5 + v.y / h + v.x / h * 0.5, 0.0, 1.0)), op))
	ci.draw_polygon(p, cores)
	var l := maxf(h * 0.05, 1.0)
	if h >= 14.0:
		var luz := Color(1, 1, 0.9, 0.45 * op)
		ci.draw_polyline(PackedVector2Array([c + Vector2(-0.02, -0.48) * h, c + Vector2(-0.17, -0.12) * h, c + Vector2(0.05, 0.02) * h, c + Vector2(0.18, -0.16) * h, c + Vector2(-0.02, -0.48) * h]), luz, l * 0.6, true)
		ci.draw_line(c + Vector2(0.05, 0.02) * h, c + Vector2(0.0, 0.46) * h, luz, l * 0.6, true)
	ci.draw_polyline(_fechar(p), Color(Color("5a3510"), op), l, true)
	var anel := PackedVector2Array()
	for i in 13:                                         # só a metade da frente do anel
		var a := PI * float(i) / 12.0
		anel.append(c + (Vector2(cos(a) * 0.62, sin(a) * 0.16)).rotated(-0.28) * h)
	ci.draw_polyline(anel, Color(Color("5a3510"), op), l * 2.4, true)
	ci.draw_polyline(anel, Color(OURO, op), l * 1.3, true)


## Janela do jogo. `tipo` = o do registro 1: 0 menu, 1 diálogo, 2 comandos, 3 mensagem, 4 linha escolhida, 5 lugar/época.
static func painel(ci: CanvasItem, r: Rect2, tipo: int, op: float, u: float) -> void:
	var fino := maxf(u * 0.22, 1.0)
	var c := corte(r, u)
	match tipo:
		4:
			_escolhida(ci, r, u)
			return
		5:
			_faixa(ci, r, op, u)
			return
	var grande := r.size.x >= u * 40.0 and r.size.y >= u * 28.0
	var fundo := 0.94 if tipo == 3 else 0.90
	if tipo != 0: placa(ci, Rect2(r.position + Vector2(u, u) * 0.8, r.size), c, Color(0, 0, 0, 0.30 * op), Color(0, 0, 0, 0.30 * op), Color.TRANSPARENT, 0.0)
	placa(ci, r, c, Color(MAR if tipo != 3 else VIOLETA, fundo * op), Color(NOITE, fundo * op), Color(LATAO, op), maxf(u * 0.6, 1.5))
	if r.size.y >= u * 12.0 and r.size.x >= u * 16.0:
		ci.draw_polyline(_fechar(contorno(r.grow(-u * 1.3), c * 0.8)), Color(OURO if tipo == 1 else CEU, (0.55 if tipo == 1 else 0.26) * op), fino, true)
	if grande:
		var raio := clampf(minf(r.size.x, r.size.y) * 0.42, u * 10.0, u * 26.0)
		var tinta := Color(AMBAR, 0.20 * op)
		mostrador(ci, Vector2(r.end.x, r.position.y) + Vector2(-1.3, 1.3) * u, -1.0, 1.0, raio, tinta, fino)
		if tipo != 2: mostrador(ci, Vector2(r.position.x, r.end.y) + Vector2(1.3, -1.3) * u, 1.0, -1.0, raio * 0.7, tinta, fino)
	match tipo:
		1:      # diálogo: a régua embaixo e o ovo no alto, sobre o aro
			graduacao(ci, Vector2(r.position.x + c * 2.0, r.end.y - u * 1.3), Vector2(r.end.x - c * 2.0, r.end.y - u * 1.3), Vector2.UP, u * 4.0, u * 1.8, Color(AMBAR, 0.55 * op), fino)
			var m := Vector2(r.get_center().x, r.position.y)
			for lado in [-1.0, 1.0]:
				ci.draw_line(m + Vector2(lado * u * 5.5, 0), m + Vector2(lado * u * 20.0, 0), Color(OURO, op), maxf(u * 0.9, 2.0), true)
				losango(ci, m + Vector2(lado * u * 21.0, 0), u * 1.3, Color(OURO, op))
			ovo(ci, m, u * 10.0, op)
		2:      # comandos: a régua na borda esquerda
			ci.draw_line(Vector2(r.position.x, r.position.y + c), Vector2(r.position.x, r.end.y - c), Color(AMBAR, op), maxf(u * 0.9, 2.0), true)
			graduacao(ci, Vector2(r.position.x, r.position.y + c), Vector2(r.position.x, r.end.y - c), Vector2.RIGHT, u * 3.0, u * 2.0, Color(AMBAR, 0.7 * op), fino)
		3:      # mensagem: um losango em cada ponta
			for x in [r.position.x, r.end.x]: losango(ci, Vector2(x, r.get_center().y), minf(u * 1.8, r.size.y * 0.25), Color(AMBAR, op))
		_:
			if grande: _cravos(ci, r, c, u, op)


# Losangos de latão nos quatro cortes.
static func _cravos(ci: CanvasItem, r: Rect2, c: float, u: float, op: float) -> void:
	for p in [r.position + Vector2(c, c) * 0.5, Vector2(r.end.x - c * 0.5, r.position.y + c * 0.5), r.end - Vector2(c, c) * 0.5, Vector2(r.position.x + c * 0.5, r.end.y - c * 0.5)]:
		losango(ci, p, u * 1.1, Color(AMBAR, op))


# Linha escolhida: luz de âmbar que se apaga para a direita, com o ponteiro marcando a esquerda.
static func _escolhida(ci: CanvasItem, r: Rect2, u: float) -> void:
	var a := r.position
	var b := r.end
	ci.draw_polygon(PackedVector2Array([a, Vector2(b.x, a.y), b, Vector2(a.x, b.y)]),
		PackedColorArray([Color(AMBAR, 0.40), Color(AMBAR, 0.08), Color(AMBAR, 0.08), Color(AMBAR, 0.40)]))
	var l := maxf(u * 0.3, 1.0)
	for y in [a.y, b.y]:
		ci.draw_polyline_colors(PackedVector2Array([Vector2(a.x, y), Vector2(b.x, y)]), PackedColorArray([Color(OURO, 0.95), Color(AMBAR, 0.25)]), l, true)
	ci.draw_line(Vector2(a.x, a.y), Vector2(a.x, b.y), OURO, maxf(u * 0.8, 2.0), true)


# Lugar e época: faixa que se apaga nos lados, entre dois fios graduados, com o ovo no meio do fio de cima.
static func _faixa(ci: CanvasItem, r: Rect2, op: float, u: float) -> void:
	var a := r.position
	var b := r.end
	var m := r.get_center().x
	var cheio := Color(NOITE, 0.92 * op)
	var beira := Color(VIOLETA, 0.55 * op)
	ci.draw_polygon(PackedVector2Array([a, Vector2(m, a.y), Vector2(m, b.y), Vector2(a.x, b.y)]), PackedColorArray([beira, cheio, cheio, beira]))
	ci.draw_polygon(PackedVector2Array([Vector2(m, a.y), Vector2(b.x, a.y), b, Vector2(m, b.y)]), PackedColorArray([cheio, beira, beira, cheio]))
	var l := maxf(u * 0.5, 1.5)
	for y in [a.y, b.y]:
		ci.draw_polyline_colors(PackedVector2Array([Vector2(a.x, y), Vector2(m, y), Vector2(b.x, y)]), PackedColorArray([Color(LATAO, 0.25 * op), Color(OURO, op), Color(LATAO, 0.25 * op)]), l, true)
	if r.size.y < u * 9.0: return
	var meio := minf(r.size.x * 0.30, u * 34.0)
	graduacao(ci, Vector2(m - meio, b.y), Vector2(m + meio, b.y), Vector2.UP, u * 3.4, u * 1.5, Color(AMBAR, 0.6 * op), maxf(u * 0.22, 1.0))
	ovo(ci, Vector2(m, a.y), clampf(r.size.y * 0.42, u * 5.0, u * 9.0), op)


## Fio entre dois blocos: some nas pontas, com o ovo deitado no meio da régua.
static func divisor(ci: CanvasItem, r: Rect2, u: float) -> void:
	var m := r.get_center()
	ci.draw_polyline_colors(PackedVector2Array([Vector2(r.position.x, m.y), m, Vector2(r.end.x, m.y)]), PackedColorArray([Color(AMBAR, 0.0), Color(AMBAR, 0.85), Color(AMBAR, 0.0)]), maxf(u * 0.35, 1.0), true)
	var meio := minf(r.size.x * 0.25, u * 24.0)
	for lado in [-1.0, 1.0]:
		graduacao(ci, m + Vector2(lado * u * 3.5, 0), m + Vector2(lado * meio, 0), Vector2.DOWN, u * 2.6, u * 1.2, Color(AMBAR, 0.5), maxf(u * 0.2, 1.0))
	ovo(ci, m, u * 4.6)


## Ponteiro de relógio: argola atrás e a ponta em `ponta`. `k` = pixels da tela por unidade.
static func ponteiro(ci: CanvasItem, ponta: Vector2, k: float, brilho: float = 0.0) -> void:
	var o := ponta - Vector2(6.0, 0) * k
	var folha := PackedVector2Array([o + Vector2(2.0, -0.7) * k, o + Vector2(3.0, -2.5) * k, ponta, o + Vector2(3.0, 2.5) * k, o + Vector2(2.0, 0.7) * k])
	var escuro := Color(0.02, 0.02, 0.08, 0.92)
	var argola := o + Vector2(1.0, 0) * k
	ci.draw_arc(argola, k * 1.15, 0.0, TAU, 20, escuro, k * 1.35, true)
	ci.draw_polyline(_fechar(folha), escuro, k * 0.9, true)
	ci.draw_polygon(folha, PackedColorArray([AMBAR, OURO, Color("fff6da"), AMBAR, AMBAR]))
	if brilho > 0.0: ci.draw_colored_polygon(folha, Color(1, 1, 1, 0.45 * brilho))
	ci.draw_arc(argola, k * 1.15, 0.0, TAU, 20, AMBAR.lerp(Color.WHITE, 0.4 * brilho), k * 0.6, true)


## Seta de rolagem: meia ampulheta. `c` = centro.
static func rolagem(ci: CanvasItem, c: Vector2, u: float, sobe: bool) -> void:
	var d := -1.0 if sobe else 1.0
	var p := PackedVector2Array([c + Vector2(0, 3.0 * d) * u, c + Vector2(3.4, -1.4 * d) * u, c + Vector2(-3.4, -1.4 * d) * u])
	ci.draw_polyline(_fechar(p), Color(0, 0, 0, 0.6), maxf(u * 0.9, 1.5), true)
	ci.draw_polygon(p, PackedColorArray([OURO, AMBAR, AMBAR]))
	ci.draw_line(c + Vector2(-3.4, -2.8 * d) * u, c + Vector2(3.4, -2.8 * d) * u, AMBAR, maxf(u * 0.6, 1.0), true)


## Barra de HP (0), MP (1) ou tempo (2): canaleta de latão com a marca de cada quarto.
static func barra(ci: CanvasItem, r: Rect2, tipo: int, k: float) -> void:
	ci.draw_rect(r.grow(1.0), Color(0.02, 0.02, 0.08, 0.85))
	ci.draw_rect(r.grow(1.0), Color(LATAO, 0.80), false, 1.0)
	var cor := cor_barra(tipo, k)
	if k > 0.0 and r.size.x > 0.0:
		var w := maxf(r.size.x * k, 1.0)
		var a := r.position
		ci.draw_polygon(PackedVector2Array([a, a + Vector2(w, 0), a + Vector2(w, r.size.y), a + Vector2(0, r.size.y)]),
			PackedColorArray([cor.lightened(0.30), cor.lightened(0.30), cor.darkened(0.18), cor.darkened(0.18)]))
	if r.size.x >= 40.0:
		for i in range(1, 4):
			var x := r.position.x + r.size.x * float(i) / 4.0
			ci.draw_line(Vector2(x, r.position.y), Vector2(x, r.end.y), Color(NOITE, 0.75), 1.0)


static func cor_barra(tipo: int, k: float) -> Color:
	match tipo:
		1: return CEU
		2: return OURO if k >= 1.0 else Color("b98be0")
		_: return ALERTA if k < 0.25 else JADE


## Aro do retrato: latão com um fio de ouro e um losango em cada ponto cardeal. A imagem já foi desenhada.
static func aro(ci: CanvasItem, r: Rect2, raio: float, larg: float) -> void:
	for q in [[larg * 0.5, LATAO, larg], [larg * 1.35, OURO, maxf(larg * 0.4, 1.0)]]:
		var st := StyleBoxFlat.new()
		st.draw_center = false
		st.border_color = q[1]
		st.set_border_width_all(maxi(int(roundf(q[2])), 1))
		st.set_corner_radius_all(int(roundf(raio + q[0])))
		st.draw(ci.get_canvas_item(), r.grow(q[0]))
	var m := r.get_center()
	for p in [Vector2(m.x, r.position.y - larg), Vector2(r.end.x + larg, m.y), Vector2(m.x, r.end.y + larg), Vector2(r.position.x - larg, m.y)]:
		losango(ci, p, larg * 1.7, NOITE)
		losango(ci, p, larg * 1.2, AMBAR)


## Pausa, confirmações e avisos do app: a mesma família de janela, por cima do fundo do próprio painel.
static func moldura(ci: CanvasItem, tam: Vector2) -> void:
	var u := 720.0 / 224.0
	var r := Rect2(Vector2.ZERO, tam)
	ci.draw_rect(r, LATAO, false, 2.0)
	ci.draw_rect(r.grow(-5.0), Color(OURO, 0.35), false, 1.0)
	if tam.x < 160.0 or tam.y < 90.0: return
	var raio := clampf(minf(tam.x, tam.y) * 0.30, 40.0, 110.0)
	mostrador(ci, Vector2(tam.x - 5.0, 5.0), -1.0, 1.0, raio, Color(AMBAR, 0.22), 1.0)
	mostrador(ci, Vector2(5.0, tam.y - 5.0), 1.0, -1.0, raio * 0.7, Color(AMBAR, 0.22), 1.0)
	graduacao(ci, Vector2(24.0, tam.y - 5.0), Vector2(tam.x - 24.0, tam.y - 5.0), Vector2.UP, 12.0, 6.0, Color(AMBAR, 0.5), 1.0)
	for p in [Vector2.ZERO, Vector2(tam.x, 0), tam, Vector2(0, tam.y)]: losango(ci, p, 6.0, AMBAR)
	ovo(ci, Vector2(tam.x * 0.5, 0), u * 9.0)
