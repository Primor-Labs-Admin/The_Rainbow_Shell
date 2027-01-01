extends SceneTree
# Synthetic UI fixture only; never bypass integrity checks in the released launcher.
class TestHost extends "res://launcher_nativo.gd":
	var ready_fixture := false
	var requests: Array = []
	func _check_play_ready() -> void:
		play_ready=ready_fixture
	func _play(original: bool = false, recovery: bool = false, boot_pick: String = "", boot_sha: String = "", retried_preparation: bool = false) -> void:
		requests.append([original,recovery,boot_pick,boot_sha,retried_preparation])
var checks:=0
var failures:=0
func ck(ok:bool,label:String):
	checks+=1
	if not ok: failures+=1;printerr("FAIL: "+label)
func _initialize(): call_deferred("run")
func put(path:String,b:PackedByteArray):
	var f:=FileAccess.open(path,FileAccess.WRITE);f.store_buffer(b);f.close()
func run():
	var d:=OS.get_environment("TRS_DADOS")
	if not d.begins_with("/tmp/trs071-") or DirAccess.dir_exists_absolute(d.path_join("saves")):quit(2);return
	var h:=TestHost.new();h.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT);root.add_child(h);await process_frame
	var m=h.menu
	ck(m.na_casa and m._casa_count()==5 and not m.casa_nos[5].caixa.visible,"five home actions")
	m._casa_ativar(0)
	ck(m.play_screen and m.linhas.map(func(r):return r.id)==["importar_rom"],"unprepared only open ROM")
	h.ready_fixture=true;m.abrir_inicio();m._casa_ativar(0)
	ck(m.play_screen and h.requests.is_empty(),"prepared no slots does not launch automatically")
	ck(m.linhas.map(func(r):return r.id)==["new_game","srm_open"],"new game and import")
	m.acao("accept");ck(h.requests.size()==1 and h.requests.back()[2]=="new","explicit new game request")
	var b:=PackedByteArray();b.resize(8192);b.fill(0);b.encode_u16(0x1ff8,0xe41b)
	var source:=h._srm_dir().path_join("fixture.srm");put(source,b)
	h._menu_ativar("srm_open");ck(h.play_mode=="srm_files" and not h.save_settings_flow,"Play import flow")
	h._menu_ativar("srm_file:fixture.srm");h._menu_ativar("srm_src:0");h._menu_ativar("srm_dst:4")
	ck(h.play_mode=="srm_confirm" and m.linhas[0].id=="play_back","explicit confirmation")
	var folder:String=h.Converter.pasta_save(d);var base:=folder.path_join("ct_sram.srm")
	var helper:="import fcntl,pathlib,sys,time; p=pathlib.Path(sys.argv[1]); f=open(str(p)+'.lock','a'); fcntl.flock(f,fcntl.LOCK_EX); pathlib.Path(str(p)+'.ready').touch(); end=time.monotonic()+8;\nwhile not pathlib.Path(str(p)+'.release').exists() and time.monotonic()<end: time.sleep(.03)"
	var pid:=OS.create_process("python3",["-c",helper,base]);var deadline:=Time.get_ticks_msec()+3000
	while not FileAccess.file_exists(base+".ready") and Time.get_ticks_msec()<deadline:await create_timer(.02).timeout
	ck(FileAccess.file_exists(base+".ready"),"other process holds real lock")
	h._menu_ativar("srm_commit")
	ck(h.play_mode=="srm_confirm" and h.srm_dest==4 and h.status.contains("Salvamentos em uso"),"lock message and retry selection retained")
	ck(not FileAccess.file_exists(base+".page2") and FileAccess.get_file_as_bytes(source)==b,"refusal leaves source and destination intact")
	put(base+".release",PackedByteArray([1]));deadline=Time.get_ticks_msec()+3000
	while OS.is_process_running(pid) and Time.get_ticks_msec()<deadline:await create_timer(.02).timeout
	ck(not OS.is_process_running(pid),"fixture releases lock")
	h._menu_ativar("srm_commit")
	ck(h.play_mode=="main" and m.play_screen and h.play_ready,"successful import returns to Play")
	ck(h.status.contains("Jogo 5 importado") and h._save_total_slots()==1,"success shows destination")
	ck(m.linhas.map(func(r):return r.id)==["continue_saved","load_state","native_slots","srm_open","new_game"],"five approved actions")
	ck(m.linhas[1].tipo=="info","no pause save yet: info row")
	ck(h._continue_slot()==4,"continue latest imported slot")
	var saved:=FileAccess.get_file_as_bytes(base+".page2");ck(saved.size()==8192 and saved[0x1fe0]==1 and h._slot_valid(saved,1),"correct page and native marker")
	m.acao("accept");ck(h.requests.back()[2]=="5" and h.requests.back()[3]==h._native_slot_request(4).sha,"continue exact slot and SHA")
	h._menu_ativar("native_slots");ck(m.linhas.map(func(r):return r.id)==["native_slot:4","novo_mais","play_back"],"native save list")
	h._menu_ativar("novo_mais");ck(h.play_mode=="mais" and m.linhas.map(func(r):return r.id)==["mais_slot:4","play_back"],"New Game + lists the valid saves")
	h._menu_ativar("mais_slot:4");ck(h.requests.back()[2]=="mais5" and h.requests.back()[3]==h._native_slot_request(4).sha,"New Game + takes the exact slot and SHA")
	h._menu_ativar("mais_slot:0");ck(h.requests.back()[2]=="mais5","New Game + refuses an empty slot")
	m.acao("cancel");h._menu_ativar("native_slots")
	m.acao("accept");ck(h.requests.back()[2]=="5","native slot request")
	m.acao("cancel");ck(h.play_mode=="main","back to play")
	ck(FileAccess.get_file_as_bytes(base+".page2")==saved and FileAccess.get_file_as_bytes(source)==b,"no save writes by browsing or request")
	# Gamepad navigation of disabled state must not launch anything.
	var count:=h.requests.size();m.cursor=1;m.acao("accept");ck(h.requests.size()==count,"disabled state cannot launch")
	m.cursor=0;m.atualizar()
	if DisplayServer.get_name()!="headless":
		await create_timer(.4).timeout;await RenderingServer.frame_post_draw
		var cap:=OS.get_environment("TRS_TEST_CAPTURE")
		if not cap.is_empty(): root.get_texture().get_image().save_png(cap)
	print("DEV07.1 Play/import: ",checks," checks, ",failures," failures");quit(1 if failures else 0)
