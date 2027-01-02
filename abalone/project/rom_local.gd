extends RefCounted
# Only the original locally supplied USA dump is accepted; no network.
const Mods = preload("res://mods.gd")
const SIZE := 4194304
# Extensões que o seletor mostra e aceita (o conteúdo é sempre conferido pelo SHA-1, a extensão não prova nada).
const EXT_ROM := ["sfc","smc","bin","rom"]
const EXT_COMPACTADO := ["zip","7z","rar","gz","tar","xz","bz2"]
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
	if path.get_extension().to_lower() not in EXT_ROM: return PackedByteArray()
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
	if b.is_empty(): return {"ok":false,"erro":diagnose(path)}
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

# Diz, em português simples, POR QUE um arquivo não serve (só lê; nunca altera nada). Devolve "" se o arquivo serve.
static func diagnose(path: String) -> String:
	var nome := path.get_file()
	var ext := path.get_extension().to_lower()
	if DirAccess.dir_exists_absolute(path): return "«%s» é uma pasta, não um arquivo. Abra a pasta e escolha o arquivo .sfc ou .smc." % nome
	if not FileAccess.file_exists(path): return "Não achei o arquivo «%s». Ele foi movido ou apagado?" % nome
	if ext in EXT_COMPACTADO:
		return "«%s» é um arquivo compactado (.%s). Extraia-o antes (no Windows: botão direito › Extrair tudo; no Linux: extrair aqui) e escolha o arquivo .sfc ou .smc que sai de dentro. Nada foi alterado." % [nome, ext]
	if ext in ["srm","sav","state","ct","rsave","estado"]:
		return "«%s» é um arquivo de save, não a ROM. A ROM é um arquivo .sfc ou .smc com 4 MiB." % nome
	if ext in ["iso","cue","nds","3ds","img","chd","pbp","apk","exe","dll"]:
		return "«%s» (.%s) não é uma ROM de Super Nintendo. O jogo precisa da versão de Super Nintendo (SNES) de Chrono Trigger, em inglês dos EUA, num arquivo .sfc ou .smc." % [nome, ext]
	if ext not in EXT_ROM:
		return "«%s» não parece uma ROM: a extensão .%s não é .sfc nem .smc. Se for mesmo a ROM, renomeie para terminar em .sfc e tente de novo." % [nome, ext]
	var d := DirAccess.open(path.get_base_dir())
	if d != null and d.is_link(path.get_file()):
		return "«%s» é um atalho (link), e por segurança atalhos não são aceitos. Escolha o arquivo de verdade." % nome
	var f := FileAccess.open(path, FileAccess.READ)
	if f == null: return "Não consegui abrir «%s» para ler (sem permissão ou em uso por outro programa)." % nome
	var tam := f.get_length()
	f.close()
	if tam not in [SIZE, SIZE + 512]:
		var mib := "%.2f" % (tam / 1048576.0)
		var dica := ""
		if tam < SIZE: dica = " Parece uma ROM cortada, de outro jogo ou um download incompleto."
		elif tam > SIZE + 512: dica = " Parece uma imagem de outro sistema (PlayStation, DS) ou vários jogos juntos."
		return "«%s» tem %s MiB (%d bytes). A ROM certa de Chrono Trigger para Super Nintendo tem 4 MiB (%d bytes, ou %d com cabeçalho de 512 bytes).%s Nada foi alterado." % [nome, mib, tam, SIZE, SIZE + 512, dica]
	return "«%s» tem o tamanho certo, mas o conteúdo não é o Chrono Trigger USA original. Costuma ser a versão japonesa ou europeia, uma tradução, uma ROM com patch ou hack, ou um dump com defeito. O jogo precisa da versão USA sem modificações. Nada foi alterado." % nome

# Pastas onde as pessoas costumam deixar a ROM. [{"nome","path"}]
static func pastas_comuns() -> Array:
	var out: Array = []
	var home := OS.get_environment("USERPROFILE") if OS.get_name() == "Windows" else OS.get_environment("HOME")
	var cand := [["Downloads", OS.get_system_dir(OS.SYSTEM_DIR_DOWNLOADS)], ["Área de trabalho", OS.get_system_dir(OS.SYSTEM_DIR_DESKTOP)],
		["Documentos", OS.get_system_dir(OS.SYSTEM_DIR_DOCUMENTS)], ["Pasta pessoal", home]]
	var vistos := {}
	for c in cand:
		var p: String = String(c[1]).replace("\\", "/")
		if p.is_empty() or vistos.has(p) or not DirAccess.dir_exists_absolute(p): continue
		vistos[p] = true
		out.append({"nome": c[0], "path": p})
	if OS.get_name() == "Windows":
		for i in DirAccess.get_drive_count():
			var dn := DirAccess.get_drive_name(i)
			out.append({"nome": "Disco " + dn, "path": dn + "/"})
	return out

# Procura a ROM certa nas pastas comuns (e um nível de subpastas). Só lê; só confere arquivos com o tamanho certo.
# Devolve {"achou": caminho ou "", "recusados": [texto], "compactados": [caminho]}.
static func procurar(pastas: Array = []) -> Dictionary:
	var res := {"achou": "", "recusados": [], "compactados": []}
	var lista: Array = pastas if not pastas.is_empty() else pastas_comuns().map(func(c): return c["path"])
	var analisados := 0
	for base in lista:
		var dirs: Array = [String(base)]
		var top := DirAccess.open(String(base))
		if top != null:
			top.include_hidden = false
			for sub in top.get_directories():
				if dirs.size() < 40: dirs.append(String(base).path_join(sub))
		for dir in dirs:
			var dd := DirAccess.open(dir)
			if dd == null: continue
			var files := dd.get_files()
			files.sort()
			for n in files:
				var ext := n.get_extension().to_lower()
				var full: String = String(dir).path_join(n)
				if ext in EXT_COMPACTADO:
					if n.to_lower().contains("chrono") or n.to_lower().contains("trigger"):
						if full not in res["compactados"]: res["compactados"].append(full)
					continue
				if ext not in EXT_ROM: continue
				var fa := FileAccess.open(full, FileAccess.READ)
				if fa == null: continue
				var tam := fa.get_length()
				fa.close()
				if tam not in [SIZE, SIZE + 512]: continue
				analisados += 1
				if analisados > 200: return res
				if not verified_bytes(full).is_empty():
					res["achou"] = full
					return res
				res["recusados"].append(diagnose(full))
	return res
