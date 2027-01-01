extends SceneTree
const LocalRom=preload("res://rom_local.gd")
var checks:=0
func ck(ok: bool, why: String) -> void:
	if not ok:
		printerr("FAIL: "+why); quit(1); assert(ok,why)
	checks+=1
func _initialize(): call_deferred("run")
func put(path:String,b:PackedByteArray):
	var f:=FileAccess.open(path,FileAccess.WRITE); assert(f!=null); f.store_buffer(b); f.close()
func run():
	var path:=OS.get_environment("TRS_DADOS")
	if not path.begins_with("/tmp/trs0513-") or DirAccess.dir_exists_absolute(path): quit(2);return
	var h=load("res://launcher.tscn").instantiate();root.add_child(h);await process_frame
	var m=h.menu
	ck(m.na_casa and m._casa_count()==5 and not m.casa_nos[5].caixa.visible,"exact five entries")
	ck(m.casa_nos.filter(func(r):return r.caixa.visible).map(func(r):return r.rotulo.text)==["Jogar","Configurações","Dobra Viva","Enviar chamado","Sair"],"labels")
	ck(m.estudio_logo.is_visible_in_tree(),"brand preserved")
	if DisplayServer.get_name()!="headless":
		await create_timer(0.4).timeout; await RenderingServer.frame_post_draw
		var cap:=OS.get_environment("TRS_TEST_CAPTURE")
		if not cap.is_empty(): root.get_texture().get_image().save_png(cap)
	m.acao("accept")
	ck(m.play_screen and m.linhas.size()==1 and m.linhas[0].id=="importar_rom","first run only Open ROM")
	ck(m.play_context.text.contains(LocalRom.folder(path)) and m.play_context.text.contains(".sfc") and m.play_context.text.contains(".smc") and m.play_context.text.contains("USA"),"real ROM path and formats")
	ck(DirAccess.dir_exists_absolute(LocalRom.folder(path)),"ROM folder created")
	if DisplayServer.get_name()!="headless":
		await create_timer(0.4).timeout; await RenderingServer.frame_post_draw
		var cap:=OS.get_environment("TRS_TEST_CAPTURE_PREP")
		if not cap.is_empty(): root.get_texture().get_image().save_png(cap)
	m.acao("accept")
	ck(h.browser_kind=="rom" and h.browser_dir==LocalRom.folder(path) and m.play_screen,"ROM browser stays in Play")
	m.acao("cancel");ck(h.browser_kind.is_empty() and m.linhas.size()==1,"cancel returns to single action")
	var bad:=LocalRom.folder(path).path_join("invalida.sfc"); var b:=PackedByteArray();b.resize(4194304);b.fill(42);put(bad,b)
	ck(LocalRom.verified_bytes(bad).is_empty(),"incorrect hash rejected")
	h._import_rom(bad)
	ck(not h.converting and h.status.contains("ROM recusada"),"invalid ROM never starts extraction")
	ck(FileAccess.get_file_as_bytes(bad)==b and not FileAccess.file_exists(LocalRom.folder(path).path_join("ct_usa.sfc")),"original intact, no canonical copy")
	var smc:=LocalRom.folder(path).path_join("invalida.smc");b.resize(4194816);put(smc,b);ck(LocalRom.verified_bytes(smc).is_empty(),"invalid headered ROM refused")
	m.acao("cancel");ck(m.na_casa,"back to home")
	m.casa_cursor=1;m.acao("accept")
	ck(not m.na_casa and not m.play_screen and m.ABAS[m.aba].id=="geral","settings independent")
	var visible_ids:Array=[]
	for i in m.ABAS.size():
		if m.abas_nos[i].caixa.visible: visible_ids.append(m.ABAS[i].id)
	ck(visible_ids==["geral","opcoes","visual","interface","combate","audio","controles","acessibilidade","estados","rom","sobre"],"all preferences, no Play tab")
	for i in m.ABAS.size()-1:
		m.acao("down");ck(m.aba!=0,"category rotation excludes Play")
	m.ir_aba("audio");ck(m.linhas.any(func(r):return r.id=="vozes"),"audio preserved")
	m.ir_aba("gamepad");ck(m.linhas.any(func(r):return r.id=="ctrl:a"),"gamepad preserved")
	m.ir_aba("teclado");ck(m.linhas.any(func(r):return r.id=="ctrl:a"),"keyboard preserved")
	m.ir_aba("estados");ck(m.linhas.any(func(r):return r.id=="srm_open"),"import belongs in settings")
	h._menu_ativar("srm_open");ck(m.play_screen and h.play_mode=="srm_files","save import accessible without prepared game")
	m.acao("cancel");ck(not m.play_screen and m.ABAS[m.aba].id=="estados","import returns to settings")
	m.ir_aba("rom");ck(not m.linhas.any(func(r):return r.id in ["importar_rom","continuar"]),"no ROM setup shortcut in resources")
	m.ir_aba("sobre");ck(m.linhas[0].valor=="DEV09","version and credits")
	m.abrir_inicio();m.acao("accept")
	# Test only the prepared UI branch without pretending to have a real commercial asset.
	h.play_ready=true;m.atualizar()
	ck(m.linhas.map(func(r):return r.id)==["new_game","srm_open"],"prepared without saves: new/import")
	var folder:String=h.Converter.pasta_save(path);DirAccess.make_dir_recursive_absolute(folder)
	var battery:=PackedByteArray();battery.resize(8192);battery.fill(0);battery.encode_u16(0x1ff8,0xe41b)
	put(folder.path_join("ct_sram.srm"),battery);m.atualizar()
	ck(m.linhas.map(func(r):return r.id)==["continue_saved","load_state","native_slots","srm_open","new_game"],"prepared with save: approved five options")
	ck(m.linhas[1].tipo=="info","no pause save: Continue from where I stopped only explains")
	var estado:=battery.duplicate();estado[0x1fe4]=0x54;estado[0x1fe5]=0x52;estado[0x1fe6]=0x53;estado[0x1fe7]=0x45
	put(folder.path_join("ct_sram.srm.estado"),estado);m.atualizar()
	ck(m.linhas.map(func(r):return r.id)==["continue_saved","load_state","native_slots","srm_open","new_game"],"pause save keeps the five options")
	ck(m.linhas[1].tipo=="acao","pause save: Continue from where I stopped is an action")
	DirAccess.remove_absolute(folder.path_join("ct_sram.srm.estado"));m.atualizar()
	h._menu_ativar("native_slots");ck(m.linhas[0].id=="native_slot:0" and m.linhas.map(func(r):return r.id)==["native_slot:0","novo_mais","play_back"],"native slot preserved")
	ck(h._save_bytes(folder.path_join("ct_sram.srm"))==battery,"save unchanged")
	m.abrir_inicio()
	root.mode=Window.MODE_WINDOWED
	await process_frame
	for resolution in [Vector2i(960,720),Vector2i(1280,720),Vector2i(1280,800),Vector2i(1680,720)]:
		root.size=resolution; await process_frame
		ck(m._casa_count()==5 and not m.casa_nos[5].caixa.visible and m.estudio_logo.is_visible_in_tree(),"home ratio "+str(resolution))
	m.aplicar_acessibilidade(true,1.25); await process_frame
	for i in range(1,5):
		ck(not m.casa_nos[i].caixa.get_rect().intersects(m.casa_nos[i-1].caixa.get_rect()),"125 percent no overlap")
	m.definir_cena_visivel(true);ck(not m.estudio_logo.visible,"logo hidden during pause")
	print("DEV05.13 navigation: ",checks," checks passed");quit(0)
