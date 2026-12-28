extends RefCounted
## As janelas do Time Egg dentro do jogo: caixas de relógio. Esmalte azul guilhochado num aro de latão com parafusos, a
## linha escolhida é uma placa escovada, o cursor é um ponteiro e o rosto fica num mostrador (peças em molduras/egg_*.png,
## feitas por tools/arte/materiais_interfaces.py). Só desenho: os retângulos são os dos registros do motor
## (ui_abalone.gd) e nada aqui muda o lugar de letra, cursor ou barra. `u` = pixels da tela por pixel do jogo.
const Icones = preload("res://icones_interface.gd")
const FONTE_TITULO := "res://timeegg/AlegreyaSC-Bold.ttf"
const FONTE_TEXTO := "res://timeegg/AlegreyaSans-Medium.ttf"
const NOITE := Color("0a0d1c")
const MAR := Color("142040")
const AMBAR := Color("e0b56e")
const OURO := Color("f2cd86")
const LATAO := Color("a9793c")
const TEXTO := Color("f4ead4")
const SULCO := Color("c79a55")
const CEU := Color("6f9fd0")
const JADE := Color("83b98d")
const ALERTA := Color("ff8a72")


static func _fechar(p: PackedVector2Array) -> PackedVector2Array:
	var q := p.duplicate()
	q.append(p[0])
	return q


static func losango(ci: CanvasItem, c: Vector2, r: float, cor: Color) -> void:
	if r < 0.5: return
	ci.draw_colored_polygon(PackedVector2Array([c + Vector2(-r, 0), c + Vector2(0, -r), c + Vector2(r, 0), c + Vector2(0, r)]), cor)


## Peça de nove partes: os cantos de `m` px da arte saem com `d` px na tela. Sem o miolo quando `vazada`.
static func nove(ci: CanvasItem, nome: String, r: Rect2, m: float, d: float, cor := Color.WHITE, vazada := false) -> bool:
	var t := Icones.arte(nome)
	if t == null: return false
	d = minf(d, minf(r.size.x, r.size.y) * 0.5)
	var ts := t.get_size()
	var x := [r.position.x, r.position.x + d, r.end.x - d, r.end.x]
	var y := [r.position.y, r.position.y + d, r.end.y - d, r.end.y]
	var sx := [0.0, m, ts.x - m, ts.x]
	var sy := [0.0, m, ts.y - m, ts.y]
	for j in 3: for i in 3:
		if vazada and i == 1 and j == 1: continue
		var q := Rect2(x[i], y[j], x[i + 1] - x[i], y[j + 1] - y[j])
		if q.size.x > 0.0 and q.size.y > 0.0:
			ci.draw_texture_rect_region(t, q, Rect2(sx[i], sy[j], sx[i + 1] - sx[i], sy[j + 1] - sy[j]), cor)
	return true


static func esmalte(ci: CanvasItem, r: Rect2, op: float) -> void:
	if r.size.x < 1.0 or r.size.y < 1.0: return
	var t := Icones.arte("egg_esmalte")
	if t == null: ci.draw_rect(r, Color(MAR.lerp(NOITE, 0.5), op))
	else: ci.draw_texture_rect(t, r, true, Color(1, 1, 1, op))
	# a luz cai de cima: o fundo da caixa é mais escuro
	ci.draw_polygon(PackedVector2Array([r.position, Vector2(r.end.x, r.position.y), r.end, Vector2(r.position.x, r.end.y)]),
		PackedColorArray([Color(0.30, 0.38, 0.62, 0.10 * op), Color(0.30, 0.38, 0.62, 0.10 * op), Color(0, 0, 0.02, 0.34 * op), Color(0, 0, 0.02, 0.34 * op)]))


## Janela do jogo. `tipo` = o do registro 1: 0 menu, 1 diálogo, 2 comandos ou cartão, 3 mensagem, 4 linha escolhida,
## 5 lugar/época, 6 o cartão de quem está escolhido.
static func painel(ci: CanvasItem, r: Rect2, tipo: int, op: float, u: float) -> void:
	if tipo == 4:
		if not nove(ci, "egg_placa_latao", r, 14.0, minf(u * 2.4, r.size.y * 0.4)): ci.draw_rect(r, LATAO.darkened(0.3))
		return
	var d := minf(u * (10.0 if tipo in [0, 1] else 8.0), r.size.y * 0.42)
	ci.draw_rect(Rect2(r.position + Vector2(u, u * 1.4), r.size - Vector2(u, 0)), Color(0, 0, 0, 0.34 * op))
	esmalte(ci, r.grow(-minf(d * 0.16, r.size.x * 0.2)), (0.97 if tipo != 1 else 0.94) * op)
	if tipo == 6: ci.draw_rect(r.grow(-d * 0.3), Color(OURO, 0.13))
	if r.size.y < u * 24.0:   # peça baixa: só o fio de latão, sem parafusos
		var l := maxf(u * 0.9, 2.0)
		ci.draw_rect(r.grow(-l * 0.5), Color(LATAO.darkened(0.45), op), false, l)
		ci.draw_rect(r.grow(-l * 0.35), Color("d9ae68", op), false, maxf(l * 0.4, 1.0))
	else:
		var tom := Color(1.18, 1.14, 1.05, op) if tipo == 6 else Color(0.90, 0.88, 0.86, op)
		if not nove(ci, "egg_aro_latao", r, 48.0, d, tom, true): ci.draw_rect(r, Color(LATAO, op), false, maxf(u * 0.6, 1.5))
	if tipo == 5 and r.size.x >= u * 90.0:     # lugar e época: um traço gravado de cada lado do nome
		for lado in [-1.0, 1.0]:
			var x: float = r.get_center().x + lado * (r.size.x * 0.5 - u * 7.0)
			ci.draw_line(Vector2(x, r.get_center().y), Vector2(x - lado * u * 8.0, r.get_center().y), Color(OURO, 0.8 * op), maxf(u * 0.5, 1.0), true)


## Fio gravado: um sulco escuro com a luz embaixo.
static func divisor(ci: CanvasItem, r: Rect2, u: float) -> void:
	var l := maxf(u * 0.28, 1.0)
	ci.draw_rect(Rect2(r.position, Vector2(r.size.x, l)), Color(0, 0, 0.02, 0.65))
	ci.draw_rect(Rect2(r.position + Vector2(0, l), Vector2(r.size.x, l)), Color(SULCO, 0.62))


## Ponteiro de relógio com a ponta em `ponta`. `k` = pixels da tela por unidade.
static func ponteiro(ci: CanvasItem, ponta: Vector2, k: float, brilho: float = 0.0) -> void:
	var t := Icones.arte("egg_ponteiro")
	if t == null:
		ci.draw_colored_polygon(PackedVector2Array([ponta, ponta + Vector2(-6, -2.4) * k, ponta + Vector2(-6, 2.4) * k]), OURO)
		return
	# contorno escuro por baixo: a ponta também precisa aparecer sobre a placa de latão
	var r := Rect2(ponta - Vector2(9.8, 2.4) * k, Vector2(10.4, 4.8) * k)
	var c := PackedVector2Array([ponta + Vector2(1.0, 0) * k, ponta + Vector2(-5.4, -3.0) * k, ponta + Vector2(-4.0, 0) * k, ponta + Vector2(-5.4, 3.0) * k])
	ci.draw_colored_polygon(c, Color(0.05, 0.04, 0.06, 0.92))
	ci.draw_texture_rect_region(t, Rect2(r.position + Vector2(0.4, 0.7) * k, r.size), Rect2(60, 10, 100, 44), Color(0, 0, 0, 0.75))
	ci.draw_texture_rect_region(t, r, Rect2(60, 10, 100, 44), Color(1.5 + brilho * 0.5, 1.45 + brilho * 0.5, 1.3 + brilho * 0.4))
	ci.draw_colored_polygon(PackedVector2Array([ponta, ponta + Vector2(-4.6, -2.1) * k, ponta + Vector2(-3.4, 0) * k, ponta + Vector2(-4.6, 2.1) * k]), Color("ffe9b8"))


## Seta de rolagem. `c` = centro.
static func rolagem(ci: CanvasItem, c: Vector2, u: float, sobe: bool) -> void:
	var d := -1.0 if sobe else 1.0
	var p := PackedVector2Array([c + Vector2(0, 2.2 * d) * u, c + Vector2(3.0, -1.4 * d) * u, c + Vector2(-3.0, -1.4 * d) * u])
	ci.draw_polyline(_fechar(p), Color(0.08, 0.05, 0.02, 0.9), maxf(u * 0.9, 1.5), true)
	ci.draw_polygon(p, PackedColorArray([Color("f4d08c"), Color("b98a48"), Color("b98a48")]))


## Barra de HP (0), MP (1) ou tempo (2): canaleta funda no esmalte, com o fio de latão embaixo.
static func barra(ci: CanvasItem, r: Rect2, tipo: int, k: float) -> void:
	ci.draw_rect(r.grow(1.0), Color(0.01, 0.01, 0.04, 0.92))
	ci.draw_rect(Rect2(r.position + Vector2(-1, r.size.y + 1.0), Vector2(r.size.x + 2.0, 1.0)), Color(SULCO, 0.75))
	if k <= 0.0: return
	var cor := cor_barra(tipo, k)
	var q := Rect2(r.position, Vector2(maxf(r.size.x * k, 1.0), r.size.y))
	ci.draw_rect(q, cor.darkened(0.12))
	ci.draw_rect(Rect2(q.position, Vector2(q.size.x, maxf(q.size.y * 0.35, 1.0))), cor.lightened(0.22))


static func cor_barra(tipo: int, k: float) -> Color:
	match tipo:
		1: return CEU
		2: return OURO if k >= 1.0 else Color("b5803e")
		_: return ALERTA if k < 0.25 else JADE


## Aro do retrato quadrado: um fio de latão. A imagem já foi desenhada.
static func aro(ci: CanvasItem, r: Rect2, raio: float, larg: float) -> void:
	for q in [[larg * 0.5, LATAO.darkened(0.35), larg * 1.2], [larg * 0.8, AMBAR, maxf(larg * 0.45, 1.0)]]:
		var st := StyleBoxFlat.new()
		st.draw_center = false
		st.border_color = q[1]
		st.set_border_width_all(maxi(int(roundf(q[2])), 1))
		st.set_corner_radius_all(int(roundf(raio + q[0])))
		st.draw(ci.get_canvas_item(), r.grow(q[0]))


## O rosto num mostrador: a imagem já vem redonda; o aro com os minutos por cima.
static func mostrador_rosto(ci: CanvasItem, rosto: Texture2D, r: Rect2) -> void:
	var l := minf(r.size.x, r.size.y)
	var q := Rect2(r.get_center() - Vector2(l, l) * 0.5, Vector2(l, l))
	ci.draw_texture_rect(rosto, q.grow(-l * 0.105), false)
	var t := Icones.arte("egg_aro_mostrador")
	if t != null: ci.draw_texture_rect(t, q, false)


## Pausa, confirmações e avisos do app: a mesma caixa, por cima do fundo do próprio painel.
static func moldura(ci: CanvasItem, tam: Vector2) -> void:
	var r := Rect2(Vector2.ZERO, tam)
	if not nove(ci, "egg_aro_latao", r, 48.0, 34.0, Color.WHITE, true): ci.draw_rect(r, LATAO, false, 2.0)
