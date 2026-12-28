extends SceneTree
# Com os pacotes de verdade instalados (TRS_MODS_REAIS = pasta mods/.installed), toda combinação de vozes que o menu
# oferece tem de abrir a partida: 512 eventos não bastavam para o Misto e o jogo recusava começar.
const Mods = preload("res://mods.gd")
const Bridge = preload("res://mods_nativo.gd")
func _init() -> void:
	var raiz := OS.get_environment("TRS_MODS_REAIS"); var dados := OS.get_environment("TRS_DADOS"); var n := 0; var ruins := 0
	var mods: Array = Mods.scan([raiz])["mods"]
	var base: Dictionary = JSON.parse_string(FileAccess.get_file_as_string(raiz.path_join(".choices.json")))
	for k in base.keys(): if k.begins_with("."): base.erase(k)
	for lingua in ["pt", "en"]:
		for ini in ["desligado", "fortes", "todos"]:
			for d in ["desligado"] + (["ligado", "unissono", "misto"] if lingua == "pt" else ["dialogo_en", "unissono_en", "misto_en"]):
				var e := base.duplicate()
				e["inimigos_sons"] = ini; e["voz_duplas"] = d
				if lingua == "en":
					for h in ["crono","marle","lucca","robo","frog","ayla","magus"]: e["voz_"+h] = "en"
					for t in ["idioma_interface","idioma_ptbr_nativo","idioma_textos_jogo"]: e.erase(t)
				var r: Dictionary = Bridge.planejar(mods, e, raiz, dados); n += 1
				if not r.get("ok", false): ruins += 1; print("FAIL: ", lingua, " ", ini, " ", d, ": ", r.get("erro", r))
	print("combinacoes_voz: %d combinações, %d recusadas" % [n, ruins]); quit(1 if ruins or n == 0 else 0)
