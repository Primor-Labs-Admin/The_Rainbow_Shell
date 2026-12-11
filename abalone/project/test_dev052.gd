extends SceneTree
func _initialize() -> void:
	call_deferred("run")
func run() -> void:
	# Test-only: never allow execution against the player's regular data directory.
	if OS.get_environment("TRS_DEV052_TEST")!="1" or not OS.get_environment("TRS_DADOS").begins_with("/tmp/") or DirAccess.dir_exists_absolute(OS.get_environment("TRS_DADOS").path_join("saves")):
		push_error("Use uma pasta temporária vazia e TRS_DEV052_TEST=1.")
		quit(2)
		return
	var h=load("res://launcher.tscn").instantiate()
	root.add_child(h)
	await process_frame
	var m=h.menu
	assert(m.na_casa)
	m._casa_ativar(0)
	assert(m.play_screen and not m.na_casa and m.linhas.size()==1 and m.linhas[0]["id"]=="importar_rom")
	m.ir_aba("estados")
	h._menu_ativar("srm_open")
	assert(DirAccess.dir_exists_absolute(h._srm_dir()))
	var down:=InputEventKey.new(); down.physical_keycode=KEY_DOWN; down.pressed=true
	var accept:=InputEventJoypadButton.new(); accept.button_index=JOY_BUTTON_A; accept.pressed=true
	var back:=InputEventJoypadButton.new(); back.button_index=JOY_BUTTON_B; back.pressed=true
	assert(h.play_mode=="srm_files")
	assert(m.linhas.any(func(row): return row["id"]=="srm_empty"))
	h._menu_ativar("srm_file:../externo.srm"); assert(h.play_mode=="srm_files")
	assert(m.entrada(back) and h.play_mode=="main" and not m.play_screen and m.ABAS[m.aba].id=="estados")
	m.acao("cancel")
	assert(m.na_casa)
	var folder: String=h.Converter.pasta_save(h.data)
	DirAccess.make_dir_recursive_absolute(folder)
	var b:=PackedByteArray(); b.resize(8192); b.fill(0)
	b.encode_u16(0x1ff8,0xe41b)
	var f:=FileAccess.open(folder.path_join("ct_sram.srm"),FileAccess.WRITE);f.store_buffer(b); f.close()
	m.abrir_jogar(false);h.play_ready=true;m.atualizar() # synthetic save UI only
	assert(m.linhas.size()==5 and m.linhas[2]["id"]=="native_slots")
	m.cursor=2;m.acao("accept");assert(h.play_mode=="native" and m.linhas[0]["id"]=="native_slot:0")
	m.acao("cancel"); assert(h.play_mode=="main")
	m.ir_aba("estados")
	h._menu_ativar("srm_open"); assert(h.play_mode=="srm_files")
	var src: String=h._srm_dir().path_join("teste.srm")
	f=FileAccess.open(src,FileAccess.WRITE); f.store_buffer(b);f.close()
	h._menu_ativar("srm_refresh"); assert(m.linhas.any(func(row): return row["id"]=="srm_file:teste.srm"))
	h._menu_ativar("srm_file:teste.srm"); assert(h.play_mode=="srm_slots" and m.linhas.size()==4)
	h._menu_ativar("srm_src:0"); assert(h.play_mode=="srm_dest" and m.linhas.size()==10 and m.linhas[0]["tipo"]=="acao" and m.linhas[1]["tipo"]=="acao")
	m.acao("cancel"); assert(h.play_mode=="srm_slots")
	m.acao("cancel"); assert(h.play_mode=="srm_files")
	m.acao("cancel"); assert(h.play_mode=="main")
	m.ir_aba("estados")
	h._menu_ativar("srm_open")
	h._menu_ativar("srm_file:teste.srm")
	h._menu_ativar("srm_src:0")
	h._menu_ativar("srm_dst:1")
	assert(h.play_mode=="srm_confirm" and m.linhas[0]["id"]=="play_back")
	m.acao("cancel")
	assert(h.play_mode=="srm_dest" and h._save_total_slots()==1)
	h._menu_ativar("srm_dst:1")
	m.acao("down"); m.acao("accept")
	assert(h.play_mode=="main" and h._save_total_slots()==2)
	assert(h._save_bytes(src)==b)
	# Occupied slot confirmation stays inside Layout 3. Cancel is the default.
	var original: PackedByteArray=h._save_bytes(folder.path_join("ct_sram.srm"))
	h._menu_ativar("srm_open")
	assert(m.linhas[0]["desc"].contains("Pasta de importação: "+h._srm_dir()))
	h._menu_ativar("srm_file:teste.srm"); h._menu_ativar("srm_src:0"); h._menu_ativar("srm_dst:0")
	assert(h.srm_overwrite and h.play_mode=="srm_confirm" and m.cursor==0 and m.linhas[1]["nome"]=="Confirmar substituição")
	var click:=InputEventMouseButton.new(); click.button_index=MOUSE_BUTTON_LEFT; click.pressed=true
	m._clique_linha(click,0)
	assert(h.play_mode=="srm_dest" and h._save_bytes(folder.path_join("ct_sram.srm"))==original)
	h._menu_ativar("srm_dst:0")
	m.acao("down"); m.acao("accept")
	assert(h.play_mode=="main" and h._save_total_slots()==2 and h._save_bytes(src)==b)
	await process_frame
	if DisplayServer.get_name()!="headless":
		await create_timer(0.5).timeout
		await RenderingServer.frame_post_draw
		var capture:=root.get_texture().get_image()
		if not OS.get_environment("TRS_TEST_CAPTURE").is_empty(): capture.save_png(OS.get_environment("TRS_TEST_CAPTURE"))
	print("DEV053 UI: all assertions passed")
	quit(0)
