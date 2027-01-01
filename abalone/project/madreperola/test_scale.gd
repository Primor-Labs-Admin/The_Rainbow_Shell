extends SceneTree
const U = preload("res://ui_abalone.gd")
var ui: Control
var failures := 0
var checks := 0
func _initialize() -> void:
	_run.call_deferred()
func ck(ok: bool, why: String) -> void:
	checks += 1
	if not ok:
		failures += 1
		printerr("FAIL: " + why)
func shot() -> Image:
	await process_frame
	await RenderingServer.frame_post_draw
	await RenderingServer.frame_post_draw
	return root.get_texture().get_image()
func _run() -> void:
	var fixtures := OS.get_environment("MADRE_FIXTURES")
	var dest := OS.get_environment("MADRE_CAPTURES")
	if DisplayServer.get_name() == "headless" or fixtures.is_empty() or dest.is_empty():
		quit(2)
		return
	DirAccess.make_dir_recursive_absolute(dest)
	var frame := TextureRect.new()
	frame.expand_mode = TextureRect.EXPAND_IGNORE_SIZE
	frame.stretch_mode = TextureRect.STRETCH_SCALE
	root.add_child(frame)
	frame.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	ui = U.new()
	ui.instalar(frame)
	var changed := 0
	var coverage: Dictionary = {}
	for dims in [Vector2i(960,720),Vector2i(1280,720),Vector2i(1280,800),Vector2i(1680,720)]:
		root.size = dims
		for page in ["inventario","equipamento","tecnicas","loja","formacao","salvar"]:
			ui.atual = U.ler(FileAccess.get_file_as_bytes(fixtures.path_join(page+".ui")))
			ck(ui.valido(), "fixture "+page)
			var original: Dictionary = ui.atual.duplicate(true)
			ui._redesenhar()
			for theme in ["abalone","madreperola"]:
				ui.aplicar_tema(theme)
				ui.aplicar_escala_texto(1.0)
				var a: Image = await shot()
				var pair := Image.create(dims.x*3,dims.y,false,a.get_format())
				pair.blit_rect(a,Rect2i(Vector2i.ZERO,dims),Vector2i.ZERO)
				for i in [1,2]:
					var before: int = ui.escala_ampliacoes
					ui.aplicar_escala_texto(1.15 if i==1 else 1.25)
					var b: Image = await shot()
					var grew: bool = ui.escala_ampliacoes > before
					var key := "%s/%dx%d/%d" % [theme,dims.x,dims.y,i]
					if grew and b.get_data()!=a.get_data(): coverage[key] = true
					print("SCALE ",page," ",key," growth=",ui.escala_ampliacoes-before," pixels_changed=",b.get_data()!=a.get_data())
					ck(b.get_size()==dims,"dimensions")
					if b.get_data()!=a.get_data(): changed += 1
					pair.blit_rect(b,Rect2i(Vector2i.ZERO,dims),Vector2i(i*dims.x,0))
					ck(intacto(ui.atual, original),"records unchanged")
				ui.aplicar_escala_texto(1.0)
				var back: Image = await shot()
				ck(back.get_data()==a.get_data(),"pixel reversal")
				ck(pair.save_png(dest.path_join("%s_%s_%dx%d.png" % [page,theme,dims.x,dims.y]))==OK,"capture")
	ck(changed>0,"negative control: scaling changes actual pixels")
	ck(coverage.size()==16,"actual growth and changed pixels for both scales, themes and all ratios")
	ui.aplicar_escala_texto(9.0)
	ck(ui.escala_texto==1.0,"invalid scale fallback")
	frame.queue_free()
	await process_frame
	print("R11 scale checks=",checks," failures=",failures," changed=",changed)
	quit(0 if failures==0 else 1)

## Tudo o que foi lido do motor continua igual. O desenho pode acrescentar medidas dele ao registro; mudar o que veio, não.
func intacto(agora, lido) -> bool:
	if lido is Dictionary:
		return agora is Dictionary and lido.keys().all(func(k): return agora.has(k) and intacto(agora[k], lido[k]))
	if lido is Array:
		return agora is Array and agora.size() == lido.size() and range(lido.size()).all(func(i): return intacto(agora[i], lido[i]))
	return agora == lido
