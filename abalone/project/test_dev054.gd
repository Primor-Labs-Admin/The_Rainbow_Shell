extends SceneTree
var checks := 0
func check(ok: bool) -> void:
	checks+=1
	if not ok:
		push_error("DEV054 FAIL check %d" % checks)
		quit(1)
		assert(ok)
func hash_bytes(b: PackedByteArray) -> PackedByteArray:
	var h:=HashingContext.new(); h.start(HashingContext.HASH_SHA256); h.update(b); return h.finish()
func sumslot(b: PackedByteArray, slot: int) -> int:
	var sum:=0; var carry:=0
	for y in range(0x9fe,-1,-2):
		var v:=sum+b.decode_u16(slot*0xa00+y)+carry
		carry=1 if v>65535 else 0; sum=v&65535
	return sum
func put(path: String, b: PackedByteArray) -> void:
	var f:=FileAccess.open(path,FileAccess.WRITE); f.store_buffer(b); f.close()
func _initialize() -> void:
	call_deferred("run")
func run() -> void:
	if OS.get_environment("TRS_DEV054_TEST")!="1" or not OS.get_environment("TRS_DADOS").begins_with("/tmp/trs054-") or DirAccess.dir_exists_absolute(OS.get_environment("TRS_DADOS").path_join("saves")):
		quit(2); return
	var h=load("res://launcher.tscn").instantiate(); root.add_child(h); await process_frame
	var m=h.menu; m._casa_ativar(0)
	check(m.linhas.size()==1 and m.linhas[0]["id"]=="importar_rom")
	h._menu_ativar("new_game"); check(h.pending_boot_pick=="new")
	var folder: String=h.Converter.pasta_save(h.data); DirAccess.make_dir_recursive_absolute(folder)
	var base:=folder.path_join("ct_sram.srm"); var pages: Array[PackedByteArray]=[]
	for pg in range(3):
		var b:=PackedByteArray(); b.resize(8192); b.fill(0)
		for sl in range(3):
			b[sl*0xa00+0x5f3]=pg*3+sl+1
			b[sl*0xa00+0x581]=255; b[sl*0xa00+0x582]=255; b[sl*0xa00+0x212]=pg*3+sl+1
			b.encode_u16(0x1ff8+2*sl,0xe41b); b.encode_u16(0x1ff0+2*sl,sumslot(b,sl))
		pages.append(b);put(base+("" if pg==0 else ".page%d" % (pg+1)),b)
	check(h._save_total_slots()==9)
	check(h._native_slot_request(-1).is_empty() and h._native_slot_request(9).is_empty())
	for n in range(9):
		var req: Dictionary=h._native_slot_request(n); var sl:=n%3; var pg:=floori(n/3.0)
		check(req["pick"]==str(n+1) and req["sha"]==hash_bytes(pages[pg].slice(sl*0xa00,(sl+1)*0xa00)).hex_encode())
		check(h._native_slot_preview(n)==null)
		var path:=base+("" if pg==0 else ".page%d" % (pg+1))+".preview.slot%d" % sl
		var rgb:=PackedByteArray(); rgb.resize(256*224*3);rgb.fill(70+n)
		var preview: PackedByteArray="TRSPREV1".to_ascii_buffer()+String(req["sha"]).hex_decode()+hash_bytes(rgb)+rgb
		put(path,preview)
		var tx: Texture2D=h._native_slot_preview(n); check(tx!=null and tx.get_width()==256 and tx.get_height()==224)
		preview[72]^=1; put(path,preview); check(h._native_slot_preview(n)==null)
		preview[72]^=1;preview[8]^=1;put(path,preview);check(h._native_slot_preview(n)==null)
		preview[8]^=1;put(path,preview)
		h.play_mode="native";h._menu_ativar("native_slot:%d" % n)
		check(h.pending_boot_pick==str(n+1) and h.pending_boot_sha==req["sha"])
	for pg in range(3): check(h._save_bytes(base+("" if pg==0 else ".page%d" % (pg+1)))==pages[pg])
	h.play_mode="main";h._menu_ativar("new_game");check(h.pending_boot_pick=="new")
	for pg in range(3): check(h._save_bytes(base+("" if pg==0 else ".page%d" % (pg+1)))==pages[pg])
	h.status="Bancada sintética — sem dados comerciais."
	m.abrir_jogar(false);h.play_mode="native";m.atualizar();check(m.linhas.size()==10)
	check(m.play_preview.visible and m.play_preview.texture!=null)
	await process_frame
	if DisplayServer.get_name()!="headless":
		await create_timer(0.3).timeout; await RenderingServer.frame_post_draw
		if not OS.get_environment("TRS_TEST_CAPTURE").is_empty(): root.get_texture().get_image().save_png(OS.get_environment("TRS_TEST_CAPTURE"))
	print("DEV054 UI: %d checks passed" % checks);quit(0)
