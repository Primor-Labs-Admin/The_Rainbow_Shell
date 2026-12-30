extends Control
## Exploração no tema Rebirth, com o jogador parado: a equipe (vida e magia) embaixo à direita e o botão do menu embaixo
## à esquerda. O motor só manda os registros 8 do TUI1 enquanto ninguém anda e o menu poderia abrir; aqui eles aparecem
## devagar e somem depressa. Camada à parte: enquanto esmaece, o resto da interface não é redesenhado.
const D = preload("res://rebirth/design.gd")
const Combate = preload("res://rebirth/combate.gd")
const SURGE := 0.35              # segundos
const SOME := 0.15
const CARTAO := Vector2(80.0, 11.0)     # em pixels do jogo
const VAO := 1.4
const AZUL := Color(0.30, 0.36, 0.82, 0.86)
const VIDRO := Color(0.10, 0.08, 0.08, 0.58)
const AMARELO := Color("#F4E14A")
const ROTULO := Color(0.86, 0.88, 0.94, 0.78)
const FRACO := Color("#F04A46")
const PERDIDO := Color(0.42, 0.03, 0.05, 0.92)
const NOME := 5.0                # a letra dos nomes, e a da palavra do botão
const MARGEM := 8.0
const BASE := 205.0              # o padrão num quadro de 224: a linha de baixo dos dois lados
const RECUO := 19.0              # 224 - 205: distância da base até a borda de baixo. O mundo tem 240 linhas (não 224), então a
                                 # base acompanha a altura do quadro -- senão a HUD fica mais pra cima no worldmap

var equipe: Array = []           # {nome, hp, hp_max, mp, mp_max}, na ordem do jogo
var botao := ""
var visivel := false             # o que o motor pediu; modulate.a corre atrás
var linha := BASE                # onde fica o fio do botão: sobe se houver um nome de lugar embaixo
var _linha_alvo := BASE
var _s := Vector2.ONE
var _largura := 256.0
var _altura := 224.0             # a altura do quadro atual (224 no campo, 240 no worldmap): de onde sai a base da HUD
var _fonte: Font
var _texto := 1.0

func _init() -> void:
	name = "CampoRebirth"
	mouse_filter = Control.MOUSE_FILTER_IGNORE
	modulate.a = 0.0
	visible = false
	set_process(false)

static func ler(recs: Array) -> Array:
	var out: Array = []
	for r in recs:
		if int(r["t"]) != 8 or int(r["a"]) > 2 or int(r["v2"]) < 1: continue
		out.append({"nome": String(r["txt"]), "hp": int(r["v1"]), "hp_max": int(r["v2"]), "mp": maxi(int(r["x"]), 0), "mp_max": maxi(int(r["y"]), 0)})
	return out

## O botão do menu fica na base. Se um painel do canto de baixo à esquerda (o placard do ano "1000 d.C.", o nome de um
## lugar) encostaria nele, o botão DESCE para logo abaixo do painel -- assim o painel fica acima do botão, como o produtor
## pediu. Se não couber embaixo (o painel vai até o fundo), aí sim o botão sobe para cima dele, para não se sobrepor.
const ALTURA_DICA := 11.0        # a altura da faixa do botão, em pixels do jogo (o mesmo CARTAO.y)
static func linha_livre(recs: Array, largura: float, base_y := BASE) -> float:
	var y := base_y
	var fundo := base_y + RECUO - 1.0            # ~a última linha do quadro
	for r in recs:
		if int(r["t"]) != 1 or int(r["a"]) == 1 or float(r["x"]) >= largura * 0.4: continue
		var baixo := float(r["y"]) + maxf(float(r["h"]), 0.0)
		if baixo <= base_y - ALTURA_DICA: continue            # o painel está todo acima do botão: não encosta
		var abaixo := baixo + ALTURA_DICA                     # o botão logo abaixo do painel (o painel acima)
		if abaixo <= fundo: y = maxf(y, abaixo)               # cabe embaixo
		else: y = minf(y, float(r["y"]) - 6.0)                # não cabe: sobe o botão para cima do painel
	return y

## A linha de base dos dois lados: uma distância fixa da borda de baixo do quadro, para não subir quando o mundo tem 240 linhas.
func _base() -> float:
	return _altura - RECUO

func mostrar(quadro: Dictionary, tamanho: Vector2, fonte: Font, texto: float) -> void:
	var recs: Array = quadro.get("recs", [])
	var nova := ler(recs)
	var s := tamanho / Vector2(float(quadro["w"]), float(quadro["h"]))
	visivel = not nova.is_empty()
	if visivel:
		var alt := float(quadro["h"])
		if nova != equipe or s != _s or fonte != _fonte or texto != _texto or _largura != float(quadro["w"]) or _altura != alt: queue_redraw()
		_altura = alt
		_linha_alvo = linha_livre(recs, float(quadro["w"]), _base())
		if modulate.a <= 0.0: linha = _linha_alvo
		equipe = nova
		_s = s
		_fonte = fonte
		_texto = texto
		_largura = float(quadro["w"])
	if visivel or modulate.a > 0.0: set_process(true)

func esconder() -> void:
	visivel = false
	modulate.a = 0.0
	set_process(false)

func definir_botao(nome: String) -> void:
	if nome == botao: return
	botao = nome
	queue_redraw()

func _process(dt: float) -> void:
	modulate.a = move_toward(modulate.a, 1.0 if visivel else 0.0, dt / (SURGE if visivel else SOME))
	visible = modulate.a > 0.0
	if linha != _linha_alvo:
		linha = move_toward(linha, _linha_alvo, dt * 90.0)
		queue_redraw()
	if modulate.a == (1.0 if visivel else 0.0) and linha == _linha_alvo: set_process(false)

func _draw() -> void:
	if _fonte == null or equipe.is_empty(): return
	_equipe()
	if not botao.is_empty(): _dica()

## Cartões retos e alinhados, um sob o outro; o do primeiro é azul, com um canto amarelo. Medidas em pixels do jogo.
func _equipe() -> void:
	var u := _s.y
	var x := _largura - MARGEM - CARTAO.x
	var fim := maxf(u * 0.3, 1.0)
	for i in equipe.size():
		var m: Dictionary = equipe[i]
		var o := Vector2(x, _base() - CARTAO.y - (equipe.size() - 1 - i) * (CARTAO.y + VAO))
		var caido: bool = m["hp"] == 0
		var fraco: bool = m["hp"] <= m["hp_max"] >> 3
		draw_rect(Rect2(o * _s, CARTAO * _s), AZUL if i == 0 else VIDRO)
		if i == 0: draw_colored_polygon(PackedVector2Array([o * _s, o * _s + Vector2(u * 1.7, 0), o * _s + Vector2(0, u * 1.7)]), AMARELO)
		_letra(o + Vector2(3.6, 6.4), 31.0, m["nome"], NOME, D.SILVER if caido else D.PEARL, false)
		_letra(o + Vector2(35.6, 6.4), 5.6, "HP", 3.5, ROTULO, false)
		_letra(o + Vector2(41.0, 6.4), 13.8, str(m["hp"]), 5.7, FRACO if fraco else D.PEARL, true)
		_letra(o + Vector2(58.6, 6.4), 6.0, "MP", 3.5, ROTULO, false)
		_letra(o + Vector2(64.6, 6.4), 11.2, str(m["mp"]), 5.4, D.PEARL, true)
		_barra(Rect2((o + Vector2(3.6, 7.6)) * _s, Vector2(51.2, 1.1) * _s), float(m["hp"]) / m["hp_max"], [Color("#A9E3B8"), Color("#D3F5DC")], fim)
		_barra(Rect2((o + Vector2(58.6, 7.6)) * _s, Vector2(17.2, 1.1) * _s), float(m["mp"]) / maxf(m["mp_max"], 1.0), [Color("#C3A6E6"), Color("#E2D0F7")], fim)

## Cheio claro, o que falta em vermelho escuro e um risco branco no fim.
func _barra(r: Rect2, k: float, cores: Array, fim: float) -> void:
	draw_rect(r, PERDIDO)
	k = clampf(k, 0.0, 1.0)
	if k > 0.0: Combate._faixa(self, Rect2(r.position, Vector2(r.size.x * k, r.size.y)), cores)
	draw_rect(Rect2(r.end.x - fim, r.position.y, fim, r.size.y), D.PEARL)

## `p` = começo da linha de base; a letra encolhe até caber em `larg`.
func _letra(p: Vector2, larg: float, txt: String, tam: float, cor: Color, direita: bool) -> void:
	var t := maxi(roundi(tam * _s.y * _texto), 1)
	var w := _fonte.get_string_size(txt, HORIZONTAL_ALIGNMENT_LEFT, -1, t).x
	if w > larg * _s.x:
		t = maxi(floori(t * larg * _s.x / w), 1)
		w = _fonte.get_string_size(txt, HORIZONTAL_ALIGNMENT_LEFT, -1, t).x
	var o := p * _s
	if direita: o.x += larg * _s.x - w
	draw_string_outline(_fonte, o, txt, HORIZONTAL_ALIGNMENT_LEFT, -1, t, maxi(roundi(_s.y * 0.7), 1), Color(0, 0, 0, 0.55))
	draw_string(_fonte, o, txt, HORIZONTAL_ALIGNMENT_LEFT, -1, t, cor)

## Três pontos, o botão, a palavra e um fio que esmaece, começando num losango. A faixa tem a altura de um cartão.
func _dica() -> void:
	var u := _s.y * CARTAO.y / 13.0
	var o := Vector2(MARGEM * _s.x, linha * _s.y)
	var fio := maxf(u * 0.3, 1.0)
	Combate._faixa(self, Rect2(o - Vector2(0, 13.0 * u), Vector2(74.0, 13.0) * u), [Color(0, 0, 0, 0.42), Color(0, 0, 0, 0.30), Color(0, 0, 0, 0)])
	D.draw_fade_line(self, o, 74.0 * u, fio, Color(D.PEARL, 0.9))
	Combate._losango(self, o, u * 1.5, D.PEARL)
	Combate._losango(self, o, u * 0.8, Color(0.05, 0.06, 0.08))
	for i in 3: Combate._losango(self, o + Vector2(4.0, -9.4 + i * 2.9) * u, u * (1.0 if i == 1 else 0.7), Color(D.PEARL, 1.0 if i == 1 else 0.6))
	var t := maxi(roundi(5.4 * u), 1)
	var w := _fonte.get_string_size(botao, HORIZONTAL_ALIGNMENT_LEFT, -1, t).x
	var raio := 4.3 * u
	var meio := maxf(w + 4.0 * u - raio * 2.0, 0.0)      # nome comprido ("Backspace"): o círculo vira cápsula
	var c := o + Vector2(8.0 * u + raio, -6.5 * u)
	for f in [[raio, Color(D.PEARL, 0.9)], [raio - maxf(u * 0.5, 1.0), Color(0.05, 0.06, 0.08)]]:
		draw_circle(c, f[0], f[1], true, -1.0, true)
		if meio > 0.0:
			draw_circle(c + Vector2(meio, 0), f[0], f[1], true, -1.0, true)
			draw_rect(Rect2(c - Vector2(0, f[0]), Vector2(meio, f[0] * 2.0)), f[1])
	draw_string(_fonte, c + Vector2((meio - w) * 0.5, t * 0.36), botao, HORIZONTAL_ALIGNMENT_LEFT, -1, t, D.PEARL)
	var tm := maxi(roundi(NOME * _s.y * _texto), 1)
	var p := c + Vector2(meio + raio + 3.0 * u, tm * 0.36)
	draw_string_outline(_fonte, p, "Menu", HORIZONTAL_ALIGNMENT_LEFT, -1, tm, maxi(roundi(u * 0.7), 1), Color(0, 0, 0, 0.55))
	draw_string(_fonte, p, "Menu", HORIZONTAL_ALIGNMENT_LEFT, -1, tm, D.PEARL)
