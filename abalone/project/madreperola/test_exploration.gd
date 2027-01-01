extends SceneTree
const U=preload("res://ui_abalone.gd")
const DS=preload("res://madreperola/design.gd")
var checks:=0
var failures:=0
var frame: TextureRect
var ui: Control
var fixtures: String
var dest: String
func _initialize() -> void:
	_run.call_deferred()
func ck(ok: bool,msg: String) -> void:
	checks+=1
	if not ok:
		failures+=1
		printerr("FAIL: "+msg)
func shot() -> Image:
	await process_frame
	await process_frame
	await RenderingServer.frame_post_draw
	await RenderingServer.frame_post_draw
	return root.get_texture().get_image()
func _run() -> void:
	fixtures=OS.get_environment("MADRE_FIXTURES")
	dest=OS.get_environment("MADRE_CAPTURES")
	if DisplayServer.get_name()=="headless" or fixtures.is_empty() or dest.is_empty():
		quit(2)
		return
	create_timer(90.0).timeout.connect(func(): quit(3))
	DirAccess.make_dir_recursive_absolute(dest)
	frame=TextureRect.new()
	frame.expand_mode=TextureRect.EXPAND_IGNORE_SIZE
	frame.stretch_mode=TextureRect.STRETCH_SCALE
	root.add_child(frame)
	frame.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	var bg:=Image.load_from_file(fixtures.path_join("field.png"))
	if bg==null or bg.is_empty():
		quit(4)
		return
	frame.texture=ImageTexture.create_from_image(bg)
	ui=U.new()
	ui.instalar(frame)
	for dims in [Vector2i(960,720),Vector2i(1280,720),Vector2i(1280,800),Vector2i(1680,720)]:
		root.size=dims
		for page in ["dialog_pt","dialog_en","place","era","map_help","bare"]:
			var records:=U.ler(FileAccess.get_file_as_bytes(fixtures.path_join(page+".ui")))
			if records.is_empty():
				printerr("invalid fixture "+page)
				quit(5)
				return
			ui.atual=records
			ui._redesenhar()
			var before:=records.duplicate(true)
			var a: Image=await shot()
			ui.aplicar_tema("madreperola")
			ck(ui.madre_exploracao(),"scope "+page)
			var b: Image=await shot()
			ck(a.get_size()==dims and b.get_size()==dims,"dimensions "+page)
			ck(intacto(ui.atual, before),"records unchanged "+page)
			if page=="bare":
				ck(a.get_data()==b.get_data(),"no overlay when no records")
			else:
				ck(a.get_data()!=b.get_data(),"distinct theme "+page)
				# Far top-left of the scene is outside every fixture panel.
				ck(a.get_pixel(1,1)==b.get_pixel(1,1),"scene untouched "+page)
				var pair:=Image.create(dims.x*2,dims.y,false,a.get_format())
				pair.blit_rect(a,Rect2i(Vector2i.ZERO,dims),Vector2i.ZERO)
				pair.blit_rect(b,Rect2i(Vector2i.ZERO,dims),Vector2i(dims.x,0))
				ck(pair.save_png(dest.path_join("%s_%dx%d.png"%[page,dims.x,dims.y]))==OK,"capture "+page)
			ui.aplicar_tema("abalone")
			var c: Image=await shot()
			ck(c.get_data()==a.get_data(),"reversal "+page)
	ui.atual=U.ler(FileAccess.get_file_as_bytes(fixtures.path_join("fade.ui")))
	ui.aplicar_tema("madreperola")
	ui._redesenhar()
	await shot()
	ck(ui.modulate==Color(0,0,0,1) and ui.fundo.modulate==ui.modulate,"fade both layers")
	ui.limpar()
	ck(not ui.valido() and not ui.madre_exploracao(),"clear")
	frame.queue_free()
	await process_frame
	await process_frame
	print("MADRE_R06 checks=",checks," failures=",failures)
	quit(0 if checks>=120 and failures==0 else 1)

## Tudo o que foi lido do motor continua igual. O desenho pode acrescentar medidas dele ao registro; mudar o que veio, não.
func intacto(agora, lido) -> bool:
	if lido is Dictionary:
		return agora is Dictionary and lido.keys().all(func(k): return agora.has(k) and intacto(agora[k], lido[k]))
	if lido is Array:
		return agora is Array and agora.size() == lido.size() and range(lido.size()).all(func(i): return intacto(agora[i], lido[i]))
	return agora == lido
