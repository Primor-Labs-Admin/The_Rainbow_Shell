extends SceneTree
const DS = preload("res://madreperola/design.gd")
const Preview = preload("res://madreperola/preview.gd")
var failures := 0
var checks := 0

func _initialize() -> void:
	_run.call_deferred()

func check(ok: bool, message: String) -> void:
	checks += 1
	if not ok:
		failures += 1
		push_error(message)

func _run() -> void:
	check(DS.ID == "madreperola", "stable theme id")
	for bg in [DS.OBSIDIAN, DS.ABYSS]:
		for fg in [DS.PEARL, DS.SILVER, DS.GOLD]:
			check(DS.contrast(fg, bg) >= 4.5, "text contrast")
	check(DS.contrast(DS.PEARL, DS.PEARL) < 4.5, "contrast negative control")
	check(is_equal_approx(DS.panel_style(true, 0.5).bg_color.a, 0.5), "opacity")
	check(is_equal_approx(DS.panel_style(true, -1.0).bg_color.a, 0.0), "opacity clamp")
	var normal := DS.make_theme()
	var compact := DS.make_theme(true)
	var large := DS.make_theme(false, 1.5)
	check(normal.default_font_size > compact.default_font_size, "compact font")
	check(large.default_font_size > normal.default_font_size, "accessibility scale")
	var focus := normal.get_stylebox("focus", "Button") as StyleBoxFlat
	check(focus != null and not focus.draw_center and focus.border_color == DS.GOLD, "focus visible")
	check(normal.get_stylebox("disabled", "Button") != normal.get_stylebox("hover", "Button"), "state isolation")
	for id in DS.ICON_PATHS:
		var icon := DS.icon_texture(id, 32)
		check(icon != null and icon.get_width() == 32 and icon.get_height() == 32, "generated icon " + id)
		check(icon == DS.icon_texture(id, 32), "icon cache " + id)
	check(DS.icon_texture("unknown") == null, "unknown icon negative control")
	var p := Preview.new()
	root.add_child(p)
	p.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	await process_frame
	await process_frame
	check(p.theme != null and p.get_child_count() == 3, "isolated preview mounted")
	var args := OS.get_cmdline_user_args()
	if args.size() == 1 and args[0] == "--capture":
		if DisplayServer.get_name() == "headless":
			check(false, "capture requires graphical renderer")
		else:
			for s in [Vector2i(960, 720), Vector2i(1280, 720), Vector2i(1280, 800), Vector2i(1680, 720)]:
				root.size = s
				await process_frame
				await RenderingServer.frame_post_draw
				await RenderingServer.frame_post_draw
				var im := root.get_texture().get_image()
				check(im != null and not im.is_empty(), "viewport image")
				if im != null and not im.is_empty():
					check(im.get_size() == s, "capture dimensions")
					check(im.save_png("user://madreperola_%dx%d.png" % [s.x, s.y]) == OK, "capture write")
			print("CAPTURE_DIR=", OS.get_user_data_dir())
	print("MADREPEROLA checks=", checks, " failures=", failures)
	quit(0 if failures == 0 and checks > 20 else 1)
