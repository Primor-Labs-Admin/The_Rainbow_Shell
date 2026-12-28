extends Control
## O que se move atrás das letras do menu Rebirth: as órbitas do mostrador do título, as da linha escolhida e os fios de
## luz do feixe. Camada à parte, sobre os painéis e sob o texto: a cada quadro só ela é redesenhada. Sem nada disso na
## tela, não gasta nada; com efeitos reduzidos, fica desenhada e parada.
const Menu = preload("res://rebirth/menu.gd")
const CLARO := Color(0.80, 0.90, 1.0)

var pecas: Array = []            # [tipo do painel, retângulo, unidade, onde as órbitas podem aparecer (no feixe: a caixa do ícone)]
var parado := false
const QUADRADOS := 99            # os quadrados em volta do rosto do título (não é um painel do motor)
const ABRE := 0.75               # segundos que levam para abrir
var _dono := -1
var _abriu := 0
var _fios: Array = []            # os pedaços já cortados, depois de abertos: [linha, cor]

func _init() -> void:
	name = "LuzesRebirth"
	mouse_filter = Control.MOUSE_FILTER_IGNORE
	set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	set_process(false)

func mostrar(novas: Array, quieto := false) -> void:
	if novas.is_empty() and pecas.is_empty(): return
	var dono := -1
	for p in novas:
		if p[0] == QUADRADOS: dono = p[4]
	if dono != _dono:                                # outro personagem, ou a página acabou de abrir: nascem de novo
		_dono = dono
		_abriu = Time.get_ticks_msec()
	pecas = novas
	_fios = []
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
			var dono := _rosto_do_titulo(recs, r)
			if dono >= 0:
				var tapa: Array = []                 # o que está por cima deles
				for o in recs:
					if int(o["t"]) == 1 and int(o["a"]) in [0, 3, 5, 12, 13, 14, 16, 19]: tapa.append(_forma(o, s, borda))
				var faixa := Rect2()
				for o in recs:
					if int(o["t"]) == 1 and int(o["a"]) == 1: faixa = Rect2(Vector2(o["x"], o["y"]) * s, Vector2(o["w"], o["h"]) * s)
				out.append([QUADRADOS, Rect2(Vector2(r["x"], r["y"]) * s, Vector2(r["w"], r["h"]) * s), s.y, [faixa, minf(borda, 0.0), tapa], dono])
				continue
		var q := Rect2(Vector2(r["x"], r["y"]) * s, Vector2(r["w"], r["h"]) * s)
		if int(r["a"]) == 10 and borda < q.position.x: q = Rect2(borda, q.position.y, q.end.x - borda, q.size.y)
		out.append([int(r["a"]), q, s.y, _icone(recs, s, q) if int(r["a"]) == 10 else area])
	return out

## O contorno de um painel que tapa os quadrados: redondo nos discos; o que nasce na borda da imagem vai até a da janela.
static func _forma(o: Dictionary, s: Vector2, borda: float) -> PackedVector2Array:
	var q := Rect2(Vector2(o["x"], o["y"]) * s, Vector2(o["w"], o["h"]) * s)
	if int(o["a"]) == 5 and int(o["x"]) == 0: q = Menu.etiqueta_da_borda(q, s.y, borda)
	var pts := PackedVector2Array()
	if int(o["a"]) in [12, 13, 16]:
		for i in 32: pts.append(q.get_center() + Vector2.from_angle(TAU * i / 32.0) * (q.size.x * 0.5 + s.y * 0.2))
		return pts
	var x := minf(borda, q.position.x) if int(o["x"]) == 0 and int(o["a"]) != 5 else q.position.x
	return PackedVector2Array([Vector2(x, q.position.y), Vector2(q.end.x, q.position.y), q.end, Vector2(x, q.end.y)])

## Quem está no disco do título (o rosto redondo que cabe nele), -1 = ninguém.
static func _rosto_do_titulo(recs: Array, disco: Dictionary) -> int:
	var q := Rect2(disco["x"], disco["y"], disco["w"], disco["h"])
	for r in recs:
		var c := int(r.get("v1", 0))
		if int(r["t"]) == 5 and c >= 0xE800 and c < 0xF000 and q.has_point(Vector2(r["x"], r["y"])): return c & 7
	return -1

## O quadrado `k`, em unidades a partir do centro do rosto: cada um maior que o anterior e mais girado, até ficar de pé.
const QUANTOS := 12
static func quadrado(k: int, abertura := 1.0) -> PackedVector2Array:
	var raio := lerpf(9.0, 12.5 * pow(1.215, k), abertura)
	var giro := PI * 0.5 - deg_to_rad(9.5) * (QUANTOS - 1 - k) - (1.0 - abertura) * 1.2
	var pts := PackedVector2Array()
	for i in 5: pts.append(Vector2.from_angle(giro + PI * 0.5 * i) * raio)
	return pts

func _quadrados(p: Array) -> void:
	var u: float = p[2]
	var f := 1.0 if parado else clampf((Time.get_ticks_msec() - _abriu) / 1000.0 / ABRE, 0.0, 1.0)
	if _fios.is_empty() or f < 1.0:
		_fios = []
		var c: Vector2 = p[1].get_center()
		var faixa: Rect2 = p[3][0]
		var cima := Menu.corte(faixa, u, 0.0)
		var baixo := Menu.corte(faixa, u, 1.0)
		var forma := PackedVector2Array([Vector2(p[3][1], faixa.position.y), Vector2(cima.x, faixa.position.y), Vector2(baixo.x, faixa.end.y), Vector2(p[3][1], faixa.end.y)])
		for k in QUANTOS:
			var g := clampf(f * 1.6 - 0.6 * k / QUANTOS, 0.0, 1.0)     # os de dentro saem primeiro
			g = 1.0 - pow(1.0 - g, 3.0)
			var linha := PackedVector2Array()
			for v in quadrado(k, g): linha.append(c + v * u)
			var partes: Array = Geometry2D.intersect_polyline_with_polygon(linha, forma)
			for t in p[3][2]:
				var fora: Array = []
				for parte in partes: fora.append_array(Geometry2D.clip_polyline_with_polygon(parte, t))
				partes = fora
			var cor := Color(CLARO, lerpf(0.46, 0.20, float(k) / QUANTOS) * g)
			for parte in partes: _fios.append([parte, cor])
	for x in _fios: draw_polyline(x[0], x[1], maxf(u * 0.3, 1.0), true)

## O ícone aceso sobre o feixe: a opção escolhida, o rosto redondo ou o disco da peça. Devolve a caixa em que o aro cabe.
static func _icone(recs: Array, s: Vector2, feixe: Rect2) -> Rect2:
	for r in recs:
		var c := int(r.get("v1", 0))
		var lado := 0.0
		if int(r["t"]) == 5 and c >= 0x70 and c <= 0x76: lado = 9.0
		elif int(r["t"]) == 5 and c >= 0xE800 and c < 0xF000 and c & 8: lado = float(c >> 4 & 0x7F)
		elif int(r["t"]) == 1 and int(r["a"]) == 13: lado = float(r["w"])
		if lado <= 0.0: continue
		var q := Rect2(Vector2(r["x"], r["y"]) * s, Vector2.ONE * lado * s.y)
		if q.get_center().y < feixe.position.y or q.get_center().y > feixe.end.y: continue
		return q if c >= 0x70 and c <= 0x76 else q.grow(q.size.x * (0.5 / Menu.ARO - 1.0) * 0.5)
	return Rect2()

func _draw() -> void:
	var t := 0.0 if parado else fmod(Time.get_ticks_msec() / 1000.0, 3600.0)
	for p in pecas:
		match p[0]:
			4: _linha(p[1], p[2], t)
			10: _feixe(p[1], p[2], t, p[3])
			QUADRADOS: _quadrados(p)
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

# O pulso da opção escolhida, a cada PULSO segundos: acende de repente e se apaga devagar (1 a 0).
const PULSO := 2.0
static func pulso(t: float) -> float:
	var f := fposmod(t / PULSO, 1.0)
	return pow(1.0 - f / 0.86, 2.0) if f < 0.86 else smoothstep(0.86, 1.0, f)

# O feixe clareia, o ícone acende e um aro sai dele, cresce e some; no meio, fios de luz que correm devagar.
func _feixe(r: Rect2, u: float, t: float, icone: Rect2) -> void:
	var p := 0.35 if parado else pulso(t)
	Menu.feixe(self, r, Color(0.20, 0.42, 1.0), Color(0.36, 0.66, 1.0), 0.16 * p)
	for k in 3:
		var pts := PackedVector2Array()
		var cores := PackedColorArray()
		for i in 41:
			var f := i / 40.0
			pts.append(Vector2(r.position.x + r.size.x * f * 0.9, r.get_center().y + sin(f * (3.4 + 1.3 * k) - t * (0.55 + 0.22 * k) + k * 2.1) * r.size.y * (0.42 - 0.07 * k) * (1.0 - 0.8 * f)))   # juntam-se na ponta
			cores.append(Color(0.55, 0.80, 1.0, 0.70 * sin(PI * minf(0.12 + f * 0.95, 1.0)) * (0.65 + 0.35 * sin(t * 0.8 + k * 1.9 + f * 4.0))))
		draw_polyline_colors(pts, cores, maxf(u * (0.55 - 0.12 * k), 1.0), true)
	if icone.size.x <= 0.0: return
	var c := icone.get_center()
	var raio := icone.size.x * Menu.ARO
	Menu.brilho(self, Rect2(c - Vector2.ONE * raio * 2.1, Vector2.ONE * raio * 4.2), Color(0.35, 0.65, 1.0, 0.25 + 0.65 * p))
	Menu.brilho(self, Rect2(c - Vector2.ONE * raio * 1.1, Vector2.ONE * raio * 2.2), Color(0.60, 0.90, 1.0, 0.85 * p))
	if parado: return
	for atraso in [0.0, 0.20]:                       # dois aros, o segundo mais fraco
		var f := fposmod(t / PULSO - atraso, 1.0)
		var forca := maxf(1.0 - pow(f / 0.88, 2.0), 0.0) * (0.60 if atraso == 0.0 else 0.22)
		if forca > 0.0: draw_arc(c, raio * (1.0 + 0.95 * f), 0, TAU, 72, Color(0.84, 0.92, 1.0, forca), maxf(u * 0.35, 1.0), true)
	for k in 3:                                      # astros miúdos em volta
		var v := Vector2.from_angle(t * (0.9 - 0.35 * k) + k * 2.2) * raio * (1.10 + 0.13 * k)
		draw_circle(c + v, u * 0.32, Color(0.90, 0.96, 1.0, 0.55), true, -1.0, true)
