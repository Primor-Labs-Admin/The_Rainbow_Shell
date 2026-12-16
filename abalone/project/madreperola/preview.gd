extends Control
## Isolated original fixture. No ROM, saves, mods or game process.
const DS = preload("res://madreperola/design.gd")

class Ornament extends Control:
	func _ready() -> void:
		mouse_filter = Control.MOUSE_FILTER_IGNORE
		resized.connect(queue_redraw)
	func _draw() -> void:
		DS.draw_frame(self, Rect2(Vector2.ZERO, size))

class Samples extends Control:
	func _ready() -> void:
		custom_minimum_size = Vector2(220, 96)
		mouse_filter = Control.MOUSE_FILTER_IGNORE
		resized.connect(queue_redraw)
	func _draw() -> void:
		var w := minf(size.x - 96.0, 280.0)
		DS.draw_target(self, Rect2(Vector2(size.x - 60.0, 22), Vector2(46, 46)))
		DS.draw_gauge(self, Rect2(0, 5, w, 14), 70, 100, "hp")
		DS.draw_gauge(self, Rect2(0, 31, w, 14), 35, 100, "mp")
		DS.draw_gauge(self, Rect2(0, 57, w, 14), 95, 100, "atb")

func _ready() -> void:
	theme = DS.make_theme()
	var bg := ColorRect.new()
	bg.color = DS.OBSIDIAN
	bg.mouse_filter = Control.MOUSE_FILTER_IGNORE
	add_child(bg)
	bg.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	var margin := MarginContainer.new()
	add_child(margin)
	margin.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	for side in ["left", "right", "top", "bottom"]:
		margin.add_theme_constant_override("margin_" + side, 28)
	var panel := PanelContainer.new()
	margin.add_child(panel)
	var col := VBoxContainer.new()
	col.add_theme_constant_override("separation", 12)
	panel.add_child(col)
	var heading := Label.new()
	heading.text = "Madrepérola"
	heading.theme_type_variation = &"MadreHeading"
	col.add_child(heading)
	var subtitle := Label.new()
	subtitle.text = "The Rainbow Shell · laboratório visual / visual lab"
	col.add_child(subtitle)
	for item in [["Continuar / Continue", "play"], ["Inventário / Inventory", "item"], ["Configurações / Settings", "settings"]]:
		var b := Button.new()
		b.text = item[0]
		b.icon = DS.icon_texture(item[1], 28)
		b.alignment = HORIZONTAL_ALIGNMENT_LEFT
		col.add_child(b)
		if item[1] == "play":
			b.grab_focus.call_deferred()
	var blocked := Button.new()
	blocked.text = "Indisponível / Unavailable"
	blocked.disabled = true
	blocked.icon = DS.icon_texture("lock", 24, DS.SILVER)
	col.add_child(blocked)
	var samples := Samples.new()
	col.add_child(samples)
	var ornament := Ornament.new()
	# Overlay belongs to the preview root, not to the PanelContainer layout.
	add_child(ornament)
	ornament.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	ornament.offset_left = 28
	ornament.offset_right = -28
	ornament.offset_top = 28
	ornament.offset_bottom = -28
