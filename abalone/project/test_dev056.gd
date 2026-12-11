extends SceneTree
var checks:=0
func check(ok:bool)->void:
	checks+=1
	assert(ok,"DEV056 check %d"%checks)
func _initialize()->void:
	call_deferred("run")
func run()->void:
	var path:=OS.get_environment("TRS_DADOS")
	if OS.get_environment("TRS_DEV056_TEST")!="1" or not path.begins_with("/tmp/trs056-") or DirAccess.dir_exists_absolute(path.path_join("saves")):
		quit(2);return
	var h=load("res://launcher.tscn").instantiate();root.add_child(h);await process_frame
	var m=h.menu;m._casa_ativar(0)
	check(m.linhas.size()==1 and m.linhas[0].id=="importar_rom")
	m.ir_aba("estados");h._menu_ativar("srm_open");check(m.linhas.any(func(r):return r["id"]=="rsave_open"))
	h._menu_ativar("rsave_open");check(h.play_mode=="rsave_files" and h._rsave_files().is_empty())
	h._menu_ativar("rsave_file:../forbidden.rsave");check(h.play_mode=="rsave_files")
	check(h._play_back() and h.play_mode=="srm_files");check(h._play_back() and h.play_mode=="main")
	var folder:String=h.Converter.pasta_save(h.data);DirAccess.make_dir_recursive_absolute(folder)
	var battery:=folder.path_join("ct_sram.srm")
	var b:=PackedByteArray();b.resize(8192);b.fill(0);b.encode_u16(0x1ff8,0xe41b)
	var f:=FileAccess.open(battery,FileAccess.WRITE);f.store_buffer(b);f.close()
	m.ir_aba("estados");check(m.linhas.any(func(r):return r.id=="rsave_export_menu"))
	h._menu_ativar("rsave_export_menu");check(h.play_mode=="rsave_export")
	h._menu_ativar("rsave_export:0");var files:Array=h._rsave_files();check(files.size()==1 and h._save_bytes(battery)==b)
	h._menu_ativar("rsave_export:0");check(h._rsave_files()==files)
	h._menu_ativar("play_back");check(h.play_mode=="main" and m.ABAS[m.aba].id=="estados")
	h._menu_ativar("srm_open");h._menu_ativar("rsave_open");h._menu_ativar("rsave_file:"+String(files[0]));check(h.play_mode=="srm_dest" and h.rsave_selected)
	h._menu_ativar("srm_dst:0");check(h.play_mode=="srm_confirm" and h.srm_overwrite)
	h._menu_ativar("play_back");check(h.play_mode=="srm_dest" and h._save_bytes(battery)==b)
	h._menu_ativar("srm_dst:8");check(h.play_mode=="srm_confirm" and not h.srm_overwrite)
	h._menu_ativar("srm_commit");check(h.play_mode=="main" and h._save_total_slots()==2 and h._save_bytes(battery)==b)
	check(h._slot_valid(h._save_bytes(battery+".page3"),2));check(h._rsave_files()==files)
	print("DEV056 UI: %d checks passed"%checks);quit(0)
