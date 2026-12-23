extends SceneTree
var checks:=0
var failures:=0
func ck(ok:bool, label:String):
	checks+=1
	if not ok: failures+=1;printerr("FAIL: "+label)
func _initialize(): call_deferred("run")
func mark(dir:String,name_:String):
	var f:=FileAccess.open(dir.path_join(name_),FileAccess.WRITE)
	if f!=null: f.store_string("1");f.close()
func press(button:int)->InputEventJoypadButton:
	var e:=InputEventJoypadButton.new();e.pressed=true;e.button_index=button;return e
func run():
	var d:=OS.get_environment("TRS_DADOS")
	if not d.begins_with("/tmp/trs07-combined-"): quit(2);return
	var h=load("res://launcher.tscn").instantiate();root.add_child(h);await process_frame
	print("Mod IDs: ",h.mods.map(func(m):return m.id))
	print("Choices: ",h.choices)
	print("Status: ",h.status)
	ck(h.packages.size()==4,"four packages imported")
	ck(h._group_on("texto_nativo"),"native translation selected")
	ck(h._group_on("catalogo_interface"),"PT interface selected")
	ck(h._group_on("mapa_voz"),"combat voice selected")
	ck(h._wide_complete(),"widescreen and wide menus selected")
	ck(h.choices.get("janelas_transparentes","")=="medio","window opacity selected")
	ck(h._video_choice()=="original","video preset 1x selected (v2_010 removido)")
	ck(h.errors.is_empty(),"valid manifests")
	ck(h.Bridge.conflitos_escolha(h.mods,h.choices).is_empty(),"no conflicts")
	var saved=h.choices.duplicate()
	h._play_first_run();ck(h.choices==saved,"second run preserves choices")
	# Simulate the exact host pause acknowledgement without game resources.
	var session=d.path_join("exit-fixture");DirAccess.make_dir_recursive_absolute(session)
	h.converter.session_dir=session
	h._embed_load_bindings()
	h.embed_pads["a"]=JOY_BUTTON_B
	h.embed_pads["b"]=JOY_BUTTON_A
	h.embed_counters.resize(12)
	h.embed_active=true;h._embed_confirm_exit(false)
	ck(h.embed_confirm_pending and not h.embed_confirm_close_app,"request return to launcher when running")
	ck(FileAccess.file_exists(session.path_join("pause")),"pause marker created")
	mark(session,"paused");h._embed_tick()
	ck(h.embed_dialog!=null and not h.embed_confirm_pending,"dialog after pause acknowledgement")
	h._input(press(JOY_BUTTON_A));ck(h.embed_dialog==null and not FileAccess.file_exists(session.path_join("quit")),"mapped B cancels")
	h._embed_confirm_exit(false);ck(h.embed_dialog!=null,"reopen confirmation")
	h._input(press(JOY_BUTTON_B));ck(h.embed_exit_pending and not h.embed_close_app,"mapped A confirms return to launcher")
	ck(FileAccess.file_exists(session.path_join("quit")),"quit marker delivered")
	h._resume_game();ck(not FileAccess.file_exists(session.path_join("resume")),"no resume after quit")
	h._embed_end();ck(not h.embed_exit_pending and h.embed_dialog==null and not h.start_pause_panel.visible,"return to main menu")
	DirAccess.remove_absolute(session.path_join("quit"));h.embed_active=true;h._embed_confirm_exit(true)
	ck(h.embed_confirm_pending and h.embed_confirm_close_app,"request app close distinct from return")
	h._embed_tick();ck(h.embed_dialog!=null,"close dialog after pause ack")
	h._input(press(JOY_BUTTON_B));ck(h.embed_close_app and h.embed_exit_pending,"close app confirmation")
	h._embed_end();h.converter.fechar_sessao()
	var exe:=OS.get_environment("TRS_EXIT_FIXTURE")
	if not exe.is_empty():
		var real_session:=d.path_join("real-exit-fixture")
		DirAccess.make_dir_recursive_absolute(real_session)
		ck(OS.execute("chmod",["700",real_session])==0,"private native session")
		OS.set_environment("TRS_SESSION_DIR",real_session)
		OS.set_environment("TRS_HOST_PID",str(OS.get_process_id()))
		OS.set_environment("TRS_EMBEDDED","1")
		h.converter.session_dir=real_session
		h.converter.embedded=true
		h.embed_close_app=false
		h.embed_active=true
		h.converter.pid_jogo=OS.create_process(exe,[])
		ck(h.converter.pid_jogo>0,"native pause child launched")
		var deadline:=Time.get_ticks_msec()+3000
		while not FileAccess.file_exists(real_session.path_join("paused")) and Time.get_ticks_msec()<deadline:
			await create_timer(0.025).timeout
		ck(FileAccess.file_exists(real_session.path_join("paused")),"actual native loop acknowledges pause")
		await process_frame
		h._embed_confirm_exit(false)
		ck(h.embed_dialog!=null,"native pause exit dialog")
		h._input(press(JOY_BUTTON_B))
		deadline=Time.get_ticks_msec()+3000
		while h.converter.pid_jogo>0 and Time.get_ticks_msec()<deadline:
			await create_timer(0.025).timeout
		ck(h.converter.pid_jogo==-1 and not h.embed_exit_pending and h.menu.visible,"native child exits; launcher remains open")
		ck(h.status.contains("Partida encerrada"),"native child success status: "+h.status)
	print("DEV07 recovery: ",checks," checks, ",failures," failures");quit(1 if failures else 0)
