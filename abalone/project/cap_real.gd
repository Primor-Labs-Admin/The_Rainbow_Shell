extends SceneTree
# Capturas do Abalone de verdade (launcher.tscn) sobre sessões reais gravadas por tools/te_host.py (NOME.taf + NOME.tui).
#   TRS_DADOS=/tmp/trsui-… TRS_CAP_SESS=<pasta com NOME.taf e NOME.tui> TRS_TEST_CAPTURE_DIR=<saída> [TRS_TEST_TAMANHO=1920x1080]
#   TRS_CAP_TEMAS=abalone,madreperola,timeegg  TRS_CAP_MEDIR=1 (só mede: lista os textos que ficam fora da janela)
# Nada do jogo entra no Git: as sessões e as capturas ficam fora do repositório.
var h

func _initialize() -> void:
	call_deferred("run")

func run() -> void:
	var dados := OS.get_environment("TRS_DADOS")
	var sess := OS.get_environment("TRS_CAP_SESS")
	var cap := OS.get_environment("TRS_TEST_CAPTURE_DIR")
	if not dados.begins_with("/tmp/trsui-") or sess.is_empty() or cap.is_empty():
		printerr("requer TRS_DADOS=/tmp/trsui-…, TRS_CAP_SESS e TRS_TEST_CAPTURE_DIR")
		quit(2)
		return
	DirAccess.make_dir_recursive_absolute(dados)
	DirAccess.make_dir_recursive_absolute(cap)
	h = load("res://launcher.tscn").instantiate()
	root.add_child(h)
	await process_frame
	await process_frame
	h.ui_abalone.registrar_medidas = true
	var tam := OS.get_environment("TRS_TEST_TAMANHO")
	if tam.contains("x"):
		root.mode = Window.MODE_WINDOWED
		root.size = Vector2i(int(tam.get_slice("x", 0)), int(tam.get_slice("x", 1)))
		for i in 4: await process_frame
	h.embed_counters.resize(12)
	h.embed_counters.fill(0)
	h._embed_load_bindings()
	var nomes: Array = []
	for f in DirAccess.get_files_at(sess):
		if f.ends_with(".tui"): nomes.append(f.trim_suffix(".tui"))
	nomes.sort()
	if nomes.has("campo"):         # a cena de fundo dos menus vem do campo
		nomes.erase("campo")
		nomes.push_front("campo")
	var temas: PackedStringArray = OS.get_environment("TRS_CAP_TEMAS").split(",") if OS.get_environment("TRS_CAP_TEMAS") != "" else PackedStringArray(["abalone", "madreperola", "timeegg"])
	for tema in temas:
		h.tema_visual = tema
		h.ui_abalone.aplicar_tema(tema)
		for nome in nomes:
			var d := dados.path_join("sess-" + nome)
			DirAccess.make_dir_recursive_absolute(d)
			DirAccess.copy_absolute(sess.path_join(nome + ".taf"), d.path_join("frame"))
			DirAccess.copy_absolute(sess.path_join(nome + ".tui"), d.path_join("ui"))
			if FileAccess.file_exists(sess.path_join("rostos")): DirAccess.copy_absolute(sess.path_join("rostos"), d.path_join("rostos"))
			h.converter.session_dir = d
			h.menu.hide()
			h.start_pause_panel.hide()
			h.battle_hud.hide()
			h.embed_seq = -1
			h.embed_logico = Vector2.ZERO
			h.ui_abalone.limpar()
			h._video_set_live("nitido")
			h._embed_frame()
			# o ui vem alguns quadros na frente da imagem: iguala a sequência do ui à do quadro
			var bu := FileAccess.get_file_as_bytes(d.path_join("ui"))
			bu.encode_u32(4, maxi(h.embed_seq, 0))
			var fu := FileAccess.open(d.path_join("ui"), FileAccess.WRITE)
			fu.store_buffer(bu)
			fu.close()
			h.ui_abalone.atualizar(d, h.embed_seq)
			if nome == "campo": h.ui_abalone.guardar_cena(h.embed_texture.get_image(), h.embed_logico)
			h.view.show()
			h.embed_loading.hide()
			for i in 3: await process_frame
			await RenderingServer.frame_post_draw
			root.get_texture().get_image().save_png(cap.path_join("%s-%s.png" % [tema, nome]))
			if OS.get_environment("TRS_CAP_DEBUG") == nome:
				for m in h.ui_abalone.medidas:
					print("MED ", m["txt"], " x=", int(m["x"]), " y=", int(m["y"]), " tam=", m["tam"], " esc=", m["r"].get("esc", 1.0), " pn=", m["r"].get("pn", ""))
			for p in problemas(h.ui_abalone):
				print("PROBLEMA ", tema, " ", nome, " ", p)
	quit(0)


# Linhas desenhadas que cruzam a borda de uma janela ou se encostam em outra linha.
func problemas(ui) -> Array:
	var out: Array = []
	var atual: Dictionary = ui.atual
	if atual.is_empty(): return out
	var s := Vector2(ui.size.x / float(atual["w"]), ui.size.y / float(atual["h"]))
	var paineis: Array = []
	var tipos: Array = []
	for o in atual["recs"]:
		if int(o["t"]) == 1 and int(o["a"]) != 4 and int(o["w"]) >= 12 and int(o["h"]) >= 10:
			paineis.append(Rect2(float(o["x"]), float(o["y"]), float(o["w"]), float(o["h"])))
			tipos.append(int(o["a"]))
	var caixas: Array = []
	for m in ui.medidas:
		var gl: Rect2 = ui.caixa_da_letra(m["x"], m["y"], m["largura"], m["tam"])
		caixas.append(ui.faixa_da_letra(m["x"], m["y"], m["largura"], m["tam"]))
		for i in paineis.size():
			var pu: Rect2 = paineis[i]
			var pr := Rect2(pu.position * s, pu.size * s)
			if pr.intersects(gl.grow(-0.5)) and not pr.encloses(gl):
				var coberta := false
				for j in range(i + 1, paineis.size()):
					var pj := Rect2(paineis[j].position * s, paineis[j].size * s)
					if tipos[j] in [1, 2, 3, 5] and pj.encloses(gl): coberta = true
				if coberta: continue
				out.append("cruza janela %s: '%s' (%d px)" % [str(pu), m["txt"], m["tam"]])
				break
	for i in caixas.size():
		for j in range(i + 1, caixas.size()):
			if ui.se_encostam(caixas[i], caixas[j]):
				out.append("letras sobrepostas: '%s' x '%s'" % [ui.medidas[i]["txt"], ui.medidas[j]["txt"]])
	return out
