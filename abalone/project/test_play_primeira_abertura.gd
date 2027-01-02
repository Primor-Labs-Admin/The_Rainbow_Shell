extends SceneTree
# 23/12/2026: a primeira abertura instala os quatro pacotes obrigatórios mesmo com o Inimigos.trsmod (opcional) e outros
# arquivos na pasta mods, e já liga as vozes (Inimigos em "Todos os ataques e dor"). Também vale por cima de uma pasta
# "quebrada" (nenhum módulo instalado, só .choices.json). Uso: tests/play_primeira_abertura.sh (monta as pastas).
var checks := 0
var failures := 0
func ck(ok: bool, label: String):
	checks += 1
	if not ok:
		failures += 1; printerr("FAIL: " + label)
func _initialize(): call_deferred("run")
func ids(h) -> Array:
	return h.mods.map(func(m): return m["id"])
func run():
	var d := OS.get_environment("TRS_DADOS")
	if not d.begins_with("/tmp/trs-play-"): quit(2); return
	var h = load("res://launcher.tscn").instantiate(); root.add_child(h); await process_frame
	var presentes: Array = ids(h)
	for id in ["voz_crono", "golpes_novos", "idioma_ptbr_nativo", "apresentacao_widescreen", "menus_amplos", "retratos_novos", "inimigos_sons"]:
		ck(id in presentes, "instalado: " + id)
	ck(h._group_on("mapa_voz"), "Vozes de combate ligado")
	ck(h.choices.get("inimigos_sons", "") == "todos", "Inimigos em 'Todos os ataques e dor'")
	ck(h.choices.get("voz_crono", "") != "", "voz_crono tem opção escolhida")
	var linha := _vozes_linha(h)
	ck(linha.get("valor", "") == "Ligado" and linha.get("tipo", "") == "escolha", "tela Som: Vozes de combate Ligado com seletor: " + str(linha))
	ck(h.status_raw.begins_with("Recursos iniciais") or h.status_raw.begins_with("Pacote"), "mensagem: " + h.status_raw)
	# por cima de uma pasta quebrada: some tudo que foi instalado e fica só o .choices.json
	for id in presentes:
		if DirAccess.dir_exists_absolute(h.root.path_join(id)):
			OS.move_to_trash(h.root.path_join(id)) if false else _rm(h.root.path_join(id))
	var f := FileAccess.open(h.root.path_join(".choices.json"), FileAccess.WRITE); f.store_string("{}"); f.close()
	h.queue_free(); await process_frame
	var h2 = load("res://launcher.tscn").instantiate(); root.add_child(h2); await process_frame
	ck("voz_crono" in ids(h2) and "inimigos_sons" in ids(h2), "pasta quebrada: reinstala")
	ck(h2._group_on("mapa_voz") and h2.choices.get("inimigos_sons", "") == "todos", "pasta quebrada: vozes ligadas")
	var linha2 := _vozes_linha(h2)
	ck(linha2.get("valor", "") == "Ligado" and linha2.get("tipo", "") == "escolha", "pasta quebrada, tela Som: " + str(linha2))
	# 1.2.0: Dobra Viva e Sprites em HD começam ligados; desligados por quem joga, continuam desligados na próxima abertura
	for id in h2.PRONTOS:
		DirAccess.make_dir_recursive_absolute(h2.root.path_join(id))
		var g := FileAccess.open(h2.root.path_join(id).path_join("mod.json"), FileAccess.WRITE)
		g.store_string(JSON.stringify({"id": id, "name": id, "options": [{"id": "original", "name": "Desligado", "patches": []}, {"id": "ligado", "name": "Ligado", "patches": []}]})); g.close()
	# por cima da 1.1.9: sai o PNG dela que já tem WebP ao lado; fica o de outro tamanho (posto por quem joga) e o que não tem WebP
	var arte := Array(FileAccess.get_file_as_string("res://arte_119.txt").split("\n", false)).slice(0, 3).map(func(l): return l.split(" "))
	for i in 3:
		var png: String = h2.root.path_join(arte[i][1])
		DirAccess.make_dir_recursive_absolute(png.get_base_dir())
		var z := PackedByteArray(); z.resize(int(arte[i][0]) + (1 if i == 1 else 0))
		var w := FileAccess.open(png, FileAccess.WRITE); w.store_buffer(z); w.close()
		if i < 2: w = FileAccess.open(png.trim_suffix(".png") + ".webp", FileAccess.WRITE); w.store_string("RIFF"); w.close()
	h2.queue_free(); await process_frame
	var h3 = load("res://launcher.tscn").instantiate(); root.add_child(h3); await process_frame
	ck(not FileAccess.file_exists(h3.root.path_join(arte[0][1])), "arte da 1.1.9 por baixo da nova: sai")
	ck(FileAccess.file_exists(h3.root.path_join(arte[1][1])), "PNG de quem joga: fica")
	ck(FileAccess.file_exists(h3.root.path_join(arte[2][1])), "sem WebP ao lado: fica")
	for id in h3.PRONTOS:
		ck(h3.choices.get(id, "") == "ligado", "começa ligado: " + id)
		h3.choices[id] = "original"
	h3._save_choices()
	h3.queue_free(); await process_frame
	var h4 = load("res://launcher.tscn").instantiate(); root.add_child(h4); await process_frame
	for id in h4.PRONTOS:
		ck(h4.choices.get(id, "") == "original", "desligado continua desligado: " + id)
	print("checks=", checks, " failures=", failures)
	quit(1 if failures > 0 else 0)
func _rm(p: String) -> void:
	var dd := DirAccess.open(p)
	if dd == null: return
	dd.include_hidden = true
	for n in dd.get_files(): dd.remove(n)
	for n in dd.get_directories(): _rm(p.path_join(n))
	DirAccess.remove_absolute(p)
func _vozes_linha(h) -> Dictionary:
	for l in h._menu_linhas_base("audio"):
		if l["id"] == "vozes": return l
	return {}
