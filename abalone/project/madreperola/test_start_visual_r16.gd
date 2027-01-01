extends SceneTree
# Actual Godot launcher UI; all saves and engine process are synthetic.
class Host extends "res://launcher_nativo.gd":
	var requests: Array = []
	func _check_play_ready() -> void:
		play_ready=true
	func _play(original: bool = false, recovery: bool = false, boot_pick: String = "", boot_sha: String = "", retried_preparation: bool = false) -> void:
		requests.append([original,recovery,boot_pick,boot_sha,retried_preparation])
var checks:=0
var failures:=0
var capture_dir: String
func ck(ok: bool, label: String) -> void:
	checks+=1
	if not ok:
		failures+=1
		printerr("FAIL: "+label)
func _initialize() -> void:
	call_deferred("run")
func put(path: String, bytes: PackedByteArray) -> void:
	var f:=FileAccess.open(path,FileAccess.WRITE)
	f.store_buffer(bytes)
	f.close()
func fixture(n: int) -> PackedByteArray:
	var b:=PackedByteArray()
	b.resize(8192)
	b.fill(255)
	for i in range(0xa00): b[i]=0
	b[0x580]=0
	b[0x581]=1
	b[0x582]=0x80
	b[0x212]=n+5
	b[0x262]=6
	var sum:=0
	var carry:=0
	for y in range(0x9fe,-1,-2):
		var v:=sum+b.decode_u16(y)+carry
		carry=1 if v>65535 else 0
		sum=v&65535
	b.encode_u16(0x1ff0,sum)
	b.encode_u16(0x1ff8,0xe41b)
	for i in 4: b[0x1fe4+i]="TRSE".unicode_at(i)
	return b
func snap(h: Host, label: String) -> void:
	await process_frame
	await process_frame
	await RenderingServer.frame_post_draw
	var image:=root.get_texture().get_image()
	ck(image.save_png(capture_dir.path_join(label+".png"))==OK,"capture "+label)
	var panel: Control=h.embed_dialog.painel if h.embed_dialog!=null else h.start_pause_panel
	var rect:=panel.get_global_rect()
	var screen:=root.get_visible_rect()
	ck(screen.encloses(rect),"panel fits "+label+" "+str(rect)+" in "+str(screen))
func start_session(h: Host, d: String, n: int) -> void:
	var sess:=d.path_join("session-%d"%n)
	DirAccess.make_dir_recursive_absolute(sess)
	put(sess.path_join("paused"),"1".to_ascii_buffer())
	h.converter.session_dir=sess
	h.converter.embedded=true
	h.embed_active=false
	h.converter.pid_jogo=OS.create_process("sh",["-c","while [ ! -e \"$1/quit\" ]; do sleep 0.05; done","sh",sess])
	h._start_pause_show()
func choose(h: Host, n: int) -> void:
	if n==1: h.embed_dialog.confirmed.emit()
	else: h.embed_dialog.custom_action.emit(str(n))
func run() -> void:
	var d:=OS.get_environment("TRS_DADOS")
	capture_dir=OS.get_environment("R16_CAPTURES")
	if not d.begins_with("/tmp/trs-r16-") or DirAccess.dir_exists_absolute(d.path_join("saves")) or capture_dir.is_empty():
		quit(2);return
	DirAccess.make_dir_recursive_absolute(d)
	DirAccess.make_dir_recursive_absolute(capture_dir)
	var h:=Host.new()
	h.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	root.add_child(h)
	await process_frame
	h.tema_visual=OS.get_environment("R16_THEME")
	h.acess_escala=int(OS.get_environment("R16_SCALE"))
	ck(h.tema_visual in ["abalone","madreperola"] and h.acess_escala in [100,115,125],"matrix preference")
	h.menu.aplicar_tema(h.tema_visual)
	h._acess_aplicar()
	root.mode=Window.MODE_WINDOWED
	root.size=Vector2i(960,720)
	await process_frame
	# The ordinary exit confirmation must follow the selected visual theme too.
	h._embed_confirm_exit(false)
	ck(h.embed_dialog!=null,"exit confirmation opens")
	if h.tema_visual=="madreperola":
		ck(h.embed_dialog.get_meta("start_madre",false),"exit confirmation receives Madrepérola theme")
		# painel claro desde "Pausa e confirmações na Madrepérola: claras como o menu do Y"
		ck(h.embed_dialog.painel.get_theme_stylebox("panel").bg_color.is_equal_approx(Color(h.Menu.CL_FUNDO,0.97)),"exit confirmation uses the light Madrepérola panel")
	await snap(h,"exit-confirm")
	h.embed_dialog.canceled.emit()
	var folder:String=h.Converter.pasta_save(d)
	DirAccess.make_dir_recursive_absolute(folder)
	var base:=folder.path_join("ct_sram.srm")
	put(base,fixture(0))
	for n in range(1,4):
		var bytes:=fixture(n)
		put(h._estado_path(n),bytes)
		var req:=h._estado_request(n)
		ck(not req.is_empty(),"valid state %d"%n)
		var stamp:="15/12/2026 14:0%d"%n
		put(h._estado_path(n)+".date.slot0","TRSDATE1".to_ascii_buffer()+String(req["sha"]).hex_decode()+stamp.to_ascii_buffer())
		ck(h._estado_info(n)["quando"]==stamp,"date %d"%n)
	start_session(h,d,0)
	for dims in [Vector2i(960,720),Vector2i(1280,720),Vector2i(1280,800),Vector2i(1680,720)]:
		root.size=dims
		await process_frame
		var key:="%dx%d"%[dims.x,dims.y]
		h._start_pause_show()
		await snap(h,key+"-pause")
		ck(h.start_pause_buttons[1].get_theme_font_size("font_size")==roundi(22.0*h.acess_escala/100.0),"actual pause font")
		ck(h.start_pause_panel.get_meta("start_madre",false)== (h.tema_visual=="madreperola"),"actual theme")
		h.start_pause_buttons[1].pressed.emit()
		await snap(h,key+"-save")
		h.embed_dialog.canceled.emit()
		h.start_pause_buttons[6].pressed.emit()
		await snap(h,key+"-load")
		ck(h.embed_dialog.botoes[0].get_theme_font_size("font_size")==roundi(22.0*h.acess_escala/100.0),"actual modal font")
		h.embed_dialog.canceled.emit()
		for n in range(1,4):
			h.start_pause_buttons[6].pressed.emit()
			choose(h,n)
			ck(h.embed_dialog.title=="Carregar estado %d?"%n,"confirmation %d"%n)
			await snap(h,key+"-confirm-%d"%n)
			h.embed_dialog.canceled.emit()
	# Exercise each save marker and the same process handoff as the existing pause regression.
	for n in range(1,4):
		h.start_pause_buttons[1].pressed.emit()
		choose(h,n)
		h.embed_dialog.confirmed.emit()
		ck(FileAccess.file_exists(h.converter.session_dir.path_join(h._estado_marker(n))) and h.estado_pedido_slot==n,"save marker %d"%n)
		DirAccess.remove_absolute(h.converter.session_dir.path_join(h._estado_marker(n)))
		put(h.converter.session_dir.path_join("save-result"),"1".to_ascii_buffer())
		h._estado_tick()
		ck(h.estado_pedido.is_empty(),"save reply %d"%n)
		var req:=h._estado_request(n)
		h.start_pause_buttons[6].pressed.emit()
		choose(h,n)
		h.embed_dialog.confirmed.emit()
		ck(h.estado_carregar_pendente.get("pick","")==req["pick"],"pending load %d"%n)
		var deadline:=Time.get_ticks_msec()+3000
		while h.converter.pid_jogo>0 and Time.get_ticks_msec()<deadline:
			await create_timer(.02).timeout
		ck(h.requests.size()==n and h.requests.back()[2]==req["pick"] and h.requests.back()[3]==req["sha"],"handoff %d"%n)
		if n<3: start_session(h,d,n)
	ck(FileAccess.get_file_as_bytes(base)==fixture(0),"native bytes intact")
	for n in range(1,4): ck(h._estado_bytes(n)==fixture(n),"state bytes intact %d"%n)
	# Reversible theme/scale application without touching saved bytes.
	h.tema_visual="madreperola";h.acess_escala=125;h._start_pause_show()
	ck(h.start_pause_buttons[1].get_theme_font_size("font_size")==28 and h.start_pause_panel.get_meta("start_madre",false),"apply high contrast and scale")
	h.tema_visual="abalone";h.acess_escala=100;h._start_pause_show()
	ck(h.start_pause_buttons[1].get_theme_font_size("font_size")==22 and not h.start_pause_panel.get_meta("start_madre",false),"restore base theme and font")
	ck(h.start_pause_panel.get_theme_stylebox("panel").bg_color==Color("0b1a22"),"restore classic panel color")
	h.set_process(false)
	h.menu_music.stop()
	h.menu_music.stream=null
	h.queue_free()
	await process_frame
	await create_timer(0.2).timeout
	print("R16 START VISUAL: ",checks," checks, ",failures," failures")
	quit(1 if failures else 0)
