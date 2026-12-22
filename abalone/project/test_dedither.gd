extends SceneTree
# 22/12 — filtro "Fundir pontilhado (dedither)" (filtros_video.gd). Cena sintética (arte própria, nada do jogo) com os padrões
# que o SNES usava: xadrez, colunas e linhas alternadas, mais controles que NÃO podem mudar (linha fina, contorno, texto de 1 pixel).
# Com tela (Xvfb) e TRS_TEST_CAPTURE_DIR grava antes/depois. Uso: Godot --path abalone/project --script res://test_dedither.gd
const Filtros = preload("res://filtros_video.gd")
const LW := 256
const LH := 224
const E := 4            # ampliação da prova
var checks := 0
var failures := 0

func ck(ok: bool, msg: String) -> void:
	checks += 1
	if not ok:
		failures += 1
		printerr("FAIL: " + msg)

func cena() -> Image:
	var im := Image.create(LW, LH, false, Image.FORMAT_RGB8)
	im.fill(Color8(40, 60, 90))
	# céu: degradê de dois azuis em xadrez (0..60)
	for y in range(0, 60):
		for x in range(0, 256):
			im.set_pixel(x, y, Color8(70, 120, 200) if (x + y) % 2 == 0 else Color8(88, 140, 214))
	# água: colunas alternadas (60..110, x 0..128) e linhas alternadas (x 128..256)
	for y in range(60, 110):
		for x in range(0, 128):
			im.set_pixel(x, y, Color8(30, 90, 150) if x % 2 == 0 else Color8(44, 108, 168))
		for x in range(128, 256):
			im.set_pixel(x, y, Color8(30, 90, 150) if y % 2 == 0 else Color8(44, 108, 168))
	# personagem: corpo liso + sombra em xadrez + contorno escuro de 1 pixel
	for y in range(130, 190):
		for x in range(40, 80):
			im.set_pixel(x, y, Color8(200, 60, 60))
	for x in range(39, 81):
		im.set_pixel(x, 129, Color8(20, 10, 10)); im.set_pixel(x, 190, Color8(20, 10, 10))
	for y in range(129, 191):
		im.set_pixel(39, y, Color8(20, 10, 10)); im.set_pixel(80, y, Color8(20, 10, 10))
	for y in range(190, 204):
		for x in range(36, 84):
			im.set_pixel(x, y, Color8(40, 60, 90) if (x + y) % 2 == 0 else Color8(24, 36, 54))
	# controles: linha fina vertical e horizontal de 1 pixel, "texto" de traços de 1 pixel, degraus lisos
	for y in range(120, 200): im.set_pixel(120, y, Color8(240, 240, 240))
	for x in range(130, 230): im.set_pixel(x, 150, Color8(240, 240, 240))
	for i in range(0, 20, 2):
		for y in range(170, 180): im.set_pixel(140 + i, y, Color8(255, 255, 0))
	for y in range(190, 224):
		for x in range(100, 256):
			im.set_pixel(x, y, Color8(160, 160, 160) if x < 180 else Color8(60, 60, 60))
	return im

func renderiza(im: Image, estilo: String, dd: bool) -> Image:
	var vp := SubViewport.new()
	vp.size = Vector2i(LW * E, LH * E)
	vp.transparent_bg = false
	vp.render_target_update_mode = SubViewport.UPDATE_ALWAYS
	root.add_child(vp)
	var tr := TextureRect.new()
	tr.texture = ImageTexture.create_from_image(im)
	tr.texture_filter = CanvasItem.TEXTURE_FILTER_NEAREST
	tr.stretch_mode = TextureRect.STRETCH_SCALE
	tr.expand_mode = TextureRect.EXPAND_IGNORE_SIZE
	tr.size = Vector2(LW * E, LH * E)
	tr.material = Filtros.material(estilo, Vector2(LW, LH), dd)
	vp.add_child(tr)
	await process_frame
	await process_frame
	var out: Image = vp.get_texture().get_image()
	out.convert(Image.FORMAT_RGB8)
	vp.queue_free()
	return out

func lum(im: Image, x: int, y: int) -> float:
	return im.get_pixel(x * E + E / 2, y * E + E / 2).get_luminance()

func maxdif(a: Image, b: Image, r: Rect2i) -> float:
	var m := 0.0
	for y in range(r.position.y * E, (r.position.y + r.size.y) * E):
		for x in range(r.position.x * E, (r.position.x + r.size.x) * E):
			var ca := a.get_pixel(x, y); var cb := b.get_pixel(x, y)
			m = maxf(m, maxf(absf(ca.r - cb.r), maxf(absf(ca.g - cb.g), absf(ca.b - cb.b))))
	return m

func _initialize() -> void:
	_run.call_deferred()

func _run() -> void:
	var cap := OS.get_environment("TRS_TEST_CAPTURE_DIR")
	var im := cena()
	for estilo in ["nitido", "xbr", "ntsc", "scanlines"]:
		var off: Image = await renderiza(im, estilo, false)
		var on: Image = await renderiza(im, estilo, true)
		if estilo == "nitido":
			ck(maxdif(off, on, Rect2i(112, 120, 16, 70)) < 0.02, "nitido: linha fina vertical intacta (%.3f)" % maxdif(off, on, Rect2i(112, 120, 16, 70)))
			ck(maxdif(off, on, Rect2i(140, 146, 90, 8)) < 0.02, "nitido: linha fina horizontal intacta")
			ck(maxdif(off, on, Rect2i(138, 168, 24, 14)) < 0.02, "nitido: traços de 1 pixel intactos")
			ck(maxdif(off, on, Rect2i(120, 195, 120, 25)) < 0.02, "nitido: degrau liso intacto")
			ck(maxdif(off, on, Rect2i(36, 128, 48, 4)) < 0.02, "nitido: contorno do personagem intacto")
			# o pontilhado vira cor lisa (contraste entre vizinhos cai a perto de zero)
			var c_off := absf(lum(off, 100, 20) - lum(off, 101, 20))
			var c_on := absf(lum(on, 100, 20) - lum(on, 101, 20))
			ck(c_off > 0.03 and c_on < 0.004, "nitido: xadrez do céu funde (%.3f -> %.4f)" % [c_off, c_on])
			var w_off := absf(lum(off, 40, 80) - lum(off, 41, 80))
			var w_on := absf(lum(on, 40, 80) - lum(on, 41, 80))
			ck(w_off > 0.03 and w_on < 0.004, "nitido: colunas da água fundem (%.3f -> %.4f)" % [w_off, w_on])
			var l_off := absf(lum(off, 200, 80) - lum(off, 200, 81))
			var l_on := absf(lum(on, 200, 80) - lum(on, 200, 81))
			ck(l_off > 0.03 and l_on < 0.004, "nitido: linhas da água fundem (%.3f -> %.4f)" % [l_off, l_on])
			var s_off := absf(lum(off, 60, 196) - lum(off, 61, 196))
			var s_on := absf(lum(on, 60, 196) - lum(on, 61, 196))
			ck(s_off > 0.02 and s_on < 0.004, "nitido: sombra em xadrez funde (%.3f -> %.4f)" % [s_off, s_on])
			# a média de cor se conserva (funde, não clareia nem escurece)
			var m_off := (lum(off, 100, 20) + lum(off, 101, 20)) / 2.0
			var m_on := (lum(on, 100, 20) + lum(on, 101, 20)) / 2.0
			ck(absf(m_off - m_on) < 0.01, "nitido: brilho médio do céu conservado (%.3f x %.3f)" % [m_off, m_on])
		else:
			var a_off := absf(lum(off, 100, 20) - lum(off, 101, 20))
			var a_on := absf(lum(on, 100, 20) - lum(on, 101, 20))
			ck(a_on <= a_off + 0.001, "%s: com o filtro, o xadrez não piora (%.3f -> %.4f)" % [estilo, a_off, a_on])
			if estilo == "xbr":
				ck(a_on < 0.02, "xbr: xadrez do céu fundido antes dos contornos (%.4f)" % a_on)
		if cap != "":
			var par := Image.create(LW * E * 2 + 8, LH * E, false, Image.FORMAT_RGB8)
			par.fill(Color.WHITE)
			par.blit_rect(off, Rect2i(0, 0, LW * E, LH * E), Vector2i(0, 0))
			par.blit_rect(on, Rect2i(0, 0, LW * E, LH * E), Vector2i(LW * E + 8, 0))
			par.save_png(cap.path_join("dedither-%s.png" % estilo))
	print("dedither: %d verificações, %d falhas" % [checks, failures])
	quit(1 if failures > 0 else 0)
