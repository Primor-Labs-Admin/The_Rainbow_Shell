extends SceneTree
var checks := 0
func _initialize() -> void:
	call_deferred("run")
func ck(ok: bool, message: String) -> bool:
	if not ok:
		printerr("FAIL: ",message)
		quit(1)
		return false
	checks += 1
	return true
func run() -> void:
	if not OS.get_environment("TRS_DADOS").begins_with("/tmp/"):
		quit(2)
		return
	var h=load("res://launcher.tscn").instantiate()
	root.add_child(h)
	await process_frame
	var m=h.menu
	var logo: TextureRect=m.estudio_logo
	if not ck(m.na_casa and logo.is_visible_in_tree(),"logo visible on home"): return
	if not ck(logo.texture != null and logo.texture.get_size()==Vector2(660,348),"original asset loaded"): return
	if not ck(logo.mouse_filter==Control.MOUSE_FILTER_IGNORE,"logo cannot capture input"): return
	if not ck(logo.stretch_mode==TextureRect.STRETCH_KEEP_ASPECT_CENTERED,"no stretching"): return
	if not ck(Rect2(Vector2.ZERO,Vector2(1280,720)).encloses(Rect2(logo.position,logo.size)),"logo within canvas"): return
	if not ck(not Rect2(logo.position,logo.size).intersects(Rect2(m.concha.position,m.concha.size)),"no collision with shell"): return
	if not ck(not Rect2(logo.position,logo.size).intersects(Rect2(m.casa_hero.position,m.casa_hero.size)),"no collision with title"): return
	root.mode=Window.MODE_WINDOWED
	await process_frame
	for resolution in [Vector2i(960,720),Vector2i(1280,720),Vector2i(1280,800),Vector2i(1680,720)]:
		root.size=resolution
		await process_frame
		if not ck(logo.is_visible_in_tree() and logo.size==Vector2(228,120),"layout "+str(resolution)): return
	m.aplicar_acessibilidade(true,1.25)
	if not ck(logo.is_visible_in_tree(),"accessibility preserves branding"): return
	m.definir_cena_visivel(true)
	if not ck(not logo.is_visible_in_tree(),"hidden over paused gameplay"): return
	m.definir_cena_visivel(false)
	if not ck(logo.is_visible_in_tree(),"visible after leaving game"): return
	m._casa_ativar(0)
	if not ck(not logo.is_visible_in_tree(),"not present over submenus"): return
	m.abrir_inicio()
	if not ck(logo.is_visible_in_tree(),"returns with main menu"): return
	root.size=Vector2i(1280,720)
	m.aplicar_acessibilidade(false,1.0)
	if DisplayServer.get_name()!="headless":
		await create_timer(0.5).timeout
		await RenderingServer.frame_post_draw
		var path=OS.get_environment("TRS_TEST_CAPTURE")
		if not path.is_empty(): root.get_texture().get_image().save_png(path)
	print("DEV05.12 branding: ",checks," checks passed")
	quit(0)
