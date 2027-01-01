extends SceneTree
var count:=0
var failures:=0
func ck(ok:bool, why:String):
	if ok: count+=1
	else: failures+=1;printerr("FAIL: "+why)
func _initialize(): call_deferred("run")
func write_file(p:String,b:PackedByteArray):
	var f:=FileAccess.open(p,FileAccess.WRITE)
	if f!=null: f.store_buffer(b); f.close()
func run():
	var d:=OS.get_environment("TRS_DADOS")
	if not d.begins_with("/tmp/trs06-") or DirAccess.dir_exists_absolute(d): quit(2);return
	var h=load("res://launcher.tscn").instantiate();root.add_child(h);await process_frame
	var folder:String=h.Converter.pasta_save(d)
	ck(h.Converter.preparar_pasta_save(d),"save dir")
	var base:=folder.path_join("ct_sram.srm")
	var good:=PackedByteArray();good.resize(8192);good.encode_u16(0x1ff8,0xe41b)
	var broken:=good.duplicate();broken[0]=1
	var other:=PackedByteArray();other.resize(8192);other.encode_u16(0x1ffa,0xe41b)
	ck(h._slot_valid(good,0),"slot 0 good")
	ck(not h._slot_valid(broken,0),"slot 0 corrupted")
	ck(h._save_slots(other)==1 and not h._slot_valid(other,0),"other slot insufficient")
	write_file(base,other);write_file(base+".auto",broken);write_file(base+".auto.bak",good);write_file(base+".quick",other);write_file(base+".quick.bak",good)
	var ids:Array=h._menu_linhas("estados").map(func(r):return r.id)
	ck("restore_auto_backup" in ids and "restore_quick_backup" in ids,"backup actions")
	ck(not "restore_auto" in ids and not "restore_quick" in ids,"bad primary not offered")
	h._confirm_restore_battery(false,".auto.bak")
	ck(h.save_pending_source==base+".auto.bak","backup selected")
	h._restore_battery()
	ck(h._slot_valid(h._save_bytes(folder.path_join("ct_sram.recovery.srm")),0),"isolated recovery")
	ck(h._save_bytes(base)==other and h._save_bytes(base+".auto")==broken and h._save_bytes(base+".auto.bak")==good,"originals untouched")
	ids=h._menu_linhas("estados").map(func(r):return r.id)
	ck(not "restore_auto_backup" in ids,"prior recovery protected")
	h._start_pause_show()
	ck(h.start_pause_buttons.size()==9 and not h.start_pause_buttons[1].disabled and not h.start_pause_buttons[3].disabled,"pause saves enabled")
	h.live_original=true;h._start_pause_show();ck(h.start_pause_buttons[4].disabled,"classic protected")
	h.live_original=false;h._start_pause_show();ck(not h.start_pause_buttons[4].disabled,"experimental fast option")
	h.embed_pads={"up":JOY_BUTTON_DPAD_UP,"down":JOY_BUTTON_DPAD_DOWN}
	var down:=InputEventJoypadButton.new();down.pressed=true;down.button_index=JOY_BUTTON_DPAD_DOWN
	var up:=InputEventJoypadButton.new();up.pressed=true;up.button_index=JOY_BUTTON_DPAD_UP
	ck(h._start_pause_input(down) and h.start_pause_buttons[1].has_focus(),"controller reaches Save")
	ck(h._start_pause_input(down) and h.start_pause_buttons[2].has_focus(),"controller reaches Quit")
	ck(h._start_pause_input(down) and h.start_pause_buttons[3].has_focus(),"controller reaches Save and quit")
	ck(h._start_pause_input(down) and h.start_pause_buttons[4].has_focus(),"controller reaches fast mode")
	ck(h._start_pause_input(down) and h.start_pause_buttons[8].has_focus(),"controller reaches the minimap switch")
	var mini:bool=h.converter.minimapa
	h.start_pause_buttons[8].pressed.emit();ck(h.converter.minimapa!=mini and h.start_pause_buttons[8].text=="Minimapa: "+("ligado" if not mini else "desligado"),"the minimap switch says what it did")
	h.start_pause_buttons[8].pressed.emit();ck(h.converter.minimapa==mini,"and goes back")
	ck(h._start_pause_input(down) and h.start_pause_buttons[5].has_focus(),"controller reaches Rainbow Shell menu")
	ck(h._start_pause_input(down) and h.start_pause_buttons[7].has_focus(),"controller reaches the report")
	ck(h._start_pause_input(down) and h.start_pause_buttons[0].has_focus(),"controller wraps")
	ck(h._start_pause_input(up) and h.start_pause_buttons[7].has_focus(),"controller reverse wraps")
	h.live_original=true;h._start_pause_show()
	ck(h._start_pause_input(up) and h.start_pause_buttons[7].has_focus(),"classic reaches the report")
	ck(h._start_pause_input(up) and h.start_pause_buttons[5].has_focus(),"classic reaches Rainbow Shell menu")
	ck(h._start_pause_input(up) and h.start_pause_buttons[3].has_focus(),"classic navigation excludes fast")
	print("DEV06 Abalone recovery and fast menu: ",count," checks passed; ",failures," failed");quit(1 if failures else 0)
