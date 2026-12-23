extends SceneTree
# 23/12 — mede, em cada interface (Abalone, Madrepérola, Time Egg), idioma (PT/EN) e escala de texto (100/115/125%), os textos
# (Label/Button) do launcher que passam da própria caixa, da janela que os contém ou da tela. Lista o que estoura.
#   Godot --path <cópia em /tmp/trs-medir-…> --script res://medir_texto.gd   (TRS_DADOS=/tmp/trs-medir-… novo)
const Language = preload("res://interface_language.gd")
var achados := {}
var total := 0
var h
var m

func _initialize() -> void:
	_run.call_deferred()

func _verifica(n: Node, ctx: String) -> void:
	if n is Control and not (n as Control).is_visible_in_tree(): return
	if n is Label or n is Button:
		var c: Control = n
		var t: String = String(TranslationServer.translate(c.text))
		if t.strip_edges() != "" and c.size.x > 0.0:
			total += 1
			var f: Font = c.get_theme_font("font")
			var fs: int = c.get_theme_font_size("font_size")
			var larg := 0.0
			for linha in t.split("\n"): larg = maxf(larg, f.get_string_size(linha, HORIZONTAL_ALIGNMENT_LEFT, -1, fs).x)
			var motivo := ""
			var quebra: bool = n is Label and (n as Label).autowrap_mode != TextServer.AUTOWRAP_OFF
			if quebra:
				if c.get_combined_minimum_size().y > c.size.y + 1.0: motivo = "altura %d > %d" % [c.get_combined_minimum_size().y, c.size.y]
			else:
				var lim: float = c.size.x - (12.0 if n is Button else 0.0)
				var corta: bool = n is Label and ((n as Label).clip_text or (n as Label).text_overrun_behavior != TextServer.OVERRUN_NO_TRIMMING)
				if larg > lim + 0.5 and not corta: motivo = "largura %d > %d" % [larg, c.size.x]
			if motivo == "" and not quebra:
				var r := Rect2(c.global_position, Vector2(larg, c.size.y))
				var p := c.get_parent()
				while p is Control:
					var pc: Control = p
					if pc.clip_contents or pc is PanelContainer or pc is Panel:
						var pr := Rect2(pc.global_position, pc.size)
						if pr.size.x > 0 and r.end.x > pr.end.x + 1.0 and c.size.x >= larg: motivo = "passa do painel %s por %d" % [pc.name, r.end.x - pr.end.x]
						break
					p = p.get_parent()
			if motivo == "":
				var tela := Rect2(Vector2.ZERO, root.size)
				var re := Rect2(c.global_position, Vector2(minf(larg, c.size.x), c.size.y))
				if not quebra and (re.end.x > tela.end.x + 1.0 or re.end.y > tela.end.y + 1.0): motivo = "passa da tela"
			if motivo != "":
				var chave := "%s | %s" % [c.name, t.left(60)]
				if not achados.has(chave): achados[chave] = []
				achados[chave].append("%s: %s" % [ctx, motivo])
	for k in n.get_children():
		_verifica(k, ctx)

func _esperar(n: int = 4) -> void:
	for i in n: await process_frame

func _run() -> void:
	h = load("res://launcher.tscn").instantiate()
	root.add_child(h)
	await process_frame
	m = h.menu
	root.size = Vector2i(1280, 720)
	var abas: Array = m.ABAS.map(func(a): return a.id)
	for escala in [100, 125]:
		h.acess_escala = escala
		m.aplicar_acessibilidade(false, escala / 100.0)
		for tema in ["abalone", "madreperola", "timeegg"]:
			m.aplicar_tema(tema)
			h.tema_visual = tema
			for lingua in ["pt", "en"]:
				Language.apply(lingua)
				await _esperar()
				var ctx0 := "%s/%s/%d%%" % [tema, lingua, escala]
				# a casa (tela inicial) e a pausa do Start
				m.abrir_inicio()
				await _esperar()
				_verifica(root, ctx0 + "/casa")
				m.fechar()
				h._start_pause_show()
				await _esperar()
				_verifica(root, ctx0 + "/pausa")
				h.start_pause_panel.hide()
				for tab in abas:
					m.abrir(tab)
					m.foco_abas = false
					m.atualizar()
					await _esperar()
					var n: int = m.linhas.size()
					for ci in range(0, n):
						if not m._selecionavel(ci): continue
						m.cursor = ci
						m.atualizar()
						await process_frame
						_verifica(root, "%s/%s#%d" % [ctx0, tab, ci])
	var chaves := achados.keys()
	chaves.sort()
	for k in chaves:
		print("ESTOURA ", k, "  ->  ", achados[k][0], "  (+", achados[k].size() - 1, ")")
	print("MEDIDOS ", total, " ESTOUROS ", chaves.size())
	quit(0)
