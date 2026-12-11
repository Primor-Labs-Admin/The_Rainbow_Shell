extends RefCounted
# Only the original locally supplied USA dump is accepted; no network.
const Mods = preload("res://mods.gd")
const SIZE := 4194304
const USA_SHA1 := "de5822f4f2f7a55acb8926d4c0eaa63d5d989312"
# Optional copy of the player's ROM, beside the data folder. Until 11/12/2026 it lived in ROM_ANTIGA; the first
# preparation copies that folder to "rom" (never moves or deletes it), and the old one is used while the copy is missing.
const ROM_ANTIGA := "time-egg/rom"
static func folder(data: String) -> String:
	if not OS.get_environment("TRS_DADOS").is_empty(): return data.path_join("rom")
	var nova := data.get_base_dir().path_join("rom")
	var antiga := data.get_base_dir().path_join(ROM_ANTIGA)
	if not DirAccess.dir_exists_absolute(nova) and DirAccess.dir_exists_absolute(antiga) and Mods.native_root_safe(antiga): return antiga
	return nova
static func prepare_dir(data: String) -> bool:
	if not Mods.native_root_safe(data): return false
	if OS.get_environment("TRS_DADOS").is_empty():
		var nova := data.get_base_dir().path_join("rom")
		var antiga := data.get_base_dir().path_join(ROM_ANTIGA)
		if not DirAccess.dir_exists_absolute(nova) and Mods.native_root_safe(antiga):
			preload("res://migrar_pasta.gd").copiar(antiga, nova)
	var target:=folder(data)
	var parent:=target.get_base_dir()
	if not Mods.native_root_safe(parent): return false
	var d := DirAccess.open(parent)
	if d==null or d.is_link("rom") or d.file_exists("rom"): return false
	if not d.dir_exists("rom") and d.make_dir("rom")!=OK: return false
	return Mods.native_root_safe(target)

static func verified_bytes(path: String) -> PackedByteArray:
	if path.get_extension().to_lower() not in ["sfc","smc"]: return PackedByteArray()
	var d := DirAccess.open(path.get_base_dir())
	if d==null or d.is_link(path.get_file()) or not d.file_exists(path.get_file()): return PackedByteArray()
	var f := FileAccess.open(path,FileAccess.READ)
	if f==null or f.get_length() not in [SIZE,SIZE+512]: return PackedByteArray()
	if f.get_length()==SIZE+512: f.seek(512)
	var b:=f.get_buffer(SIZE)
	var hash:=HashingContext.new()
	hash.start(HashingContext.HASH_SHA1); hash.update(b)
	return b if b.size()==SIZE and hash.finish().hex_encode()==USA_SHA1 else PackedByteArray()
static func existing(data: String) -> String:
	if not prepare_dir(data): return ""
	var path:=folder(data).path_join("ct_usa.sfc")
	if not verified_bytes(path).is_empty(): return path
	# DEV08: the player may copy the dump with its own name ("Chrono Trigger (USA).sfc"...).
	# Any regular .sfc/.smc in this folder that verifies as the USA original is accepted;
	# import_file() then copies it to ct_usa.sfc. The player's file is never moved or changed.
	var d := DirAccess.open(folder(data))
	if d==null: return ""
	var names := d.get_files()
	names.sort()
	for n in names:
		if n=="ct_usa.sfc" or n.begins_with("ct-import-") or d.is_link(n): continue
		var candidate:=folder(data).path_join(n)
		if not verified_bytes(candidate).is_empty(): return candidate
	return ""
static func import_file(path: String,data: String) -> Dictionary:
	if not prepare_dir(data): return {"ok":false,"erro":"Pasta local da ROM insegura."}
	var b:=verified_bytes(path)
	if b.is_empty(): return {"ok":false,"erro":"ROM recusada. Use Chrono Trigger USA original (.sfc ou .smc, 4 MiB ou +512 B). Nenhum arquivo foi alterado."}
	var dir:=folder(data)
	var dest:=dir.path_join("ct_usa.sfc")
	var d:=DirAccess.open(dir)
	if d.is_link("ct_usa.sfc") or d.dir_exists("ct_usa.sfc"): return {"ok":false,"erro":"Destino da ROM inseguro; nenhum arquivo alterado."}
	if d.file_exists("ct_usa.sfc"):
		if not verified_bytes(dest).is_empty(): return {"ok":true,"path":dest}
		return {"ok":false,"erro":"Já existe um arquivo incompatível em "+dest+". Mova-o manualmente antes de tentar novamente."}
	var temp:="ct-import-%d-%d.sfc" % [OS.get_process_id(),Time.get_ticks_usec()]
	if d.file_exists(temp) or d.dir_exists(temp) or d.is_link(temp): return {"ok":false,"erro":"Destino temporário ocupado."}
	var tmp:=dir.path_join(temp)
	var f:=FileAccess.open(tmp,FileAccess.WRITE)
	if f==null: return {"ok":false,"erro":"Não foi possível copiar a ROM."}
	f.store_buffer(b); f.flush(); var err:=f.get_error(); f.close()
	if err!=OK or verified_bytes(tmp).is_empty() or d.file_exists("ct_usa.sfc") or d.dir_exists("ct_usa.sfc") or d.is_link("ct_usa.sfc") or d.rename(temp,"ct_usa.sfc")!=OK:
		d.remove(temp)
		return {"ok":false,"erro":"Falha ao copiar/verificar a ROM; original preservado."}
	return {"ok":true,"path":dest}
