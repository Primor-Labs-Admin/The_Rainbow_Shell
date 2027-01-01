extends SceneTree
const U = preload("res://ui_abalone.gd")
const DS = preload("res://madreperola/design.gd")
const HUD = preload("res://battle_hud.gd")
var checks := 0
var failures := 0
var frame: TextureRect
var ui: Control
var hud: Control
var fixtures := ""
var dest := ""
func _initialize() -> void:
	_run.call_deferred()
func ck(ok: bool,msg: String) -> void:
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
func compare(a: Image,b: Image,id: String) -> void:
	ck(a.get_size()==b.get_size() and a.get_data()!=b.get_data(),"different render "+id)
	var s := a.get_size()
	var p := Image.create(s.x*2,s.y,false,a.get_format())
	p.blit_rect(a,Rect2i(Vector2i.ZERO,s),Vector2i.ZERO)
	p.blit_rect(b,Rect2i(Vector2i.ZERO,s),Vector2i(s.x,0))
	ck(p.save_png(dest.path_join(id+".png"))==OK,"comparison "+id)
func load_fixture(id: String) -> Dictionary:
	return U.ler(FileAccess.get_file_as_bytes(fixtures.path_join(id+".ui")))
func counts(records: Array,t: int,a: int=-1) -> int:
	return records.filter(func(r):return r.t==t and (a<0 or r.a==a)).size()
func has_text(records: Array,s: String) -> bool:
	return records.any(func(r):return r.t==2 and r.txt==s)
func _run() -> void:
	fixtures=OS.get_environment("MADRE_FIXTURES")
	dest=OS.get_environment("MADRE_CAPTURES")
	if DisplayServer.get_name()=="headless" or fixtures.is_empty() or dest.is_empty():
		quit(2);return
	create_timer(90.0).timeout.connect(func(): quit(3))
	DirAccess.make_dir_recursive_absolute(dest)
	var background := ColorRect.new()
	background.color=Color("#10151e")
	root.add_child(background)
	background.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	frame=TextureRect.new()
	frame.expand_mode=TextureRect.EXPAND_IGNORE_SIZE
	frame.stretch_mode=TextureRect.STRETCH_SCALE
	var image:=Image.load_from_file(fixtures.path_join("arena.png"))
	ck(image!=null and not image.is_empty(),"synthetic arena")
	frame.texture=ImageTexture.create_from_image(image)
	root.add_child(frame)
	ui=U.new()
	ui.instalar(frame)
	ui.efeitos_reduzidos=true   # a seta do alvo pulsa com o relógio; parada, a volta do tema pode ser conferida ponto a ponto
	hud=HUD.new()
	root.add_child(hud)
	var target_names := {"attack":"Attack","tech":"Localized action","combo":"DU","item":"IT"}
	var packet:=PackedByteArray()
	packet.resize(104)
	for j in 4: packet[j]="TBH1".to_ascii_buffer()[j]
	packet[4]=0
	packet[5]=1
	packet[8]=1
	packet.encode_u16(10,20)
	packet.encode_u16(12,100)
	packet.encode_u16(14,8)
	packet.encode_u16(16,12)
	packet[18]=0
	packet[19]=40
	for j in 5: packet[20+j]="Crono".to_ascii_buffer()[j]
	for dims in [Vector2i(960,720),Vector2i(1280,720),Vector2i(1280,800),Vector2i(1680,720)]:
		root.size=dims
		await process_frame
		var width:=minf(float(dims.x),float(dims.y)*4.0/3.0)
		var height:=width*3.0/4.0
		frame.size=Vector2(width,height)
		frame.position=(Vector2(dims)-frame.size)/2.0
		for id in ["commands","attack","tech","combo","item","cancel","confirm"]:
			ui.atual=load_fixture(id)
			ui._redesenhar()
			if not ui.valido() or ui.tela()!=U.TELA_COMBATE:
				printerr("Invalid native TUI1: "+id)
				quit(4)
				return
			ck(true,"native TUI1 "+id)
			var records: Array=ui.atual.recs
			var before: Dictionary=ui.atual.duplicate(true)
			if target_names.has(id):
				ck(counts(records,1)==4 and counts(records,1,4)==0 and counts(records,3)==1 and counts(records,3,2)==1 and has_text(records,target_names[id]),"only confirmed action and independent cursor "+id)
			elif id=="confirm":
				ck(counts(records,1)==3 and counts(records,3,2)==0 and not has_text(records,"IT"),"confirmation removes action")
			else:
				ck(counts(records,1,4)>0 or id=="cancel","command list")
				ck(counts(records,3,2)==0,"no target cursor")
			var a: Image=await shot()
			ui.aplicar_tema("madreperola")
			ck(ui.madre_combate() and ui.cor_texto(5)==U.Y_CLARO[5],"battle semantic colors")
			var b: Image=await shot()
			ck(a.get_size()==dims and b.get_size()==dims,"dimensions")
			compare(a,b,"%s_%dx%d"%[id,dims.x,dims.y])
			ck(intacto(ui.atual, before),"native records immutable")
			ui.aplicar_tema("abalone")
			var c: Image=await shot()
			ck(c.get_data()==a.get_data(),"pixel-exact reversal "+id)
		ui.limpar()
		hud.set_packet(packet)
		var a: Image=await shot()
		hud.aplicar_tema("madreperola")
		var b: Image=await shot()
		compare(a,b,"fallback_%dx%d"%[dims.x,dims.y])
		ck(hud.packet==packet and hud.visible,"fallback packet preserved")
		hud.aplicar_tema("abalone")
		var c: Image=await shot()
		ck(c.get_data()==a.get_data(),"fallback reversal")
		hud.set_packet(PackedByteArray())
		ck(not hud.visible,"invalid fallback hidden")
	ui.atual=load_fixture("attack")
	ui.atual.brilho=0
	ui.aplicar_tema("madreperola")
	ui._redesenhar()
	await shot()
	ck(ui.modulate==Color(0,0,0,1) and ui.fundo.modulate==ui.modulate,"native brightness preserved")
	ui.limpar()
	ck(not ui.valido(),"clear")
	frame.queue_free()
	hud.queue_free()
	background.queue_free()
	await process_frame
	await process_frame
	print("MADRE_R05 checks=",checks," failures=",failures)
	quit(0 if checks>200 and failures==0 else 1)

## Tudo o que foi lido do motor continua igual. O desenho pode acrescentar medidas dele ao registro; mudar o que veio, não.
func intacto(agora, lido) -> bool:
	if lido is Dictionary:
		return agora is Dictionary and lido.keys().all(func(k): return agora.has(k) and intacto(agora[k], lido[k]))
	if lido is Array:
		return agora is Array and agora.size() == lido.size() and range(lido.size()).all(func(i): return intacto(agora[i], lido[i]))
	return agora == lido
