extends RefCounted
## Tema Rebirth: vidro escuro, letras brancas, linhas finas que esmaecem e realce verde-água. Mesma API de
## madreperola/design.gd (temas.gd escolhe um dos dois). Desenho próprio, nenhuma arte de outro jogo.
const Madre = preload("res://madreperola/design.gd")
const ID := "rebirth"
const OBSIDIAN := Color("#0A0F16")
const ABYSS := Color("#17303C")
const BRONZE := Color("#54707E")
const GOLD := Color("#8FE6DC")
const JADE := Color("#4FD6A5")
const VIOLET := Color("#6FA6E0")
const PEARL := Color("#F7FAFB")
const SILVER := Color("#AEBBC3")
const WARNING := Color("#FF9A9A")
static var _fundo: Texture2D
static var _fundos_menu := {}                 # nome do arquivo -> Texture2D (ou null, se não existe), em cache

## Arte de fundo do menu do jogo. `cena` escolhe o cenário (""=padrão, "equip"=Equipar): fundos/menu_rebirth[_cena][_ultrawide].*
## (user:// troca a do pacote). Procura, em ordem: cena+ultrawide, cena 16:9, padrão+ultrawide, padrão 16:9. Sem arquivo, null.
static func menu_fundo_texture(ultrawide: bool = false, cena: String = "") -> Texture2D:
	var base := "menu_rebirth" + ("_" + cena if cena != "" else "")
	var nomes := ([base + "_ultrawide"] if ultrawide else []) + [base]
	if cena != "":
		nomes += (["menu_rebirth_ultrawide"] if ultrawide else []) + ["menu_rebirth"]
	for nome in nomes:
		if not _fundos_menu.has(nome):
			_fundos_menu[nome] = _carregar_fundo_menu(nome)
		if _fundos_menu[nome] != null:
			return _fundos_menu[nome]
	return null

static func _carregar_fundo_menu(nome: String) -> Texture2D:
	for raiz in ["user://", "res://"]:
		for ext in ["jpg", "png"]:
			var rel: String = "fundos/%s.%s" % [nome, ext]
			if FileAccess.file_exists(raiz + rel):
				var im := Image.new()
				var bytes := FileAccess.get_file_as_bytes(raiz + rel)
				if (im.load_jpg_from_buffer(bytes) if ext == "jpg" else im.load_png_from_buffer(bytes)) == OK:
					return ImageTexture.create_from_image(im)
	return null

static func heading_font() -> Font:
	return ThemeDB.fallback_font

static func nacre_texture() -> Texture2D:
	if _fundo == null:
		var g := Gradient.new()
		g.offsets = PackedFloat32Array([0.0, 0.55, 1.0])
		g.colors = PackedColorArray([Color("#14303A"), OBSIDIAN, Color("#0E1A2A")])
		var t := GradientTexture2D.new()
		t.gradient = g
		t.fill_from = Vector2(0, 0)
		t.fill_to = Vector2(1, 1)
		t.width = 256
		t.height = 256
		_fundo = t
	return _fundo

static func sheen(phase: float, reduced: bool) -> Color:
	return GOLD.lerp(PEARL, 0.0 if reduced else 0.35 * (0.5 + 0.5 * sin(TAU * phase)))

static func box_style(bg: Color, edge: Color, thickness: int = 1, compact: bool = false) -> StyleBoxFlat:
	return Madre.box_style(bg, edge, thickness, compact)

static func panel_style(compact: bool = false, opacity: float = 1.0) -> StyleBoxFlat:
	return box_style(Color(OBSIDIAN, clampf(opacity, 0.0, 1.0)), BRONZE, 1, compact)

static func icon_texture(id: String, pixels: int = 32, color: Color = PEARL) -> Texture2D:
	return Madre.icon_texture(id, pixels, color)

## Linha horizontal cheia à esquerda que esmaece até sumir à direita.
static func draw_fade_line(c: CanvasItem, from: Vector2, width: float, thickness: float, color: Color) -> void:
	c.draw_polyline_colors(PackedVector2Array([from, from + Vector2(width * 0.35, 0), from + Vector2(width, 0)]),
		PackedColorArray([color, color, Color(color, 0.0)]), thickness, true)

## Moldura: um fio que esmaece em cima (da esquerda) e outro embaixo (da direita).
static func draw_frame(c: CanvasItem, r: Rect2, _compact: bool = false) -> void:
	if r.size.x < 16.0 or r.size.y < 16.0:
		return
	var i := r.grow(-1.0)
	draw_fade_line(c, i.position, i.size.x, 2.0, Color(PEARL, 0.85))
	c.draw_polyline_colors(PackedVector2Array([i.end, i.end - Vector2(i.size.x * 0.35, 0), i.end - Vector2(i.size.x, 0)]),
		PackedColorArray([Color(GOLD, 0.7), Color(GOLD, 0.7), Color(GOLD, 0.0)]), 2.0, true)

## Alvo da luta: os quatro cantos do Madrepérola na cor pedida.
static func draw_target(c: CanvasItem, r: Rect2, color: Color = GOLD) -> void:
	Madre.draw_target(c, r, color)
