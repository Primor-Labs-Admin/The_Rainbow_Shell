extends RefCounted
## O desenho do painel de recursos (painel_recursos.gd): cartões, gráfico dos quadros, orçamento, mapa de blocos e tabelas.
## Cada linha do painel é [tipo, nome, valor, fração, extra]; aqui cada tipo tem uma altura e um desenho. Só desenha.
## Uma linha pode ter um sexto valor, para o mouse: {"dica": texto, "lista": nome, "total": quantas há} (roda do mouse percorre).
const LARGURA := 620.0
const ESCALA := 0.8             # fixa: o painel tem sempre a mesma largura e a mesma letra, com muita ou pouca coisa dentro
const ALTO := 880.0             # o que cabe em 720 pontos de tela nessa escala: as listas rolam antes de passar disto
const MARGEM := 16.0
const UTIL := LARGURA - 2.0 * MARGEM
const QUADRO_MS := 1000.0 / 60.0

const FUNDO := Color("0b161ef2")
const CAIXA := Color("0e1c25")
const BORDA := Color("21394a")
const TRILHO := Color("1b2f3b")
const TEXTO := Color("edf3f5")
const FRACO := Color("9db1bb")
const OURO := Color("f0cf7a")
const MAL := Color("eb6263")
const ALERTA := Color("d28e05")
const AZUL := Color("338ced")
## As cores das partes do quadro: ordem fixa (validada para daltonismo no fundo CAIXA). A cor é da parte, nunca da posição.
const CORES := [Color("338ced"), Color("e76624"), Color("00a888"), Color("d28e05"), Color("e24d8b"), Color("0aac23")]

const ALTURAS := {"abas": 40.0, "cartoes": 82.0, "grafico": 104.0, "orcamento": 40.0, "mapa": 168.0, "titulo": 30.0, "colunas": 20.0, "nota": 18.0, "teclas": 30.0, "mal": 24.0, "aviso": 24.0, "modos": 36.0, "no": 22.0, "diag": 38.0}
const BOM := Color("0aac23")
const LINHA := 24.0

static func altura(linhas: Array) -> float:
	var h := 0.0
	for l in linhas: h += ALTURAS.get(l[0], LINHA)
	return h + 8.0

## Devolve onde ficou e o que responde ao mouse: {"origem", "esc", "alto", "zonas": [{"r", "acao", "dica", "lista", "total"}]}, com as zonas
## na medida do painel. `lugar` é quanto ele foi arrastado; `mouse`, a posição na tela (INF = fora).
static func desenhar(c: CanvasItem, fonte: Font, linhas: Array, tela: Vector2, lugar := Vector2.ZERO, mouse := Vector2.INF) -> Dictionary:
	var alto := altura(linhas)
	var esc := minf(ESCALA, (tela.x - 16.0) / LARGURA)
	var livre := (tela - Vector2(LARGURA, alto) * esc).max(Vector2.ZERO)
	var origem := (Vector2(tela.x - LARGURA * esc - 8.0, 8.0) + lugar).clamp(Vector2.ZERO, livre)
	var zonas := []
	var m := (mouse - origem) / esc if mouse.is_finite() else Vector2.INF
	c.draw_set_transform(origem, 0.0, Vector2(esc, esc))
	_caixa(c, Rect2(0, 0, LARGURA, alto), FUNDO, BORDA, 10)
	var y := 0.0
	for l in linhas:
		var h: float = ALTURAS.get(l[0], LINHA)
		match l[0]:
			"abas": _abas(c, fonte, l, y, zonas, m)
			"cartoes": _cartoes(c, fonte, l[4], y)
			"grafico": _quadros(c, fonte, l[4], Rect2(MARGEM, y + 6.0, UTIL, h - 12.0), zonas, m)
			"orcamento": _orcamento(c, fonte, l[4], Rect2(MARGEM, y + 6.0, UTIL, 16.0))
			"mapa": _mapa(c, fonte, l[4], Rect2(MARGEM, y + 4.0, UTIL, h - 8.0), zonas, m)
			"titulo":
				_texto(c, fonte, Vector2(MARGEM, y + 22.0), l[1], 15, TEXTO, UTIL * 0.6)
				_direita(c, fonte, LARGURA - MARGEM, y + 22.0, l[2], 12, FRACO)
			"colunas":
				_texto(c, fonte, Vector2(MARGEM, y + 14.0), l[1], 12, FRACO, UTIL * 0.5)
				_colunas(c, fonte, l[2], y + 14.0, 12, FRACO)
				c.draw_line(Vector2(MARGEM, y + 19.0), Vector2(LARGURA - MARGEM, y + 19.0), BORDA)
			"nota": _texto(c, fonte, Vector2(MARGEM, y + 13.0), l[1], 12, FRACO, UTIL)
			"teclas": _teclas(c, fonte, l[4], y, zonas, m)
			"mal", "aviso": _problema(c, fonte, l, y)
			"diag": _diag(c, fonte, l, y)
			"modos": _modos(c, fonte, l, y, zonas, m)
			"no": _no(c, fonte, l, y, zonas, m)
			_: _linha(c, fonte, l, y)
		if l.size() > 5: zonas.append({"r": Rect2(MARGEM, y, UTIL, h), "acao": "", "dica": l[5].get("dica", ""), "lista": l[5].get("lista", ""), "total": l[5].get("total", 0)})
		y += h
	c.draw_set_transform(Vector2.ZERO)
	return {"origem": origem, "esc": esc, "alto": alto, "zonas": zonas}

static func _zona(zonas: Array, r: Rect2, acao: String, dica := "") -> void:
	zonas.append({"r": r, "acao": acao, "dica": dica, "lista": "", "total": 0})

## A caixa de detalhes ao lado do cursor, por cima de tudo.
static func dica(c: CanvasItem, fonte: Font, texto: String, mouse: Vector2, tela: Vector2) -> void:
	var l := texto.split("\n")
	var w := 0.0
	for t in l: w = maxf(w, minf(420.0, fonte.get_string_size(t, HORIZONTAL_ALIGNMENT_LEFT, -1, 11).x))
	var tam := Vector2(w + 18.0, l.size() * 15.0 + 11.0)
	var p := mouse + Vector2(14, 18)
	if p.x + tam.x > tela.x - 4.0: p.x = mouse.x - tam.x - 10.0
	if p.y + tam.y > tela.y - 4.0: p.y = mouse.y - tam.y - 10.0
	p = p.max(Vector2(4, 4))
	_caixa(c, Rect2(p, tam), Color("050c12f8"), FRACO, 6)
	for i in l.size(): _texto(c, fonte, p + Vector2(9.0, 16.0 + i * 15.0), l[i], 11, TEXTO if i == 0 else FRACO, 420.0)

# ---- peças ----

static func _caixa(c: CanvasItem, r: Rect2, cor: Color, borda := Color.TRANSPARENT, raio := 6) -> void:
	var s := StyleBoxFlat.new()
	s.bg_color = cor
	s.set_corner_radius_all(raio)
	if borda.a > 0.0:
		s.border_color = borda
		s.set_border_width_all(1)
	c.draw_style_box(s, r)

static func _texto(c: CanvasItem, fonte: Font, p: Vector2, t: String, tam: int, cor: Color, largura := -1.0) -> void:
	if largura > 0.0 and fonte.get_string_size(t, HORIZONTAL_ALIGNMENT_LEFT, -1, tam).x > largura:
		while t.length() > 1 and fonte.get_string_size(t + "…", HORIZONTAL_ALIGNMENT_LEFT, -1, tam).x > largura: t = t.left(-1)
		t += "…"
	c.draw_string(fonte, p, t, HORIZONTAL_ALIGNMENT_LEFT, -1, tam, cor)

static func _direita(c: CanvasItem, fonte: Font, x: float, y: float, t: String, tam: int, cor: Color) -> float:
	var w := fonte.get_string_size(t, HORIZONTAL_ALIGNMENT_LEFT, -1, tam).x
	c.draw_string(fonte, Vector2(x - w, y), t, HORIZONTAL_ALIGNMENT_LEFT, -1, tam, cor)
	return w

## "a|b": colunas de 92 pontos, alinhadas à direita.
static func _colunas(c: CanvasItem, fonte: Font, t: String, y: float, tam: int, cor: Color) -> float:
	var p := t.split("|")
	for i in p.size(): _direita(c, fonte, LARGURA - MARGEM - 92.0 * (p.size() - 1 - i), y, p[i], tam, cor)
	return 92.0 * (p.size() - 1) + fonte.get_string_size(p[0], HORIZONTAL_ALIGNMENT_LEFT, -1, tam).x

static func _abas(c: CanvasItem, fonte: Font, l: Array, y: float, zonas: Array, m: Vector2) -> void:
	var x := MARGEM
	for i in l[4]["nomes"].size():
		var nome: String = l[4]["nomes"][i]
		var w := fonte.get_string_size(nome, HORIZONTAL_ALIGNMENT_LEFT, -1, 14).x
		var ativa: bool = i == l[4]["ativa"]
		var z := Rect2(x - 8.0, y + 4.0, w + 16.0, 31.0)
		if z.has_point(m) and not ativa: _caixa(c, z, TRILHO, Color.TRANSPARENT, 5)
		_zona(zonas, z, "aba:%d" % i)
		_texto(c, fonte, Vector2(x, y + 25.0), nome, 14, TEXTO if ativa or z.has_point(m) else FRACO)
		if ativa: c.draw_rect(Rect2(x, y + 33.0, w, 2.0), OURO)
		x += w + 22.0
	c.draw_line(Vector2(0, y + 35.5), Vector2(LARGURA, y + 35.5), BORDA)
	_direita(c, fonte, LARGURA - MARGEM, y + 25.0, l[2], 13, OURO)
	_zona(zonas, Rect2(0, y, LARGURA, 36.0), "arrasta")   # (depois das abas: elas vêm primeiro)

## Cartão: {"nome", "valor", "nota", "serie" (opcional), "estado": 0 normal, 1 alerta, 2 ruim}
static func _cartoes(c: CanvasItem, fonte: Font, lista: Array, y: float) -> void:
	var vao := 8.0
	var w := (UTIL - vao * (lista.size() - 1)) / lista.size()
	for i in lista.size():
		var k: Dictionary = lista[i]
		var r := Rect2(MARGEM + i * (w + vao), y + 6.0, w, 72.0)
		var estado: int = k.get("estado", 0)
		_caixa(c, r, CAIXA, [BORDA, ALERTA, MAL][estado])
		_texto(c, fonte, r.position + Vector2(10, 18), k["nome"], 12, FRACO, w - (34.0 if estado > 0 else 20.0))
		if estado > 0: _sinal(c, Vector2(r.end.x - 16.0, r.position.y + 13.0), [ALERTA, ALERTA, MAL][estado])
		_texto(c, fonte, r.position + Vector2(10, 42), k["valor"], 20, TEXTO, w - 20.0)
		var serie: PackedFloat32Array = k.get("serie", PackedFloat32Array())
		if serie.size() > 1: _minigrafico(c, serie, Rect2(r.position.x + 10.0, r.position.y + 50.0, w - 20.0, 15.0))
		else: _texto(c, fonte, r.position + Vector2(10, 61), k.get("nota", ""), 11, FRACO, w - 20.0)

static func _minigrafico(c: CanvasItem, v: PackedFloat32Array, r: Rect2) -> void:
	var topo := 0.001
	for x in v: topo = maxf(topo, x)
	var p := PackedVector2Array()
	for i in v.size(): p.append(Vector2(r.position.x + r.size.x * i / (v.size() - 1), r.end.y - r.size.y * v[i] / (topo * 1.1)))
	var area := p.duplicate()
	area.append(r.end)
	area.append(Vector2(r.position.x, r.end.y))
	if Geometry2D.triangulate_polygon(area).size() > 0: c.draw_colored_polygon(area, Color(AZUL, 0.18))
	c.draw_polyline(p, AZUL, 1.5, true)

## Triângulo de aviso: o estado nunca é dito só pela cor.
static func _sinal(c: CanvasItem, p: Vector2, cor: Color) -> void:
	c.draw_colored_polygon(PackedVector2Array([p + Vector2(0, -7), p + Vector2(7, 5), p + Vector2(-7, 5)]), cor)
	c.draw_rect(Rect2(p.x - 1.0, p.y - 3.0, 2.0, 4.0), CAIXA)
	c.draw_rect(Rect2(p.x - 1.0, p.y + 2.0, 2.0, 2.0), CAIXA)

## Um traço por quadro do motor (os últimos 5 s), com o limite de 16,7 ms. {"ms", "max", "limite", "acima"}
static func _quadros(c: CanvasItem, fonte: Font, e: Dictionary, r: Rect2, zonas: Array, m: Vector2) -> void:
	_caixa(c, r, CAIXA, BORDA)
	var v: PackedFloat32Array = e["ms"]
	var topo := QUADRO_MS * 1.5
	for x in v: topo = maxf(topo, x)
	var g := Rect2(r.position.x + 44.0, r.position.y + 10.0, r.size.x - 54.0, r.size.y - 18.0)
	var y := g.end.y - g.size.y * QUADRO_MS / topo
	c.draw_line(Vector2(g.position.x, g.end.y + 0.5), Vector2(g.end.x, g.end.y + 0.5), BORDA)
	_direita(c, fonte, g.position.x - 6.0, y + 4.0, e["limite"], 11, FRACO)
	if topo > QUADRO_MS * 1.3: _direita(c, fonte, g.position.x - 6.0, g.position.y + 8.0, "%d ms" % roundi(topo), 11, FRACO)
	var l: float = g.size.x / e["max"]
	var ruins := 0
	for i in v.size():
		var ruim := v[i] > QUADRO_MS
		ruins += int(ruim)
		var h := maxf(1.0, g.size.y * v[i] / topo)
		c.draw_rect(Rect2(g.position.x + i * l, g.end.y - h, maxf(1.0, l - 0.5), h), MAL if ruim else AZUL)
	var i_m := int((m.x - g.position.x) / l) if g.grow(4.0).has_point(m) else -1
	if i_m >= 0 and i_m < v.size():
		c.draw_rect(Rect2(g.position.x + i_m * l, g.position.y, maxf(1.0, l), g.size.y), Color(TEXTO, 0.25))
		_zona(zonas, r, "", e["dica"] % [v[i_m], (v.size() - 1 - i_m) / 60.0])
	c.draw_dashed_line(Vector2(g.position.x, y), Vector2(g.end.x, y), Color(TEXTO, 0.55), 1.0, 4.0)
	if ruins > 0:
		var t: String = e["acima"] % ruins
		var w := fonte.get_string_size(t, HORIZONTAL_ALIGNMENT_LEFT, -1, 11).x
		_caixa(c, Rect2(g.end.x - w - 24.0, g.position.y - 4.0, w + 24.0, 17.0), CAIXA, Color.TRANSPARENT, 4)
		_sinal(c, Vector2(g.end.x - w - 14.0, g.position.y + 5.0), MAL)
		_texto(c, fonte, Vector2(g.end.x - w - 3.0, g.position.y + 8.0), t, 11, TEXTO)

## O quadro inteiro numa barra: cada parte com a sua cor, na ordem fixa, e a folga até 16,7 ms. {"partes": [[cor, ms]], "livre", "total"}
static func _orcamento(c: CanvasItem, fonte: Font, e: Dictionary, r: Rect2) -> void:
	_caixa(c, r, TRILHO, Color.TRANSPARENT, 4)
	var soma := 0.0
	for p in e["partes"]: soma += p[1]
	var escala := r.size.x / maxf(QUADRO_MS, soma)
	var x := r.position.x
	for p in e["partes"]:
		var w: float = p[1] * escala
		if w >= 1.0: _caixa(c, Rect2(x, r.position.y, maxf(1.0, w - 2.0), r.size.y), CORES[p[0]], Color.TRANSPARENT, 3 if w > 8.0 else 0)
		x += w
	_texto(c, fonte, Vector2(r.position.x, r.end.y + 14.0), e["total"], 12, TEXTO)
	_direita(c, fonte, r.end.x, r.end.y + 14.0, e["livre"], 12, FRACO)

## Linha de tabela: cor da parte (extra, opcional), nome, colunas e uma barra fina embaixo.
static func _linha(c: CanvasItem, fonte: Font, l: Array, y: float) -> void:
	var x := MARGEM
	var cor := AZUL
	if l.size() > 4 and l[4] is int:
		cor = CORES[l[4]]
		_caixa(c, Rect2(x, y + 5.0, 9.0, 9.0), cor, Color.TRANSPARENT, 2)
		x += 16.0
	var w := _colunas(c, fonte, l[2], y + 14.0, 13, TEXTO)
	_texto(c, fonte, Vector2(x, y + 14.0), l[1], 13, TEXTO, LARGURA - MARGEM - x - w - 12.0)
	if l[3] >= 0.0:
		c.draw_rect(Rect2(x, y + 18.5, LARGURA - MARGEM - x, 2.0), TRILHO)
		c.draw_rect(Rect2(x, y + 18.0, (LARGURA - MARGEM - x) * clampf(l[3], 0.0, 1.0), 3.0), cor)

## Uma frase do diagnóstico e, embaixo, onde começar. Nível: 0 bom, 1 atenção, 2 ruim, 3 informação; cada um com o seu sinal.
static func _diag(c: CanvasItem, fonte: Font, l: Array, y: float) -> void:
	var nivel: int = l[4]["nivel"]
	var cor: Color = [BOM, ALERTA, MAL, AZUL][nivel]
	_caixa(c, Rect2(MARGEM, y + 3.0, UTIL, 34.0), Color(cor, 0.13), Color.TRANSPARENT, 5)
	c.draw_rect(Rect2(MARGEM, y + 3.0, 3.0, 34.0), cor)
	var p := Vector2(MARGEM + 17.0, y + 15.0)
	if nivel in [1, 2]: _sinal(c, p, cor)
	elif nivel == 0: c.draw_polyline(PackedVector2Array([p + Vector2(-5, 0), p + Vector2(-1, 4), p + Vector2(6, -5)]), cor, 2.5, true)
	else:
		c.draw_circle(p, 6.0, cor)
		c.draw_rect(Rect2(p.x - 1.0, p.y - 1.0, 2.0, 4.5), CAIXA)
		c.draw_rect(Rect2(p.x - 1.0, p.y - 4.0, 2.0, 2.0), CAIXA)
	_texto(c, fonte, Vector2(MARGEM + 30.0, y + 18.0), l[1], 13, TEXTO, UTIL - 38.0)
	var w := _direita(c, fonte, LARGURA - MARGEM - 8.0, y + 32.0, l[2], 11, FRACO)
	if not String(l[4]["onde"]).is_empty(): _texto(c, fonte, Vector2(MARGEM + 30.0, y + 32.0), "→ " + l[4]["onde"], 11, OURO, UTIL - w - 50.0)

## Escolha entre formas de ver a mesma página: {"nomes", "ativa", "acao"}
static func _modos(c: CanvasItem, fonte: Font, l: Array, y: float, zonas: Array, m: Vector2) -> void:
	var x := MARGEM
	for i in l[4]["nomes"].size():
		var nome: String = l[4]["nomes"][i]
		var r := Rect2(x, y + 8.0, fonte.get_string_size(nome, HORIZONTAL_ALIGNMENT_LEFT, -1, 12).x + 20.0, 22.0)
		var ativa: bool = i == l[4]["ativa"]
		_caixa(c, r, TRILHO if ativa or r.has_point(m) else CAIXA, OURO if ativa else BORDA, 11)
		_texto(c, fonte, r.position + Vector2(10, 15), nome, 12, TEXTO if ativa else FRACO)
		_zona(zonas, r, "%s:%d" % [l[4]["acao"], i])
		x += r.size.x + 6.0
	_direita(c, fonte, LARGURA - MARGEM, y + 23.0, l[2], 12, FRACO)

## Um galho da árvore: extra = {"nivel", "filhos", "aberto", "chave", "cor" (opcional)}; o clique abre e fecha.
static func _no(c: CanvasItem, fonte: Font, l: Array, y: float, zonas: Array, m: Vector2) -> void:
	var e: Dictionary = l[4]
	var r := Rect2(MARGEM - 6.0, y, UTIL + 12.0, 22.0)
	if r.has_point(m): _caixa(c, r, CAIXA, Color.TRANSPARENT, 4)
	var nivel: int = mini(e["nivel"], 16)
	for i in nivel: c.draw_line(Vector2(MARGEM + 5.0 + i * 13.0, y), Vector2(MARGEM + 5.0 + i * 13.0, y + 22.0), TRILHO)
	var x := MARGEM + nivel * 13.0
	if e["filhos"]:
		var p := Vector2(x + 5.0, y + 11.0)
		var t := [p + Vector2(-4, -2), p + Vector2(4, -2), p + Vector2(0, 4)] if e["aberto"] else [p + Vector2(-2, -4), p + Vector2(3, 0), p + Vector2(-2, 4)]
		c.draw_colored_polygon(PackedVector2Array(t), OURO if r.has_point(m) else FRACO)
		_zona(zonas, r, "no:" + e["chave"])
	var cor := AZUL
	if e.get("cor", -1) >= 0:
		cor = CORES[e["cor"]]
		_caixa(c, Rect2(x + 14.0, y + 5.0, 9.0, 9.0), cor, Color.TRANSPARENT, 2)
	if l[3] >= 0.0: c.draw_rect(Rect2(x + 14.0, y + 18.0, (LARGURA - MARGEM - x - 14.0) * clampf(l[3], 0.0, 1.0), 2.0), cor)
	if e.get("cor", -1) >= 0: x += 14.0
	var w := _colunas(c, fonte, l[2], y + 14.0, 12, TEXTO)
	_texto(c, fonte, Vector2(x + 14.0, y + 14.0), l[1], 13, TEXTO, LARGURA - MARGEM - x - w - 26.0)

static func _problema(c: CanvasItem, fonte: Font, l: Array, y: float) -> void:
	var cor := MAL if l[0] == "mal" else ALERTA
	_caixa(c, Rect2(MARGEM, y + 1.0, UTIL, 21.0), Color(cor, 0.13), Color.TRANSPARENT, 4)
	_sinal(c, Vector2(MARGEM + 13.0, y + 12.5), cor)
	var w := _direita(c, fonte, LARGURA - MARGEM - 8.0, y + 16.0, l[2], 12, TEXTO)
	_texto(c, fonte, Vector2(MARGEM + 27.0, y + 16.0), l[1], 13, TEXTO, UTIL - w - 48.0)

## [["F3", "fecha"], ...]
static func _teclas(c: CanvasItem, fonte: Font, t: Array, y: float, zonas: Array, m: Vector2) -> void:
	c.draw_line(Vector2(0, y + 4.5), Vector2(LARGURA, y + 4.5), BORDA)
	var x := MARGEM
	for p in t:
		var w := fonte.get_string_size(p[0], HORIZONTAL_ALIGNMENT_LEFT, -1, 11).x
		var w2 := fonte.get_string_size(p[1], HORIZONTAL_ALIGNMENT_LEFT, -1, 12).x
		var z := Rect2(x - 5.0, y + 7.0, w + w2 + 26.0, 25.0)
		var sobre := z.has_point(m)
		if sobre: _caixa(c, z, TRILHO, Color.TRANSPARENT, 5)
		_zona(zonas, z, "tecla:" + p[0])
		_caixa(c, Rect2(x, y + 11.0, w + 10.0, 17.0), CAIXA, OURO if sobre else BORDA, 4)
		_texto(c, fonte, Vector2(x + 5.0, y + 24.0), p[0], 11, OURO)
		_texto(c, fonte, Vector2(x + w + 16.0, y + 24.0), p[1], 12, TEXTO if sobre else FRACO)
		x += w + 16.0 + w2 + 16.0

## Mapa de blocos: a área é o tamanho. [[nome, bytes, texto, dica], ...], do maior para o menor.
static func _mapa(c: CanvasItem, fonte: Font, itens: Array, r: Rect2, zonas: Array, m: Vector2) -> void:
	var areas := ladrilhos(itens.map(func(i): return i[1]), r)
	for i in areas.size():
		var q: Rect2 = areas[i]
		if q.size.x < 3.0 or q.size.y < 3.0: continue
		_zona(zonas, q, "", itens[i][3])
		_caixa(c, Rect2(q.position, q.size - Vector2(2, 2)), Color("2370cd") if q.has_point(m) else Color("1757ac"), Color.TRANSPARENT, 3)
		if q.size.x > 54.0 and q.size.y > 20.0: _texto(c, fonte, q.position + Vector2(7, 15), itens[i][0], 12, Color.WHITE, q.size.x - 16.0)
		if q.size.x > 54.0 and q.size.y > 36.0: _texto(c, fonte, q.position + Vector2(7, 30), itens[i][2], 11, Color("cce3fd"), q.size.x - 16.0)

## Retângulos proporcionais aos valores (em ordem decrescente), o mais quadrados que der.
static func ladrilhos(valores: Array, r: Rect2) -> Array:
	var saida := []
	var total := 0.0
	for v in valores: total += v
	if total <= 0.0 or r.size.x <= 0.0 or r.size.y <= 0.0: return saida
	var k := r.size.x * r.size.y / total
	var i := 0
	while i < valores.size():
		var lado := minf(r.size.x, r.size.y)
		if lado <= 0.0: break
		var soma := 0.0
		var n := 0
		var pior := INF
		while i + n < valores.size():
			var s: float = soma + valores[i + n] * k
			var grosso := s / lado
			var novo := maxf(valores[i] * k / grosso / grosso, grosso * grosso / maxf(0.0001, valores[i + n] * k))
			if n > 0 and novo > pior: break
			soma = s
			pior = novo
			n += 1
		var g := soma / lado
		var p := r.position
		for j in n:
			var c: float = valores[i + j] * k / g
			if r.size.x >= r.size.y:
				saida.append(Rect2(p, Vector2(g, c)))
				p.y += c
			else:
				saida.append(Rect2(p, Vector2(c, g)))
				p.x += c
		if r.size.x >= r.size.y: r = Rect2(r.position + Vector2(g, 0), r.size - Vector2(g, 0))
		else: r = Rect2(r.position + Vector2(0, g), r.size - Vector2(0, g))
		i += n
	return saida
