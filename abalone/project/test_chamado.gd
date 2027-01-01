extends SceneTree
# Enviar chamado com anexo, contra o recebedor e o formulário falsos de tests/chamado_falso.py.
const Chamado = preload("res://chamado.gd")
var checks := 0
var failures := 0
var base := ""
func _initialize() -> void: _run.call_deferred()
func ck(ok: bool, m: String) -> void:
	checks += 1
	if not ok:
		failures += 1
		printerr("FAIL: " + m)
func pede(c: String) -> Variant:
	var h := HTTPRequest.new()
	root.add_child(h)
	h.request(base + c)
	var r: Array = await h.request_completed
	h.queue_free()
	return JSON.parse_string((r[3] as PackedByteArray).get_string_from_utf8()) if c == "/registro" else null
func janela(imgs: Array, som := PackedByteArray()) -> Control:
	var d = Chamado.new()
	d.oferecer(imgs, som)
	d.preparar("1.1.9", "Linux", func(s: String) -> String: return s)
	root.add_child(d)
	d.popup_centered()
	d.campos[1].text = "Título"; d.campos[2].text = "Descrição"; d.campos[3].text = "Passos"
	return d
func espera(d) -> void:
	var fim := Time.get_ticks_msec() + 8000
	while d.enviando and Time.get_ticks_msec() < fim: await process_frame
	ck(not d.enviando, "envio terminou")
func tecla(k: int) -> InputEventKey:
	var e := InputEventKey.new()
	e.physical_keycode = k; e.pressed = true
	return e
func _run() -> void:
	base = OS.get_environment("TRS_CHAMADO_TESTE").trim_suffix("/texto")
	create_timer(60.0).timeout.connect(func(): quit(3))
	var img := Image.create(1920, 1080, false, Image.FORMAT_RGBA8)
	for i in 400: img.fill_rect(Rect2i(randi() % 1800, randi() % 1000, 120, 80), Color(randf(), randf(), randf()))
	var feito := [0]
	var d = janela([["Tela desta pausa", img], ["Última captura (F12)", null]])
	d.enviado.connect(func(): feito[0] += 1)
	ck(d._imagens.size() == 2, "imagem que não existe não é oferecida")
	ck(d.imagem == 0 and not d._mini.visible, "começa em Nenhum")
	d.enviar(); await espera(d)
	var r: Dictionary = await pede("/registro")
	ck(feito[0] == 1 and r.imagens.is_empty() and r.textos.size() == 1 and not r.textos[0].has(Chamado.C_LINK), "sem escolher, só o texto vai")
	d._ir(5)
	ck(d.entrada(tecla(KEY_RIGHT), null) and d.imagem == 1 and d._mini.visible, "seta escolhe a imagem e mostra a miniatura")
	await pede("/modo/imagem/limite")
	d.enviar(); await espera(d)
	r = await pede("/registro")
	ck(r.textos.size() == 1 and feito[0] == 1 and d.campos[2].text == "Descrição", "imagem recusada: texto não vai e continua na janela")
	await pede("/modo/imagem/fora")
	d.enviar(); await espera(d)
	r = await pede("/registro")
	ck(r.textos.size() == 1 and r.get == 1, "endereço de resposta estranho não é seguido")
	await pede("/modo/imagem/ok"); await pede("/modo/texto/erro")
	d.enviar(); await espera(d)
	await pede("/modo/texto/ok")
	d.enviar(); await espera(d)
	r = await pede("/registro")
	ck(r.imagens.size() == 3 and feito[0] == 2, "só o texto falhou: a imagem não vai de novo")
	ck(r.imagens[-1][0] <= Chamado.IMAGEM_MAX and r.imagens[-1][1] == "ffd8ff" and r.imagens[-1][2] == "ffd9", "JPEG dentro do limite")
	ck(r.textos[-1].get(Chamado.C_LINK, "") == "https://drive.google.com/file/d/%s/view" % "A".repeat(33), "link no campo do formulário")
	var lida := Image.new()
	ck(lida.load_jpg_from_buffer(Chamado.comprimir(img)) == OK and lida.get_size() == Vector2i(1280, 720) and img.get_width() == 1920, "reduzida a 1280 sem mexer na original")
	d.queue_free()
	# som: cabeçalho de 44 bytes e um segundo de silêncio
	var wav := "RIFF".to_ascii_buffer()
	wav.resize(44 + 48000 * 4)
	wav.encode_u32(24, 48000)
	d = janela([["Tela desta pausa", img], ["Última captura (F12)", img]], wav)
	ck(d._imagens.map(func(x): return x[0]) == ["Nenhum", "Tela desta pausa", "Tela desta pausa + som", "Última captura (F12)", "Som dos últimos 15 segundos"], "escolhas com som")
	d._ir(5)
	d._trocar_imagem(2)
	ck(d._ouvir != null and d._ouvir.stream.mix_rate == 48000 and d._mini.visible, "anexo com som toca e mostra a imagem")
	await pede("/modo/imagem/pasta")
	d.enviar(); await espera(d)
	r = await pede("/registro")
	ck(r.sons.size() == 1 and int(r.sons[0][0]) == wav.size() and r.sons[0][1] == "52494646" and r.imagens.size() == 4 and r.textos[-1].get(Chamado.C_LINK, "") == "https://drive.google.com/drive/folders/" + "A".repeat(33), "imagem e som juntos: link da pasta")
	await pede("/modo/imagem/ok")
	d.queue_free()
	d = janela([], wav)
	d._trocar_imagem(1)
	ck(d._imagens.size() == 2 and not d._mini.visible, "só som")
	d.queue_free()
	d = janela([], "lixo".to_ascii_buffer())
	ck(d._imagens.size() == 1, "som inválido não é oferecido")
	d.queue_free()
	root.size = Vector2i(1280, 720)
	var h = load("res://launcher_nativo.gd").new()
	h.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	root.add_child(h)
	await process_frame
	for tema in ["abalone", "madreperola", "timeegg", "rebirth"]:
		for escala in [100, 125]:
			for tipo in [0, 1]:
				d = Chamado.new()
				d.estilo_aplicar = func(a, b, c): h.PainelAbalone.aplicar_start(a, b, c)
				d.oferecer([["Tela desta pausa", img]])
				d.preparar("1.1.9", "Linux", func(s: String) -> String: return s)
				d.aplicar_tema(tema, escala)
				h.add_child(d)
				d.popup_centered()
				d._trocar_tipo(tipo)
				d._trocar_imagem(1)
				d.avisar("O anexo não foi enviado, nem o texto. Tente de novo ou mude Anexo para Nenhum. Seu texto continua aqui.")
				for i in 4: await process_frame
				var q: Rect2 = d.painel.get_global_rect()
				ck(h.get_viewport_rect().encloses(q), "cabe na tela: %s %d%% tipo %d %s" % [tema, escala, tipo, str(q)])
				d.queue_free()
				await process_frame
	h.queue_free()
	d = janela([])
	d._ir(5)
	ck(d.entrada(tecla(KEY_RIGHT), null) and d.imagem == 0, "sem imagens, a linha só explica o F12")
	d.queue_free()
	OS.set_environment("TRS_CHAMADO_IMAGEM_TESTE", "https://example.invalid/")
	d = janela([["Tela desta pausa", img]])
	ck(Chamado.recebedor() == Chamado.RECEBEDOR and (d.campos.size() == 5) == Chamado.RECEBEDOR.is_empty(), "sem recebedor, sem linha Imagem")
	d.queue_free()
	await process_frame
	print("Chamado com anexo: %d checks, %d failures" % [checks, failures])
	quit(0 if failures == 0 else 1)
