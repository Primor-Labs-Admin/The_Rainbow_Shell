extends RefCounted
## Madrepérola R02: primitives only; no mutation of Abalone, game state or input.
const ID := "madreperola"
const OBSIDIAN := Color("#10151E")
const ABYSS := Color("#202F42")
const BRONZE := Color("#9C784B")
const GOLD := Color("#D4B77C")
const JADE := Color("#60B5AB")
const VIOLET := Color("#897BAF")
const PEARL := Color("#E6DFD1")
const SILVER := Color("#A9B3C1")
const WARNING := Color("#FFAAAA")
const ICON_PATHS := {
	"play": "M9 5 L19 12 L9 19 Z",
	"back": "M19 12 H5 M5 12 L12 5 M5 12 L12 19",
	"item": "M9 3 H15 M10 3 V9 L6 14 Q4 20 12 21 Q20 20 18 14 L14 9 V3 M7 15 H17",
	"attack": "M5 19 L17 7 M14 4 L20 4 L20 10 M5 13 L11 19 M4 20 L7 17",
	"time": "M5 3 H19 M5 21 H19 M7 3 C7 8 8 9 12 12 C16 15 17 16 17 21 M17 3 C17 8 16 9 12 12 C8 15 7 16 7 21",
	"map": "M3 5 L9 3 L15 5 L21 3 V19 L15 21 L9 19 L3 21 Z M9 3 V19 M15 5 V21",
	"settings": "M3 6 H21 M3 12 H21 M3 18 H21 M8 3 V9 M16 9 V15 M10 15 V21",
	"save": "M4 3 H17 L21 7 V21 H3 V3 Z M7 3 V9 H16 V3 M7 21 V14 H17 V21",
	"target": "M3 8 V3 H8 M16 3 H21 V8 M21 16 V21 H16 M8 21 H3 V16 M12 8 V16 M8 12 H16",
	"diamond": "M12 3 L21 12 L12 21 L3 12 Z",
	"lock": "M6 10 H18 V21 H6 Z M8 10 V7 Q8 3 12 3 Q16 3 16 7 V10",
}
static var _icon_cache: Dictionary = {}
static var _heading: Font
static var _nacre: Texture2D
const HEADING_PATH := "res://madreperola/fonts/CrimsonPro.ttf"

static func heading_font() -> Font:
	if _heading == null:
		# Raw bytes work in the loose project, without editor imports.
		var raw := FileAccess.get_file_as_bytes(HEADING_PATH)
		if not raw.is_empty():
			var f := FontFile.new()
			f.data = raw
			if f.has_char(0x00E3) and f.has_char(0x00E7):
				_heading = f
		if _heading == null:
			_heading = ThemeDB.fallback_font
	return _heading

static func nacre_texture() -> Texture2D:
	if _nacre != null:
		return _nacre
	# Deterministic low-frequency nacre strata. Only one small texture per process.
	var im := Image.create(128,128,false,Image.FORMAT_RGB8)
	for y in 128:
		for x in 128:
			var p := Vector2(x,y)/127.0
			var wave := sin(TAU*(p.x*1.5+p.y*2.0+0.15*sin(p.x*TAU)))
			var band := pow(0.5+0.5*wave,6.0)
			var base := ABYSS.lerp(OBSIDIAN,clampf((p.x+p.y)*0.5,0.0,1.0))
			var tint := JADE.lerp(VIOLET,0.5+0.5*sin(p.x*TAU+p.y))
			im.set_pixel(x,y,base.lerp(tint,band*0.075))
	_nacre = ImageTexture.create_from_image(im)
	return _nacre

static func sheen(phase: float, reduced: bool) -> Color:
	var k := 0.0 if reduced else 0.5+0.5*sin(TAU*phase)
	return GOLD.lerp(PEARL,0.22*k)

static func box_style(bg: Color, edge: Color, thickness: int = 1, compact: bool = false) -> StyleBoxFlat:
	var s := StyleBoxFlat.new()
	s.bg_color = bg
	s.border_color = edge
	s.set_border_width_all(thickness)
	s.set_corner_radius_all(2 if compact else 4)
	s.anti_aliasing = true
	for side in [SIDE_LEFT, SIDE_RIGHT, SIDE_TOP, SIDE_BOTTOM]:
		s.set_content_margin(side, 6.0 if compact else 12.0)
	return s

static func panel_style(compact: bool = false, opacity: float = 1.0) -> StyleBoxFlat:
	return box_style(Color(OBSIDIAN, clampf(opacity, 0.0, 1.0)), BRONZE, 1, compact)

static func make_theme(compact: bool = false, text_scale: float = 1.0) -> Theme:
	var t := Theme.new()
	var scale := clampf(text_scale, 1.0, 1.5)
	t.default_font_size = roundi((16.0 if compact else 20.0) * scale)
	var title_font := heading_font()
	t.set_type_variation("MadreHeading", "Label")
	t.set_font("font", "MadreHeading", title_font)
	t.set_font_size("font_size", "MadreHeading", roundi((20.0 if compact else 30.0) * scale))
	t.set_color("font_color", "MadreHeading", GOLD)
	t.set_color("font_color", "Label", PEARL)
	t.set_stylebox("panel", "PanelContainer", panel_style(compact))
	t.set_stylebox("panel", "Panel", panel_style(compact))
	var normal := box_style(OBSIDIAN, Color(BRONZE, 0.5), 1, compact)
	var selected := box_style(ABYSS, GOLD, 2, compact)
	var pressed := box_style(Color("#353023"), GOLD, 2, compact)
	var disabled := box_style(OBSIDIAN, Color(BRONZE, 0.35), 1, compact)
	var focus := box_style(Color.TRANSPARENT, GOLD, 2, compact)
	focus.draw_center = false
	for kind in ["Button", "CheckButton", "OptionButton"]:
		for state in ["normal", "hover", "pressed", "hover_pressed", "disabled", "focus"]:
			var style: StyleBoxFlat = normal
			match state:
				"hover": style = selected
				"pressed", "hover_pressed": style = pressed
				"disabled": style = disabled
				"focus": style = focus
			t.set_stylebox(state, kind, style)
		for state in ["font_color", "font_hover_color", "font_pressed_color", "font_focus_color", "font_hover_pressed_color"]:
			t.set_color(state, kind, PEARL)
		t.set_color("font_disabled_color", kind, SILVER)
	t.set_stylebox("background", "ProgressBar", box_style(OBSIDIAN, BRONZE, 1, true))
	t.set_stylebox("fill", "ProgressBar", box_style(JADE, JADE, 0, true))
	t.set_color("font_color", "ProgressBar", PEARL)
	return t

static func icon_texture(id: String, pixels: int = 32, color: Color = PEARL) -> Texture2D:
	if not ICON_PATHS.has(id):
		return null
	var n := clampi(pixels, 16, 96)
	var key := "%s:%d:%s" % [id, n, color.to_html(true)]
	if _icon_cache.has(key):
		return _icon_cache[key]
	var svg := '<svg xmlns="http://www.w3.org/2000/svg" width="%d" height="%d" viewBox="0 0 24 24"><path d="%s" fill="none" stroke="#%s" stroke-opacity="%s" stroke-width="1.65" stroke-linecap="round" stroke-linejoin="round"/></svg>' % [n, n, ICON_PATHS[id], color.to_html(false), str(color.a)]
	var im := Image.new()
	if im.load_svg_from_string(svg) != OK:
		return null
	var tex := ImageTexture.create_from_image(im)
	# Bounded cache; callers retain referenced textures even after eviction.
	if _icon_cache.size() >= 128:
		_icon_cache.clear()
	_icon_cache[key] = tex
	return tex

static func draw_frame(c: CanvasItem, r: Rect2, compact: bool = false) -> void:
	if r.size.x < 16.0 or r.size.y < 16.0:
		return
	var inset := 2.0
	var inner := r.grow(-inset)
	c.draw_rect(inner, BRONZE, false, 1.0, true)
	var length := minf(10.0 if compact else 34.0, minf(inner.size.x, inner.size.y) * 0.23)
	var corners := [inner.position, Vector2(inner.end.x, inner.position.y), inner.end, Vector2(inner.position.x, inner.end.y)]
	var signs := [Vector2(1, 1), Vector2(-1, 1), Vector2(-1, -1), Vector2(1, -1)]
	for i in range(4):
		var p: Vector2 = corners[i]
		var s: Vector2 = signs[i]
		var a := p + Vector2(length * s.x, 0)
		var b := p + Vector2(0, length * s.y)
		var mid := p + s * length * 0.27
		c.draw_polyline_colors(PackedVector2Array([a, mid, b]), PackedColorArray([JADE, VIOLET, GOLD]), 2.0, true)
		if not compact:
			var etch := p + s * length * 0.14
			c.draw_polyline(PackedVector2Array([etch+Vector2(s.x*length*0.65,0),etch,etch+Vector2(0,s.y*length*0.65)]),Color(GOLD,0.38),1.0,true)
			var q := p + s * length * 0.45
			c.draw_colored_polygon(PackedVector2Array([q + Vector2(0, -3), q + Vector2(3, 0), q + Vector2(0, 3), q + Vector2(-3, 0)]), GOLD)

static func draw_target(c: CanvasItem, r: Rect2, color: Color = GOLD) -> void:
	if r.size.x < 8.0 or r.size.y < 8.0:
		return
	var l := minf(10.0, minf(r.size.x, r.size.y) * 0.25)
	for s in [Vector2(1, 1), Vector2(-1, 1), Vector2(-1, -1), Vector2(1, -1)]:
		var p := r.get_center() - Vector2(s.x * r.size.x, s.y * r.size.y) * 0.5
		c.draw_polyline(PackedVector2Array([p + Vector2(s.x * l, 0), p, p + Vector2(0, s.y * l)]), color, 2.0, true)

static func draw_gauge(c: CanvasItem, r: Rect2, value: float, maximum: float, kind: String) -> void:
	if r.size.x <= 4.0 or r.size.y <= 4.0:
		return
	var fraction := clampf(value / maximum, 0.0, 1.0) if maximum > 0.0 else 0.0
	var fill: Color = {"hp": JADE, "mp": VIOLET, "atb": GOLD}.get(kind, SILVER)
	c.draw_rect(r, OBSIDIAN)
	c.draw_rect(r, BRONZE, false, 1.0)
	var inside := r.grow(-2.0)
	inside.size.x *= fraction
	if fraction > 0.0:
		c.draw_rect(inside, fill)

static func luminance(c: Color) -> float:
	return 0.2126 * _linear(c.r) + 0.7152 * _linear(c.g) + 0.0722 * _linear(c.b)

static func _linear(v: float) -> float:
	return v / 12.92 if v <= 0.04045 else pow((v + 0.055) / 1.055, 2.4)

static func contrast(a: Color, b: Color) -> float:
	var x := luminance(a)
	var y := luminance(b)
	return (maxf(x, y) + 0.05) / (minf(x, y) + 0.05)
