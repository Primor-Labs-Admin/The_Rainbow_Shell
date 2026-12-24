extends SceneTree
# Tema Rebirth: diálogo sem fundo (nome, fio que esmaece, fala recuada). Registros TUI1 sintéticos, nada do jogo.
#   Godot --path abalone/project --script res://rebirth/test_dialogo.gd   (com tela também confere pixels)
#   REBIRTH_CAPTURES=<pasta fora do repositório> grava as capturas.
const U = preload("res://ui_abalone.gd")
const Temas = preload("res://temas.gd")
var checks := 0
var failures := 0
var ui: Control

func ck(ok: bool, msg: String) -> void:
	checks += 1
	if not ok:
		failures += 1
		printerr("FAIL: " + msg)

func _initialize() -> void:
	_run.call_deferred()

func rec(t: int, a: int, b: int, x: int, y: int, w: int, h: int, v1 := 0, v2 := 0, txt := "") -> PackedByteArray:
	var u := txt.to_utf8_buffer()
	var p := PackedByteArray()
	p.resize(20)
	p[0] = t; p[1] = a; p[2] = b
	p.encode_s16(4, x); p.encode_s16(6, y); p.encode_s16(8, w); p.encode_s16(10, h)
	p.encode_u16(12, v1); p.encode_u16(14, v2); p.encode_u16(16, u.size())
	return p + u

func fala(txt: String, y: int, nome := 0, x := 8, cor := 0) -> PackedByteArray:
	return rec(2, 12, cor, x, y, 232, 12, 2 if nome > 0 else 0, nome, txt)

func quadro(recs: Array) -> Dictionary:
	var h := "TUI1".to_ascii_buffer()
	h.resize(24)
	h.encode_u16(8, 256); h.encode_u16(10, 224)
	h[13] = 1; h.encode_u16(14, recs.size())
	for r in recs: h += r
	return U.ler(h)

func foto(u: Dictionary, tema: String, nome := "") -> Image:
	ui.aplicar_tema(tema)
	ui.atual = u
	ui._redesenhar()
	if DisplayServer.get_name() == "headless": return null
	for i in 2: await process_frame
	await RenderingServer.frame_post_draw
	var im := root.get_texture().get_image()
	var dir := OS.get_environment("REBIRTH_CAPTURES")
	if nome != "" and dir != "": im.save_png(dir.path_join(nome + ".png"))
	return im

func partes(recs: Array) -> Array:
	ui.atual = quadro(recs)
	return ui.partes_da_fala(ui.atual["recs"][-1])

func _run() -> void:
	create_timer(45.0).timeout.connect(func(): quit(3))
	ck(Temas.proximo("abalone", -1) == "rebirth" and Temas.proximo("rebirth", 1) == "abalone" and Temas.valido("x") == "abalone", "ordem do seletor")
	for k in ["OBSIDIAN","ABYSS","BRONZE","GOLD","JADE","VIOLET","PEARL","SILVER","WARNING"]:
		ck((Temas.design("rebirth") as Script).get_script_constant_map().has(k), "cor " + k)
	root.size = Vector2i(1280, 960)
	var frame := TextureRect.new()
	frame.expand_mode = TextureRect.EXPAND_IGNORE_SIZE
	frame.stretch_mode = TextureRect.STRETCH_SCALE
	var bg := Image.create(256, 224, false, Image.FORMAT_RGB8)
	for y in 224: for x in 256:
		bg.set_pixel(x, y, Color(0.62, 0.52, 0.38) if (x / 16 + y / 16) % 2 == 0 else Color(0.75, 0.68, 0.55))
	frame.texture = ImageTexture.create_from_image(bg)
	root.add_child(frame)
	frame.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	ui = U.new()
	ui.instalar(frame)
	await process_frame

	var painel := rec(1, 1, 255, 0, 131, 256, 80)
	ck(partes([painel, fala("Cloud: É que ficou quente...", 141, 6)]) == ["Cloud", "É que ficou quente..."], "nome separado da fala")
	ck(partes([painel, fala("Clo", 141, 6)]) == ["Clo", ""], "nome ainda sendo digitado já nasce no lugar")
	ck(partes([painel, fala("Cloud:", 141, 6)]) == ["Cloud", ""], "só o nome")
	ck(partes([painel, fala("Sem nome aqui", 141)]) == ["", "Sem nome aqui"], "linha sem falante")
	ck(partes([painel, fala("Texto trocado", 141, 6)]) == ["", "Texto trocado"], "marca que não casa com o texto é ignorada")
	ck(partes([painel, fala("Linha de cima", 141), fala("Lucca: Oi!", 157, 6)]) == ["", "Lucca: Oi!"], "sem lugar para o nome: linha inteira")

	var u := quadro([painel, fala("Cloud: É que ficou quente... aqui no sol.", 141, 6), fala("Vamos para a sombra?", 157, 0, 16),
		fala("Sim", 173, 0, 32, 2), rec(3, 0, 0, 16, 173, 0, 0), fala("Agora não", 189, 0, 32)])
	var antes := u.duplicate(true)
	var im := await foto(u, "rebirth", "rebirth-baixo")
	ck(ui.atual == antes, "registros intactos")
	var topo := quadro([rec(1, 1, 255, 0, 8, 256, 80), fala("Tifa: Uma caixa no topo da tela.", 18, 5)])
	var im_topo := await foto(topo, "rebirth", "rebirth-topo")
	var vazio := await foto(quadro([]), "rebirth")
	if im != null:
		var e := Vector2(im.get_width() / 256.0, im.get_height() / 224.0)
		var em := func(i: Image, x: float, y: float) -> Color: return i.get_pixelv(Vector2i(Vector2(x, y) * e))
		ck(em.call(im, 254, 170).get_luminance() > em.call(vazio, 254, 170).get_luminance() * 0.9 and em.call(im, 240, 209) == em.call(vazio, 240, 209), "sem caixa: a cena aparece à direita e abaixo da fala")
		ck(em.call(im, 14, 165).get_luminance() < em.call(vazio, 14, 165).get_luminance() * 0.6, "sombra atrás das linhas")
		ck(em.call(im_topo, 14, 40) == em.call(vazio, 14, 40), "a sombra acaba com a última linha")
		var perto: float = em.call(im, 20, 139.6).get_luminance() - em.call(im, 20, 142.5).get_luminance()
		var longe: float = absf(em.call(im, 109, 139.6).get_luminance() - em.call(im, 109, 137.0).get_luminance())
		ck(perto > 0.15 and longe < 0.08, "fio claro à esquerda que some à direita (%.2f, %.2f)" % [perto, longe])
		ck(im_topo.get_data() != vazio.get_data(), "caixa no topo desenhada")
		var marcado := quadro([painel, fala("Cloud: Oi.", 141, 6)])
		var comum := quadro([painel, fala("Cloud: Oi.", 141)])
		for t in ["abalone", "madreperola"]:
			var com := await foto(marcado, t, t)
			var sem := await foto(comum, t)
			ck(com.get_data() == sem.get_data(), t + ": a marca do falante não muda o desenho")
			ck(em.call(com, 240, 205) != em.call(vazio, 240, 205), t + ": continua com o painel (controle)")
	print("REBIRTH: %d checks, %d failures" % [checks, failures])
	quit(0 if failures == 0 else 1)
