extends RefCounted
## Menu do tema Rebirth: fundo com mostrador de relógio, faixa azul lateral, listas prateadas, etiquetas pretas e selo de nível.
## Só desenho, a partir dos registros TUI1 (ui_abalone.gd). Tudo em vetor próprio; nenhuma arte de outro jogo.
const D = preload("res://rebirth/design.gd")
const Combate = preload("res://rebirth/combate.gd")
const TINTA := Color("#101C2C")          # letra sobre as linhas prateadas
const ROTULO := Color("#5CC4F2")         # PV, PM e EXP no cartão
const BASE := Color("#22344E")           # fundo opaco de uma janela aberta sobre outra

static func fundo(ci: CanvasItem, r: Rect2) -> void:
	ci.draw_polygon(PackedVector2Array([r.position, Vector2(r.end.x, r.position.y), r.end, Vector2(r.position.x, r.end.y)]),
		PackedColorArray([Color("#2C4360"), Color("#4A5B6C"), Color("#1A2633"), Color("#0A1830")]))
	var u := r.size.y / 224.0
	_mostrador(ci, r.position + Vector2(r.size.x * 0.66, r.size.y * 0.44), u * 92.0, u, Color(0.80, 0.90, 1.0, 0.10))
	_mostrador(ci, r.position + Vector2(u * 6.0, u * 14.0), u * 58.0, u, Color(0.45, 0.75, 1.0, 0.20))
	Combate._faixa(ci, Rect2(Vector2(r.end.x - r.size.x * 0.10, r.position.y), Vector2(r.size.x * 0.10, r.size.y)), [Color(0.05, 0.25, 0.60, 0.0), Color(0.05, 0.25, 0.60, 0.45)])

static func _mostrador(ci: CanvasItem, c: Vector2, raio: float, u: float, cor: Color) -> void:
	var fio := maxf(u * 0.3, 1.0)
	for k in [1.0, 0.94, 0.70, 0.40]: ci.draw_arc(c, raio * k, 0, TAU, 96, cor, fio * (2.0 if k == 1.0 else 1.0), true)
	for i in 60:
		var v := Vector2.from_angle(TAU * i / 60.0)
		ci.draw_line(c + v * raio * (0.84 if i % 5 == 0 else 0.89), c + v * raio * 0.94, cor, fio * (2.0 if i % 5 == 0 else 1.0), true)

const FAIXA := Color(0.05, 0.20, 0.55, 0.94)      # onde a faixa lateral começa
const FAIXA_FIM := Color(0.08, 0.30, 0.68, 0.86)  # e a cor dela junto ao corte
const RODAPE := Color(0, 0.01, 0.03, 0.72)       # e o rodapé

## Janela mais larga que a imagem: a faixa lateral e o rodapé, que nascem na borda da imagem, seguem até a da janela (`x`).
static func sobra(r: Rect2, kind: int, x: float) -> Rect2:
	return Rect2(x, r.position.y, r.position.x - x, r.size.y) if x < r.position.x and kind in [1, 3, 5] else Rect2()

## `borda` = o lado esquerdo da janela, para as peças que nascem na borda da imagem.
static func painel(ci: CanvasItem, r: Rect2, kind: int, u: float, borda := INF) -> void:
	var resto := sobra(r, kind, borda)
	if resto.size.x > 0.0: ci.draw_rect(resto, {1: FAIXA, 5: ETIQUETA}.get(kind, RODAPE))
	var fio := maxf(u * 0.25, 1.0)
	match kind:
		1:                                       # faixa azul lateral
			_lateral(ci, r, u)
		2:                                       # linha de lista
			Combate._faixa(ci, r, [Color(0.93, 0.95, 0.97, 0.94), Color(0.82, 0.86, 0.90, 0.90), Color(0.72, 0.77, 0.83, 0.86)])
			ci.draw_line(Vector2(r.position.x, r.end.y), r.end, Color(0.10, 0.18, 0.30, 0.45), fio, true)
		6 when r.size.y <= 1.5 * u:              # fio entre duas linhas de atributos
			ci.draw_line(r.position, Vector2(r.end.x, r.position.y), Color(0.80, 0.90, 1.0, 0.22), fio, true)
		6:                                       # faixa de um número no cartão do personagem
			Combate._faixa(ci, r, [Color(0, 0.01, 0.03, 0.50), Color(0, 0.01, 0.03, 0.40), Color(0, 0.01, 0.03, 0.0)])
		3 when r.size.y <= 2.5 * u:              # fio sob o nome; dois pixels = o personagem escolhido
			_fio_nome(ci, r, u, r.size.y > 1.5 * u)
		3:                                       # rodapé e descrição
			Combate._faixa(ci, r, [RODAPE, Color(0, 0.01, 0.03, 0.52), Color(0, 0.01, 0.03, 0.0)])
			var luz := Color(D.PEARL, 0.55)      # um fio só, da borda até onde esmaece
			ci.draw_polyline_colors(PackedVector2Array([r.position - Vector2(resto.size.x, 0), r.position + Vector2(r.size.x * 0.35, 0), Vector2(r.end.x, r.position.y)]),
				PackedColorArray([luz, luz, Color(luz, 0.0)]), fio, true)
		4:                                       # escolhido
			Combate._faixa(ci, r.grow_individual(0, u * 1.2, u * 6.0, u * 1.2), [Color(0.15, 0.50, 1.0, 0.30), Color(0.15, 0.50, 1.0, 0.22), Color(0.15, 0.50, 1.0, 0.0)])
			Combate._faixa(ci, r, [Color(Combate.AZUL_C, 0.98), Color(Combate.AZUL_A, 0.95), Color(Combate.AZUL_C, 0.80)])
			Combate._faixa(ci, Rect2(Vector2(r.position.x, r.end.y - fio * 2.0), Vector2(r.size.x, fio * 2.0)), [Color(Combate.CIANO, 0.95), Color("#BFF4FF"), Color(Combate.CIANO, 0.1)])
		5:
			if r.size.x <= 5.0 * u:              # marcador de opção
				Combate._losango(ci, r.get_center(), r.size.y * 0.5, Color(0.72, 0.86, 1.0, 0.75))
				return
			_etiqueta(ci, r, u, borda < INF)
		_:                                       # vidro
			Combate._coluna(ci, r, [Color(0.42, 0.56, 0.74, 0.40), Color(0.24, 0.34, 0.50, 0.46), Color(0.16, 0.24, 0.38, 0.52)])
			ci.draw_rect(r, Color(0.85, 0.93, 1.0, 0.42), false, fio, true)
			ci.draw_line(r.position, Vector2(r.end.x, r.position.y), Color(1, 1, 1, 0.55), fio, true)

const ETIQUETA := Color(0.0, 0.004, 0.012, 0.97)

## Etiqueta preta: ponta aguda à direita e, solto dela, um fio que repete a ponta. À esquerda, nasce reta na borda da
## janela (`reta`) ou tem os cantos cortados.
static func _etiqueta(ci: CanvasItem, r: Rect2, u: float, reta: bool) -> void:
	var p := r.size.y * 0.5
	var c := 0.0 if reta else r.size.y * 0.28
	var pts := PackedVector2Array([r.position + Vector2(c, 0), Vector2(r.end.x - p, r.position.y), Vector2(r.end.x - p * 0.25, r.position.y + p * 0.62),
		Vector2(r.end.x - p * 0.25, r.end.y - p * 0.62), Vector2(r.end.x - p, r.end.y), Vector2(r.position.x + c, r.end.y)])
	if not reta: pts.append_array([Vector2(r.position.x, r.end.y - c), Vector2(r.position.x, r.position.y + c)])
	Combate._poli(ci, pts, ETIQUETA)
	var eco := PackedVector2Array()
	for i in range(1, 5): eco.append(pts[i] + Vector2(u * 1.5, 0))
	ci.draw_polyline(eco, Color(0.72, 0.86, 1.0, 0.60), maxf(u * 0.3, 1.0), true)

## A faixa lateral: azul cheio até um corte inclinado, com losangos em fio por dentro.
static func _lateral(ci: CanvasItem, r: Rect2, u: float) -> void:
	var alto := r.end.x - u * 11.0
	var baixo := r.end.x - u * 19.0
	var forma := PackedVector2Array([r.position, Vector2(alto, r.position.y), Vector2(baixo, r.end.y), Vector2(r.position.x, r.end.y)])
	ci.draw_polygon(forma, PackedColorArray([FAIXA, FAIXA_FIM, FAIXA_FIM, FAIXA]))
	var fio := maxf(u * 0.3, 1.0)
	for d in [[Vector2(0.74, 0.17), [22.0, 34.0, 50.0]], [Vector2(0.20, 0.80), [30.0, 46.0, 66.0]]]:
		var c: Vector2 = r.position + r.size * d[0]
		for raio in d[1]:
			var v: float = raio * u
			for trecho in Geometry2D.intersect_polyline_with_polygon(PackedVector2Array([c + Vector2(0, -v), c + Vector2(v, 0), c + Vector2(0, v), c + Vector2(-v, 0), c + Vector2(0, -v)]), forma):
				ci.draw_polyline(trecho, Color(0.62, 0.82, 1.0, 0.13), fio, true)
	ci.draw_line(forma[1], forma[2], Color(0.45, 0.72, 1.0, 0.55), maxf(u * 0.4, 1.0), true)

static func _fio_nome(ci: CanvasItem, r: Rect2, u: float, escolhido: bool) -> void:
	var fio := maxf(u * 0.3, 1.0)
	var y := r.position.y
	if escolhido:
		brilho(ci, Rect2(r.position.x - 6.0 * u, y - 14.0 * u, r.size.x + 8.0 * u, 20.0 * u), Color(0.10, 0.45, 1.0, 0.95))
	else:
		brilho(ci, Rect2(r.position.x - 4.0 * u, y - 11.0 * u, r.size.x * 0.85, 14.0 * u), Color(0.10, 0.35, 0.95, 0.40))
	Combate._faixa(ci, Rect2(r.position.x, y - fio * 0.5, r.size.x, fio * (1.6 if escolhido else 1.0)),
		[Color("#BFF4FF") if escolhido else Color(0.85, 0.93, 1.0, 0.85), Color(0.70, 0.86, 1.0, 0.55), Color(0.70, 0.86, 1.0, 0.0)])
	Combate._losango(ci, Vector2(r.position.x, y), u * 1.1, Color(0.80, 0.92, 1.0, 0.9))

static var _luz: GradientTexture2D

## Mancha de luz redonda, sem degraus: serve de brilho e de sombra.
static func brilho(ci: CanvasItem, r: Rect2, cor: Color) -> void:
	if _luz == null:
		var g := Gradient.new()
		g.offsets = PackedFloat32Array([0.0, 0.35, 0.7, 1.0])
		g.colors = PackedColorArray([Color(1, 1, 1, 1), Color(1, 1, 1, 0.62), Color(1, 1, 1, 0.16), Color(1, 1, 1, 0)])
		_luz = GradientTexture2D.new()
		_luz.gradient = g
		_luz.fill = GradientTexture2D.FILL_RADIAL
		_luz.fill_from = Vector2(0.5, 0.5)
		_luz.fill_to = Vector2(1.0, 0.5)
		_luz.width = 256
		_luz.height = 256
	ci.draw_texture_rect(_luz, r, false, cor)

## Medalhão: miolo escuro com desenho de relógio, anel ciano aceso e aro azul. As órbitas giram à parte (orbitas.gd). `k` = quanto falta andar no aro
## (a experiência até o próximo nível). O número é um texto à parte.
static func selo(ci: CanvasItem, r: Rect2, u: float, k: float) -> void:
	var c := r.get_center()
	var raio := minf(r.size.x, r.size.y) * 0.5
	var fio := maxf(u * 0.22, 1.0)
	var orbita := Color(0.72, 0.86, 1.0, 0.38)
	brilho(ci, Rect2(c - Vector2.ONE * raio * 1.75, Vector2.ONE * raio * 3.5), Color(0.10, 0.38, 1.0, 0.80))
	ci.draw_line(c + Vector2(-1.25, 1.25) * raio, c + Vector2(-0.70, 0.70) * raio, orbita, fio, true)
	ci.draw_line(c + Vector2(0.70, -0.70) * raio, c + Vector2(1.05, -1.05) * raio, orbita, fio, true)
	var ini := -PI * 0.5                         # o aro enche do alto, no sentido do relógio; o resto fica apagado
	ci.draw_arc(c, raio * 0.90, 0, TAU, 96, Color(0.02, 0.05, 0.13, 0.85), raio * 0.20, true)
	if k > 0.0: ci.draw_arc(c, raio * 0.90, ini, ini + TAU * k, 96, Color(0.13, 0.44, 0.98, 0.95), raio * 0.20, true)
	for i in 48:                                 # gravação do aro
		var v := Vector2.from_angle(ini + TAU * i / 48.0)
		ci.draw_line(c + v * raio * 0.86, c + v * raio * (0.97 if i % 4 == 0 else 0.92), Color(0.75, 0.90, 1.0, 0.40 if i < 48.0 * k else 0.12), fio, true)
	ci.draw_arc(c, raio, 0, TAU, 96, Color(0.78, 0.84, 1.0, 0.70), fio, true)
	ci.draw_circle(c, raio * 0.78, Color(0.012, 0.035, 0.12, 0.97), true, -1.0, true)
	brilho(ci, Rect2(c - Vector2.ONE * raio * 0.74, Vector2.ONE * raio * 1.48), Color(0.08, 0.25, 0.80, 0.55))
	var grava := Color(0.40, 0.62, 1.0, 0.20)
	for q in 2:                                  # dois quadrados girados e um círculo, no fundo do miolo
		var pts := PackedVector2Array()
		for i in 5: pts.append(c + Vector2.from_angle(PI * 0.5 * i + PI * 0.25 * q) * raio * 0.66)
		ci.draw_polyline(pts, grava, fio, true)
	ci.draw_arc(c, raio * 0.46, 0, TAU, 64, grava, fio, true)
	ci.draw_arc(c, raio * 0.78, 0, TAU, 96, Color(0.35, 0.50, 0.72, 0.30), fio, true)
	if k > 0.0:
		ci.draw_arc(c, raio * 0.78, ini, ini + TAU * k, 96, Color("#46D3F7"), raio * 0.09, true)
		ci.draw_arc(c, raio * 0.78, ini, ini + TAU * k, 96, Color("#D4F8FF"), raio * 0.035, true)

## O medalhão em que o texto está, ou {}.
static func selo_do_texto(recs: Array, r: Dictionary) -> Dictionary:
	var p := Vector2(float(r["x"]) + float(r["w"]) * 0.5, float(r["y"]) + float(r["h"]) * 0.5)
	for o in recs:
		if int(o["t"]) == 4 and int(o["a"]) == 2 and Rect2(o["x"], o["y"], o["w"], o["h"]).has_point(p): return o
	return {}

static var _grossa: FontVariation

## Texto do miolo: a palavra pequena em cima, o número grande e grosso no centro, em proporção ao círculo.
static func nivel(ci: CanvasItem, fonte: Font, r: Rect2, txt: String) -> void:
	var c := r.get_center()
	var d := minf(r.size.x, r.size.y) * 0.78     # o miolo
	var numero := txt.is_valid_int()
	if numero:
		if _grossa == null: _grossa = FontVariation.new()
		_grossa.base_font = fonte
		_grossa.variation_embolden = 0.55
		fonte = _grossa
	var tam := maxi(roundi(d * (0.44 if numero else 0.19)), 6)
	var largura := fonte.get_string_size(txt, HORIZONTAL_ALIGNMENT_LEFT, -1, tam).x
	var pos := Vector2(c.x - largura * 0.5, c.y + d * (0.07 if numero else -0.24) + tam * 0.36)
	ci.draw_string(fonte, pos + Vector2.ONE * maxf(d * 0.012, 1.0), txt, HORIZONTAL_ALIGNMENT_LEFT, -1, tam, Color(0, 0, 0.05, 0.7))
	ci.draw_string(fonte, pos, txt, HORIZONTAL_ALIGNMENT_LEFT, -1, tam, Color.WHITE if numero else Color("#D6E4F7"))

## Ícones da lista principal, na ordem dela, numa grade de 24: equipar, itens, técnicas, ajustes, grupo, salvar, missões.
static func icone(ci: CanvasItem, qual: int, o: Vector2, lado: float, aceso: bool) -> void:
	var e := lado / 24.0
	if aceso: brilho(ci, Rect2(o - Vector2.ONE * lado * 0.5, Vector2.ONE * lado * 2.0), Color(0.55, 0.85, 1.0, 0.55))
	else: _icone(ci, qual, o + Vector2.ONE * e * 1.4, e, Color(0, 0.01, 0.05, 0.45))
	_icone(ci, qual, o, e, Color.WHITE if aceso else (Color("#8FA6C4") if qual == 6 else Color("#A9CBF5")))

## Atributos, na ordem da ficha (força, vigor, velocidade, magia, precisão, esquiva, defesa mágica), e ataque, defesa,
## tempo e ouro. Mesma grade de 24.
static func atributo(ci: CanvasItem, qual: int, o: Vector2, lado: float) -> void:
	var e := lado / 24.0
	_atributo(ci, qual, o + Vector2.ONE * e * 1.6, e, Color(0, 0.01, 0.05, 0.45))
	_atributo(ci, qual, o, e, Color("#E6F1FF"))

static func _atributo(ci: CanvasItem, qual: int, o: Vector2, e: float, cor: Color) -> void:
	var pts := func(v: Array) -> PackedVector2Array:
		var r := PackedVector2Array()
		for i in range(0, v.size(), 2): r.append(o + Vector2(v[i], v[i + 1]) * e)
		return r
	var forma := func(v: Array) -> void: Combate._poli(ci, pts.call(v), cor)
	var traco := func(v: Array, l: float) -> void: ci.draw_polyline(pts.call(v), cor, l * e, true)
	var disco := func(x: float, y: float, r: float) -> void: ci.draw_circle(o + Vector2(x, y) * e, r * e, cor, true, -1.0, true)
	var aro := func(x: float, y: float, r: float, l: float) -> void: ci.draw_arc(o + Vector2(x, y) * e, r * e, 0, TAU, 40, cor, l * e, true)
	match qual:
		0:                                       # braço dobrado
			traco.call([4, 19.5, 17, 19.5], 5.0)
			traco.call([17, 19, 14.5, 7.5], 4.2)
			disco.call(13.5, 5.6, 3.4)
			disco.call(9.0, 16.0, 4.4)
		1:                                       # coração
			disco.call(7.6, 8.4, 4.8)
			disco.call(16.4, 8.4, 4.8)
			forma.call([3.6, 11, 20.4, 11, 12, 21.5])
		2:                                       # bota com asa
			forma.call([9, 3, 15.5, 3, 15.5, 13, 9, 13])
			forma.call([9, 12, 15, 12, 22, 17, 22, 21, 9, 21])
			for y in [5.0, 9.0, 13.0]: traco.call([7.4, y + 1.5, 1.5, y - 1.0], 2.2)
		3:                                       # estrela de quatro pontas num aro
			aro.call(12.0, 12.0, 9.6, 1.8)
			forma.call([12, 4.5, 14, 10, 19.5, 12, 14, 14, 12, 19.5, 10, 14, 4.5, 12, 10, 10])
		4:                                       # alvo
			aro.call(12.0, 12.0, 7.6, 2.0)
			disco.call(12.0, 12.0, 2.6)
			for v in [[12, 1, 12, 7], [12, 17, 12, 23], [1, 12, 7, 12], [17, 12, 23, 12]]: traco.call(v, 2.0)
		5:                                       # vento
			for v in [[2, 8, 14, 8, 17, 6, 15.5, 3, 13, 4], [2, 13, 19, 13, 22, 10.5, 20.5, 8, 18.5, 8.6], [5, 18, 14, 18, 16.5, 20, 14.5, 22]]: traco.call(v, 2.2)
		6, 8:                                    # escudo; o da defesa mágica leva uma estrela vazada
			traco.call([12, 2.5, 20.5, 5.5, 20, 13, 17, 18.5, 12, 22, 7, 18.5, 4, 13, 3.5, 5.5, 12, 2.5, 13, 2.9], 2.0)
			forma.call([12, 6, 13.7, 10.3, 18, 12, 13.7, 13.7, 12, 18, 10.3, 13.7, 6, 12, 10.3, 10.3] if qual == 6 else [12, 5.5, 12, 19.2, 8.6, 16.8, 6.4, 12.6, 6.2, 7.6])
		7: _icone(ci, 0, o, e, cor)              # espada
		9:                                       # relógio
			aro.call(12.0, 12.0, 9.4, 2.0)
			traco.call([12, 6.5, 12, 12.5, 16, 14.8], 2.0)
		10:                                      # moedas
			aro.call(9.2, 9.6, 6.6, 2.0)
			ci.draw_arc(o + Vector2(14.6, 14.6) * e, 6.6 * e, -PI * 0.42, PI * 0.92, 40, cor, 2.0 * e, true)

## Elemento do personagem num selo redondo: raio, água, fogo, sombra. `lado` é o do selo inteiro.
const ELEMENTOS := [Color("#FFD84A"), Color("#5CC2FF"), Color("#FF8A3C"), Color("#C58BFF")]
static func elemento(ci: CanvasItem, qual: int, o: Vector2, lado: float) -> void:
	var c := o + Vector2.ONE * lado * 0.5
	var cor: Color = ELEMENTOS[qual]
	brilho(ci, Rect2(o - Vector2.ONE * lado * 0.3, Vector2.ONE * lado * 1.6), Color(cor, 0.35))
	ci.draw_circle(c, lado * 0.47, Color(0.02, 0.05, 0.13, 0.92), true, -1.0, true)
	ci.draw_arc(c, lado * 0.45, 0.0, TAU, 40, Color(cor, 0.9), maxf(lado * 0.055, 1.0), true)
	var forma := func(v: Array, tinta: Color) -> void:       # desenho numa grade de 24, encolhido para caber no aro
		var r := PackedVector2Array()
		for i in range(0, v.size(), 2): r.append(c + (Vector2(v[i], v[i + 1]) - Vector2(12, 12)) * lado / 30.0)
		Combate._poli(ci, r, tinta)
	match qual:
		0:
			forma.call([14.5, 1.5, 5, 13.5, 11, 13.5], cor)
			forma.call([9.5, 22.5, 19, 10.5, 13, 10.5], cor)
			forma.call([14.5, 1.5, 11, 13.5, 9.5, 22.5, 13, 10.5], cor)
		1:
			var gota := [12.0, 1.5]
			for i in 21:
				var a := -0.42 + (PI + 0.84) * i / 20.0
				gota.append_array([12.0 + 7.2 * cos(a), 14.8 + 7.2 * sin(a)])
			forma.call(gota, cor)
			forma.call([8.2, 14.5, 9.8, 14.5, 10.4, 16.8, 12.4, 18.4, 11.8, 19.8, 9.2, 18.2], Color(1, 1, 1, 0.75))
		2:
			forma.call([12.5, 1.5, 13.2, 5.5, 16.2, 9, 17.2, 7, 19.2, 11, 19.6, 15, 18, 19, 15, 21.8, 12, 22.5, 9, 21.8, 6, 19, 4.4, 15, 5.2, 11, 7.6, 7.6, 8.6, 10, 11, 6], cor)
			forma.call([12.4, 11, 14.4, 14.4, 15.6, 17, 14.8, 20, 12, 21.4, 9.2, 20, 8.6, 17, 10.4, 14.4], Color("#FFE08A"))
		3:
			var lua := []                                    # lua minguante
			for i in 21: lua.append_array([12.0 + 9.6 * cos(0.75 + 4.78 * i / 20.0), 12.0 + 9.6 * sin(0.75 + 4.78 * i / 20.0)])
			for i in 21: lua.append_array([15.6 + 7.4 * cos(5.1 - 3.92 * i / 20.0), 12.0 + 7.4 * sin(5.1 - 3.92 * i / 20.0)])
			forma.call(lua, cor)

static func _icone(ci: CanvasItem, qual: int, o: Vector2, e: float, cor: Color) -> void:
	var pts := func(v: Array) -> PackedVector2Array:
		var r := PackedVector2Array()
		for i in range(0, v.size(), 2): r.append(o + Vector2(v[i], v[i + 1]) * e)
		return r
	var forma := func(v: Array) -> void: Combate._poli(ci, pts.call(v), cor)
	var traco := func(v: Array, l: float) -> void: ci.draw_polyline(pts.call(v), cor, l * e, true)
	var disco := func(x: float, y: float, r: float) -> void: ci.draw_circle(o + Vector2(x, y) * e, r * e, cor, true, -1.0, true)
	var arco := func(x: float, y: float, r: float, a: float, b: float, l: float) -> void: ci.draw_arc(o + Vector2(x, y) * e, r * e, a, b, 40, cor, l * e, true)
	match qual:
		0:                                       # espada
			forma.call([22, 2, 21, 7, 11, 17, 7, 13, 17, 3])
			traco.call([4.5, 11.5, 12.5, 19.5], 2.6)
			traco.call([7.5, 16.5, 3.5, 20.5], 2.8)
			disco.call(3.2, 20.8, 2.0)
		1:                                       # frasco
			traco.call([8.5, 2.5, 15.5, 2.5], 2.6)
			traco.call([10, 3, 10, 8], 1.9)
			traco.call([14, 3, 14, 8], 1.9)
			arco.call(12.0, 15.0, 7.2, -PI * 0.5 + 0.28, PI * 1.5 - 0.28, 1.9)
			var cheio := []
			for i in 17: cheio.append_array([12.0 + 5.0 * cos(PI * i / 16.0), 15.0 + 5.0 * sin(PI * i / 16.0)])
			forma.call(cheio)
		2:                                       # centelha
			for c in [[10.0, 13.5, 9.5], [19.5, 5.0, 4.5]]:
				var v := []
				for i in 8:
					var r: float = c[2] * (1.0 if i % 2 == 0 else 0.27)
					v.append_array([c[0] + r * sin(PI * 0.25 * i), c[1] - r * cos(PI * 0.25 * i)])
				forma.call(v)
		3:                                       # engrenagem
			arco.call(12.0, 12.0, 5.6, 0.0, TAU, 3.6)
			for i in 8:
				var d := Vector2.from_angle(TAU * i / 8.0)
				traco.call([12 + d.x * 6.5, 12 + d.y * 6.5, 12 + d.x * 10.8, 12 + d.y * 10.8], 3.6)
		4:                                       # duas pessoas
			disco.call(9.0, 7.5, 4.2)
			var ombros := [1.5, 21.0]
			for i in 13: ombros.append_array([9.0 - 7.5 * cos(PI * i / 12.0), 20.0 - 6.5 * sin(PI * i / 12.0)])
			ombros.append_array([16.5, 21.0])
			forma.call(ombros)
			arco.call(16.2, 7.5, 3.4, -PI * 0.55, PI * 0.55, 2.0)
			traco.call([18.2, 13.8, 20.8, 15.6, 22.2, 18.2, 22.4, 21.0], 2.0)
		5:                                       # disquete
			traco.call([3, 3, 17, 3, 21, 7, 21, 21, 3, 21, 3, 3, 4, 3], 2.0)
			forma.call([7, 3, 15.5, 3, 15.5, 9, 7, 9])
			forma.call([6.5, 13, 17.5, 13, 17.5, 21, 6.5, 21])
		6:                                       # diário
			traco.call([5, 2.5, 19.5, 2.5, 19.5, 21.5, 5, 21.5, 5, 2.5, 6, 2.5], 2.0)
			for y in [8.0, 12.0, 16.0]:
				disco.call(8.8, y, 1.1)
				traco.call([11.5, y, 16.5, y], 1.8)
		# Só na pausa do app: continuar, carregar, sair, salvar e sair, avanço rápido, início.
		7: forma.call([6, 3, 20.5, 12, 6, 21])
		8, 10:
			traco.call([3, 14, 3, 21, 21, 21, 21, 14], 2.2)
			traco.call([12, 5, 12, 15] if qual == 8 else [12, 3, 12, 11], 2.4)
			forma.call([12, 1.5, 17, 8, 7, 8] if qual == 8 else [7, 10, 17, 10, 12, 16.5])
		9:
			traco.call([13, 3, 4, 3, 4, 21, 13, 21], 2.2)
			traco.call([9, 12, 17, 12], 2.4)
			forma.call([15.5, 7, 22, 12, 15.5, 17])
		11:
			forma.call([2.5, 4, 12, 12, 2.5, 20])
			forma.call([12, 4, 21.5, 12, 12, 20])
		12:
			traco.call([1.5, 12.5, 12, 3, 22.5, 12.5], 2.4)
			traco.call([5, 11.5, 5, 21, 19, 21, 19, 11.5], 2.2)
			traco.call([12, 21, 12, 14], 4.0)

## Janela aberta sobre outra já desenhada (o seletor sobre a prévia, o alvo sobre a lista).
static func cobre(recs: Array, r: Dictionary) -> bool:
	if int(r["a"]) != 0: return false
	var a := Rect2(r["x"], r["y"], r["w"], r["h"]).grow(-4.0)
	for o in recs:
		if is_same(o, r): return false
		if int(o["t"]) == 1 and int(o["a"]) == 0 and a.intersects(Rect2(o["x"], o["y"], o["w"], o["h"])): return true
	return false

## Letra escura só sobre linha prateada que não esteja coberta pela barra azul.
static func sobre_prata(recs: Array, r: Dictionary) -> bool:
	var prata := false
	var p := Vector2(float(r["x"]) + 0.5, float(r["y"]) + float(r["h"]) * 0.5)
	for o in recs:
		if int(o["t"]) != 1: continue
		var k := int(o["a"])
		if k != 2 and k != 4: continue
		if Rect2(o["x"], o["y"], o["w"], o["h"]).has_point(p): prata = k == 2
	return prata
