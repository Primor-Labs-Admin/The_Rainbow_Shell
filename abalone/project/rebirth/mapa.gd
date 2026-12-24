extends RefCounted
## Minimapa do tema Rebirth: um mostrador redondo com o jogador no centro e, ampliado, o mapa inteiro. Só mostra o que o
## registro 7 do TUI1 traz: as áreas já exploradas e a posição. O terreno vem do arquivo "world-map" da sessão, coberto
## por uma névoa onde o jogador ainda não foi: nada do que falta descobrir é revelado.
const D = preload("res://rebirth/design.gd")
const Combate = preload("res://rebirth/combate.gd")
const Menu = preload("res://rebirth/menu.gd")
const COLS := 48                 # o mundo tem 1536 x 1024 pontos e dá a volta nas bordas: 48 x 32 áreas de 32 pontos
const LINHAS := 32
const PASSO := 32.0
const ALCANCE := 9.0             # áreas do centro à borda do mostrador
const RAIO := 31.0               # em pixels do jogo
const MARGEM := 9.0
const JANELA := 24               # áreas recortadas em volta do jogador (cobre o mostrador com folga)
const SOLO := Color(0.92, 0.95, 1.0)
const FORA := Color(0.02, 0.05, 0.12)
const EXPLORADO := Color(0.36, 0.68, 0.98, 0.78)

const MAPA := Vector2i(384, 256) # o terreno: um ponto a cada 4 do mundo, 8 por área
const POR_AREA := 8
const NEVOA := 3                 # pontos da névoa por área
const VISTA := 3                 # áreas à volta de onde pisou: menos que a tela original mostra dali (4 x 3,5)

static var sessao := ""          # a pasta da sessão, dita pela interface
static var _terreno: Image
static var _terreno_id := 0      # a série do registro, 0 = nenhum
static var _terreno_de := ""
static var _solo: ImageTexture
static var _solo_chave := ""
static var _chave := ""
static var _textura: ImageTexture

## 384 letras hexadecimais, quatro áreas em cada, a primeira no bit mais alto. {} se não for isso.
static func ler(r: Dictionary) -> Dictionary:
	var txt := String(r.get("txt", ""))
	if txt.length() != COLS * LINHAS / 4 or not txt.is_valid_hex_number(): return {}
	if int(r["v1"]) >= COLS * 32 or int(r["v2"]) >= LINHAS * 32 or not int(r["a"]) in [1, 2]: return {}
	return {"txt": txt, "pos": Vector2(r["v1"], r["v2"]) / PASSO, "solo": int(r.get("b", 0)), "amplo": int(r["a"]) == 2}

static func visto(txt: String, x: int, y: int) -> bool:
	var i := posmod(y, LINHAS) * COLS + posmod(x, COLS)
	return (txt.substr(i >> 2, 1).hex_to_int() >> (3 - (i & 3))) & 1 == 1

## O terreno da série pedida; falso enquanto não houver um arquivo inteiro dela (aí as áreas aparecem em azul liso).
static func _carregar(serie: int) -> bool:
	if serie == 0 or sessao.is_empty(): return false
	if serie == _terreno_id and sessao == _terreno_de: return true
	var f := FileAccess.open(sessao.path_join("world-map"), FileAccess.READ)
	var total := MAPA.x * MAPA.y * 3
	if f == null or f.get_length() != 12 + total: return false
	var cab := f.get_buffer(12)
	if cab.slice(0, 4).get_string_from_ascii() != "TWM1" or cab.decode_u16(4) != MAPA.x or cab.decode_u16(6) != MAPA.y or cab[8] != serie: return false
	var rgb := f.get_buffer(total)
	if rgb.size() != total: return false
	_terreno = Image.create_from_data(MAPA.x, MAPA.y, false, Image.FORMAT_RGB8, rgb)
	_terreno_id = serie
	_terreno_de = sessao
	_solo_chave = ""
	return true

## `n` áreas do terreno a partir de `de`, dando a volta nas bordas do mundo.
static func _chao(de: Vector2i, n: Vector2i) -> Texture2D:
	var chave := "%d/%s/%s" % [_terreno_id, de, n]
	if chave == _solo_chave: return _solo
	var img := Image.create_empty(n.x * POR_AREA, n.y * POR_AREA, false, Image.FORMAT_RGB8)
	var o := Vector2i(posmod(de.x, COLS), posmod(de.y, LINHAS)) * POR_AREA
	for dy in [0, MAPA.y]:
		for dx in [0, MAPA.x]: img.blit_rect(_terreno, Rect2i(Vector2i.ZERO, MAPA), Vector2i(dx, dy) - o)
	_solo = ImageTexture.create_from_image(img)
	_solo_chave = chave
	return _solo

## As áreas vistas de perto (255), por linha: a trilha do registro e um círculo de VISTA à volta dela.
static func vistas(txt: String, de: Vector2i, n: Vector2i) -> PackedByteArray:
	var m := PackedByteArray()
	m.resize(n.x * n.y)
	for y in range(-VISTA, n.y + VISTA):
		for x in range(-VISTA, n.x + VISTA):
			if not visto(txt, de.x + x, de.y + y): continue
			for dy in range(maxi(-VISTA, -y), mini(VISTA, n.y - 1 - y) + 1):
				for dx in range(maxi(-VISTA, -x), mini(VISTA, n.x - 1 - x) + 1):
					if dx * dx + dy * dy <= VISTA * VISTA + 1: m[(y + dy) * n.x + x + dx] = 255
	return m

## A névoa sobre o terreno: cheia no que falta explorar, e só se abre já dentro do que foi visto.
static func _nevoa(txt: String, de: Vector2i, n: Vector2i) -> Texture2D:
	var chave := "n/%s/%s/%s" % [txt, de, n]
	if chave == _chave: return _textura
	var img := Image.create_from_data(n.x, n.y, false, Image.FORMAT_L8, vistas(txt, de, n))
	img.resize(n.x * NEVOA, n.y * NEVOA, Image.INTERPOLATE_BILINEAR)
	var b := img.get_data()
	var fora := PackedByteArray()
	fora.resize(b.size() * 2)
	for i in b.size():
		fora[i * 2] = 255
		fora[i * 2 + 1] = clampi((255 - b[i]) * 5 / 2, 0, 255)
	_textura = ImageTexture.create_from_image(Image.create_from_data(n.x * NEVOA, n.y * NEVOA, false, Image.FORMAT_LA8, fora))
	_chave = chave
	return _textura

## Recorte de `n` áreas a partir de `de`, com as bordas suavizadas. Só é refeito quando muda.
static func _recorte(txt: String, de: Vector2i, n: Vector2i) -> Texture2D:
	var chave := "%s/%s/%s" % [txt, de, n]
	if chave == _chave: return _textura
	var img := Image.create_empty(n.x, n.y, false, Image.FORMAT_RGBA8)
	for y in n.y:
		for x in n.x: img.set_pixel(x, y, Color(1, 1, 1, 1.0 if visto(txt, de.x + x, de.y + y) else 0.0))
	img.resize(n.x * 6, n.y * 6, Image.INTERPOLATE_CUBIC)
	_textura = ImageTexture.create_from_image(img)
	_chave = chave
	return _textura

static func desenhar(ci: CanvasItem, r: Dictionary, largura: float, s: Vector2, fonte: Font) -> void:
	var m := ler(r)
	if m.is_empty(): return
	if m["amplo"]: _amplo(ci, m, largura, s, fonte)
	else: _mostrador(ci, m, largura, s, fonte)

static func _mostrador(ci: CanvasItem, m: Dictionary, largura: float, s: Vector2, fonte: Font) -> void:
	var u := s.y
	var fio := maxf(u * 0.25, 1.0)
	var raio := RAIO * u
	var c := Vector2(largura * s.x - (RAIO + MARGEM) * u, (RAIO + MARGEM) * u)
	Menu.brilho(ci, Rect2(c - Vector2.ONE * raio * 1.5, Vector2.ONE * raio * 3.0), Color(0, 0.01, 0.04, 0.75))
	ci.draw_circle(c, raio, Color(0.015, 0.04, 0.10, 0.80), true, -1.0, true)
	var pos: Vector2 = m["pos"]
	var de := Vector2i(pos.floor()) - Vector2i.ONE * (JANELA / 2)
	var pts := PackedVector2Array()
	var uvs := PackedVector2Array()
	for i in 72:
		var v := Vector2.from_angle(TAU * i / 72.0)
		pts.append(c + v * raio * 0.90)
		uvs.append((pos - Vector2(de) + v * ALCANCE * 0.90) / float(JANELA))
	if _carregar(m["solo"]):
		ci.draw_polygon(pts, PackedColorArray([SOLO]), uvs, _chao(de, Vector2i.ONE * JANELA))
		ci.draw_polygon(pts, PackedColorArray([FORA]), uvs, _nevoa(m["txt"], de, Vector2i.ONE * JANELA))
	else: ci.draw_polygon(pts, PackedColorArray([EXPLORADO]), uvs, _recorte(m["txt"], de, Vector2i.ONE * JANELA))
	var grava := Color(0.75, 0.90, 1.0, 0.13)
	for k in [0.30, 0.60]: ci.draw_arc(c, raio * k, 0, TAU, 72, grava, fio, true)
	for a in 4: ci.draw_line(c + Vector2.from_angle(PI * 0.5 * a) * raio * 0.12, c + Vector2.from_angle(PI * 0.5 * a) * raio * 0.88, grava, fio, true)
	ci.draw_arc(c, raio * 0.95, 0, TAU, 96, Color(0.02, 0.05, 0.13, 0.88), raio * 0.10, true)      # o aro gravado
	for i in 60:
		var v := Vector2.from_angle(TAU * i / 60.0)
		ci.draw_line(c + v * raio * 0.915, c + v * raio * (0.985 if i % 5 == 0 else 0.95), Color(0.75, 0.90, 1.0, 0.65 if i % 5 == 0 else 0.30), fio, true)
	ci.draw_arc(c, raio, 0, TAU, 96, Color(0.78, 0.86, 1.0, 0.80), fio * 1.4, true)
	ci.draw_arc(c, raio * 0.90, 0, TAU, 96, Color(Combate.CIANO, 0.55), fio, true)
	var norte := c - Vector2(0, raio)
	Combate._losango(ci, norte, 5.2 * u, Color(0.02, 0.05, 0.13, 1.0))
	Combate._losango(ci, norte, 4.4 * u, Combate.AZUL_A)
	_letra(ci, fonte, norte, "N", 5.6 * u)
	_jogador(ci, c, u)

static func _amplo(ci: CanvasItem, m: Dictionary, largura: float, s: Vector2, fonte: Font) -> void:
	var u := s.y
	var fio := maxf(u * 0.25, 1.0)
	var lado := minf(224.0 * 0.66 / LINHAS, (largura - 28.0) / COLS) * u      # uma área na tela
	var t := Vector2(COLS, LINHAS) * lado
	var r := Rect2((Vector2(largura * s.x, 224.0 * u) - t) * 0.5 + Vector2(0, 5.0 * u), t)
	var fora := r.grow(4.0 * u)
	Combate._coluna(ci, fora, [Color(0.02, 0.06, 0.14, 0.90), Color(0.02, 0.05, 0.12, 0.86), Color(0.01, 0.03, 0.08, 0.92)])
	var tudo := Vector2i(COLS, LINHAS)
	if _carregar(m["solo"]):
		ci.draw_texture_rect(_chao(Vector2i.ZERO, tudo), r, false, SOLO)
		ci.draw_texture_rect(_nevoa(m["txt"], Vector2i.ZERO, tudo), r, false, FORA)
	else: ci.draw_texture_rect(_recorte(m["txt"], Vector2i.ZERO, tudo), r, false, EXPLORADO)
	for i in range(1, 6): ci.draw_line(r.position + Vector2(t.x * i / 6.0, 0), Vector2(r.position.x + t.x * i / 6.0, r.end.y), Color(0.75, 0.90, 1.0, 0.09), fio, true)
	for i in range(1, 4): ci.draw_line(r.position + Vector2(0, t.y * i / 4.0), Vector2(r.end.x, r.position.y + t.y * i / 4.0), Color(0.75, 0.90, 1.0, 0.09), fio, true)
	ci.draw_rect(fora, Color(0.85, 0.93, 1.0, 0.42), false, fio, true)
	D.draw_frame(ci, fora)
	var tag := Rect2(Vector2(fora.position.x, fora.position.y - 15.0 * u), Vector2(92.0, 12.0) * u)
	Menu.painel(ci, tag, 5, u)
	_letra(ci, fonte, tag.get_center(), ci.tr("Áreas exploradas"), 7.6 * u)
	_jogador(ci, r.position + (m["pos"] as Vector2) * lado, u)

static func _jogador(ci: CanvasItem, c: Vector2, u: float) -> void:
	Menu.brilho(ci, Rect2(c - Vector2.ONE * 9.0 * u, Vector2.ONE * 18.0 * u), Color(0.35, 0.80, 1.0, 0.75))
	Combate._losango(ci, c, 3.9 * u, Color(0.02, 0.06, 0.16, 0.95))
	Combate._losango(ci, c, 2.8 * u, Color.WHITE)

static func _letra(ci: CanvasItem, fonte: Font, c: Vector2, txt: String, tam_: float) -> void:
	var tam := maxi(roundi(tam_), 6)
	var l := fonte.get_string_size(txt, HORIZONTAL_ALIGNMENT_LEFT, -1, tam).x
	ci.draw_string(fonte, Vector2(c.x - l * 0.5, c.y + tam * 0.36), txt, HORIZONTAL_ALIGNMENT_LEFT, -1, tam, Color.WHITE)
