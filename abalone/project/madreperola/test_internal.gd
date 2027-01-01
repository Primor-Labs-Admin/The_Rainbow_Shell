extends SceneTree
const U = preload("res://ui_abalone.gd")
const DS = preload("res://madreperola/design.gd")
var checks := 0
var failures := 0
var ui: Control
var frame: TextureRect
var fixtures := ""
var dest := ""

func _initialize() -> void:
	_run.call_deferred()

func ck(ok: bool, msg: String) -> void:
	checks += 1
	if not ok:
		failures += 1
		printerr("FAIL: " + msg)

func shot() -> Image:
	await process_frame
	await process_frame
	await RenderingServer.frame_post_draw
	await RenderingServer.frame_post_draw
	return root.get_texture().get_image()

func load_fixture(id: String) -> Dictionary:
	return U.ler(FileAccess.get_file_as_bytes(fixtures.path_join(id + ".ui")))

func show_fixture(id: String) -> void:
	ui.atual = load_fixture(id)
	ui._redesenhar()

func _run() -> void:
	fixtures = OS.get_environment("MADRE_FIXTURES")
	dest = OS.get_environment("MADRE_CAPTURES")
	if DisplayServer.get_name() == "headless" or fixtures.is_empty() or dest.is_empty():
		quit(2)
		return
	DirAccess.make_dir_recursive_absolute(dest)
	frame = TextureRect.new()
	frame.expand_mode = TextureRect.EXPAND_IGNORE_SIZE
	frame.stretch_mode = TextureRect.STRETCH_SCALE
	root.add_child(frame)
	frame.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	# Blank transparent synthetic TAF layer; existing fixture regression checks the real chroma-key pipeline.
	ui = U.new()
	ui.instalar(frame)
	ck(ui.tema_visual == "abalone", "default")
	for dims in [Vector2i(960,720), Vector2i(1280,720), Vector2i(1280,800), Vector2i(1680,720)]:
		root.size = dims
		for page in ["inventario","equipamento","tecnicas","loja","formacao","salvar"]:
			show_fixture(page)
			ck(ui.valido() and ui.tela() == U.TELA_MENU, "decoded " + page)
			var original: Dictionary = ui.atual.duplicate(true)
			var a: Image = await shot()
			ui.aplicar_tema("madreperola")
			ck(ui.madre_menu() and ui.cor_texto(0) == U.Y_CLARO[0] and ui.cor_texto(5) == U.Y_CLARO[5], "theme semantics")
			var b: Image = await shot()
			ck(a.get_size() == dims and b.get_size() == dims and a.get_data() != b.get_data(), "distinct frames " + page)
			ck(intacto(ui.atual, original), "records untouched " + page)
			var pair := Image.create(dims.x*2,dims.y,false,a.get_format())
			pair.blit_rect(a,Rect2i(Vector2i.ZERO,dims),Vector2i.ZERO)
			pair.blit_rect(b,Rect2i(Vector2i.ZERO,dims),Vector2i(dims.x,0))
			ck(pair.save_png(dest.path_join("%s_%dx%d.png" % [page,dims.x,dims.y])) == OK, "comparison")
			ui.aplicar_tema("abalone")
			var c: Image = await shot()
			ck(c.get_data() == a.get_data(), "pixel-exact reversal " + page)
	show_fixture("black")
	ui.aplicar_tema("madreperola")
	var black: Image = await shot()
	ck(ui.modulate == Color(0,0,0,1) and ui.fundo.modulate == ui.modulate, "fade both layers")
	ck(black.get_pixel(black.get_width()/2,black.get_height()/2).r < 0.01, "fade black pixel")
	ui.ligado = false
	ui._redesenhar()
	await shot()
	ck(not ui.valido(), "disabled respects TUI1 gate")
	ui.ligado = true
	ui.limpar()
	ck(not ui.valido() and not ui.madre_menu(), "invalid/empty no overlay")
	ui.aplicar_tema("invalid")
	ck(ui.tema_visual == "abalone", "unknown theme fallback")
	frame.queue_free()
	await process_frame
	await process_frame
	print("MADRE_R04 checks=",checks," failures=",failures)
	quit(0 if checks >= 148 and failures == 0 else 1)

## Tudo o que foi lido do motor continua igual. O desenho pode acrescentar medidas dele ao registro; mudar o que veio, não.
func intacto(agora, lido) -> bool:
	if lido is Dictionary:
		return agora is Dictionary and lido.keys().all(func(k): return agora.has(k) and intacto(agora[k], lido[k]))
	if lido is Array:
		return agora is Array and agora.size() == lido.size() and range(lido.size()).all(func(i): return intacto(agora[i], lido[i]))
	return agora == lido
