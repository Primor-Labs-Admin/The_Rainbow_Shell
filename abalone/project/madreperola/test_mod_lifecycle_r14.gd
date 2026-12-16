extends SceneTree
# Real launcher import/removal APIs, genuine published modules, zero game data.
const Mods = preload("res://mods.gd")
const Host = preload("res://launcher_nativo.gd")
var checks := 0
var failures := 0
func ck(ok: bool, label: String) -> void:
	checks += 1
	if not ok:
		failures += 1
		printerr("FAIL: "+label)
func _initialize() -> void:
	call_deferred("run")
func run() -> void:
	var data := OS.get_environment("TRS_DADOS")
	var source := OS.get_environment("R14_MOD_SOURCE")
	var inbox := ProjectSettings.globalize_path("res://").path_join("../../mods").simplify_path()
	if not data.begins_with("/tmp/trs-r14-mods-") or not inbox.begins_with("/tmp/trs-r14-mods-") or DirAccess.dir_exists_absolute(inbox) or source.is_empty():
		quit(2)
		return
	var h := Host.new()
	root.add_child(h)
	await process_frame
	ck(h.mods.is_empty() and h.choices.is_empty(),"clean profile has no modules")
	var expected: Dictionary = {}
	for name_ in ["Extensoes.trsmod","Idioma.trsmod","Vozes.trsmod","Widescreen.trsmod"]:
		var src := source.path_join(name_)
		var dst := inbox.path_join(name_)
		var hash_ := FileAccess.get_sha256(src)
		ck(not hash_.is_empty() and DirAccess.copy_absolute(src,dst)==OK,"copy published "+name_)
		var checked := Mods.pacote_conferir(dst)
		ck(checked["ok"],"preflight "+name_+" "+str(checked["erros"]))
		if not checked["ok"]: continue
		h._import_mod(dst)
		ck(h.status.begins_with("Pacote instalado"),"host import "+name_+" "+h.status)
		var pkg: String = checked["nome"]
		expected[pkg] = checked["mods"].keys()
		for id in checked["mods"]:
			ck(h._source_receipt(id)==hash_,"source receipt "+id)
			ck(FileAccess.get_sha256(h.root.path_join(id).path_join("mod.json"))==Mods.sha(checked["arquivos"][id+"/mod.json"],HashingContext.HASH_SHA256),"manifest identity "+id)
		var before := h.mods.size()
		h._import_mod(dst)
		ck(h.status.begins_with("Já instalado:") and h.mods.size()==before,"duplicate refusal "+name_)
		# Removal of original source disables all its installed IDs, without deleting files.
		var hidden := dst+".held"
		ck(DirAccess.rename_absolute(dst,hidden)==OK,"temporarily remove source "+name_)
		h._refresh_mods()
		var ids: Array = h.mods.map(func(m):return m["id"])
		for id in checked["mods"]:
			ck(not ids.has(id) and DirAccess.dir_exists_absolute(h.root.path_join(id)),"fallback without source "+id)
		ck(DirAccess.rename_absolute(hidden,dst)==OK,"restore source "+name_)
		h._refresh_mods()
		ck(h.mods.size()==before,"restore verified modules "+name_)
		# Existing update policy: remove explicitly, then import replacement.
		h.pkg_idx=h.packages.find(pkg)
		ck(h.pkg_idx>=0,"package listed "+pkg)
		if h.pkg_idx<0: continue
		h._remove_confirm()
		ck(h.modal_abalone!=null,"removal confirmation "+pkg)
		if h.modal_abalone==null: continue
		h.modal_abalone.confirmed.emit()
		await process_frame
		ck(not h.packages.has(pkg) and FileAccess.get_sha256(dst)==hash_,"remove installed only "+pkg+" "+h.status)
		h._import_mod(dst)
		ck(h.status.begins_with("Pacote instalado") and h.mods.size()==before,"reimport/update policy "+pkg)
	ck(expected.size()==4 and h.packages.size()==4,"four independent packages coexist")
	# Use only synthetic byte buffers to test patch conflict and fallback.
	var zero := PackedByteArray()
	zero.resize(16)
	var one := {"id":"r14_a","name":"A","options":[{"id":"off","name":"off","patches":[]},{"id":"on","name":"on","patches":[{"addr":"C0:0000","bytes":"01"}]}]}
	var two := {"id":"r14_b","name":"B","options":[{"id":"off","name":"off","patches":[]},{"id":"on","name":"on","patches":[{"addr":"C0:0000","bytes":"02"}]}]}
	var result := Mods.apply(zero,[one,two],{"r14_a":"on","r14_b":"on"})
	ck(result["applied"].size()==1 and result["errors"].size()==1 and result["rom"][0]==1 and zero[0]==0,"conflicting patch refused; source unchanged")
	var neutral := Mods.apply(zero,[one,two],{})
	ck(neutral["rom"]==zero and neutral["errors"].is_empty(),"original fallback")
	print("R14 MOD lifecycle: ",checks," checks, ",failures," failures")
	quit(1 if failures else 0)
