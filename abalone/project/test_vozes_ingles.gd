extends SceneTree
# 1.1.0: the duo/trio unison follows the game language. English game -> "unissono_en" (original English tech names,
# Vozes R14.9); Portuguese -> "unissono"; dialogue stays one; voices off stay off; an older Vozes without the English
# option keeps the Portuguese unison. Pure logic: fake modules, no game data.
const AudioMapa = preload("res://mods_audio.gd")
const Ponte = preload("res://mods_nativo.gd")
const Mods = preload("res://mods.gd")
var checks := 0
var failures := 0

func ck(ok: bool, label: String) -> void:
	checks += 1
	if not ok:
		failures += 1
		printerr("FAIL: " + label)

func duplas(com_ingles: bool, com_dialogo_en := false, com_misto := false) -> Dictionary:
	var opts: Array = [
		{"id":"desligado","name":"Desligado (original)","patches":[]},
		{"id":"ligado","name":"Ligado","patches":[],"mapa_voz":"eventos_voz.txt"},
		{"id":"unissono","name":"Uníssono","patches":[],"mapa_voz":"eventos_voz_unissono.txt"},
	]
	if com_ingles:
		opts.append({"id":"unissono_en","name":"Uníssono em inglês","patches":[],"mapa_voz":"eventos_voz_unissono_en.txt"})
	if com_dialogo_en:
		opts.append({"id":"dialogo_en","name":"Diálogo em inglês","patches":[],"mapa_voz":"eventos_voz_dialogo_en.txt"})
	if com_misto:
		opts.append({"id":"misto","name":"Misto","patches":[],"mapa_voz":"eventos_voz_misto.txt"})
		opts.append({"id":"misto_en","name":"Misto em inglês","patches":[],"mapa_voz":"eventos_voz_misto_en.txt"})
	return {"id":"voz_duplas","name":"Vozes das técnicas duplas e triplas","options":opts}

func modulos(com_ingles: bool, com_dialogo_en := false, com_misto := false) -> Array:
	return [
		{"id":"voz_crono","options":[{"id":"desligado","patches":[]},{"id":"ligado","patches":[],"mapa_voz":"eventos_voz.txt"}] + ([{"id":"en","patches":[],"mapa_voz":"eventos_voz_en.txt"}] if com_ingles else [])},
		duplas(com_ingles, com_dialogo_en, com_misto),
		{"id":"idioma_interface","options":[{"id":"off","patches":[]},{"id":"pt","patches":[],"catalogo_interface":"catalogo.txt"}]},
		{"id":"idioma_ptbr_nativo","options":[{"id":"off","patches":[]},{"id":"pt","patches":[],"texto_nativo":"texto.ctxt"}]},
		{"id":"textos_jogo_ptbr","options":[{"id":"off","patches":[]},{"id":"pt","patches":[],"textos_jogo":"textos_jogo.txt"}]},
	]

# 28/12: modo Misto (sorteio a cada golpe, feito pelo motor): o lançador só escolhe o mapa certo.
func misto() -> void:
	ck(AudioMapa.mapa_voz_ok("eventos_voz_misto.txt") and AudioMapa.mapa_voz_ok("eventos_voz_misto_en.txt"), "Misto maps accepted")
	var ok_l := "*\tt57\t0\tu.mp3\tabertura\tuni\n*\tt57\t0\ta.mp3\tabertura\tdia\n*\tt57\t100\tb.mp3\tabertura\tdia\n"
	ck(AudioMapa.parsear(ok_l)["ok"], "Misto map with uni/dia column parses")
	ck(not AudioMapa.parsear("*\tt57\t0\tu.mp3\tabertura\tzzz\n")["ok"], "control: unknown group refused")
	ck(not AudioMapa.parsear("*\tt57\t0\tu.mp3\tanimacao\tuni\n")["ok"], "control: group only on the opening phase")
	ck(not AudioMapa.parsear("*\tataque\t0\tu.mp3\tabertura\tuni\n")["ok"], "control: group only on techniques")
	ck(not AudioMapa.parsear("*\tt57\t0\tu.mp3\tabertura\tuni\tx\n")["ok"], "control: seven columns refused")
	var h = load("res://launcher_nativo.gd").new()
	h.mods = modulos(true, true, true)
	h.choices = {}
	h.vozes_duplas = "misto"
	h._group_set("mapa_voz", true)
	ck(h.choices.get("voz_duplas", "") == "misto_en" and h._tem_misto(), "English game, Misto: English Misto")
	ck(h._vozes_duplas_rotulo() == "Misto em inglês" and h._vozes_duplas_modos() == ["unissono","dialogo","misto"], "Misto label and cycle")
	h._language_set(true)
	ck(h.choices.get("voz_duplas", "") == "misto", "Portuguese game, Misto: Portuguese Misto")
	ck(h._vozes_duplas_rotulo() == "Misto", "Portuguese label")
	h.vozes_duplas = "dialogo"
	h._vozes_duplas_atualiza()
	ck(h.choices.get("voz_duplas", "") == "ligado", "control: dialogue still chosen when asked")
	h.vozes_duplas = "unissono"
	h._vozes_duplas_atualiza()
	ck(h.choices.get("voz_duplas", "") == "unissono", "control: unison still chosen when asked")
	h.free()
	# Older Vozes without Misto: the preference is kept but the unison plays; the cycle has only two modes.
	var o = load("res://launcher_nativo.gd").new()
	o.mods = modulos(true, true, false)
	o.choices = {}
	o.vozes_duplas = "misto"
	o._group_set("mapa_voz", true)
	ck(o.choices.get("voz_duplas", "") == "unissono_en" and not o._tem_misto() and o._vozes_duplas_modos() == ["unissono","dialogo"], "older Vozes: Misto falls back to unison (EN)")
	o._language_set(true)
	ck(o.choices.get("voz_duplas", "") == "unissono" and o._vozes_duplas_rotulo() == "Uníssono", "older Vozes: Misto falls back to unison (PT)")
	o.free()

func write(path: String, value: String) -> void:
	DirAccess.make_dir_recursive_absolute(path.get_base_dir())
	var f := FileAccess.open(path, FileAccess.WRITE)
	f.store_string(value)
	f.close()

func apagar(dir: String) -> void:
	var d := DirAccess.open(dir)
	if d == null:
		return
	for sub in d.get_directories():
		apagar(dir.path_join(sub))
	for f in d.get_files():
		DirAccess.remove_absolute(dir.path_join(f))
	DirAccess.remove_absolute(dir)

# Motor plan with a synthetic module (no game data): the English option feeds only the English unison files.
func planejamento() -> void:
	var t := "/tmp/trs-vozes-en-%d-%d" % [OS.get_process_id(), Time.get_ticks_usec()]
	var root := t.path_join("installed")
	var data := t.path_join("data")
	DirAccess.make_dir_recursive_absolute(data.path_join("mods"))
	var dd := root.path_join("voz_duplas")
	var dup := duplas(true)
	dup["_dir"] = dd
	write(dd.path_join("mod.json"), JSON.stringify(dup))
	for f in ["dialogo/t60_a_lucca.mp3","dialogo/t60_b_crono.mp3","unissono/t60.mp3","unissono_en/t60.mp3"]:
		write(dd.path_join(f), "audio sintetico " + f)
	write(dd.path_join("eventos_voz.txt"), "*\tt60\t0\tdialogo/t60_a_lucca.mp3\n*\tt60\t104\tdialogo/t60_b_crono.mp3\n")
	write(dd.path_join("eventos_voz_unissono.txt"), "*\tt60\t0\tunissono/t60.mp3\n")
	write(dd.path_join("eventos_voz_unissono_en.txt"), "*\tt60\t0\tunissono_en/t60.mp3\n")
	ck(Mods._validate(dup) == "", "module with dialogue, PT unison and EN unison is valid")
	var pe := Ponte.planejar([dup], {"voz_duplas":"unissono_en"}, root, data)
	var me := FileAccess.get_file_as_string(String(pe["env"].get("CT_VOZ_MAPA",""))) if pe["ok"] else ""
	ck(pe["ok"] and pe["env"]["CT_VOZES"] == "1", "EN unison turns voices on")
	ck(me == "*\tt60\t0\tvoz_duplas/unissono_en/t60.mp3\n", "EN unison: one English line per tech, at the start")
	var pu := Ponte.planejar([dup], {"voz_duplas":"unissono"}, root, data)
	var mu := FileAccess.get_file_as_string(String(pu["env"].get("CT_VOZ_MAPA",""))) if pu["ok"] else ""
	ck(mu == "*\tt60\t0\tvoz_duplas/unissono/t60.mp3\n", "PT unison unchanged")
	# English dialogue: A at the start, B after A (delays kept), files under dialogo_en/.
	var dup2 := duplas(true, true)
	dup2["_dir"] = dd
	write(dd.path_join("mod.json"), JSON.stringify(dup2))
	for f2 in ["dialogo_en/t60_a_lucca.mp3","dialogo_en/t60_b_crono.mp3"]:
		write(dd.path_join(f2), "audio sintetico " + f2)
	write(dd.path_join("eventos_voz_dialogo_en.txt"), "*\tt60\t0\tdialogo_en/t60_a_lucca.mp3\n*\tt60\t98\tdialogo_en/t60_b_crono.mp3\n")
	var pd := Ponte.planejar([dup2], {"voz_duplas":"dialogo_en"}, root, data)
	var md := FileAccess.get_file_as_string(String(pd["env"].get("CT_VOZ_MAPA",""))) if pd["ok"] else ""
	ck(pd["ok"] and md == "*\tt60\t0\tvoz_duplas/dialogo_en/t60_a_lucca.mp3\n*\tt60\t98\tvoz_duplas/dialogo_en/t60_b_crono.mp3\n", "EN dialogue: two lines with the call-and-response delay")
	DirAccess.remove_absolute(dd.path_join("dialogo_en/t60_b_crono.mp3"))
	ck(not Ponte.planejar([dup2], {"voz_duplas":"dialogo_en"}, root, data)["ok"], "control: EN dialogue with a missing file is refused")
	write(dd.path_join("mod.json"), JSON.stringify(dup))
	DirAccess.remove_absolute(dd.path_join("unissono_en/t60.mp3"))
	ck(not Ponte.planejar([dup], {"voz_duplas":"unissono_en"}, root, data)["ok"], "control: EN unison with a missing file is refused")
	ck(Ponte.planejar([dup], {"voz_duplas":"unissono"}, root, data)["ok"], "PT unison still works without the English files")
	apagar(t)
	ck(not DirAccess.dir_exists_absolute(t), "temporary folder removed")

func _initialize() -> void:
	call_deferred("run")

func run() -> void:
	# Map names: the three known ones pass, anything else is refused (an older launcher refuses the new one too).
	ck(AudioMapa.mapa_voz_ok("eventos_voz.txt"), "dialogue map accepted")
	ck(AudioMapa.mapa_voz_ok("eventos_voz_unissono.txt"), "PT unison map accepted")
	ck(AudioMapa.mapa_voz_ok("eventos_voz_unissono_en.txt"), "EN unison map accepted")
	ck(AudioMapa.mapa_voz_ok("eventos_voz_en.txt"), "EN solo map accepted")
	ck(AudioMapa.mapa_voz_ok("eventos_voz_dialogo_en.txt"), "EN dialogue map accepted")
	ck(not AudioMapa.mapa_voz_ok("eventos_voz_unissono_es.txt"), "unknown map refused")
	ck(not AudioMapa.mapa_voz_ok("../eventos_voz_unissono_en.txt"), "path in map name refused")

	var h = load("res://launcher_nativo.gd").new()
	h.mods = modulos(true)
	h.choices = {}
	h.vozes_duplas = "unissono"
	# English game (no Portuguese resource chosen), voices on.
	ck(h._jogo_em_ingles(), "no PT resource = English game")
	h._group_set("mapa_voz", true)
	ck(h.choices.get("voz_duplas", "") == "unissono_en", "English game: English unison")
	ck(h.choices.get("voz_crono", "") == "en", "English game: English solo lines")
	ck(h._uni_ingles_ativo(), "row shows English unison")
	# Portuguese game: the duo module moves to the Portuguese unison.
	h._language_set(true)
	ck(not h._jogo_em_ingles(), "PT resources = Portuguese game")
	ck(h.choices.get("voz_duplas", "") == "unissono", "Portuguese game: Portuguese unison")
	ck(not h._uni_ingles_ativo(), "row shows plain unison")
	ck(h.choices.get("voz_crono", "") == "ligado", "Portuguese game: Portuguese solo lines")
	# Back to English.
	h._language_set(false)
	ck(h.choices.get("voz_duplas", "") == "unissono_en", "back to English: English unison")
	ck(h.choices.get("voz_crono", "") == "en", "back to English: English solo lines")
	# An older Vozes without the English solo option keeps the Portuguese solo lines.
	var antigo = load("res://launcher_nativo.gd").new()
	antigo.mods = modulos(false)
	antigo.choices = {}
	antigo._group_set("mapa_voz", true)
	ck(antigo.choices.get("voz_crono", "") == "ligado", "older Vozes: Portuguese solo lines kept")
	# Dialogue does not depend on the language.
	h.vozes_duplas = "dialogo"
	h._vozes_duplas_atualiza()
	ck(h.choices.get("voz_duplas", "") == "unissono_en", "dialogue preference in English game: still the English unison")
	ck(h._uni_ingles_ativo(), "dialogue preference in English game: row shows English unison")
	h._language_set(true)
	ck(h.choices.get("voz_duplas", "") == "ligado", "dialogue in Portuguese game")
	ck(not h._uni_ingles_ativo(), "dialogue in Portuguese game: no English unison label")
	# Voices off stay off when the language changes.
	h.vozes_duplas = "unissono"
	h._group_set("mapa_voz", false)
	ck(not h.choices.has("voz_duplas") and not h.choices.has("voz_crono"), "voices off")
	h._language_set(false)
	ck(not h.choices.has("voz_duplas"), "voices stay off after language change (EN)")
	h._language_set(true)
	ck(not h.choices.has("voz_duplas"), "voices stay off after language change (PT)")
	# Older Vozes (R14.8, no English option): English game keeps the Portuguese unison.
	h.mods = modulos(false)
	h.choices = {}
	h.vozes_duplas = "unissono"
	h._group_set("mapa_voz", true)
	ck(h._jogo_em_ingles() and h.choices.get("voz_duplas", "") == "unissono", "older Vozes: Portuguese unison in English game")
	ck(not h._uni_ingles_ativo(), "older Vozes: no English unison label")
	# Control: with the English option present but the Portuguese game, never English.
	h.mods = modulos(true)
	h.choices = {}
	h._language_set(true)
	h._group_set("mapa_voz", true)
	ck(h.choices.get("voz_duplas", "") == "unissono", "control: Portuguese game never picks English")
	# 1.1.2: Vozes R14.12 has the English dialogue too: the English game offers the same two options as Portuguese.
	var d = load("res://launcher_nativo.gd").new()
	d.mods = modulos(true, true)
	d.choices = {}
	d.vozes_duplas = "unissono"
	d._group_set("mapa_voz", true)
	ck(d.choices.get("voz_duplas", "") == "unissono_en", "R14.12 English game, unison preference: English unison")
	ck(not d._uni_ingles_ativo() and d._dialogo_ingles_tem(), "R14.12: the row is a real choice in English")
	d.vozes_duplas = "dialogo"
	d._vozes_duplas_atualiza()
	ck(d.choices.get("voz_duplas", "") == "dialogo_en", "R14.12 English game, dialogue preference: English dialogue")
	ck(d.choices.get("voz_crono", "") == "en", "R14.12: solo lines stay English with the English dialogue")
	d._language_set(true)
	ck(d.choices.get("voz_duplas", "") == "ligado", "R14.12 Portuguese game, dialogue preference: Portuguese dialogue (never English)")
	d.vozes_duplas = "unissono"
	d._vozes_duplas_atualiza()
	ck(d.choices.get("voz_duplas", "") == "unissono", "R14.12 Portuguese game, unison: Portuguese unison")
	# 27/12: boss lines with Portuguese words stay out of the English game; grunts, moans and laughs serve both.
	for f in ["Ozzie_Me_Acuda","Azala_Ajoelhe-se","Slash_Derrota","Mae_Cerebro_Alvo_Detectado","Azala_Dor2","Gato_Dor2","Masamune_Dor1","Yakra_Dor3"]:
		ck(AudioMapa.fala_em_portugues("inimigo","vozes/%s_voz.mp3" % f), "spoken in Portuguese: " + f)
	for f in ["Ozzie_Dor2","Azala_Dor3","Yakra_Dor4","Azala_Gemido2","Flea_Fufufu","Dalton_Hohoho","Silencio1"]:
		ck(not AudioMapa.fala_em_portugues("inimigo","vozes/%s_voz.mp3" % f), "no words: " + f)
	# Every boss line of the source package has its English recording (same name, vozes_en/), in both maps.
	var pacote_ini := ProjectSettings.globalize_path("res://").path_join("../../vozes/inimigos_sons").simplify_path()
	if DirAccess.dir_exists_absolute(pacote_ini):
		for m in ["eventos_inimigos.txt","eventos_inimigos_todos.txt"]:
			var faltam: Array = []
			for l in AudioMapa.parsear(FileAccess.get_file_as_string(pacote_ini.path_join(m)))["linhas"]:
				var p: PackedStringArray = String(l).split("\t")
				if AudioMapa.fala_em_portugues(p[0],p[3]) and not FileAccess.file_exists(pacote_ini.path_join("vozes_en/"+p[3].get_file())): faltam.append(p[3])
			ck(faltam.is_empty(), "English recording for every line of %s: %s" % [m, str(faltam)])
	# Each solo tech says its own name in English: one recording per tech, none borrowed from another (Confuse used Slash and Cyclone).
	var vozes_dir := ProjectSettings.globalize_path("res://").path_join("../../vozes").simplify_path()
	if DirAccess.dir_exists_absolute(vozes_dir):
		for quem in ["crono","marle","lucca","robo","frog","ayla","magus"]:
			var dir_ := vozes_dir.path_join("voz_"+quem)
			var dono := {}
			var ruins: Array = []
			for l in AudioMapa.parsear(FileAccess.get_file_as_string(dir_.path_join("eventos_voz_en.txt")))["linhas"]:
				var p: PackedStringArray = String(l).split("\t")
				if not p[1].begins_with("t"): continue
				if dono.get(p[3],p[1]) != p[1] or not FileAccess.file_exists(dir_.path_join(p[3])): ruins.append(String(l))
				dono[p[3]] = p[1]
			ck(ruins.is_empty() and dono.size() >= 8, "one English recording per tech: %s %s" % [quem, str(ruins)])
	ck(not AudioMapa.fala_em_portugues("inimigo","sons/chefe_heckran_rugido.mp3") and not AudioMapa.fala_em_portugues("crono","vozes/x_voz.mp3"), "sounds and party voices untouched")
	d.free()
	h.free()
	misto()
	planejamento()
	print("test_vozes_ingles: %d checks, %d failures" % [checks, failures])
	quit(1 if failures > 0 or checks == 0 else 0)
