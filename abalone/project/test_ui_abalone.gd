extends SceneTree
# DEV09 (frente G): interface Abalone no jogo (TUI1), cor-chave nos filtros, um menu só no combate, pausa e
# confirmação no estilo Abalone, opção "Interface Abalone no jogo" e TRS_UI_ABALONE. Sessões falsas geradas por
# tools/te_ui_teste.py (desenho próprio, nada do jogo). Com tela (Xvfb) também tira capturas e confere pixels; em
# --headless só as verificações de lógica.
#   TRS_DADOS=/tmp/trsui-XXXX  TRS_UI_SESSOES=<pasta do te_ui_teste.py>  [TRS_TEST_CAPTURE_DIR=<pasta das capturas>]
var checks := 0
var failures := 0
var h
var sess := ""
var cap := ""
var dados := ""
var tela := false
const FiltrosVideoT = preload("res://filtros_video.gd")


func ck(ok: bool, label: String) -> void:
	checks += 1
	if not ok:
		failures += 1
		printerr("FAIL: " + label)


func gravar_bytes(path: String, b: PackedByteArray) -> void:
	var f := FileAccess.open(path, FileAccess.WRITE)
	if f != null:
		f.store_buffer(b)
		f.close()


func _initialize() -> void:
	call_deferred("run")


func copia(nome: String) -> String:
	var dst := dados.path_join("sess-" + nome)
	DirAccess.make_dir_recursive_absolute(dst)
	for f in ["frame", "ui", "battle-hud", "quit", "input"]:
		DirAccess.remove_absolute(dst.path_join(f))
	for f in ["frame", "ui"]:
		var src := sess.path_join(nome).path_join(f)
		if FileAccess.file_exists(src): DirAccess.copy_absolute(src, dst.path_join(f))
	return dst


func mostrar(nome: String, filtro: String = "nitido") -> String:
	var d := copia(nome)
	h.converter.session_dir = d
	h.menu.hide()
	h.start_pause_panel.hide()
	h.battle_hud.hide()
	h.embed_seq = -1
	h.embed_logico = Vector2.ZERO
	h.ui_abalone.limpar()
	h._video_set_live(filtro)
	h._embed_frame()
	h.ui_abalone.atualizar(d, h.embed_seq)
	h.view.show()
	h.embed_loading.hide()
	await process_frame
	await process_frame
	return d


func captura(nome: String) -> Image:
	# a passagem de 160 ms entre páginas termina antes da foto (com a máquina cheia ela leva mais quadros)
	var fim := Time.get_ticks_msec() + 3000
	while h != null and h.get("ui_abalone") != null and h.ui_abalone.modulate.a < 1.0 and Time.get_ticks_msec() < fim: await process_frame
	if not tela: return null
	await RenderingServer.frame_post_draw
	var img: Image = root.get_texture().get_image()
	if img != null and not cap.is_empty(): img.save_png(cap.path_join(nome + ".png"))
	return img


# Pixels "magenta de chave" (a cor 255,0,254 ou misturas dela com a arte): r e b altos, g bem abaixo dos dois.
func magentas(img: Image) -> int:
	if img == null: return -1
	var n := 0
	for y in range(0, img.get_height()):
		for x in range(0, img.get_width()):
			var c := img.get_pixel(x, y)
			if c.r > 0.5 and c.b > 0.5 and c.g < 0.45 * minf(c.r, c.b): n += 1
	return n


func key(code: int, pressed := true) -> InputEventKey:
	var e := InputEventKey.new()
	e.pressed = pressed
	e.physical_keycode = code
	e.keycode = code
	return e


func pad(b: int, pressed := true) -> InputEventJoypadButton:
	var e := InputEventJoypadButton.new()
	e.pressed = pressed
	e.button_index = b
	return e


func envia(e: InputEvent) -> void:
	root.push_input(e)
	await process_frame
	var solta: InputEvent = e.duplicate()
	solta.pressed = false
	root.push_input(solta)
	await process_frame


func ler_env(path: String) -> Dictionary:
	var out := {}
	if not FileAccess.file_exists(path): return out
	for l in FileAccess.get_file_as_string(path).split("\n"):
		if l.contains("="): out[l.get_slice("=", 0)] = l.substr(l.find("=") + 1)
	return out


func run() -> void:
	dados = OS.get_environment("TRS_DADOS")
	sess = OS.get_environment("TRS_UI_SESSOES")
	cap = OS.get_environment("TRS_TEST_CAPTURE_DIR")
	if not dados.begins_with("/tmp/trsui-") or sess.is_empty() or not DirAccess.dir_exists_absolute(sess.path_join("menu")):
		quit(2)
		return
	tela = DisplayServer.get_name() != "headless"
	if not cap.is_empty(): DirAccess.make_dir_recursive_absolute(cap)
	DirAccess.make_dir_recursive_absolute(dados)
	var U = load("res://ui_abalone.gd")

	# ---- 1. leitura TUI1: contagens, arquivo inválido, casamento por sequência ------------------------------------
	var b_menu := FileAccess.get_file_as_bytes(sess.path_join("menu/ui"))
	var u_menu: Dictionary = U.ler(b_menu)
	ck(not u_menu.is_empty() and u_menu["recs"].size() == 58 and u_menu["tela"] == 1 and u_menu["w"] == 256, "menu: 58 registros, tela 1")
	var tipos := {}
	for r in u_menu["recs"]: tipos[r["t"]] = tipos.get(r["t"], 0) + 1
	ck(tipos.get(1, 0) == 4 and tipos.get(2, 0) > 30 and tipos.get(3, 0) == 3 and tipos.get(4, 0) == 6 and tipos.get(5, 0) == 6, "menu: painéis, textos, cursor, barras e ícones: %s" % str(tipos))
	var acento := false
	for r in u_menu["recs"]:
		if r["t"] == 2 and String(r["txt"]).contains("Ação, você, é, não, ü?"): acento = true
	ck(acento, "UTF-8 com acentos lido inteiro")
	ck(U.ler(FileAccess.get_file_as_bytes(sess.path_join("invalido/ui"))).is_empty(), "ui truncado = inválido")
	ck(U.ler(b_menu + PackedByteArray([0])).is_empty(), "bytes sobrando = inválido")
	var ruim := b_menu.duplicate(); ruim[13] = 2
	ck(U.ler(ruim).is_empty(), "versão desconhecida = inválido")
	ck(U.ler(PackedByteArray()).is_empty(), "arquivo vazio = inválido")
	# título pequeno do menu de combate compacto (v1 bit 0): maiúsculas espaçadas, como o "MENU PRINCIPAL" do launcher
	var bt := PackedByteArray(); bt.resize(24 + 20 + 5)
	bt.encode_u32(0, 0x31495554); bt.encode_u16(8, 256); bt.encode_u16(10, 224); bt[12] = 2; bt[13] = 1; bt.encode_u16(14, 1)
	bt[24] = 2; bt[25] = 4; bt[26] = 4; bt.encode_s16(28, 10); bt.encode_s16(30, 10); bt.encode_s16(32, 40); bt.encode_s16(34, 4)
	bt.encode_u16(36, 1); bt.encode_u16(40, 5); for k in 5: bt[44 + k] = "Crono".to_utf8_buffer()[k]
	var ut: Dictionary = U.ler(bt)
	ck(not ut.is_empty() and int(ut["recs"][0]["v1"]) == 1 and ut["recs"][0]["txt"] == "Crono", "título do menu compacto: v1 = 1 lido")
	var uc = U.new()
	var fl: Font = ThemeDB.fallback_font
	var lc: float = uc._largura_linha(fl, "CRONO", 20, true)
	var ln: float = uc._largura_linha(fl, "CRONO", 20, false)
	ck(lc > ln + 4.0 * U.espaco_caps(20) - 0.5, "título do menu compacto: letras espaçadas (%.1f > %.1f)" % [lc, ln])
	uc.free()
	# folga à direita: a palavra portuguesa maior que a célula original segue pelo espaço vazio do painel
	var pf := func(x: int, y: int, w: int, h: int) -> Dictionary: return {"t": 1, "a": 0, "b": 255, "c": 0, "x": x, "y": y, "w": w, "h": h, "txt": ""}
	var tf := func(x: int, y: int, w: int, txt: String, c := 0) -> Dictionary: return {"t": 2, "a": 8, "b": 0, "c": c, "x": x, "y": y, "w": w, "h": 8, "txt": txt}
	var rf: Array = [pf.call(79, 40, 96, 24), tf.call(95, 48, 24, "Comprar"), tf.call(135, 48, 32, "Vender"),
		pf.call(79, 64, 96, 24), tf.call(111, 72, 24, "Comprar"),
		tf.call(300, 72, 24, "Comprar"),
		pf.call(175, 40, 144, 112), tf.call(191, 112, 32, "Curativo"), tf.call(295, 112, 16, "10", 1), tf.call(191, 124, 48, "Reviver", 1),
		tf.call(191, 136, 32, "Cura"), {"t": 3, "a": 0, "b": 0, "c": 0, "x": 210, "y": 136, "w": 0, "h": 0, "txt": ""}]
	U._marcar_folga(rf)
	ck(is_equal_approx(float(rf[1].get("folga", -1.0)), 37.0), "folga: \"Comprar\" vai até antes de \"Vender\" (37 em vez de 24): %s" % str(rf[1].get("folga")))
	ck(is_equal_approx(float(rf[4].get("folga", -1.0)), 60.0), "folga: sozinho no painel vai até a borda (60): %s" % str(rf[4].get("folga")))
	ck(not rf[5].has("folga"), "folga: fora de painel nada muda (controle negativo)")
	ck(is_equal_approx(float(rf[7].get("folga", -1.0)), 101.0), "folga: \"Curativo\" até o preço (101): %s" % str(rf[7].get("folga")))
	ck(not rf[8].has("folga") and not rf[9].has("folga"), "folga: alinhado à direita não ganha folga")
	ck(not rf[10].has("folga"), "folga: cursor logo depois da célula = sem folga")
	# linhas empilhadas a 8 px: só encolhe quando a letra lisa alcança o vizinho de fato
	var ra: Array = [pf.call(79, 88, 96, 64), tf.call(87, 104, 56, "# Possui"), tf.call(151, 112, 8, "0", 1),
		tf.call(87, 128, 80, "# Equipado"), tf.call(151, 136, 8, "1", 1),
		tf.call(200, 60, 16, "HP"), tf.call(200, 68, 64, "MP Usado")]
	U._marcar_folga(ra)
	U._marcar_apertados(ra)
	# 25/12: a descrição do Equipar mora numa janela por cima de outras duas; a borda escondida delas não pode mexer na letra
	var eq := func(x: int) -> Array: return [{"t":1,"a":0,"x":183,"y":16,"w":128,"h":192},{"t":1,"a":0,"x":87,"y":64,"w":96,"h":112},{"t":1,"a":0,"x":87,"y":176,"w":224,"h":32},{"t":2,"a":12,"b":0,"c":0,"x":x,"y":188,"w":0,"h":12,"txt":"Uma descrição comprida de exemplo aqui"}]
	var rd: Array = eq.call(95)
	U._marcar_janela(rd)
	U._marcar_vizinhas(rd)
	ck(rd[3].get("viz", []) == [Rect2(87, 176, 224, 32)], "descrição do Equipar: só a borda da própria janela vale, as escondidas não: %s" % str(rd[3].get("viz")))
	var rn: Array = eq.call(95)
	rn[3]["y"] = 170
	rn[3]["a"] = 8
	U._marcar_janela(rn)
	U._marcar_vizinhas(rn)
	ck(rn[3].has("viz"), "controle: borda à vista continua valendo")
	ck(U.caixa_da_letra(0.0, 100.0, 10.0, 20).end.y >= 104.4, "a cauda do g e do p conta na caixa da letra")
	ck(not ra[3].get("apertado", false) and not ra[1].get("apertado", false), "\"# Equipado\" com o \"1\" embaixo à direita: tamanho normal")
	ck(ra[5].get("apertado", false) and ra[6].get("apertado", false), "\"HP\" sobre \"MP Usado\" (mesma coluna): apertados (controle)")
	# casamento com o quadro: o mais recente com sequência <= à do quadro
	var ua = U.new()
	var dseq := dados.path_join("seq")
	DirAccess.make_dir_recursive_absolute(dseq)
	var grava := func(seq: int) -> void:
		var bb := b_menu.duplicate(); bb.encode_u32(4, seq)
		var f := FileAccess.open(dseq.path_join("ui"), FileAccess.WRITE); f.store_buffer(bb); f.close()
	grava.call(101)
	ua.atualizar(dseq, 100)
	ck(not ua.valido() and ua.prox.get("seq", -1) == 101, "ui adiantado (101) espera o quadro 101")
	ua.atualizar(dseq, 101)
	ck(ua.valido() and ua.atual["seq"] == 101, "quadro 101 usa o ui 101")
	grava.call(99)
	ua.atualizar(dseq, 105)
	ck(ua.valido() and ua.atual["seq"] == 101, "ui mais velho que o atual não volta atrás")
	grava.call(104)
	ua.atualizar(dseq, 105)
	ck(ua.valido() and ua.atual["seq"] == 104, "mais recente <= quadro (104 para o quadro 105)")
	# tela parada (o menu do Y): o ui vem sempre 1 ou 2 quadros na frente da imagem, a cada leitura. Antes nunca era mostrado.
	var ub = U.new()
	var fq := 200
	for i in 6:
		grava.call(fq + 1 + i % 2)               # o ui já está um ou dois quadros à frente do quadro mostrado
		ub.atualizar(dseq, fq)
		fq += 1
	ck(ub.valido() and ub.atual["recs"].size() == U.ler(b_menu)["recs"].size(), "tela parada com o ui sempre adiantado: aparece em duas leituras")
	ck(int(ub.atual["seq"]) <= fq, "o ui adotado leva o número do quadro mostrado (não é apagado como 'do futuro')")
	var ud = U.new()
	grava.call(301)
	ud.atualizar(dseq, 300)
	ck(not ud.valido(), "uma só leitura adiantada ainda espera o quadro (controle)")
	# algo muda em todo quadro (a barra de um inimigo saltando) e o ui vem dois à frente: cada imagem usa o seu
	var uf = U.new()
	var fora := 0
	for i in 12:
		var bm := b_menu.duplicate(); bm.encode_u32(4, 402 + i); bm.encode_s16(24 + 4, i)      # o primeiro registro anda
		var fm := FileAccess.open(dseq.path_join("ui"), FileAccess.WRITE); fm.store_buffer(bm); fm.close()
		uf.atualizar(dseq, 400 + i)
		if i >= 2 and (int(uf.atual.get("seq", -1)) != 400 + i or int(uf.atual["recs"][0]["x"]) != i - 2): fora += 1
	ck(fora == 0, "ui que muda sempre, dois à frente: cada quadro mostra o seu (%d fora)" % fora)
	# o motor publica o mesmo conteúdo a cada quadro com o número novo: não relê nem redesenha (desempenho)
	var c0: int = ua._conteudo
	var recs0: Array = ua.atual["recs"]
	grava.call(105)
	ua.atualizar(dseq, 105)
	ck(ua.atual["seq"] == 105 and ua._conteudo == c0 and is_same(ua.atual["recs"], recs0), "mesmo conteúdo, número novo: não relê (conteúdo %d)" % ua._conteudo)
	var bd := b_menu.duplicate(); bd.encode_u32(4, 106); bd[16] = 8
	var fd := FileAccess.open(dseq.path_join("ui"), FileAccess.WRITE); fd.store_buffer(bd); fd.close()
	ua.atualizar(dseq, 106)
	ck(ua.atual["seq"] == 106 and ua._conteudo == c0 + 1 and int(ua.atual["brilho"]) == 7, "conteúdo diferente (brilho): lê de novo (controle)")
	DirAccess.copy_absolute(sess.path_join("invalido/ui"), dseq.path_join("ui"))
	ua.atualizar(dseq, 106)
	ck(not ua.valido(), "ui inválido = nada")
	DirAccess.remove_absolute(dseq.path_join("ui"))
	ua.atualizar(dseq, 107)
	ck(not ua.valido(), "ui ausente = nada")
	ua.fundo.free()
	ua.free()

	# ---- 2. o Abalone de verdade (launcher.tscn) mostrando as sessões falsas -------------------------------------
	h = load("res://launcher.tscn").instantiate()
	root.add_child(h)
	await process_frame
	await process_frame
	var tam := OS.get_environment("TRS_TEST_TAMANHO")          # ex.: 1920x1080 (janela do teste)
	if tela and tam.contains("x"):
		root.mode = Window.MODE_WINDOWED
		root.size = Vector2i(int(tam.get_slice("x", 0)), int(tam.get_slice("x", 1)))
		for i in 4: await process_frame
	if tela: print("janela: ", root.size, " canvas: ", h.size)
	h.embed_counters.resize(12)
	h.embed_counters.fill(0)
	h._embed_load_bindings()
	var opcoes_ui: Variant = h.converter.ui_abalone
	ck(h.ui_abalone != null and h.ui_abalone.get_parent() == h.view and h.ui_abalone.fundo.get_parent() == h.view and h.ui_abalone.fundo.show_behind_parent, "camadas sobre e sob o quadro")

	await mostrar("dialogo")
	ck(h.ui_abalone.valido() and h.ui_abalone.tela() == 0 and h.ui_abalone.atual["recs"].size() == 9, "diálogo: 9 registros")
	ck(h.ui_abalone.size.is_equal_approx(h.view.size) and h.view.stretch_mode == TextureRect.STRETCH_SCALE, "mesma área e escala do quadro (_view_fit)")
	var img := await captura("dialogo")
	if tela:
		ck(h.ui_abalone.desenhos > 0, "diálogo desenhado")
		# o painel de diálogo (tipo 1) fica por cima do quadro: no meio dele não sobra o céu/grama do desenho
		var xf: Transform2D = root.get_final_transform() * h.view.get_global_transform_with_canvas()
		var ponto := Vector2i(xf * Vector2(h.view.size.x * 0.5, h.view.size.y * 206.0 / 224.0))
		var meio: Color = img.get_pixelv(ponto) if img != null and Rect2i(Vector2i.ZERO, img.get_size()).has_point(ponto) else Color.WHITE
		ck(img != null and meio.r < 0.25 and meio.g < 0.30, "painel escuro do Abalone sobre o quadro no diálogo: %s" % str(meio))

	# Windows: "frame" é só o cabeçalho e a imagem está em fq<seq % 4> (TRS_FRAME_FILA); sem ela, ou com outra no lugar, nada muda.
	var pasta_fila := dados.path_join("sess-fila")
	DirAccess.make_dir_recursive_absolute(pasta_fila)
	var cab := func(seq: int) -> PackedByteArray:
		var c := "TAF2".to_ascii_buffer()
		c.resize(32)
		for v in [[4, seq], [8, 8], [12, 4], [16, 8], [20, 4], [24, 1000], [28, 0]]: c.encode_u32(v[0], v[1])
		return c
	var cor := func(seq: int) -> PackedByteArray:
		var c := PackedByteArray()
		c.resize(8 * 4 * 3)
		c.fill(seq * 10)
		return c
	h.converter.session_dir = pasta_fila
	h.embed_seq = -1
	for i in [5, 6]: gravar_bytes(pasta_fila.path_join("fq%d" % (i % 4)), cab.call(i) + cor.call(i))
	gravar_bytes(pasta_fila.path_join("frame"), cab.call(5))
	h._embed_frame()
	ck(h.embed_seq == 5 and h.embed_texture.get_size() == Vector2(8, 4), "quadro por aviso: lê a imagem da fila (%d)" % h.embed_seq)
	gravar_bytes(pasta_fila.path_join("fq3"), cab.call(7) + cor.call(7))
	gravar_bytes(pasta_fila.path_join("frame"), cab.call(7))
	h._embed_frame()
	ck(h.embed_seq == 6, "quadro por aviso: dois de atraso mostra o seguinte (%d)" % h.embed_seq)
	h._embed_frame()
	ck(h.embed_seq == 7, "quadro por aviso: depois alcança o mais novo (%d)" % h.embed_seq)
	gravar_bytes(pasta_fila.path_join("frame"), cab.call(8))
	h._embed_frame()
	ck(h.embed_seq == 7, "quadro por aviso: sem a imagem na fila, fica o de antes (%d)" % h.embed_seq)
	gravar_bytes(pasta_fila.path_join("fq0"), cab.call(12) + cor.call(12))
	h._embed_frame()
	ck(h.embed_seq == 7, "quadro por aviso: outra imagem no lugar é recusada (%d)" % h.embed_seq)

	await mostrar("menu")
	ck(h.ui_abalone.valido() and h.ui_abalone.tela() == 1, "menu cheio: tela 1")
	img = await captura("menu")
	if tela:
		var n := magentas(img)
		ck(n == 0, "menu (nítido): nenhum pixel da cor-chave, nem borda: %d" % n)
		# setas de rolagem (cursor 3/4) desenhadas pelo Abalone: claras no centro, painel escuro ao lado (controle)
		var gr: Rect2 = h.ui_abalone.get_global_rect()
		var esc := Vector2(gr.size.x / float(h.ui_abalone.atual["w"]), gr.size.y / float(h.ui_abalone.atual["h"]))
		var claro := func(lx: float, ly: float) -> float:
			var p := (root.get_final_transform() * (gr.position + Vector2(lx, ly) * esc)).round()   # (a tela pode ser maior que o canvas)
			var mx := 0.0
			for dy in range(-1, 2):
				for dx in range(-1, 2):
					mx = maxf(mx, img.get_pixel(clampi(int(p.x) + dx, 0, img.get_width() - 1), clampi(int(p.y) + dy, 0, img.get_height() - 1)).get_luminance())
			return mx
		var su: float = claro.call(240.0, 38.0)
		var de: float = claro.call(240.0, 90.0)
		var lado: float = claro.call(226.0, 62.0)
		ck(su > 0.45 and de > 0.45 and lado < 0.3, "setas de rolagem no estilo Abalone (sobe %.2f, desce %.2f, painel ao lado %.2f)" % [su, de, lado])
		# controle negativo: sem tratar a chave, o fundo magenta aparece
		(h.view.material as ShaderMaterial).set_shader_parameter("chave", false)
		await process_frame
		var neg := await captura("menu-sem-chave-controle-negativo")
		var nn := magentas(neg)
		ck(nn > 10000, "controle negativo: sem a chave aparecem %d pixels magenta" % nn)
		(h.view.material as ShaderMaterial).set_shader_parameter("chave", true)
		for filtro in ["suave", "scanlines"]:
			await mostrar("menu", filtro)
			var mi := await captura("menu-" + filtro)
			var m := magentas(mi)
			ck(m == 0, "menu (%s): sem borda colorida da chave: %d" % [filtro, m])

	# ---- 2b. 1.1.0: ícones próprios (30–4D) e arte dos personagens (registro 6) no menu ------------------------------
	await mostrar("menu_arte")
	var recs_arte: Array = h.ui_abalone.atual.get("recs", [])
	var n6 := recs_arte.filter(func(r): return int(r["t"]) == 6).size()
	var n5 := recs_arte.filter(func(r): return int(r["t"]) == 5 and int(r["v1"]) >= 0x30).size()
	ck(h.ui_abalone.valido() and n6 == 7 and n5 == 21, "menu com arte: 7 registros de arte e 21 ícones novos lidos (%d, %d)" % [n6, n5])
	if tela:
		var sinteticos := {}
		for i in 8:
			var cor_i := Color.from_hsv(i / 8.0, 0.9, 0.95)
			var ri := Image.create(256, 256, false, Image.FORMAT_RGBA8)
			ri.fill(cor_i)
			sinteticos["rosto:%d" % i] = ri
			var rpq: Image = ri.duplicate()
			rpq.resize(128, 128)
			sinteticos["rostinho:%d" % i] = rpq
			if i < 7:
				var fi := Image.create(128, 256, false, Image.FORMAT_RGBA8)
				fi.fill(cor_i)
				sinteticos["corpo:%d" % i] = fi
		var cor_crono := Color.from_hsv(0.0, 0.9, 0.95)
		var ponto_retrato := func(img_a: Image) -> Color:
			var gra: Rect2 = h.ui_abalone.get_global_rect()
			var p := Vector2i((root.get_final_transform() * (gra.position + Vector2(168, 40) * Vector2(gra.size.x / 256.0, gra.size.y / 224.0))).round())
			return img_a.get_pixelv(p) if img_a != null and Rect2i(Vector2i.ZERO, img_a.get_size()).has_point(p) else Color.BLACK
		var dist := func(a: Color, b: Color) -> float: return absf(a.r - b.r) + absf(a.g - b.g) + absf(a.b - b.b)
		for tema_arte in ["abalone", "madreperola"]:
			h.ui_abalone.aplicar_tema(tema_arte)
			h.ui_abalone.definir_retratos(sinteticos)
			var ia := await captura("menu-arte-" + tema_arte)
			ck(h.ui_abalone.artes_desenhadas == 7 and h.ui_abalone.icones_novos == 20, "%s: 7 artes e 20 ícones novos desenhados, o código desconhecido 50 não (%d, %d)" % [tema_arte, h.ui_abalone.artes_desenhadas, h.ui_abalone.icones_novos])
			var cr: Color = ponto_retrato.call(ia)
			ck(dist.call(cr, cor_crono) < 0.12, "%s: o retrato novo ocupa a caixa do retrato (%s)" % [tema_arte, str(cr)])
		h.ui_abalone.definir_retratos({})
		var ib := await captura("menu-arte-sem-retratos-controle-negativo")
		var cb: Color = ponto_retrato.call(ib)
		ck(h.ui_abalone.artes_desenhadas == 0 and dist.call(cb, cor_crono) > 0.5, "controle negativo: sem imagens nenhuma arte é desenhada (%d, %s)" % [h.ui_abalone.artes_desenhadas, str(cb)])
		h.ui_abalone.aplicar_tema(h.tema_visual)

	# ---- 3. combate: com TUI1 válido o painel antigo (TBH1) não aparece; sem ui, aparece (controle negativo) -----
	var dc := await mostrar("combate")
	var tbh := PackedByteArray(); tbh.resize(104); tbh.fill(0)
	tbh[0] = 84; tbh[1] = 66; tbh[2] = 72; tbh[3] = 49; tbh[4] = 0; tbh[5] = 0; tbh[8] = 1
	var fh := FileAccess.open(dc.path_join("battle-hud"), FileAccess.WRITE); fh.store_buffer(tbh); fh.close()
	h.embed_active = true
	h._embed_tick()
	await process_frame
	ck(h.ui_abalone.valido() and h.ui_abalone.tela() == 2 and not h.battle_hud.visible, "combate com TUI1: painel antigo oculto (um menu só)")
	img = await captura("combate")
	DirAccess.rename_absolute(dc.path_join("ui"), dc.path_join("ui.off"))
	h._embed_tick()
	await process_frame
	ck(not h.ui_abalone.valido() and h.battle_hud.visible, "controle negativo: sem TUI1 o painel antigo volta")
	DirAccess.rename_absolute(dc.path_join("ui.off"), dc.path_join("ui"))
	h._embed_tick()
	await process_frame
	ck(h.ui_abalone.valido() and not h.battle_hud.visible, "TUI1 de volta: painel antigo oculto de novo")
	h.embed_active = false
	DirAccess.remove_absolute(dc.path_join("battle-hud"))
	h.battle_hud.hide()
	# brilho da tela (byte 16 do TUI1 = brilho + 1): a fuga/derrota esmaecem painéis e letras junto com a imagem
	var bu := FileAccess.get_file_as_bytes(dc.path_join("ui"))
	var u15: Dictionary = h.ui_abalone.ler(bu)
	bu[16] = 5
	var u4: Dictionary = h.ui_abalone.ler(bu)
	bu[16] = 1
	var u0: Dictionary = h.ui_abalone.ler(bu)
	ck(int(u15.get("brilho", -1)) == 15 and int(u4.get("brilho", -1)) == 4 and int(u0.get("brilho", -1)) == 0, "brilho lido: sem campo 15, 5 -> 4, 1 -> 0")
	var guarda: Dictionary = h.ui_abalone.atual
	h.ui_abalone.atual = u4
	h.ui_abalone._redesenhar()
	var m4: float = h.ui_abalone.modulate.r
	await process_frame
	if tela: await captura("combate-brilho-4")
	h.ui_abalone.atual = u15
	h.ui_abalone._redesenhar()
	ck(absf(m4 - 4.0 / 15.0) < 0.01 and h.ui_abalone.modulate.r > 0.999 and h.ui_abalone.fundo.modulate.r > 0.999, "painéis escurecem com a tela (%.2f) e voltam ao normal" % m4)
	h.ui_abalone.atual = guarda
	h.ui_abalone._redesenhar()

	# ---- 4. arquivo inválido: nada desenhado ---------------------------------------------------------------------
	await mostrar("invalido")
	ck(not h.ui_abalone.valido(), "sessão com ui inválido: interface vazia")
	await captura("invalido-nada")

	# ---- 5. pausa no estilo Abalone ------------------------------------------------------------------------------
	await mostrar("dialogo")
	h._start_pause_show()
	await process_frame
	await process_frame
	var st: StyleBoxFlat = h.start_pause_panel.get_theme_stylebox("panel")
	ck(h.start_pause_panel.visible and h.start_pause_veu.visible and st.bg_color.a >= 0.999, "pausa: painel opaco + véu")
	ck(root.find_children("*", "Window", true, false).is_empty(), "nenhuma Window do Godot aberta")
	ck(h.start_pause_buttons[0].has_focus(), "pausa: foco visível em Continuar")
	await captura("pausa")
	var tema_antes: String = h.tema_visual
	var escala_antes: int = h.acess_escala
	for tema in ["abalone", "madreperola", "timeegg", "rebirth"]:
		for escala in [100, 115, 125]:
			h.tema_visual = tema; h.acess_escala = escala
			h._start_pause_show()
			await process_frame
			var q: Rect2 = h.start_pause_panel.get_global_rect()
			ck(h.get_viewport_rect().encloses(q), "pausa cabe na tela: %s %d%% %s" % [tema, escala, str(q)])
			ck(absf(q.get_center().y - h.get_viewport_rect().get_center().y) <= 1.0, "pausa no meio da altura: %s %d%% %s" % [tema, escala, str(q)])
	h.tema_visual = tema_antes; h.acess_escala = escala_antes
	h._start_pause_show()
	await process_frame
	h._start_pause_input(key(KEY_DOWN))
	ck(h.start_pause_buttons[1].has_focus(), "pausa: ↓ chega a Salvar")
	# Menu do Rainbow Shell: no Windows o botão central do controle vai para a Xbox Game Bar; o Start chega ao menu por aqui.
	ck(h.start_pause_buttons.size() == 9 and h.start_pause_buttons[7].text == "Enviar chamado" and not h.start_pause_buttons[7].disabled, "pausa: opção Enviar chamado")
	ck(h.start_pause_buttons[5].text == "Menu do Rainbow Shell" and not h.start_pause_buttons[5].disabled, "pausa: opção Menu do Rainbow Shell")
	for i in 6:
		if h.start_pause_buttons[5].has_focus(): break
		h._start_pause_input(key(KEY_DOWN))
	ck(h.start_pause_buttons[5].has_focus(), "pausa: ↓ chega ao Menu do Rainbow Shell")
	# controle negativo: sem a partida pausada (sem o arquivo paused da sessão) nada muda
	h.start_pause_buttons[5].pressed.emit()
	await process_frame
	ck(h.start_pause_panel.visible and not h.menu.visible, "pausa: sem partida pausada o menu não abre")
	var pausado := FileAccess.open(h.converter.session_dir.path_join("paused"), FileAccess.WRITE)
	pausado.store_string("1"); pausado.close()
	h._start_pause_input(key(KEY_Z))   # A do jogador (Z); Enter é o Start do jogo e retoma
	for i in 5: await process_frame
	ck(not h.start_pause_panel.visible and h.menu.visible and h.menu.na_casa, "pausa: Menu do Rainbow Shell abre o menu do Abalone")
	await captura("pausa-menu-rainbow-shell")
	DirAccess.remove_absolute(h.converter.session_dir.path_join("paused"))
	h.menu.hide()
	h.menu.definir_cena_visivel(false)
	h._start_pause_show()
	await process_frame
	h.start_pause_panel.hide()
	await process_frame
	ck(not h.start_pause_veu.visible, "véu some com o painel")

	# menu do Abalone (Home) sobre a partida pausada
	await mostrar("menu")
	h.menu.definir_cena_visivel(true)
	h.menu.abrir_inicio()
	for i in 20: await process_frame
	await captura("home-sobre-partida")
	h.menu.hide()
	h.menu.definir_cena_visivel(false)

	# ---- 6. confirmação "Encerrar partida": painel Abalone; Enter/Esc, Z/X, A/B do controle -------------------------
	var dq := await mostrar("dialogo")
	h.embed_active = false
	h._embed_confirm_exit(false)
	await process_frame
	await process_frame
	ck(h.embed_dialog != null and not (h.embed_dialog is Window) and h.embed_dialog.visible, "confirmação é painel Abalone, não Window")
	ck(root.find_children("*", "Window", true, false).is_empty(), "nenhuma Window cinza do Godot")
	if h.embed_dialog != null:
		var ps: StyleBoxFlat = h.embed_dialog.painel.get_theme_stylebox("panel")
		ck(ps.bg_color.a >= 0.999 and h.embed_dialog.foco == 0 and h.embed_dialog.botoes[0].text == "Encerrar" and h.embed_dialog.botoes[1].text == "Voltar", "confirmação: opaca, foco em Encerrar")
	await captura("confirmacao")
	h.embed_dialog.escolher(1)
	await process_frame
	await captura("confirmacao-foco-voltar")
	h.embed_dialog.canceled.emit()
	await process_frame
	var casos := [
		["Z (A do jogador) confirma", [key(KEY_Z)], true],
		["X (B do jogador) volta", [key(KEY_X)], false],
		["Enter confirma", [key(KEY_ENTER)], true],
		["Enter do teclado numérico confirma", [key(KEY_KP_ENTER)], true],
		["Espaço confirma", [key(KEY_SPACE)], true],
		["Esc volta", [key(KEY_ESCAPE)], false],
		["A do controle confirma", [pad(JOY_BUTTON_A)], true],
		["B do controle volta", [pad(JOY_BUTTON_B)], false],
		["→ e Z: escolhe Voltar", [key(KEY_RIGHT), key(KEY_Z)], false],
		["direcional → e A do controle: Voltar", [pad(JOY_BUTTON_DPAD_RIGHT), pad(JOY_BUTTON_A)], false],
		["→ ← Enter: volta ao Encerrar", [key(KEY_RIGHT), key(KEY_LEFT), key(KEY_ENTER)], true],
	]
	for c in casos:
		DirAccess.remove_absolute(dq.path_join("quit"))
		h.embed_exit_pending = false
		h._embed_confirm_exit(false)
		await process_frame
		var ok_aberto: bool = h.embed_dialog != null
		for e in c[1]: await envia(e)
		var saiu := FileAccess.file_exists(dq.path_join("quit"))
		if c[2]:
			ck(ok_aberto and h.embed_dialog == null and saiu and h.embed_exit_pending, c[0])
		else:
			ck(ok_aberto and h.embed_dialog == null and not saiu and not h.embed_exit_pending, c[0])
	# controle negativo: tecla sem papel não fecha nem confirma
	DirAccess.remove_absolute(dq.path_join("quit"))
	h.embed_exit_pending = false
	h._embed_confirm_exit(false)
	await envia(key(KEY_Q))
	ck(h.embed_dialog != null and not FileAccess.file_exists(dq.path_join("quit")), "controle negativo: Q não faz nada")
	h.embed_dialog.canceled.emit()
	await process_frame
	# mapeamento trocado pelo jogador (A no botão B do controle): o mapeamento manda
	var a_antes: int = h.embed_pads["a"]
	var b_antes: int = h.embed_pads["b"]
	h.embed_pads["a"] = JOY_BUTTON_B
	h.embed_pads["b"] = JOY_BUTTON_A
	h._embed_confirm_exit(false)
	await envia(pad(JOY_BUTTON_A))
	ck(h.embed_dialog == null and not FileAccess.file_exists(dq.path_join("quit")), "A/B trocados: botão A do controle = B do jogador = voltar")
	h._embed_confirm_exit(false)
	await envia(pad(JOY_BUTTON_B))
	ck(h.embed_dialog == null and FileAccess.file_exists(dq.path_join("quit")), "A/B trocados: botão B do controle = A do jogador = encerrar")
	h.embed_pads["a"] = a_antes
	h.embed_pads["b"] = b_antes
	h.embed_exit_pending = false
	DirAccess.remove_absolute(dq.path_join("quit"))

	# ---- 6b. avisos e confirmações do menu (erro ao iniciar, remover pacote, recuperar save): painel Abalone -------
	h.embed_active = false
	h._launch_error("Teste de erro ao iniciar.")
	await process_frame
	if DisplayServer.get_name() == "headless":
		ck(h.modal_abalone == null, "sem tela: erro ao iniciar só na mensagem")
	else:
		var m = h.modal_abalone
		ck(m != null and not (m is Window) and m.visible, "erro ao iniciar é painel Abalone, não Window")
		ck(root.find_children("*", "Window", true, false).is_empty(), "erro ao iniciar: nenhuma Window cinza do Godot")
		if m != null:
			var vis: Array = m.botoes.filter(func(b): return b.visible).map(func(b): return b.text)
			ck(vis == ["Fechar", "Jogar no modo original", "Aplicar perfil recomendado"] and m.foco == 0, "erro ao iniciar: 3 botões, foco em Fechar")
			for i in 4: await process_frame
			await captura("erro-ao-iniciar")
			for i in 3: await envia(key(KEY_RIGHT))
			ck(m.foco == 0, "→ três vezes volta ao primeiro (3 botões, sem Voltar)")
			await envia(key(KEY_Q))
			ck(h.modal_abalone == m, "controle negativo: Q não fecha o aviso")
			await envia(key(KEY_X))
			ck(h.modal_abalone == null, "X (B do jogador) fecha o aviso")
	var cf = h._modal_novo()
	ck(cf != null and h._modal_novo() == null, "um aviso por vez")
	var got := []
	cf.title = "Remover pacote"
	cf.dialog_text = "Teste"
	cf.adicionar_botao("Meio", "meio")
	cf.custom_action.connect(func(a): got.append(a); h._modal_fechar(cf))
	cf.confirmed.connect(func(): got.append("ok"); h._modal_fechar(cf))
	cf.canceled.connect(func(): got.append("voltar"); h._modal_fechar(cf))
	cf.popup_centered()
	await process_frame
	await envia(key(KEY_RIGHT))
	await envia(key(KEY_Z))
	ck(got == ["meio"] and h.modal_abalone == null, "→ e Z no botão do meio: ação do meio, uma vez")

	# ---- 7. filtros num quadro real do jogo (salvo pelo te_host; só na pasta de testes) ---------------------------
	if tela and DirAccess.dir_exists_absolute(sess.path_join("mundo")):
		for filtro in ["nitido", "suave", "scanlines"]:
			await mostrar("mundo", filtro)
			ck(not h.ui_abalone.valido(), "quadro real sem ui: nada por cima")
			await captura("filtro-" + filtro)

	# ---- 7b2. F12 (TE-07): a captura é o que o jogador vê (filtro + janelas do Abalone), na pasta de saves -----------
	if tela:
		var guarda_data: String = h.data
		h.data = dados.path_join("capturas")
		DirAccess.make_dir_recursive_absolute(h.Converter.pasta_save(h.data))
		var antes: int = h.capturas
		await mostrar("filtros", "xbr")
		var tela_x := await captura("carta-xbr-tela")
		var arq: String = await h._captura_tela()
		var ci: Image = Image.load_from_file(arq) if arq != "" else null
		ck(ci != null and h.capturas == antes + 1 and arq.get_base_dir() == h.Converter.pasta_save(h.data), "F12 grava a captura na pasta de saves (%s)" % arq.get_file())
		if ci != null:
			ck(ci.get_size() == tela_x.get_size(), "captura no tamanho da janela (%s)" % str(ci.get_size()))
			var pc: Color = ci.get_pixel(int(ci.get_width() / 2), int(ci.get_height() / 3))
			var pt: Color = tela_x.get_pixel(int(ci.get_width() / 2), int(ci.get_height() / 3))
			var pr: Color = ci.get_pixel(30, ci.get_height() - 30)
			var prt: Color = tela_x.get_pixel(30, ci.get_height() - 30)
			ck(absf(pc.get_luminance() - pt.get_luminance()) < 0.02 and absf(pr.get_luminance() - prt.get_luminance()) < 0.02, "a captura é a tela com o filtro, sem o aviso por cima")
		ck(h.captura_aviso != null and h.captura_aviso.visible and String((h.captura_aviso.get_child(0) as Label).text).begins_with("Captura salva"), "aviso \"Captura salva\" na tela")
		await mostrar("dialogo")
		var arq2: String = await h._captura_tela()
		var cd: Image = Image.load_from_file(arq2) if arq2 != "" else null
		if cd != null:
			var xf2: Transform2D = root.get_final_transform() * h.view.get_global_transform_with_canvas()
			var meio2: Color = cd.get_pixelv(Vector2i(xf2 * Vector2(h.view.size.x * 0.5, h.view.size.y * 206.0 / 224.0)))
			ck(meio2.r < 0.25 and meio2.g < 0.30, "a captura do diálogo tem o painel do Abalone: %s" % str(meio2))
		else:
			ck(false, "captura do diálogo gravada")
		h.data = dados.path_join("nao-existe")
		var sem: String = await h._captura_tela()
		ck(sem == "" and h.capturas == antes + 2, "controle: sem pasta de saves, nada gravado")
		h.data = guarda_data
		h.captura_aviso.hide()


	# ---- 7c. desempenho: só filtros de uma passagem; nada pesado no motor nem no shader -------------------------
	var guarda_video := [h.native_effect, h.converter.mmpx, h.filtro_abalone, h.native_voxel, h.native_depth, h.choices.duplicate()]
	# os filtros leves de 30/12/2026 (uma passagem na placa) entram; os pesados removidos antes continuam fora
	ck(h.VIDEO_STYLES == ["nitido","suave","scanlines","crt_leve","lcd_grade","cores_quentes","cinematografico","nitidez_extra"] and h.FILTROS_ABALONE == h.VIDEO_STYLES.slice(3), "estilos de imagem: os três do motor e os cinco filtros leves do Abalone")
	var modos_certos: bool = FiltrosVideoT.MODOS.size() == h.VIDEO_STYLES.size()
	for i in h.VIDEO_STYLES.size(): modos_certos = modos_certos and FiltrosVideoT.MODOS.get(h.VIDEO_STYLES[i], -1) == i
	ck(modos_certos, "cada estilo de imagem tem o seu modo no shader")
	ck(not FiltrosVideoT.SHADER.contains("xbr") and not FiltrosVideoT.SHADER.contains("dedither"), "shader enxuto: sem xBR nem dedither")
	var ids_visual: Array = []
	for grupo in ["opcoes","visual"]:
		for l in h._menu_linhas(grupo): ids_visual.append(l["id"])
	for removido in ["video_scale","video_motion","video_dedither","native_depth","native_voxel","adaptive_render"]:
		ck(not ids_visual.has(removido), "opção removida não aparece: " + removido)
	# escolhas gravadas por versões antigas voltam para o perfil leve
	h.native_voxel = true; h.native_depth = "luz"; h.native_effect = "v2_110"; h.converter.mmpx = true; h.filtro_abalone = "xbr"
	h._menu_mudar("native_voxel", 1); h._menu_mudar("native_depth", 1); h._menu_mudar("video_scale", 1)
	h._save_choices()
	var env_leve: Dictionary = h.converter.native_visual_env(false,false,{})
	ck(env_leve.get("CT_TE_NATIVE_VOXEL","0")!="1" and env_leve.get("CT_TE_MMPX","0")!="1" and env_leve.get("CT_TE_NATIVE_DEPTH","")in["","off"], "motor nunca recebe voxel, MMPX nem 2.5D")
	ck(env_leve.get("CT_TE_NATIVE_EFFECT","") in ["","original","scanlines","v1_000","v1_001","v1_100","v1_101"], "motor só em 1x")
	h._load_choices()
	ck(not h.native_voxel and h.native_depth=="off" and not h.converter.mmpx and h.filtro_abalone=="" and not h.converter.adaptive_render, "ao abrir, preferências antigas pesadas são zeradas")
	# R07: fim inesperado do motor com efeitos ligados (tela ampla) -> uma sessão em modo visual seguro, escolhas intactas
	var guarda_wide: String = h.native_wide
	h.native_wide = "16:9"
	h._native_visual_prepare()
	h.visual_seguro_proxima=false; h.converter.visual_seguro=false
	for c in [0,73,74,75]:
		h._fim_motor(c,false)
	ck(not h.visual_seguro_proxima, "fim normal e recusas explicadas (0, 73, 74, 75) não armam o modo seguro")
	var fim_msg: String = h._fim_motor(139,false)
	ck(h.visual_seguro_proxima and fim_msg.contains("modo visual seguro") and fim_msg.contains("139"), "fim inesperado (139) com tela ampla arma uma sessão segura e avisa")
	h.converter.visual_seguro=true
	var seg: Dictionary = h.converter.native_visual_env(false,false,{})
	ck(seg["CT_TE_NATIVE_VOXEL"]=="0" and seg["CT_TE_MMPX"]=="0" and seg["CT_TE_NATIVE_WIDE"]=="" and seg["CT_TE_NATIVE_DEPTH"]=="" and seg["CT_TE_NATIVE_EFFECT"]=="", "sessão segura sem tela ampla nem filtros do motor")
	h.visual_seguro_proxima=false
	h._fim_motor(139,false)
	ck(not h.visual_seguro_proxima and not h.converter.visual_seguro, "sessão segura que cai não arma outra e devolve as escolhas na seguinte")
	h.native_wide = guarda_wide
	h.native_effect=guarda_video[0]; h.converter.mmpx=guarda_video[1]; h.filtro_abalone=guarda_video[2]
	h.native_voxel=guarda_video[3]; h.native_depth=guarda_video[4]; h.choices=guarda_video[5]
	h._native_visual_prepare()
	h._save_choices()

	# ---- 8. opção "Interface Abalone no jogo" e TRS_UI_ABALONE ------------------------------------------------------
	var linhas: Array = h._menu_linhas("interface")
	var linha := {}
	for l in linhas:
		if l["id"] == "ui_abalone": linha = l
	ck(not linha.is_empty() and linha["valor"] == ("Ligado" if opcoes_ui else "Desligado") and linha["tipo"] == "escolha", "linha da opção em Interface")
	h.converter.ui_abalone = true
	h._save_choices()
	h._menu_mudar("ui_abalone", 1)
	h.modal_abalone.confirmed.emit()
	var salvo = JSON.parse_string(FileAccess.get_file_as_string(h._choice_path()))
	ck(h.converter.ui_abalone == false and salvo is Dictionary and salvo.get(".ui_abalone", true) == false, "desligar grava .ui_abalone=false")
	h.converter.ui_abalone = true
	h._load_choices()
	ck(h.converter.ui_abalone == false, "preferência relida do arquivo")
	h._menu_mudar("ui_abalone", 1)
	ck(h.converter.ui_abalone == true, "religar")
	# TE-27: preferência e posição em Idioma; nenhum dado comercial necessário.
	var crono_anterior: bool = h.converter.crono_falante
	# 21/12: idioma fica na aba Geral (grupo 3)
	var idioma_linhas: Array = h._menu_linhas("geral")
	var crono_pos := -1
	var idioma_pos := -1
	for i in range(idioma_linhas.size()):
		if idioma_linhas[i]["id"] == "interface_language": idioma_pos = i
		if idioma_linhas[i]["id"] == "crono_falante": crono_pos = i
	ck(idioma_pos >= 0 and crono_pos == idioma_pos + 1, "Crono falante imediatamente abaixo de Idioma")
	# 27/12: uma opção só: interface, diálogos, textos e vozes trocam juntos, nos dois sentidos, com o launcher aberto.
	ck(not idioma_linhas.any(func(l): return l["id"] == "idioma"), "sem a linha separada Idioma do jogo")
	var mods_antes: Array = h.mods
	var escolhas_antes: Dictionary = h.choices.duplicate()
	h.mods = [
		{"id":"voz_crono","name":"Voz","description":"","options":[{"id":"desligado","name":"x","patches":[]},{"id":"ligado","name":"x","patches":[],"mapa_voz":"eventos_voz.txt"},{"id":"en","name":"x","patches":[],"mapa_voz":"eventos_voz_en.txt"}]},
		{"id":"idioma_ptbr_nativo","name":"Idioma","description":"","options":[{"id":"off","name":"x","patches":[]},{"id":"ptbr","name":"x","patches":[],"texto_nativo":"texto.ctxt"}]}]
	h.choices = {"voz_crono":"ligado","idioma_ptbr_nativo":"ptbr"}
	h.converter.interface_language = "pt"
	h._menu_mudar("interface_language", 1)
	h._start_pause_aplicar_tema()
	var pausa_titulo: Label = h.start_pause_panel.get_child(0).get_child(0)
	ck(h.converter.interface_language == "en" and TranslationServer.get_locale().begins_with("en"), "Idioma em inglês: interface")
	ck(h._jogo_em_ingles() and h.choices.get("voz_crono","") == "en", "Idioma em inglês: diálogos e vozes juntos")
	ck(pausa_titulo.text.to_upper() == "PAUSE", "Idioma em inglês: título da pausa acompanha (%s)" % pausa_titulo.text)
	h._menu_mudar("interface_language", 1)
	h._start_pause_aplicar_tema()
	ck(h.converter.interface_language == "pt" and not h._jogo_em_ingles() and h.choices.get("voz_crono","") == "ligado", "Idioma em português: interface, diálogos e vozes juntos")
	ck(pausa_titulo.text.to_upper() == "PAUSA", "Idioma em português: título da pausa volta")
	h.mods = mods_antes
	h.choices = escolhas_antes
	h._save_choices()
	h.converter.crono_falante = false
	h._save_choices()
	h._menu_mudar("crono_falante", 1)
	var crono_salvo = JSON.parse_string(FileAccess.get_file_as_string(h._choice_path()))
	ck(h.converter.crono_falante and crono_salvo is Dictionary and crono_salvo.get(".crono_falante", false) == true, "Crono falante: grava preferência ligada")
	h.converter.crono_falante = false
	h._load_choices()
	ck(h.converter.crono_falante, "Crono falante: relê preferência")
	h._menu_mudar("crono_falante", 1)
	ck(not h.converter.crono_falante, "Crono falante: desliga")
	h.converter.crono_falante = crono_anterior
	h._save_choices()
	h.option_group = 0
	# 1.0.7: "Cursor vai para quem ficou pronto" em Combate (grupo 2), padrão ligado, gravado em .cursor_segue
	var cursor_anterior: bool = h.converter.cursor_segue
	h.option_group = 2
	var combate_linhas: Array = h._menu_linhas("combate")
	var cursor_linha := {}
	for l in combate_linhas:
		if l["id"] == "cursor_segue": cursor_linha = l
	ck(not cursor_linha.is_empty() and cursor_linha["tipo"] == "escolha" and cursor_linha["valor"] == ("Ligado" if cursor_anterior else "Desligado"), "cursor segue: linha em Combate")
	h.converter.cursor_segue = true
	h._save_choices()
	h._menu_mudar("cursor_segue", 1)
	var cursor_salvo = JSON.parse_string(FileAccess.get_file_as_string(h._choice_path()))
	ck(not h.converter.cursor_segue and cursor_salvo is Dictionary and cursor_salvo.get(".cursor_segue", true) == false, "cursor segue: desligar grava .cursor_segue=false")
	h.converter.cursor_segue = true
	h._load_choices()
	ck(not h.converter.cursor_segue, "cursor segue: relê preferência")
	h._menu_mudar("cursor_segue", 1)
	ck(h.converter.cursor_segue, "cursor segue: religa")
	h.converter.cursor_segue = cursor_anterior
	h._save_choices()
	h.option_group = 0
	# 29/12: "Nomes originais" abaixo de Crono falante (só com o jogo em português), padrão desligado, gravado em .nomes_originais
	var no_anterior: bool = h.converter.nomes_originais
	var idioma_anterior: String = h.converter.interface_language
	h.converter.interface_language = "pt"
	ck(h._menu_linhas("geral").any(func(l): return l["id"] == "nomes_originais"), "nomes originais: linha aparece com o jogo em português")
	h.converter.interface_language = "en"
	ck(not h._menu_linhas("geral").any(func(l): return l["id"] == "nomes_originais"), "nomes originais: sem linha em inglês")
	h.converter.interface_language = "pt"
	h.converter.nomes_originais = false
	h._menu_mudar("nomes_originais", 1)
	ck(h.converter.nomes_originais, "nomes originais: ligar")
	h.converter.nomes_originais = false
	h._load_choices()
	ck(h.converter.nomes_originais, "nomes originais: relê preferência")
	h._menu_mudar("nomes_originais", 1)
	ck(not h.converter.nomes_originais, "nomes originais: desliga")
	h.converter.nomes_originais = no_anterior
	h.converter.interface_language = idioma_anterior
	# 30/12: "Vídeos do canal AiGamime" em Geral, padrão ligado, gravado em .videos_aigamime; o vídeo toca ao receber o marcador do motor
	var iv_anterior: bool = h.converter.videos_aigamime
	ck(ResourceLoader.exists(h.converter.INTRO_VIDEO), "vídeos AiGamime: o recurso res://video/abertura.ogv existe")
	ck(not h.converter.cinematicas, "cinemáticas: desligadas até segunda ordem")
	ck(not h._menu_linhas("geral").any(func(l): return l["id"] == "videos_aigamime"), "cinemáticas desligadas: sem linha em Geral")
	h.converter.cinematicas = true
	ck(h._menu_linhas("geral").any(func(l): return l["id"] == "videos_aigamime"), "vídeos AiGamime: linha volta a Geral quando religados")
	h.converter.cinematicas = false
	h.converter.videos_aigamime = true
	h._menu_mudar("videos_aigamime", 1)
	ck(not h.converter.videos_aigamime, "vídeos AiGamime: desliga")
	h.converter.videos_aigamime = true
	h._load_choices()
	ck(not h.converter.videos_aigamime, "vídeos AiGamime: relê preferência")
	h._menu_mudar("videos_aigamime", 1)
	ck(h.converter.videos_aigamime, "vídeos AiGamime: religa")
	h.converter.videos_aigamime = iv_anterior
	h._save_choices()
	var iv_sessao_antes: String = h.converter.session_dir
	var iv_sessao: String = iv_sessao_antes
	if iv_sessao.is_empty():
		iv_sessao = OS.get_temp_dir().path_join("trs-intro-" + str(Time.get_ticks_usec()))
		DirAccess.make_dir_recursive_absolute(iv_sessao)
		h.converter.session_dir = iv_sessao
	if true:
		ck(not h._intro_tick(), "vídeos AiGamime: sem marcador, nada toca")
		h._embed_marker("intro-video")
		ck(h._intro_tick() and h.intro_player != null, "vídeos AiGamime: o marcador do motor inicia o vídeo")
		ck(not FileAccess.file_exists(iv_sessao.path_join("intro-video")), "vídeos AiGamime: o marcador é consumido")
		ck(h.intro_player != null and h.intro_player.stream != null, "vídeos AiGamime: fluxo Theora carregado")
		ck(h.intro_player != null and h.intro_player.stream.resource_path == h.converter.ABERTURA and h.converter.ABERTURA == "res://video/introducao.ogv", "jogo novo: o vídeo é a introdução do produtor")
		h._intro_fim()
		ck(h.intro_player == null and FileAccess.file_exists(iv_sessao.path_join("intro-video-done")), "vídeos AiGamime: ao terminar ou pular, responde intro-video-done")
		DirAccess.remove_absolute(iv_sessao.path_join("intro-video-done"))
		# 30/12: marcador "demo" (tela de título parada): toca res://video/demonstracao.ogv
		ck(ResourceLoader.exists(h.converter.DEMO_VIDEO), "vídeos AiGamime: o recurso res://video/demonstracao.ogv existe")
		var fm := FileAccess.open(iv_sessao.path_join("intro-video"), FileAccess.WRITE)
		fm.store_string("demo")
		fm.close()
		ck(h._intro_tick() and h.intro_player != null and h.intro_player.stream != null, "vídeos AiGamime: o marcador demo inicia o vídeo da demonstração")
		ck(h.intro_player != null and h.intro_player.stream.resource_path == h.converter.DEMO_VIDEO, "vídeos AiGamime: o marcador demo usa demonstracao.ogv")
		h._intro_fim()
		DirAccess.remove_absolute(iv_sessao.path_join("intro-video-done"))
		if iv_sessao != iv_sessao_antes:
			DirAccess.remove_absolute(iv_sessao)
			h.converter.session_dir = iv_sessao_antes
	# 1.1.4: "Ataque automático" em Combate (grupo 2), padrão desligado, gravado em .ataque_auto
	var auto_anterior: bool = h.converter.ataque_auto
	h.option_group = 2
	var auto_linha := {}
	for l in h._menu_linhas("combate"):
		if l["id"] == "ataque_auto": auto_linha = l
	ck(not auto_linha.is_empty() and auto_linha["tipo"] == "escolha" and auto_linha["valor"] == ("Ligado" if auto_anterior else "Desligado"), "ataque automático: linha em Combate")
	h.converter.ataque_auto = false
	h._save_choices()
	h._menu_mudar("ataque_auto", 1)
	var auto_salvo = JSON.parse_string(FileAccess.get_file_as_string(h._choice_path()))
	ck(h.converter.ataque_auto and auto_salvo is Dictionary and auto_salvo.get(".ataque_auto", false) == true, "ataque automático: ligar grava .ataque_auto=true")
	h.converter.ataque_auto = false
	h._load_choices()
	ck(h.converter.ataque_auto, "ataque automático: relê preferência")
	h._menu_mudar("ataque_auto", 1)
	ck(not h.converter.ataque_auto, "ataque automático: desliga")
	h.converter.ataque_auto = auto_anterior
	# 26/12: "Sprites HD - Mapa" (antes "Personagens em HD no mapa") em Efeitos visuais (grupo 5), padrão desligado, gravado em .mapa_hd
	var mapa_anterior: bool = h.converter.mapa_hd
	h.converter.mapa_hd = false
	h._save_choices()
	h.option_group = 5
	var mapa_linha := {}
	for l in h._menu_linhas("visual"):
		if l["id"] == "mapa_hd": mapa_linha = l
	ck(not mapa_linha.is_empty() and mapa_linha["tipo"] == "escolha" and mapa_linha["valor"] == "Desligado" and mapa_linha["nome"] == "Sprites HD - Mapa", "mapa em HD: linha em Efeitos visuais")
	h._menu_mudar("mapa_hd", 1)
	var mapa_salvo = JSON.parse_string(FileAccess.get_file_as_string(h._choice_path()))
	ck(h.converter.mapa_hd and mapa_salvo is Dictionary and mapa_salvo.get(".mapa_hd", false) == true, "mapa em HD: ligar grava .mapa_hd=true")
	h.converter.mapa_hd = false
	h._load_choices()
	ck(h.converter.mapa_hd, "mapa em HD: relê preferência")
	h._menu_mudar("mapa_hd", 1)
	ck(not h.converter.mapa_hd, "mapa em HD: desliga")
	h.converter.mapa_hd = mapa_anterior
	h._save_choices()
	h.option_group = 2
	for f in ["mundo.txt","crono.png","marle.png","lucca.png","robo.png","frog.png","ayla.png","magus.png","epoch.png","epoch_sombra.png"]:
		ck(FileAccess.file_exists(ProjectSettings.globalize_path("res://mapa_mundi").path_join(f)), "mapa em HD: arte no projeto: " + f)
	# 25/12: "Balanceamento de combate" em Combate: três valores em ciclo, padrão Original, gravado em .balanceamento
	var bal_anterior: int = h.converter.balanceamento
	h.converter.balanceamento = 0
	for esperado in [["Equilibrado","equilibrado"],["Desafiador","desafiador"],["Original","original"]]:
		h._menu_mudar("balanceamento", 1)
		var bal_linha := {}
		for l in h._menu_linhas("combate"):
			if l["id"] == "balanceamento": bal_linha = l
		var bal_salvo = JSON.parse_string(FileAccess.get_file_as_string(h._choice_path()))
		ck(bal_linha.get("tipo","") == "escolha" and bal_linha.get("valor","") == esperado[0] and bal_salvo is Dictionary and bal_salvo.get(".balanceamento","") == esperado[1], "balanceamento: %s" % esperado[0])
		var bal_era: int = h.converter.balanceamento
		h.converter.balanceamento = (bal_era + 1) % 3
		h._load_choices()
		ck(h.converter.balanceamento == bal_era, "balanceamento: relê %s" % esperado[0])
	h.converter.balanceamento = bal_anterior
	h._save_choices()
	h.option_group = 0
	# 1.1.0: "Retratos e figuras novos" em Imagem (grupo 0). Sem o módulo a linha só informa; com ele liga e desliga,
	# grava a escolha e não aparece de novo na lista genérica de ajustes.
	var linha_ret := func() -> Dictionary:
		for l in h._menu_linhas("interface"):
			if String(l["nome"]) == "Retratos e figuras novos": return l
		return {}
	var sem_mod: Dictionary = linha_ret.call()
	ck(not sem_mod.is_empty() and sem_mod["id"] == "retratos_info" and sem_mod["tipo"] == "info", "retratos: sem o módulo a linha só informa (%s)" % str(sem_mod.get("id", "")))
	var mod_ret := {"id": "retratos_novos", "name": "Retratos", "options": [{"id": "original", "name": "Desligado", "patches": []}, {"id": "ligado", "name": "Ligado", "patches": [], "retratos": "retratos"}]}
	h.mods.append(mod_ret)
	var com_mod: Dictionary = linha_ret.call()
	ck(not com_mod.is_empty() and com_mod["id"] == "mod:retratos_novos" and com_mod["tipo"] == "escolha" and com_mod["valor"] == "Desligado", "retratos: com o módulo a linha liga e desliga (%s)" % str([com_mod.get("id", ""), com_mod.get("valor", "")]))
	h._menu_mudar("mod:retratos_novos", 1)
	ck(h.choices.get("retratos_novos", "") == "ligado" and String(linha_ret.call().get("valor", "")) == "Ligado", "retratos: liga")
	ck(not h._grouped_options().has(mod_ret), "retratos: fora da lista genérica de ajustes")
	h._menu_mudar("mod:retratos_novos", 1)
	ck(h.choices.get("retratos_novos", "original") == "original", "retratos: desliga")
	h.choices.erase("retratos_novos")
	h.mods.erase(mod_ret)
	# motor falso (script de shell) que só grava o ambiente que recebeu
	var falso := dados.path_join("dados-falsos")
	DirAccess.make_dir_recursive_absolute(falso)
	var fa := FileAccess.open(falso.path_join("ct_assets.dat"), FileAccess.WRITE); fa.store_string("x"); fa.close()
	var motor := dados.path_join("motor-falso.sh")
	var fm := FileAccess.open(motor, FileAccess.WRITE); fm.store_string("#!/bin/sh\nenv > \"$TRS_TESTE_ENV\"\n"); fm.close()
	OS.execute("chmod", ["700", motor])
	OS.set_environment("TRS_MOTOR", motor)
	var conv = load("res://importar_rom.gd").new()
	conv.embedded = true
	ck(conv.usar_dados_existentes(falso), "dados falsos aceitos")
	# [7] menu de combate compacto escolhido, [8] TRS_UI_BATALHA esperado (só com a interface Abalone ligada)
	# [9] cursor vai para quem ficou pronto, [10] TRS_CURSOR_SEGUE esperado
	var cenarios := [["ligada", true, false, "1", "", true, "1", true, "compacto", true, "1"], ["desligada (controle negativo)", false, false, "", "1", true, "", true, "", true, "1"], ["modo clássico", true, true, "", "", true, "", true, "", true, ""], ["crono desligado", true, false, "1", "", false, "", false, "", true, "1"], ["cursor desligado", true, false, "1", "", true, "1", true, "compacto", false, ""]]
	for c in cenarios:
		var arq := dados.path_join("env-%s.txt" % c[0].get_slice(" ", 0))
		OS.set_environment("TRS_TESTE_ENV", arq)
		conv.ui_abalone = c[1]
		conv.crono_falante = c[5]
		conv.menu_batalha_compacto = c[7]
		conv.cursor_segue = c[9]
		conv.ataque_auto = (c[0] != "desligada (controle negativo)")
		conv.mapa_hd = (c[0] != "desligada (controle negativo)")
		conv.balanceamento = 0 if c[0] == "desligada (controle negativo)" else 2
		var ok: bool = conv.jogar() if c[2] else conv.jogar_com_mods({"CT_IDIOMA": "pt"})
		var limite := Time.get_ticks_msec() + 5000
		while ok and OS.is_process_running(conv.pid_jogo) and Time.get_ticks_msec() < limite:
			await create_timer(0.05).timeout
		var sessao: String = conv.session_dir
		var fu := FileAccess.open(sessao.path_join("ui"), FileAccess.WRITE)
		if fu != null: fu.store_string("x"); fu.close()
		conv.pid_jogo = -1
		conv.fechar_sessao()
		var env := ler_env(arq)
		ck(ok and env.get("TRS_UI_ABALONE", "?") == c[3] and env.get("TRS_MODERN_BHUD", "?") == c[4] and env.get("TRS_FRAME_NATIVO", "") == "1", "interface %s: TRS_UI_ABALONE=%s TRS_MODERN_BHUD=%s (%s)" % [c[0], c[3], c[4], str([env.get("TRS_UI_ABALONE", "?"), env.get("TRS_MODERN_BHUD", "?")])])
		ck(ok and env.get("TRS_CRONO_FALANTE", "?") == c[6], "Crono falante: ambiente %s = %s" % [c[0], c[6]])
		ck(ok and env.get("TRS_UI_BATALHA", "?") == c[8], "menu de combate: ambiente %s TRS_UI_BATALHA=%s (%s)" % [c[0], c[8], env.get("TRS_UI_BATALHA", "?")])
		ck(ok and env.get("TRS_BALANCO", "?") == ("" if c[0] == "desligada (controle negativo)" or c[2] else "2"), "balanceamento: ambiente %s TRS_BALANCO=%s" % [c[0], env.get("TRS_BALANCO", "?")])
		ck(ok and env.get("CT_SPRITES_MUNDO", "?") == ("" if c[0] == "desligada (controle negativo)" or c[2] else ProjectSettings.globalize_path("res://mapa_mundi")), "mapa em HD: ambiente %s CT_SPRITES_MUNDO=%s" % [c[0], env.get("CT_SPRITES_MUNDO", "?")])
		ck(ok and env.get("TRS_ATAQUE_AUTO", "?") == ("" if c[0] == "desligada (controle negativo)" else "1"), "ataque automático: ambiente %s TRS_ATAQUE_AUTO=%s" % [c[0], env.get("TRS_ATAQUE_AUTO", "?")])
		ck(ok and env.get("TRS_CURSOR_SEGUE", "?") == c[10], "cursor segue: ambiente %s = %s (%s)" % [c[0], c[10], env.get("TRS_CURSOR_SEGUE", "?")])
		ck(ok and env.get("TRS_UI_ICONES", "?") == c[3] and env.get("TRS_UI_RETRATOS", "?") == "", "1.1.0 ícones novos: ambiente %s TRS_UI_ICONES=%s, sem retratos sem o módulo (%s)" % [c[0], c[3], str([env.get("TRS_UI_ICONES", "?"), env.get("TRS_UI_RETRATOS", "?")])])
		ck(not sessao.is_empty() and not DirAccess.dir_exists_absolute(sessao), "sessão apagada, inclusive o arquivo ui")
	# 1.1.0: retratos novos de um módulo sintético. Com a interface Abalone o motor recebe TRS_UI_RETRATOS=1 e o launcher
	# fica com as 23 imagens; com ela desligada, nada; com o módulo incompleto a partida é recusada (controle negativo).
	var raiz_ret := dados.path_join("mods-retratos")
	var RetT = load("res://retratos.gd")
	for f in RetT.arquivos():
		var e_rosto: bool = String(f).contains("/rosto/")
		var im_r := Image.create(256 if e_rosto else 128, 256, false, Image.FORMAT_RGB8 if e_rosto else Image.FORMAT_RGBA8)
		im_r.fill(Color.CORAL)
		var dest_r := raiz_ret.path_join("retratos_novos").path_join(f)
		DirAccess.make_dir_recursive_absolute(dest_r.get_base_dir())
		im_r.save_png(dest_r)
	var fmj := FileAccess.open(raiz_ret.path_join("retratos_novos/mod.json"), FileAccess.WRITE)
	fmj.store_string(JSON.stringify({"id": "retratos_novos", "name": "Retratos", "options": [{"id": "original", "name": "Desligado", "patches": []}, {"id": "ligado", "name": "Ligado", "patches": [], "retratos": "retratos"}]}))
	fmj.close()
	for c in [["ligada", true, "1", 23, true], ["desligada", false, "", 0, true], ["incompleto", true, "", 0, false]]:
		if c[0] == "incompleto":
			DirAccess.remove_absolute(raiz_ret.path_join("retratos_novos/retratos/corpo/ayla.png"))
		var arq_r := dados.path_join("env-retratos-%s.txt" % c[0])
		OS.set_environment("TRS_TESTE_ENV", arq_r)
		conv.ui_abalone = c[1]
		var ok_r: bool = conv.jogar_com_mods({"CT_IDIOMA": "pt", "CT_MODS_DIR": raiz_ret, "TRS_RETRATOS_MOD": "retratos_novos=ligado"})
		var limite_r := Time.get_ticks_msec() + 5000
		while ok_r and OS.is_process_running(conv.pid_jogo) and Time.get_ticks_msec() < limite_r:
			await create_timer(0.05).timeout
		conv.pid_jogo = -1
		conv.fechar_sessao()
		var env_r := ler_env(arq_r)
		if c[4]:
			ck(ok_r and env_r.get("TRS_UI_RETRATOS", "?") == c[2] and conv.retratos_imagens.size() == c[3], "retratos novos, interface %s: TRS_UI_RETRATOS=%s e %d imagens (%s, %d)" % [c[0], c[2], c[3], env_r.get("TRS_UI_RETRATOS", "?"), conv.retratos_imagens.size()])
		else:
			ck(not ok_r and conv.erro_jogo.contains("Retratos") and conv.retratos_imagens.is_empty(), "controle negativo: módulo sem uma figura recusa a partida (%s)" % conv.erro_jogo)
	OS.unset_environment("TRS_MOTOR")
	OS.unset_environment("TRS_TESTE_ENV")
	h.converter.ui_abalone = opcoes_ui
	h._save_choices()

	# ---- 7d. sem "Time Egg" (11/12/2026): pastas antigas do jogador copiadas para os nomes novos, nunca apagadas -----
	var ConvM = load("res://importar_rom.gd")
	var MigrarM = load("res://migrar_pasta.gd")
	var bin := PackedByteArray()
	for i in range(8192): bin.append((i * 37 + 11) & 255)
	var mb := dados.path_join("migra-saves")
	DirAccess.make_dir_recursive_absolute(mb.path_join("saves-time-egg/sub"))
	gravar_bytes(mb.path_join("saves-time-egg/ct_sram.srm"), bin)
	gravar_bytes(mb.path_join("saves-time-egg/sub/captura.png"), "png falso".to_utf8_buffer())
	ck(ConvM.pasta_save(mb) == mb.path_join("saves-time-egg"), "antes da cópia o jogo usa a pasta antiga de saves")
	ck(ConvM.preparar_pasta_save(mb), "preparar a pasta de saves copia a antiga")
	ck(ConvM.pasta_save(mb) == mb.path_join("saves"), "depois da cópia o jogo usa a pasta saves")
	ck(FileAccess.get_file_as_bytes(mb.path_join("saves/ct_sram.srm")) == bin and FileAccess.get_file_as_string(mb.path_join("saves/sub/captura.png")) == "png falso", "cópia idêntica, inclusive subpasta")
	ck(FileAccess.get_file_as_bytes(mb.path_join("saves-time-egg/ct_sram.srm")) == bin and FileAccess.file_exists(mb.path_join("saves-time-egg/sub/captura.png")), "pasta antiga intacta")
	ck(not DirAccess.dir_exists_absolute(mb.path_join("saves.copiando")), "sem sobra da pasta temporária")
	gravar_bytes(mb.path_join("saves/ct_sram.srm"), "progresso".to_utf8_buffer())
	ck(ConvM.preparar_pasta_save(mb) and FileAccess.get_file_as_string(mb.path_join("saves/ct_sram.srm")) == "progresso", "segunda preparação não recopia nem sobrescreve o progresso")
	var mn := dados.path_join("migra-vazio")
	DirAccess.make_dir_recursive_absolute(mn)
	ck(ConvM.preparar_pasta_save(mn) and DirAccess.dir_exists_absolute(mn.path_join("saves")) and not DirAccess.dir_exists_absolute(mn.path_join("saves-time-egg")) and DirAccess.get_files_at(mn.path_join("saves")).is_empty(), "controle negativo: sem pasta antiga, só a nova vazia")
	var ml := dados.path_join("migra-link")
	DirAccess.make_dir_recursive_absolute(ml.path_join("saves-time-egg"))
	gravar_bytes(ml.path_join("saves-time-egg/ct_sram.srm"), bin)
	OS.execute("ln", ["-s", ml.path_join("saves-time-egg/ct_sram.srm"), ml.path_join("saves-time-egg/atalho.srm")])
	ck(not MigrarM.copiar(ml.path_join("saves-time-egg"), ml.path_join("saves")) and not DirAccess.dir_exists_absolute(ml.path_join("saves")) and not DirAccess.dir_exists_absolute(ml.path_join("saves.copiando")), "link na pasta antiga: cópia recusada, nada publicado")
	ck(ConvM.pasta_save(ml) == ml.path_join("saves-time-egg") and FileAccess.get_file_as_bytes(ml.path_join("saves-time-egg/ct_sram.srm")) == bin, "cópia recusada: o jogo continua na pasta antiga, intacta")
	var mr := dados.path_join("migra-rom")
	DirAccess.make_dir_recursive_absolute(mr.path_join("dados"))
	DirAccess.make_dir_recursive_absolute(mr.path_join("time-egg/rom"))
	gravar_bytes(mr.path_join("time-egg/rom/jogo.sfc"), bin)
	var dados_env := OS.get_environment("TRS_DADOS")
	OS.unset_environment("TRS_DADOS")
	var RomM = load("res://rom_local.gd")
	ck(RomM.folder(mr.path_join("dados")) == mr.path_join("time-egg/rom"), "ROM: antes da cópia a pasta antiga é a usada")
	ck(RomM.prepare_dir(mr.path_join("dados")) and RomM.folder(mr.path_join("dados")) == mr.path_join("rom") and FileAccess.get_file_as_bytes(mr.path_join("rom/jogo.sfc")) == bin and FileAccess.get_file_as_bytes(mr.path_join("time-egg/rom/jogo.sfc")) == bin, "ROM guardada copiada para the-rainbow-shell/rom, a antiga intacta")
	OS.set_environment("TRS_DADOS", dados_env)
	var vid_antigo: String = String(h.data).path_join("video-time-egg.json")
	var vid_novo: String = String(h.data).path_join("video.json")
	var tinha_novo := FileAccess.file_exists(vid_novo)
	if tinha_novo: DirAccess.rename_absolute(vid_novo, vid_novo + ".guardado")
	gravar_bytes(vid_antigo, JSON.stringify({"versao":1,"mode":"window","ratio":"4:3","vsync":false}).to_utf8_buffer())
	h._display_load()
	ck(h.display_prefs.get("ratio") == "4:3" and h.display_prefs.get("mode") == "window", "preferências de vídeo antigas (video-time-egg.json) lidas enquanto não há video.json")
	DirAccess.remove_absolute(vid_antigo)
	if tinha_novo: DirAccess.rename_absolute(vid_novo + ".guardado", vid_novo)
	h._display_load()
	var Nome = load("res://nome.gd")
	ck(not String(ProjectSettings.get_setting("application/config/name")).to_lower().contains("time egg") and not Nome.SUBTITULO.to_lower().contains("time egg") and not Nome.LEMA.to_lower().contains("time egg"), "nome do projeto e subtítulo sem Time Egg")

	print("DEV09 interface Abalone: %d checks, %d failures%s" % [checks, failures, "" if tela else " (headless: sem capturas)"])
	quit(1 if failures > 0 else 0)
