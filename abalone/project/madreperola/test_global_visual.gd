extends SceneTree
# Actual host controls on a synthetic session, no ROM or private saves.
var failures:=0
var checks:=0
var dest: String
func ck(ok: bool,label_: String) -> void:
	checks+=1
	if not ok:
		failures+=1
		printerr("FAIL: "+label_)
func _initialize() -> void:
	call_deferred("run")
func shot() -> Image:
	await process_frame
	await process_frame
	await RenderingServer.frame_post_draw
	return root.get_texture().get_image()
func pair(h: Control,label_: String,dims: Vector2i) -> void:
	h.tema_visual="abalone"
	h._tema_aplicar_global()
	var a: Image=await shot()
	h.tema_visual="madreperola"
	h._tema_aplicar_global()
	var b: Image=await shot()
	ck(a.get_size()==dims and b.get_size()==dims,"size "+label_)
	if a.get_size()!=dims or b.get_size()!=dims: return
	ck(a.get_data()!=b.get_data(),"distinct "+label_)
	var p:=Image.create(dims.x*2,dims.y,false,a.get_format())
	p.blit_rect(a,Rect2i(Vector2i.ZERO,dims),Vector2i.ZERO)
	p.blit_rect(b,Rect2i(Vector2i.ZERO,dims),Vector2i(dims.x,0))
	ck(p.save_png(dest.path_join(label_+".png"))==OK,"capture "+label_)
func run() -> void:
	var d:=OS.get_environment("TRS_DADOS")
	dest=OS.get_environment("GLOBAL_CAPTURES")
	if not d.begins_with("/tmp/trs-ui-visual-") or dest.is_empty():
		quit(2);return
	var h=load("res://launcher_nativo.gd").new()
	h.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	root.add_child(h)
	await process_frame
	h.acess_reduzir=true
	root.mode=Window.MODE_WINDOWED
	for dims in [Vector2i(960,720),Vector2i(1280,720),Vector2i(1280,800),Vector2i(1680,720)]:
		root.size=dims
		await process_frame
		for scale_ in [100,115,125]:
			h.acess_escala=scale_
			h._acess_aplicar()
			var key:="%dx%d_%d"%[dims.x,dims.y,scale_]
			h._start_pause_show()
			h._embed_confirm_exit(false)
			if h.embed_dialog==null:
				quit(3);return
			await pair(h,"exit_"+key,dims)
			ck(root.get_visible_rect().encloses(h.embed_dialog.painel.get_global_rect()),"exit fits "+key)
			h.embed_dialog.canceled.emit()
			h.start_pause_panel.hide()
			var modal=h._modal_novo()
			modal.title="Recuperar salvamento"
			modal.dialog_text="O arquivo atual será preservado em uma cópia separada."
			modal.popup_centered()
			await pair(h,"recovery_"+key,dims)
			ck(root.get_visible_rect().encloses(modal.painel.get_global_rect()),"modal fits "+key)
			h._modal_fechar(modal)
			h.journal_panel.show_packet(PackedByteArray())
			await pair(h,"journal_"+key,dims)
			h.journal_panel.hide()
	h.set_process(false)
	h.menu_music.stop()
	h.menu_music.stream=null
	h.queue_free()
	await process_frame
	print("GLOBAL_VISUAL: ",checks," checks, ",failures," failures")
	quit(0 if failures==0 else 1)
