extends SceneTree
## Janelas do Time Egg, sem dados do jogo: tema próprio, peças desenhadas em qualquer tamanho e os mesmos textos da Abalone; e a passagem curta entre páginas.
##   Godot --headless --path abalone/project --script res://timeegg/test_janela.gd
const Egg = preload("res://timeegg/janela.gd")
const Laca = preload("res://abalone_ui/janela.gd")
const Icones = preload("res://icones_interface.gd")
const Temas = preload("res://temas.gd")
const Ui = preload("res://ui_abalone.gd")
var falhas := 0
var total := 0

func ck(ok: bool, nome: String) -> void:
	total += 1
	if not ok:
		falhas += 1
		print("FAIL: ", nome)

func _init() -> void:
	call_deferred("run")

func rec(t: int, a: int, x: int, y: int, w: int, h: int, txt := "", b := 0, v1 := 0, v2 := 0) -> PackedByteArray:
	var tx := txt.to_utf8_buffer()
	var p := PackedByteArray()
	p.resize(20)
	p[0] = t; p[1] = a; p[2] = b
	p.encode_s16(4, x); p.encode_s16(6, y); p.encode_s16(8, w); p.encode_s16(10, h)
	p.encode_u16(12, v1); p.encode_u16(14, v2); p.encode_u16(16, tx.size())
	return p + tx

func tui(tela: int) -> PackedByteArray:
	var recs: Array = []
	for i in 8: recs.append(rec(1, i if i < 6 else 0, 4 + i * 30, 4 + i * 24, 120, 6 + i * 6, "", 255))
	recs.append(rec(1, 6, 0, 0, 256, 200, "", 255))
	recs.append(rec(1, 7, 10, 100, 200, 4))
	recs.append(rec(1, 0, 3, 3, 1, 1, "", 255))
	for i in 7: recs.append(rec(2, [8, 12, 16][i % 3], 12, 10 + i * 26, 64, 8, "Técnica %d" % i, i))
	for i in 5: recs.append(rec(3, i, 6, 10 + i * 20, 8, 8))
	for i in 4: recs.append(rec(4, i % 3, 80, 40 + i * 12, 60 * i, 2, "", 0, 10 * i, 30))
	recs.append(rec(5, 0, 90, 90, 8, 8, "", 0, 0x21))
	var c := PackedByteArray()
	c.resize(24)
	for i in 4: c[i] = "TUI1".unicode_at(i)
	c.encode_u32(4, 1); c.encode_u16(8, 256); c.encode_u16(10, 224)
	c[12] = tela; c[13] = 1
	c.encode_u16(14, recs.size())
	for r in recs: c += r
	return c

func run() -> void:
	ck(Temas.no_jogo("timeegg") == "timeegg" and not Temas.com_design("timeegg"), "tema próprio dentro do jogo")
	ck(Temas.no_jogo("inexistente") == "abalone", "tema desconhecido vira Abalone")
	for arte in ["egg_aro_latao", "egg_placa_latao", "egg_esmalte", "egg_aro_mostrador", "egg_ponteiro", "abalone_nacar"]:
		ck(Icones.arte(arte) != null, "arte " + arte)
	# todas as peças das duas interfaces, em qualquer tamanho: nenhum erro de desenho (o registro do Godot é conferido fora)
	var folha := Control.new()
	var pecas := [0]
	folha.draw.connect(func():
		for w in [1.0, 2.0, 5.0, 40.0, 900.0]: for h in [1.0, 3.0, 9.0, 60.0, 700.0]: for u in [1.0, 4.8, 9.6]: for tipo in 8:
			Egg.painel(folha, Rect2(10, 10, w, h), tipo, 0.9, u)
			Laca.painel(folha, Rect2(10, 10, w, h), tipo, 0.9, u, tipo % 2 == 0)
			pecas[0] += 2)
	root.add_child(folha)
	await process_frame
	await process_frame
	ck(pecas[0] >= 1200, "peças desenhadas em todos os tamanhos")
	folha.queue_free()
	ck(Egg.cor_barra(0, 0.2) == Egg.ALERTA and Egg.cor_barra(0, 0.8) != Egg.cor_barra(1, 0.8) and Egg.cor_barra(2, 1.0) != Egg.cor_barra(2, 0.5), "cores das barras: HP baixo, MP e tempo cheio")

	root.size = Vector2i(1280, 720)
	var quadro := TextureRect.new()
	quadro.stretch_mode = TextureRect.STRETCH_SCALE
	quadro.size = Vector2(1280, 720)
	root.add_child(quadro)
	var ui = Ui.new()
	ui.instalar(quadro)
	await process_frame
	ui.registrar_medidas = true
	for tela in 4:
		var lugares := {}
		for tema in ["abalone", "timeegg"]:
			ui.aplicar_tema(tema)
			ui.atual = Ui.ler(tui(tela))
			ck(not ui.atual.is_empty(), "registros lidos, tela %d" % tela)
			var antes: int = ui.desenhos
			ui._redesenhar()
			await process_frame
			await process_frame
			ck(ui.desenhos > antes, "%s desenha a tela %d" % [tema, tela])
			var l: Array = []
			for m in ui.medidas: l.append(m["txt"])
			lugares[tema] = l
		ck(ui.y_egg() and not ui.madre_ativa(), "Time Egg na tela %d" % tela)
		ck(lugares["abalone"].size() > 0 and lugares["abalone"] == lugares["timeegg"], "os mesmos textos nas duas, tela %d" % tela)
	ui.aplicar_tema("abalone")
	ck(not ui.y_egg() and ui.cor_texto(2) == Laca.OURO, "volta ao Abalone")
	# passagem curta: começa ao mudar de página, termina em até 180 ms; desligada com "Reduzir efeitos" e fora das duas
	for tema in ["abalone", "timeegg", "madreperola"]:
		for reduz in [false, true]:
			ui.aplicar_tema(tema)
			ui.reduzir_efeitos = reduz
			ui._entrada_chave = "outra"
			ui.atual = Ui.ler(tui(1))
			ui._ver_entrada()
			ui._redesenhar()
			var move: bool = tema != "madreperola" and not reduz
			ck((ui.modulate.a < 1.0) == move and ui.fundo.modulate.a == 1.0, "passagem %s, reduzir %s" % [tema, reduz])
			var limite := Time.get_ticks_msec() + 2000        # (máquina cheia: poucos quadros por segundo atrasam a passagem)
			await create_timer(0.22).timeout
			while ui.modulate.a < 1.0 and Time.get_ticks_msec() < limite: await process_frame
			ck(ui.modulate.a == 1.0, "passagem termina, %s" % tema)
	quadro.queue_free()
	print("TIMEEGG_JANELA: ", total, " checks, ", falhas, " failures")
	quit(0 if falhas == 0 else 1)
