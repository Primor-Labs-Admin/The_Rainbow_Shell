extends RefCounted
## Combate do tema Rebirth: cartões da equipe, lista de comandos, barras, mira e números. Só desenho: recebe os registros
## TUI1 já prontos (ui_abalone.gd). Tudo em vetor próprio, a partir do que se vê em capturas; nenhuma arte de outro jogo.
const D = preload("res://rebirth/design.gd")
const AZUL_A := Color("#1677DC")
const AZUL_B := Color("#3D86F2")
const AZUL_C := Color("#2458C4")
const CIANO := Color("#4FE9F5")
const ESCALA := 0.75        # tamanho da equipe e da lista na tela (1.0 = o arranjo do motor); encolhe para o canto
const BASE := 207.0         # linha onde os dois grupos se apoiam embaixo
const MIRA := 0.6           # tamanho da mira
const PONTA := Vector2(8.0, 0.0)   # do registro do alvo até a ponta do dedo da mão original: é ali que a mira se centra
const INCLINA := 0.035      # a equipe desce para a direita, os comandos sobem

## Um pixel da tela na medida do desenho (a janela estica o canvas e os grupos inclinados encolhem por ESCALA).
static func _pixel(ci: CanvasItem) -> float:
	return 1.0 / maxf(ci.get_viewport_transform().get_scale().y * ci.get_global_transform().get_scale().y * ESCALA, 0.01)

## Faixa em degradê. As bordas de cima e de baixo, que se inclinam, terminam numa franja de um pixel que esmaece:
## o renderizador de compatibilidade não suaviza polígonos 2D, e sem ela a inclinação aparece em degraus.
static func _faixa(ci: CanvasItem, r: Rect2, cores: Array) -> void:
	if r.size.x <= 0.0 or r.size.y <= 0.0: return
	var n := cores.size() - 1
	var px := minf(_pixel(ci), r.size.y)
	var ys := [r.position.y - px * 0.5, r.position.y + px * 0.5, r.end.y - px * 0.5, r.end.y + px * 0.5]
	for i in n:
		var a := r.position.x + r.size.x * i / n
		var b := r.position.x + r.size.x * (i + 1) / n
		var ca: Color = cores[i]
		var cb: Color = cores[i + 1]
		for k in 3:
			if ys[k + 1] - ys[k] < 0.001: continue
			var em := 0.0 if k == 0 else 1.0
			var baixo := 0.0 if k == 2 else 1.0
			ci.draw_polygon(PackedVector2Array([Vector2(a, ys[k]), Vector2(b, ys[k]), Vector2(b, ys[k + 1]), Vector2(a, ys[k + 1])]),
				PackedColorArray([Color(ca, ca.a * em), Color(cb, cb.a * em), Color(cb, cb.a * baixo), Color(ca, ca.a * baixo)]))

## Degradê de cima para baixo, com a mesma franja nas bordas inclinadas.
static func _coluna(ci: CanvasItem, r: Rect2, cores: Array) -> void:
	var px := minf(_pixel(ci), r.size.y)
	var ys := [r.position.y - px * 0.5, r.position.y + px * 0.5]
	var cs := [Color(cores[0], 0.0), cores[0]]
	for i in range(1, cores.size() - 1):
		ys.append(r.position.y + r.size.y * i / (cores.size() - 1))
		cs.append(cores[i])
	ys.append_array([r.end.y - px * 0.5, r.end.y + px * 0.5])
	cs.append_array([cores[-1], Color(cores[-1], 0.0)])
	for i in ys.size() - 1:
		ci.draw_polygon(PackedVector2Array([Vector2(r.position.x, ys[i]), Vector2(r.end.x, ys[i]), Vector2(r.end.x, ys[i + 1]), Vector2(r.position.x, ys[i + 1])]),
			PackedColorArray([cs[i], cs[i], cs[i + 1], cs[i + 1]]))

static func _caixa(ci: CanvasItem, r: Rect2, cor: Color) -> void:
	_faixa(ci, r, [cor, cor])

## Polígono convexo com a mesma franja em volta.
static func _poli(ci: CanvasItem, pts: PackedVector2Array, cor: Color) -> void:
	var px := _pixel(ci)
	var centro := Vector2.ZERO
	for p in pts: centro += p / pts.size()
	var dentro := PackedVector2Array()
	var fora := PackedVector2Array()
	for p in pts:
		var v := (p - centro).normalized() * px * 0.7
		dentro.append(p - v)
		fora.append(p + v)
	ci.draw_colored_polygon(dentro, cor)
	for i in pts.size():
		var j := (i + 1) % pts.size()
		ci.draw_polygon(PackedVector2Array([dentro[i], dentro[j], fora[j], fora[i]]), PackedColorArray([cor, cor, Color(cor, 0.0), Color(cor, 0.0)]))

static func _losango(ci: CanvasItem, c: Vector2, raio: float, cor: Color) -> void:
	_poli(ci, PackedVector2Array([c + Vector2(0, -raio), c + Vector2(raio, 0), c + Vector2(0, raio), c + Vector2(-raio, 0)]), cor)

## Os grupos inclinados do quadro: cada um começa numa faixa (painel 5), que só o arranjo Rebirth do motor publica na luta.
static func grupos(recs: Array, largura: float) -> Array:
	var g: Array = []
	for r in recs:
		if int(r["t"]) == 1 and int(r["a"]) == 3 and int(r["h"]) > 12:   # janela de mensagem: encolhe reta, no próprio canto
			var m := Rect2(r["x"], r["y"], r["w"], r["h"])
			var my := m.position.y if m.position.y < 100.0 else m.end.y
			g.push_front({"r": m, "a": Vector2(m.position.x, my), "d": my, "k": 0.0, "msg": true})
		if int(r["t"]) == 1 and int(r["a"]) in [5, 9]:
			var x := float(r["x"])
			var w := float(r["w"])
			var y := float(r["y"])
			var direita := x + w * 0.5 > largura * 0.5
			var troca := 0.0 if direita else 16.0                   # a troca de personagem, em cima da lista, vai junto
			var area := Rect2(x - 14.0, y - 1.0 - troca, w + 28.0, troca + maxf(70.0, float(r["h"]) + (2.0 if direita else 20.0)))   # a lista leva junto a descrição embaixo dela, até a segunda linha
			var ancora := Vector2(x + w if direita else x, y)      # em cima: preso à primeira linha
			var destino := y
			if y > 60.0:                                           # embaixo: preso à base (a lista de seis linhas começa perto de 90)
				ancora.y = BASE
				destino = BASE
				if direita:                                        # equipe de um ou dois: o último cartão também desce
					ancora.y = y
					for o in recs:
						if int(o["t"]) == 1 and area.has_point(Vector2(o["x"], o["y"])): ancora.y = maxf(ancora.y, float(o["y"]) + float(o["h"]))
			g.append({"r": area, "a": ancora, "d": destino, "k": INCLINA if direita else -INCLINA})
	return g

## Mira, marca de quem age e números pertencem à cena: nunca encolhem nem saem do ponto do jogo.
static func _da_cena(r: Dictionary) -> bool:
	match int(r.get("t", 0)):
		2: return int(r["a"]) == 12 and int(r["c"]) == 2
		3: return int(r["a"]) == 1 or int(r["a"]) == 2
		4: return int(r["a"]) >= 3
	return false

static func _da_mensagem(r: Dictionary) -> bool:
	return (int(r.get("t", 0)) == 1 and int(r["a"]) == 3 and int(r["h"]) > 12) or (int(r.get("t", 0)) == 2 and int(r["a"]) == 12)

static func transformacao(gs: Array, r: Dictionary, s: Vector2) -> Transform2D:
	if _da_cena(r): return Transform2D.IDENTITY
	for g in gs:
		if g.has("msg") != _da_mensagem(r): continue
		if (g["r"] as Rect2).has_point(Vector2(r["x"], r["y"])):
			var k: float = g["k"] * s.y / s.x * ESCALA
			var a: Vector2 = g["a"] * s
			return Transform2D(Vector2(ESCALA, k), Vector2(0, ESCALA), Vector2(a.x * (1.0 - ESCALA), float(g["d"]) * s.y - a.y * ESCALA - k * a.x))
	return Transform2D.IDENTITY

## Altura do cabeçalho do submenu: a janela é ele, as linhas de 12 e 5 de sobra; com um rosto, o cabeçalho cresce.
static func cabeca(altura: float) -> float:
	return 9.0 + fmod(roundf(altura) - 14.0, 12.0)

static func painel(ci: CanvasItem, r: Rect2, kind: int, op: float, u: float, tempo := 0.0) -> void:
	var fio := maxf(u * 0.22, 1.0)
	match kind:
		2, 4:
			if r.size.y > 30.0 * u:                  # menu clássico: a janela inteira, não uma linha
				_caixa(ci, r, Color(0.02, 0.03, 0.05, 0.80 * op))
				_faixa(ci, Rect2(r.position, Vector2(r.size.x, fio * 2.0)), [CIANO, AZUL_B, Color(AZUL_B, 0.0)])
				return
			_faixa(ci, r.grow_individual(u * 3.0, u * 0.6, 0, u * 0.6), [Color(CIANO, 0.0), Color(CIANO, 0.22 * op), Color(AZUL_B, 0.0)])
			_faixa(ci, r, [Color(AZUL_A, 0.95 * op), Color(AZUL_B, 0.92 * op), Color(AZUL_C, 0.90 * op)])
			if kind == 4: _correnteza(ci, r, op, u, tempo)
			else:
				_pontos(ci, r, op, u, tempo)
				_clarao(ci, r, op, u, tempo)
			ci.draw_rect(r, Color(0.72, 0.87, 1.0, 0.85 * op), false, fio, true)
			if kind == 2:
				var c := Vector2(r.position.x, r.get_center().y)
				_losango(ci, c, u * 3.4, Color(0.85, 0.88, 0.92, op))
				_losango(ci, c, u * 2.2, Color(0.35, 0.38, 0.44, op))
				_losango(ci, c, u * 1.0, Color(0.95, 0.97, 1.0, op))
		8:                                           # descrição sob a lista: sombra que esmaece, fio e losango embaixo
			_faixa(ci, r.grow_individual(u * 4.0, 0, 0, 0), [Color(0, 0, 0, 0.0), Color(0, 0, 0, 0.62 * op), Color(0, 0, 0, 0.50 * op), Color(0, 0, 0, 0)])
			D.draw_fade_line(ci, Vector2(r.position.x, r.end.y), r.size.x, fio, Color(D.PEARL, 0.85 * op))
			_losango(ci, Vector2(r.position.x + u, r.end.y), u * 1.5, Color(D.PEARL, op))
			_losango(ci, Vector2(r.position.x + u, r.end.y), u * 0.8, Color(0.05, 0.06, 0.08, op))
		3:
			if r.size.y <= 12.0 * u:                 # dica: letras soltas sobre um fio que esmaece
				_faixa(ci, r, [Color(0, 0, 0, 0.55 * op), Color(0, 0, 0, 0.35 * op), Color(0, 0, 0, 0)])
				D.draw_fade_line(ci, Vector2(r.position.x, r.end.y), r.size.x, fio, Color(D.PEARL, 0.8 * op))
				return
			_faixa(ci, r, [Color(0, 0, 0, 0.78 * op), Color(0, 0, 0, 0.62 * op), Color(0, 0, 0, 0)])
			D.draw_fade_line(ci, r.position, r.size.x, fio, Color(D.PEARL, 0.9 * op))
			D.draw_fade_line(ci, Vector2(r.position.x, r.end.y), r.size.x, fio, Color(D.PEARL, 0.45 * op))
		5, 9:                                        # 9: a equipe com a lista aberta, título à direita
			if r.size.y <= 4.0 * u:                  # o fio com losangos nas pontas, sobre a equipe
				var y := r.get_center().y
				ci.draw_line(Vector2(r.position.x, y), Vector2(r.end.x, y), Color(D.PEARL, 0.85 * op), fio, true)
				for x in [r.position.x, r.end.x]: _losango(ci, Vector2(x, y), u * 1.2, Color(D.PEARL, op))
				return
			if kind == 9 or r.size.y > 30.0 * u:     # submenu: vidro prateado, claro no alto; as linhas se encaixam nele
				_coluna(ci, r, [Color(0.80, 0.88, 0.96, 0.92 * op), Color(0.66, 0.73, 0.82, 0.86 * op), Color(0.50, 0.55, 0.62, 0.78 * op), Color(0.42, 0.46, 0.52, 0.70 * op)])
				var alto := (10.0 if kind == 9 else cabeca(r.size.y / u)) * u
				_faixa(ci, Rect2(r.position, Vector2(r.size.x, alto)), [Color(1, 1, 1, 0.0), Color(1, 1, 1, 0.38 * op), Color(1, 1, 1, 0.0)])
				ci.draw_rect(r, Color(0.92, 0.96, 1.0, 0.55 * op), false, fio, true)
				var ly := r.position.y + alto
				ci.draw_line(Vector2(r.position.x + u, ly), Vector2(r.end.x - u, ly), Color(0.05, 0.08, 0.12, 0.85 * op), fio, true)
				for x in [r.position.x + u, r.end.x - u]: _losango(ci, Vector2(x, ly), u * 0.9, Color(0.05, 0.08, 0.12, op))
				return
			_faixa(ci, r, [Color(0.86, 0.90, 0.95, 0.88 * op), Color(0.74, 0.79, 0.86, 0.80 * op), Color(0.80, 0.85, 0.92, 0.55 * op)])
			ci.draw_line(Vector2(r.position.x, r.end.y - fio), Vector2(r.end.x, r.end.y - fio), Color(0.05, 0.08, 0.12, 0.7 * op), fio, true)
		_:
			_faixa(ci, r, [Color(0.01, 0.015, 0.03, 0.84 * op), Color(0.01, 0.015, 0.03, 0.78 * op), Color(0.01, 0.015, 0.03, 0.66 * op)])
			ci.draw_line(Vector2(r.position.x, r.end.y), r.end, Color(1, 1, 1, 0.14 * op), fio, true)

## `fantasma` = a fração de HP de pouco atrás (o rastro do dano, que esvazia até `k`); < 0 desliga. Só o HP usa.
## `rico` = o tratamento de vidro (só a luta pede); o menu mantém a barra lisa de antes.
static func barra(ci: CanvasItem, r: Rect2, tipo: int, k: float, u: float, tempo := 0.0, fantasma := -1.0, rico := false) -> void:
	var cheio := Rect2(r.position, Vector2(r.size.x * k, r.size.y))
	match tipo:
		2:                                           # ATB: moldura fina; cheia, acende. O brilho pulsa no meio
			var sopro := 0.5 + 0.5 * sin(tempo * 3.2)
			_caixa(ci, r, Color(0.01, 0.03, 0.06, 0.75))
			if k >= 1.0:
				_caixa(ci, r.grow(u * 0.6), Color(CIANO, 0.22))
				for f in [2.6, 1.5]: _faixa(ci, r.grow_individual(0, u * f, 0, u * f), _halo(0.50 * sopro))
				_faixa(ci, r, _acao(sopro))
			elif k > 0.0:
				_faixa(ci, cheio, _luz([Color("#1C6FA8"), Color("#27B7C4")], 0.45 * sopro))
				_caixa(ci, Rect2(cheio.end.x - u * 0.4, r.position.y, u * 0.4, r.size.y), Color(0.85, 1, 1, 0.95))
			ci.draw_rect(r, Color(0.78, 0.84, 0.88, 0.85), false, maxf(u * 0.2, 1.0), true)
		1:                                           # MP
			if rico:
				_vidro(ci, r, k, -1.0, Color(0.16, 0.10, 0.22), [Color("#B98AE0"), Color("#F0D9FB")], u)
			else:
				_caixa(ci, r, Color(0.16, 0.10, 0.22, 0.85))
				if k > 0.0: _faixa(ci, cheio, [Color("#C79BE6"), Color("#F3DEFA")])
		_:                                           # HP
			if rico:
				var enche := ([Color("#FF6A5C"), Color("#FFC2A8")] if k < 0.25 else [Color("#7FD98C"), Color("#EAFBE8")])
				_vidro(ci, r, k, fantasma, Color(0.30, 0.04, 0.07), enche, u)
			else:
				_caixa(ci, r, Color(0.42, 0.05, 0.09, 0.90))
				if k > 0.0: _faixa(ci, cheio, [Color("#FF6A5C"), Color("#FFC2A8")] if k < 0.25 else [Color("#9CE6A6"), Color("#F6FFF4")])

## Barra com profundidade (FF7R, vetor próprio): sombra solta, trilho, rastro do dano, enchimento, brilho de vidro e contorno.
static func _vidro(ci: CanvasItem, r: Rect2, k: float, fantasma: float, trilho: Color, enche: Array, u: float) -> void:
	var fio := maxf(u * 0.25, 1.0)
	_caixa(ci, Rect2(r.position + Vector2(0, fio), r.size), Color(0, 0, 0, 0.33))                         # sombra embaixo
	_faixa(ci, r, [Color(trilho, 0.92), Color(trilho.lightened(0.12), 0.92)])                             # trilho vazio
	if fantasma > k:                                                                                      # rastro do dano recente
		var rt := Rect2(Vector2(r.position.x + r.size.x * k, r.position.y), Vector2(r.size.x * (fantasma - k), r.size.y))
		_faixa(ci, rt, [Color("#D8431F"), Color("#9A2412")])
	if k > 0.0:
		var ch := Rect2(r.position, Vector2(maxf(r.size.x * k, fio), r.size.y))
		_faixa(ci, ch, enche)
		_coluna(ci, Rect2(ch.position, Vector2(ch.size.x, ch.size.y * 0.5)), [Color(1, 1, 1, 0.26), Color(1, 1, 1, 0.03)])                              # brilho de vidro em cima
		_coluna(ci, Rect2(ch.position + Vector2(0, ch.size.y * 0.62), Vector2(ch.size.x, ch.size.y * 0.38)), [Color(0, 0, 0, 0.0), Color(0, 0, 0, 0.24)])   # sombra interna embaixo
	ci.draw_rect(r, Color(0.74, 0.80, 0.88, 0.55), false, fio, true)                                      # contorno

## Quem está à esquerda e à direita de quem escolhe: o rosto, a tecla da seta e, no meio, um ponto por membro. `codigo`
## = o do motor (rebirthSwitch, ct_ui_b.c). Quem ainda não pode agir aparece escuro e sem a tecla.
const FOTO := Vector2(20.0, 13.75)
static func troca(ci: CanvasItem, pessoas, codigo: int, o: Vector2, largura: float, s: Vector2) -> void:
	var u := s.y
	var fio := maxf(u * 0.3, 1.0)
	for lado in 2:
		var id := codigo >> (3 * lado) & 7
		if id == 7: continue
		var pronto := codigo & (0x40 << lado) != 0
		var r := Rect2(o + Vector2(0.0 if lado == 0 else (largura - FOTO.x) * s.x, 0), FOTO * s)
		_caixa(ci, r, Color(0.02, 0.03, 0.05, 0.85))
		var tex: Texture2D = pessoas.tira(id, roundi(r.size.x * pessoas.nitidez(ci)))
		if tex != null: ci.draw_texture_rect(tex, r, false, Color.WHITE if pronto else Color(0.36, 0.38, 0.44))
		ci.draw_rect(r, Color(0.85, 0.90, 0.96, 0.85 if pronto else 0.35), false, fio, true)
		if not pronto: continue
		var d := -1.0 if lado == 0 else 1.0
		var c := Vector2(r.end.x if lado == 0 else r.position.x, r.get_center().y) - Vector2(d * 5.0 * s.x, 0)
		var tecla := Rect2(c - Vector2(3.2, 3.2) * u, Vector2(6.4, 6.4) * u)
		_caixa(ci, tecla, Color(0.05, 0.06, 0.08, 0.92))
		ci.draw_rect(tecla, Color(D.PEARL, 0.85), false, fio, true)
		_poli(ci, PackedVector2Array([c + Vector2(d * 1.8, 0) * u, c + Vector2(-d * 1.2, 1.9) * u, c + Vector2(-d * 1.2, -1.9) * u]), D.PEARL)
	var n := codigo >> 10 & 3
	for i in n:
		var p := o + Vector2(largura * 0.5 * s.x + (i - (n - 1) * 0.5) * 4.4 * u, 11.6 * u)
		if i == codigo >> 8 & 3: ci.draw_circle(p, u * 1.7, D.PEARL, true, -1.0, true)
		ci.draw_circle(p, u * 1.1, Color("#46BDF5"), true, -1.0, true)

static func marca(ci: CanvasItem, o: Vector2, s: Vector2) -> void:
	var c := o + Vector2(3.4, 4.0) * s
	_losango(ci, c, s.y * 3.0, Color(CIANO, 0.35))
	_losango(ci, c, s.y * 1.8, D.PEARL)

## Sobre a cabeça de quem está escolhendo.
static func vez(ci: CanvasItem, c: Vector2, u: float) -> void:
	for f in [[4.6, Color(CIANO, 0.28)], [3.4, Color(0, 0, 0, 0.7)], [2.7, D.PEARL]]:
		var a: float = u * f[0]
		_poli(ci, PackedVector2Array([c + Vector2(-a, -a * 0.6), c + Vector2(a, -a * 0.6), c + Vector2(0, a * 0.9)]), f[1])

## Mira: dois arcos de cada lado, divisas apontando para dentro e o miolo azul, centrados em `c`, onde a mão do jogo encosta o dedo.
static func mira(ci: CanvasItem, c: Vector2, u: float) -> void:
	for i in 3: ci.draw_circle(c, u * (5.0 - i * 1.3), Color(0.10, 0.35, 1.0, 0.16))
	for q in 4:
		var m := PI * 0.25 + q * PI * 0.5
		ci.draw_arc(c, u * 9.0, m - 0.36, m + 0.36, 12, Color(0, 0, 0, 0.55), u * 1.7, true)
		ci.draw_arc(c, u * 9.0, m - 0.34, m + 0.34, 12, D.PEARL, u * 0.9, true)
		ci.draw_arc(c, u * 7.3, m - 0.32, m + 0.32, 12, Color("#46BDF5"), u * 0.8, true)
		var v := Vector2.from_angle(m)
		ci.draw_line(c + v * u * 1.8, c + v * u * 3.8, CIANO, u * 0.6, true)
	ci.draw_arc(c, u * 1.6, 0, TAU, 20, CIANO, u * 0.6, true)
	for lado in [-1.0, 1.0]:
		for i in 2:
			var x: float = c.x + lado * u * (9.0 + i * 2.6)
			ci.draw_polyline(PackedVector2Array([Vector2(x + lado * u * 1.8, c.y - u * 2.0), Vector2(x, c.y), Vector2(x + lado * u * 1.8, c.y + u * 2.0)]),
				Color("#46BDF5") if i == 0 else D.PEARL, u * 0.9, true)

## Número/palavra sobre o combatente: branco com sombra preta (dano e "Errou") ou verde (cura). O crítico usa `critico`.
static func numero(ci: CanvasItem, fonte: Font, centro: Vector2, txt: String, tam: int, cura: bool) -> void:
	var brilho := Color("#22C46E") if cura else Color(0, 0, 0)
	var larg := fonte.get_string_size(txt, HORIZONTAL_ALIGNMENT_LEFT, -1, tam).x
	var p := Vector2(centro.x - larg * 0.5, centro.y + tam * 0.36)
	for f in [[0.62, 0.20], [0.40, 0.36], [0.18, 0.92]]:
		ci.draw_string_outline(fonte, p, txt, HORIZONTAL_ALIGNMENT_LEFT, -1, tam, maxi(roundi(tam * f[0]), 2), Color(brilho, f[1]))
	ci.draw_string(fonte, p, txt, HORIZONTAL_ALIGNMENT_LEFT, -1, tam, Color("#F2FFF6") if cura else Color("#FFFFFF"))

## Rótulo "Crítico/Critical" acima do número crítico (só Rebirth): branco com a mesma sombra preta dos números, menor.
static func critico(ci: CanvasItem, fonte: Font, centro: Vector2, txt: String, tam: int) -> void:
	var larg := fonte.get_string_size(txt, HORIZONTAL_ALIGNMENT_LEFT, -1, tam).x
	var p := Vector2(centro.x - larg * 0.5, centro.y + tam * 0.36)
	for f in [[0.62, 0.20], [0.40, 0.36], [0.18, 0.92]]:   # a mesma sombra preta dos números
		ci.draw_string_outline(fonte, p, txt, HORIZONTAL_ALIGNMENT_LEFT, -1, tam, maxi(roundi(tam * f[0]), 2), Color(0, 0, 0, f[1]))
	ci.draw_string(fonte, p, txt, HORIZONTAL_ALIGNMENT_LEFT, -1, tam, Color("#FFFFFF"))

## Nome da técnica sobre quem a usa: letra clara numa luz que some para os lados, azul na equipe e vermelha nos inimigos.
## `base` = o meio da linha de baixo; `largura` = a da tela, para o nome não sair dela.
static func tecnica(ci: CanvasItem, fonte: Font, base: Vector2, txt: String, tam: int, inimigo: bool, alfa: float, largura: float, u: float) -> void:
	var larg := fonte.get_string_size(txt, HORIZONTAL_ALIGNMENT_LEFT, -1, tam).x
	var c := Vector2(clampf(base.x, larg * 0.5 + u * 3.0, maxf(largura - larg * 0.5 - u * 3.0, larg * 0.5 + u * 3.0)), base.y)
	var meio := larg * 0.5 + u * 9.0
	var luz := Color("#D4170F") if inimigo else Color("#1787E0")
	var fio := Color("#FF6A4A") if inimigo else Color("#8FE3FF")
	const COLUNAS := 32
	for f in [[tam * 1.3, Color(0.0, 0.01, 0.03), 0.42], [tam * 1.0, luz, 0.85]]:   # sombra atrás da letra, depois a luz
		for i in COLUNAS:                          # a altura e a força caem juntas até as pontas, sem quina
			var xs := [lerpf(-1.0, 1.0, float(i) / COLUNAS), lerpf(-1.0, 1.0, float(i + 1) / COLUNAS)]
			var pts := PackedVector2Array()
			var cores := PackedColorArray()
			for t in xs:
				var k := 0.5 + 0.5 * cos(PI * t)
				pts.append(Vector2(c.x + t * meio, c.y - float(f[0]) * (0.25 + 0.75 * k)))
				cores.append(Color(f[1], 0.0))
			for t in [xs[1], xs[0]]:
				pts.append(Vector2(c.x + t * meio, c.y))
				cores.append(Color(f[1], float(f[2]) * alfa * (0.5 + 0.5 * cos(PI * t))))
			ci.draw_polygon(pts, cores)
	var e := maxf(u * 0.55, 1.0)
	for lado in [-1.0, 1.0]:
		var ponta: float = c.x + lado * meio
		ci.draw_polygon(PackedVector2Array([Vector2(c.x, c.y - e * 0.5), Vector2(ponta, c.y - e * 0.5), Vector2(ponta, c.y + e * 0.5), Vector2(c.x, c.y + e * 0.5)]),
			PackedColorArray([Color(fio, alfa), Color(fio, 0.0), Color(fio, 0.0), Color(fio, alfa)]))
	var o := Vector2(c.x - larg * 0.5, c.y - tam * 0.26)
	ci.draw_string_outline(fonte, o, txt, HORIZONTAL_ALIGNMENT_LEFT, -1, tam, maxi(roundi(u * 0.9), 2), Color(0.02, 0.04, 0.08, 0.6 * alfa))
	ci.draw_string(fonte, o, txt, HORIZONTAL_ALIGNMENT_LEFT, -1, tam, Color(0.97, 0.98, 1.0, alfa))

## O que se move na linha escolhida: a luz na ponta esquerda respira, duas ondas finas correm para a direita e algumas
## faíscas sobem e se apagam. Tudo sai de `tempo` (segundos) e fica dentro de `r`; parado em zero, é um desenho fixo.
const FAISCAS := 7
static func _correnteza(ci: CanvasItem, r: Rect2, op: float, u: float, tempo: float) -> void:
	var sopro := 0.5 + 0.5 * sin(tempo * 1.7)
	_faixa(ci, Rect2(r.position, Vector2(r.size.x * (0.30 + 0.06 * sopro), r.size.y)), [Color(0.62, 0.90, 1.0, (0.55 + 0.20 * sopro) * op), Color(CIANO, 0.20 * op), Color(CIANO, 0.0)])
	var meio := r.get_center().y
	for f in [[0.30, 5.2, 1.5, 0.0, 0.60, 0.34], [0.20, 7.6, 2.3, 2.1, 0.32, 0.26]]:   # altura, voltas, pressa, fase, força, grossura
		var pts := PackedVector2Array()
		var cores := PackedColorArray()
		for i in 41:
			var k := i / 40.0
			var h: float = sin(k * float(f[1]) - tempo * float(f[2]) + float(f[3])) * (0.65 + 0.35 * sin(k * 2.3 + tempo * 0.6))
			pts.append(Vector2(r.position.x + r.size.x * k, meio + h * r.size.y * float(f[0])))
			cores.append(Color(0.66, 0.90, 1.0, float(f[4]) * op * smoothstep(0.0, 0.22, k) * (1.0 - smoothstep(0.86, 1.0, k))))
		ci.draw_polyline_colors(pts, cores, maxf(u * float(f[5]), 1.0), true)
	for i in FAISCAS:
		var vida := fposmod(tempo * (0.22 + 0.05 * (i % 3)) + i * 0.37, 1.0)
		var volta := floorf(tempo * (0.22 + 0.05 * (i % 3)) + i * 0.37)      # cada volta nasce noutro lugar
		var x := fposmod(sin((i + 1) * 12.99 + volta * 7.23) * 43.7, 1.0)
		var p := Vector2(r.position.x + r.size.x * clampf(0.04 + 0.86 * x + 0.06 * vida, 0.0, 0.97), lerpf(r.end.y - r.size.y * 0.18, r.position.y + r.size.y * 0.18, vida))
		var a := sin(vida * PI) * op
		ci.draw_circle(p, u * 1.0, Color(0.55, 0.88, 1.0, 0.22 * a), true, -1.0, true)
		ci.draw_circle(p, u * 0.38, Color(0.92, 0.98, 1.0, 0.85 * a), true, -1.0, true)

## Uma linha do que a luta rendeu: o ícone num quadrado e a frase numa faixa escura que some para a direita. Entra
## deslizando enquanto `alfa` cresce. `tipo` = a mensagem do jogo (0 e 1 experiência e pontos, 2 dinheiro, 3 item,
## 4 nível, 5 a 7 técnica aprendida).
static func ganho(ci: CanvasItem, fonte: Font, r: Rect2, txt: String, tipo: int, tam: int, alfa: float, u: float) -> void:
	r.position.x += (1.0 - alfa) * u * 14.0
	var q := Rect2(r.position, Vector2(r.size.y, r.size.y))
	var faixa := Rect2(Vector2(q.end.x + u, r.position.y), Vector2(r.size.x - q.size.x - u, r.size.y))
	_caixa(ci, q, Color(0.10, 0.12, 0.15, 0.78 * alfa))
	ci.draw_rect(q, Color(0.85, 0.90, 0.96, 0.40 * alfa), false, maxf(u * 0.22, 1.0), true)
	_faixa(ci, faixa, [Color(0.03, 0.04, 0.06, 0.80 * alfa), Color(0.03, 0.04, 0.06, 0.66 * alfa), Color(0.03, 0.04, 0.06, 0.18 * alfa)])
	_icone_ganho(ci, q.get_center(), tipo, u, Color(D.PEARL, alfa))
	var larg := fonte.get_string_size(txt, HORIZONTAL_ALIGNMENT_LEFT, -1, tam).x
	var cabe := faixa.size.x - u * 5.0
	if larg > cabe: tam = maxi(floori(tam * cabe / larg), 6)         # frase comprida: letra menor, nunca cortada
	var o := Vector2(faixa.position.x + u * 2.5, r.get_center().y + (fonte.get_ascent(tam) - fonte.get_descent(tam)) * 0.5)
	ci.draw_string(fonte, o + Vector2(0.35, 0.45) * u, txt, HORIZONTAL_ALIGNMENT_LEFT, -1, tam, Color(0, 0, 0, 0.85 * alfa))
	ci.draw_string(fonte, o, txt, HORIZONTAL_ALIGNMENT_LEFT, -1, tam, Color(0.97, 0.98, 1.0, alfa))

static func _brilho(ci: CanvasItem, c: Vector2, raio: float, cor: Color) -> void:   # estrela de quatro pontas
	for q in 4:
		var d := Vector2.from_angle(q * PI * 0.5)
		_poli(ci, PackedVector2Array([c + d * raio, c + d.rotated(PI * 0.25) * raio * 0.28, c, c + d.rotated(-PI * 0.25) * raio * 0.28]), cor)

static func _icone_ganho(ci: CanvasItem, c: Vector2, tipo: int, u: float, cor: Color) -> void:
	match tipo:
		0, 1:
			_brilho(ci, c + Vector2(-1.1, -0.8) * u, u * 3.1, cor)
			_brilho(ci, c + Vector2(2.3, 2.2) * u, u * 1.9, cor)
		2:                                           # moeda
			ci.draw_arc(c, u * 2.9, 0, TAU, 28, cor, u * 0.75, true)
			ci.draw_line(c + Vector2(0, -1.3) * u, c + Vector2(0, 1.3) * u, cor, u * 0.8, true)
		3:                                           # bolsa
			ci.draw_circle(c + Vector2(0, 1.0) * u, u * 2.6, cor, true, -1.0, true)
			_poli(ci, PackedVector2Array([c + Vector2(-1.7, -3.3) * u, c + Vector2(1.7, -3.3) * u, c + Vector2(0.9, -1.2) * u, c + Vector2(-0.9, -1.2) * u]), cor)
		4:                                           # subiu de nível
			_poli(ci, PackedVector2Array([c + Vector2(0, -3.4) * u, c + Vector2(3.0, 0.1) * u, c + Vector2(-3.0, 0.1) * u]), cor)
			_caixa(ci, Rect2(c + Vector2(-1.1, 0.1) * u, Vector2(2.2, 3.0) * u), cor)
		_:                                           # técnica aprendida
			_brilho(ci, c, u * 3.8, cor)

## `cores` (igualmente espaçadas) com uma luz parada no meio, de força `forca`, que não chega às pontas.
static func _luz(cores: Array, forca: float) -> Array:
	var saida := []
	for i in 17:
		var x := i / 16.0
		var p := x * (cores.size() - 1)
		var a := mini(floori(p), cores.size() - 2)
		var cor: Color = (cores[a] as Color).lerp(cores[a + 1], p - a)
		var d := (x - 0.5) / 0.19
		saida.append(cor.lerp(Color(0.94, 1.0, 1.0, cor.a), forca * exp(-d * d)))
	return saida

## A barra de ação cheia: azul fechado de ponta a ponta, para a luz do meio ter de onde sair. `sopro` vai de 0 a 1.
static func _acao(sopro: float) -> Array:
	return _luz([Color("#1580C6"), Color("#1F9BDC"), Color("#1580C6")], sopro)

## O clarão que passa da barra, em cima e embaixo, só no meio.
static func _halo(forca: float) -> Array:
	return range(17).map(func(i): return Color(CIANO.lerp(Color.WHITE, 0.4), forca * exp(-pow((i / 16.0 - 0.5) / 0.19, 2.0))))

## O cartão de quem age: a borda direita respira, por baixo do texto.
## Poeira de estrelas no fundo azul do card ativo (FF7R; sem a linha): pontinhos miúdos que derivam devagar para a direita,
## sobem/descem de leve e cintilam. [fx inicial, fy, raio, fase, velocidade].
const POEIRA := [[0.10, 0.30, 0.55, 0.0, 0.016], [0.25, 0.62, 0.42, 1.7, 0.010], [0.40, 0.22, 0.68, 3.0, 0.013],
	[0.55, 0.50, 0.48, 4.4, 0.020], [0.68, 0.30, 0.60, 2.2, 0.009], [0.82, 0.58, 0.40, 5.1, 0.015],
	[0.33, 0.44, 0.38, 0.9, 0.012], [0.90, 0.40, 0.55, 2.8, 0.011], [0.15, 0.52, 0.46, 3.9, 0.018],
	[0.62, 0.72, 0.42, 1.2, 0.014], [0.48, 0.34, 0.5, 5.6, 0.017]]
static func _pontos(ci: CanvasItem, r: Rect2, op: float, u: float, tempo: float) -> void:
	for p in POEIRA:
		var fx: float = fposmod(p[0] + tempo * p[4], 1.0)
		var fy: float = p[1] + 0.035 * sin(tempo * 0.7 + p[3])
		var c: Vector2 = r.position + Vector2(r.size.x * fx, r.size.y * fy)
		var borda: float = clampf(minf(fx, 1.0 - fx) / 0.07, 0.0, 1.0)             # some ao entrar/sair pelas pontas
		var cintila: float = 0.55 + 0.45 * sin(tempo * 1.3 + p[3])
		var a: float = (0.12 + 0.22 * cintila) * op * borda
		var raio: float = u * p[2]
		ci.draw_circle(c, raio * 2.4, Color(0.75, 0.88, 1.0, a * 0.26), true, -1.0, true)   # halo
		ci.draw_circle(c, raio, Color(0.97, 0.99, 1.0, a), true, -1.0, true)                # miolo

static func _clarao(ci: CanvasItem, r: Rect2, op: float, u: float, tempo: float) -> void:
	var sopro := 0.5 + 0.5 * sin(tempo * 1.7)
	_faixa(ci, Rect2(r.position.x + r.size.x * 0.72, r.position.y, r.size.x * 0.28, r.size.y), [Color(0.62, 0.86, 1.0, 0.0), Color(0.62, 0.86, 1.0, (0.10 + 0.24 * sopro) * op)])
	_losango(ci, Vector2(r.end.x, r.get_center().y), u * (0.9 + 0.5 * sopro), Color(0.90, 0.97, 1.0, (0.45 + 0.45 * sopro) * op))
