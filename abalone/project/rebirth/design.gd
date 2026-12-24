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
