extends SceneTree
# R17: actual host API with different synthetic package versions, no game data.
const Mods=preload("res://mods.gd")
const Host=preload("res://launcher_nativo.gd")
var checks:=0
var failures:=0
func ck(ok: bool, label: String) -> void:
	checks+=1
	if not ok:
		failures+=1
		printerr("FAIL: "+label)
func _initialize() -> void:
	call_deferred("run")
func pack(path: String, version: int, valid: bool=true) -> void:
	var z:=ZIPPacker.new()
	if z.open(path)!=OK: push_error("zip open failed");return
	var opt: Array=[{"id":"off","name":"Original","patches":[]},{"id":"v%d"%version,"name":"Synthetic","patches":[{"addr":"C0:0000","bytes":"%02X"%version}]}]
	var m: Dictionary={"id":"r17_fixture","name":"Fixture v%d"%version,"version":str(version),"options":opt}
	if not valid: m.erase("options")
	for item in [["pacote.json",JSON.stringify({"nome":"R17 fixture"})],["r17_fixture/mod.json",JSON.stringify(m)],["r17_fixture/README.txt","Synthetic version %d"%version]]:
		if z.start_file(item[0])!=OK: push_error("zip entry failed");return
		if z.write_file(String(item[1]).to_utf8_buffer())!=OK: push_error("zip write failed");return
		if z.close_file()!=OK: push_error("zip close entry failed");return
	if z.close()!=OK: push_error("zip close failed");return
func run() -> void:
	var data:=OS.get_environment("TRS_DADOS")
	var inbox:=ProjectSettings.globalize_path("res://").path_join("../../mods").simplify_path()
	if not data.begins_with("/tmp/trs-r17-mod-") or not inbox.begins_with("/tmp/trs-r17-mod-") or DirAccess.dir_exists_absolute(inbox):
		quit(2);return
	var h:=Host.new();root.add_child(h);await process_frame
	var a:=inbox.path_join("fixture-v1.trsmod")
	var b:=inbox.path_join("fixture-v2.trsmod")
	var bad:=inbox.path_join("fixture-invalid.trsmod")
	pack(a,1);pack(b,2);pack(bad,3,false)
	var ha:=FileAccess.get_sha256(a);var hb:=FileAccess.get_sha256(b)
	var ca:=Mods.pacote_conferir(a);var cb:=Mods.pacote_conferir(b)
	ck(ca["ok"] and cb["ok"] and ha!=hb,"distinct valid versions")
	ck(not Mods.pacote_conferir(bad)["ok"],"invalid replacement preflight")
	h._import_mod(a)
	ck(h.mods.size()==1 and h._source_receipt("r17_fixture")==ha,"v1 installed and authenticated")
	var zero:=PackedByteArray();zero.resize(16)
	var chosen: Dictionary={"r17_fixture":"v1"}
	h.choices=chosen.duplicate()
	ck(Mods.apply(zero,h.mods,h.choices)["rom"][0]==1,"v1 explicit selection")
	var manifest:=h.root.path_join("r17_fixture/mod.json")
	var old:=FileAccess.get_file_as_bytes(manifest)
	h._import_mod(bad)
	ck(h.status.begins_with("Pacote recusado") and FileAccess.get_file_as_bytes(manifest)==old,"bad update leaves v1 untouched")
	h._import_mod(b)
	ck(h.status.begins_with("Já instalado") and h._source_receipt("r17_fixture")==ha,"direct overwrite refused")
	ck(FileAccess.get_file_as_bytes(manifest)==old and h.choices==chosen,"v1 bytes and choices retained")
	# Remove source temporarily: catalogue must fall back, installed bytes retained.
	ck(DirAccess.rename_absolute(a,a+".held")==OK,"hide v1 source")
	h._refresh_mods()
	ck(h.mods.is_empty() and h.choices.is_empty() and FileAccess.get_file_as_bytes(manifest)==old,"receipt mismatch disables old cache")
	ck(Mods.apply(zero,h.mods,{})["rom"]==zero,"original fallback with no source")
	ck(DirAccess.rename_absolute(a+".held",a)==OK,"restore v1 source")
	h._refresh_mods()
	ck(h.mods.size()==1,"v1 restored")
	h.choices=chosen.duplicate()
	h.pkg_idx=h.packages.find("R17 fixture")
	ck(h.pkg_idx>=0,"package available for removal")
	h._remove_confirm();h.modal_abalone.canceled.emit();await process_frame
	ck(h.mods.size()==1 and h.choices==chosen,"cancel removal preserves v1")
	h._remove_confirm();h.modal_abalone.confirmed.emit();await process_frame
	ck(h.mods.is_empty() and h.choices.is_empty() and not FileAccess.file_exists(manifest),"explicit removal clears selection")
	ck(FileAccess.get_sha256(a)==ha and FileAccess.get_sha256(b)==hb,"both original archives retained")
	h._import_mod(b)
	ck(h.mods.size()==1 and h._source_receipt("r17_fixture")==hb,"v2 installed and authenticated")
	ck(FileAccess.get_file_as_bytes(manifest)!=old and h.choices.is_empty(),"v2 new bytes starts neutral")
	ck(Mods.apply(zero,h.mods,chosen)["rom"]==zero,"stale v1 option falls back to original")
	ck(Mods.apply(zero,h.mods,{"r17_fixture":"v2"})["rom"][0]==2 and zero[0]==0,"v2 explicit selection only, original intact")
	# Roll back with retained v1 archive.
	h.pkg_idx=h.packages.find("R17 fixture");h._remove_confirm();h.modal_abalone.confirmed.emit();await process_frame
	h._import_mod(a)
	ck(h.mods.size()==1 and h._source_receipt("r17_fixture")==ha and FileAccess.get_file_as_bytes(manifest)==old,"rollback v1 exact bytes")
	ck(h.choices.is_empty() and FileAccess.get_sha256(b)==hb,"rollback neutral and v2 preserved")
	h.set_process(false);h.menu_music.stop();h.menu_music.stream=null;h.queue_free();await process_frame;await create_timer(0.2).timeout
	print("R17 MOD UPDATE: ",checks," checks, ",failures," failures")
	quit(1 if failures else 0)
