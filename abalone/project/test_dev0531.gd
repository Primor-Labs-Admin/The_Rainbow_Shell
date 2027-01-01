extends SceneTree
const Prefs=preload("res://video_display.gd")
var checks:=0
var failures:=0
func ck(ok: bool, why: String) -> void:
	if not ok:
		printerr("FAIL: "+why); failures+=1; return
	checks+=1
func _initialize(): call_deferred("run")
func run():
	var path:=OS.get_environment("TRS_DADOS")
	if not path.begins_with("/tmp/trs31-") or DirAccess.dir_exists_absolute(path): quit(2);return
	var h=load("res://launcher.tscn").instantiate(); root.add_child(h); await process_frame
	var m=h.menu
	ck(h.display_prefs==Prefs.defaults(),"new installation defaults")
	if DisplayServer.get_name()!="headless":
		await create_timer(0.4).timeout
		ck(root.mode in [Window.MODE_EXCLUSIVE_FULLSCREEN,Window.MODE_FULLSCREEN],"actual startup fullscreen")
	ck(m._casa_count()==5 and not m.casa_nos[5].caixa.visible,"home preserved")
	m.casa_cursor=1;m.acao("accept")
	m.ir_aba("opcoes")   # 21/12: Configurações abre em Geral; janela e VSync ficam em Tela
	var ids: Array = m.linhas.map(func(r):return r.id)
	var display_index := ids.find("display_mode")
	ck(display_index>=0 and ids.slice(display_index,display_index+3)==["display_mode","display_ratio","display_vsync"],"always present without mods")
	ck(Prefs.window_mode("fullscreen")==Window.MODE_EXCLUSIVE_FULLSCREEN,"exclusive request")
	ck(Prefs.window_mode("borderless")==Window.MODE_FULLSCREEN,"borderless request")
	ck(Prefs.window_mode("window")==Window.MODE_WINDOWED,"window request")
	m.foco_abas=false;m.cursor=display_index
	var event:=InputEventJoypadButton.new();event.button_index=JOY_BUTTON_DPAD_RIGHT;event.pressed=true
	m.entrada(event)
	ck(h.display_prefs.mode=="borderless","controller selection")
	await create_timer(0.4).timeout
	if DisplayServer.get_name()!="headless": ck(root.mode==Window.MODE_FULLSCREEN,"actual fullscreen borderless")
	m.entrada(event);await create_timer(0.4).timeout
	ck(h.display_prefs.mode=="window","window selected")
	if DisplayServer.get_name()!="headless": ck(root.mode==Window.MODE_WINDOWED,"actual windowed")
	var e:=InputEventKey.new();e.pressed=true;e.physical_keycode=KEY_F11
	h._input(e);await create_timer(0.4).timeout
	ck(h.display_prefs.mode=="borderless","F11 uses last fullscreen")
	h._input(e);await create_timer(0.4).timeout
	ck(h.display_prefs.mode=="window","F11 returns to window")
	for area in [Vector2(960,720),Vector2(1280,720),Vector2(1280,800),Vector2(1680,720)]:
		for ratio in Prefs.RATIOS:
			var rect:=Prefs.aperture(area,ratio)
			ck(rect.position.x>=-0.01 and rect.position.y>=-0.01 and rect.end.x<=area.x+0.01 and rect.end.y<=area.y+0.01,"fits "+ratio)
			ck(rect.get_center().distance_to(area*0.5)<0.01,"centered")
			if ratio!="auto":ck(absf(rect.size.x/rect.size.y-Prefs.RATIO_VALUES[ratio])<0.001,"correct ratio")
			else:ck(rect.size==area,"auto uses available area")
	h._display_change("display_ratio",4);h._display_change("display_vsync",1)
	ck(h.display_prefs.ratio=="21:9" and not h.display_prefs.vsync,"ratio and vsync")
	ck(h.view.size.is_equal_approx(h.battle_hud.size) and h.view.position==h.battle_hud.position,"view and HUD aligned")
	ck(h.view.stretch_mode==TextureRect.STRETCH_KEEP_ASPECT_CENTERED,"texture never stretched")
	h._display_change("display_pular",1);ck(h.display_prefs.pular=="0" and Prefs.valid({"versao":1,"mode":"window","ratio":"auto","vsync":true}) and not Prefs.valid({"versao":1,"mode":"window","ratio":"auto","vsync":true,"pular":"9"}),"image limit: choice, old file accepted, bad value refused")
	ck(Prefs.PULAR.map(func(p): return Prefs.PULAR_LABELS[p])==["Automático","60","30","20","15"] and Prefs.PULAR.map(Prefs.janela_max)==[120,120,60,60,60],"image limit: labels and window cap")
	var saved:Dictionary=h.display_prefs.duplicate();h._display_load();ck(h.display_prefs==saved,"persistence")
	# Refuse write before applying changes.
	var d:=DirAccess.open(path);ck(d.make_dir(Prefs.FILE+".tmp")==OK,"simulate blocked atomic write")
	h._display_change("display_mode",1);ck(h.display_prefs==saved,"failed save preserves mode")
	ck(d.remove(Prefs.FILE+".tmp")==OK,"cleanup")
	var pad:=InputEventJoypadButton.new();pad.pressed=true;pad.button_index=JOY_BUTTON_A
	h._display_cursor(pad);ck(h.display_pad_cursor,"controller cursor hidden")
	var mouse:=InputEventMouseMotion.new();mouse.relative=Vector2(2,0);h._display_cursor(mouse);ck(not h.display_pad_cursor,"mouse restores cursor")
	var ini:="[video]\nfullscreen=0\nvsync=1\nwindow_scale=3\n[sound]\nvolume=70\n[video]\nvsync=1\n[controls]\nkey_a=Z\n"
	var merged:=Prefs.native_ini(ini,saved)
	ck(merged.count("fullscreen=0")==1 and merged.count("vsync=0")==1 and not merged.contains("vsync=1"),"native fallback keys")
	ck(merged.contains("window_scale=3") and merged.contains("volume=70") and merged.contains("key_a=Z"),"other INI keys preserved")
	ck(not Prefs.valid({"versao":1,"mode":"bad","ratio":"auto","vsync":true}),"invalid mode refused")
	ck(not Prefs.valid({"versao":1,"mode":"window","ratio":"bad","vsync":true}),"invalid ratio refused")
	ck(not Prefs.valid({"versao":1,"mode":"window","ratio":"auto","vsync":1}),"invalid vsync refused")
	h._start_pause_show();ck(not h.start_pause_buttons[1].disabled and not h.start_pause_buttons[3].disabled,"pause Save and Save and quit enabled")
	h.pending_recovery=true;h._start_pause_show();ck(h.start_pause_buttons[1].disabled and h.start_pause_buttons[3].disabled,"recovery session keeps pause saves off")
	h.pending_recovery=false;h.start_pause_panel.hide()
	if DisplayServer.get_name()!="headless":
		h._display_commit(Prefs.defaults().merged({"mode":"window"},true));root.size=Vector2i(1280,720);m.ir_aba("opcoes");await create_timer(0.3).timeout;await RenderingServer.frame_post_draw
		var cap:=OS.get_environment("TRS_TEST_CAPTURE")
		if not cap.is_empty(): ck(root.get_texture().get_image().save_png(cap)==OK,"screenshot")
	print("DEV05.31 display: ",checks," checks passed; ",failures," failed");quit(1 if failures else 0)
