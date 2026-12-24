extends SceneTree
## Números de dano/cura/erro sobre os combatentes: claros e com borda em TODAS as interfaces (Madrepérola usava tinta escura).
const Ui = preload("res://ui_abalone.gd")
var falhas := 0
var total := 0

func ck(ok: bool, nome: String) -> void:
	total += 1
	if not ok:
		falhas += 1
		print("FAIL: ", nome)

func _initialize() -> void:
	_rodar.call_deferred()

func _rodar() -> void:
	var s := Vector2(4, 4)
	for tema in ["abalone", "madreperola", "timeegg", "rebirth"]:
		for rec in [{"b": 0, "txt": "128"}, {"b": 3, "txt": "35"}, {"b": 0, "txt": "Miss"}]:
			var ui = Ui.new()
			ui.aplicar_tema(tema)
			ui.atual = {"tela": Ui.TELA_COMBATE, "recs": [], "w": 256, "h": 224}
			var r := {"t": 2, "a": 12, "b": rec["b"], "c": 2, "x": 40, "y": 40, "w": 48, "h": 12, "txt": rec["txt"]}
			var vp := SubViewport.new()
			vp.size = Vector2i(400, 300)
			vp.transparent_bg = false
			vp.render_target_update_mode = SubViewport.UPDATE_ALWAYS
			root.add_child(vp)
			var fundo := ColorRect.new()
			fundo.color = Color("c9b79a")   # cenário claro: o pior caso para letra clara
			fundo.size = Vector2(400, 300)
			vp.add_child(fundo)
			var c := Control.new()
			c.size = Vector2(400, 300)
			vp.add_child(c)
			c.draw.connect(func(): ui._numero_claro(c, r, s))
			c.queue_redraw()
			await process_frame
			await RenderingServer.frame_post_draw
			await RenderingServer.frame_post_draw
			var img := vp.get_texture().get_image()
			var claros := 0
			var escuros := 0
			for y in range(img.get_height()):
				for x in range(img.get_width()):
					var l := img.get_pixel(x, y).get_luminance()
					if l > 0.8: claros += 1
					elif l < 0.15: escuros += 1
			ck(claros > 40, "%s %s: tem letra clara (%d)" % [tema, rec["txt"], claros])
			ck(escuros > 40, "%s %s: tem borda escura (%d)" % [tema, rec["txt"], escuros])
			if tema == "madreperola" and rec["txt"] == "128": img.save_png("/tmp/numero_madre.png")
			vp.queue_free()
			ui.free()
	print("NUMEROS_CLAROS: %d checks, %d failures" % [total, falhas])
	quit(1 if falhas > 0 else 0)
