extends SceneTree
# 23/12 — letras que passam da janela. Com janelas empilhadas (como as do jogo) e linhas coladas, a letra lisa não cruza a borda
# de nenhuma janela nem encosta na linha vizinha. Registros inventados (nada do jogo). Sem tela: só a conta do desenho
# (modo de simulação do ui_abalone.gd); o controle negativo mostra que, sem a correção, o mesmo quadro estoura.
#   Godot --headless --path <cópia em /tmp/trsui-…> --script res://test_texto_janelas.gd
const U = preload("res://ui_abalone.gd")
var checks := 0
var failures := 0

func _initialize() -> void:
	_run.call_deferred()

func ck(ok: bool, msg: String) -> void:
	checks += 1
	if not ok:
		failures += 1
		printerr("FAIL: " + msg)

func painel(x: int, y: int, w: int, h: int) -> Dictionary:
	return {"t": 1, "a": 0, "b": 255, "c": 0, "x": x, "y": y, "w": w, "h": h, "v1": 0, "v2": 0, "txt": ""}

func texto(x: int, y: int, w: int, txt: String, classe := 8, c := 0) -> Dictionary:
	return {"t": 2, "a": classe, "b": 0, "c": c, "x": x, "y": y, "w": w, "h": classe, "v1": 0, "v2": 0, "txt": txt}

# Quadro 398x224 na janela de 1920x1080. Devolve {cruza, encosta}: linhas que cruzam a borda de uma janela / que se tocam.
func medir(ui, recs: Array, corrigir: bool) -> Dictionary:
	var atual := {"seq": 1, "w": 398, "h": 224, "tela": 1, "recs": recs, "brilho": 15}
	U._marcar_folga(recs)
	U._marcar_apertados(recs)
	U._marcar_janela(recs)
	U._marcar_vizinhas(recs)
	if not corrigir:
		for r in recs:
			r.erase("viz")
	ui.atual = atual
	ui.size = Vector2(1920, 1080)
	var s := Vector2(1920.0 / 398.0, 1080.0 / 224.0)
	ui._resolver_colisoes(s) if corrigir else null
	ui._simulando = true
	ui.medidas = []
	for r in recs:
		if int(r["t"]) == 2: ui._texto(ui, r, s)
	ui._simulando = false
	var paineis: Array = []
	for o in recs:
		if int(o["t"]) == 1: paineis.append(Rect2(float(o["x"]) * s.x, float(o["y"]) * s.y, float(o["w"]) * s.x, float(o["h"]) * s.y))
	var cruza := 0
	var faixas: Array = []
	for m in ui.medidas:
		var gl: Rect2 = U.caixa_da_letra(m["x"], m["y"], m["largura"], m["tam"])
		faixas.append(U.faixa_da_letra(m["x"], m["y"], m["largura"], m["tam"]))
		for pr in paineis:
			if pr.intersects(gl.grow(-0.5)) and not pr.encloses(gl):
				cruza += 1
				break
	var encosta := 0
	for i in faixas.size():
		for j in range(i + 1, faixas.size()):
			if U.se_encostam(faixas[i], faixas[j]): encosta += 1
	return {"cruza": cruza, "encosta": encosta, "n": ui.medidas.size()}

func _run() -> void:
	var ui = U.new()
	root.add_child(ui)
	# 1) janelas empilhadas: a faixa de baixo começa dentro do corpo da janela grande (como a lista de armas do jogo)
	var base := func() -> Array:
		return [painel(183, 16, 128, 192), painel(87, 64, 96, 112), painel(87, 176, 224, 32),
			texto(191, 156, 32, "Linha A"), texto(191, 168, 48, "Linha longa B"), texto(287, 168, 16, "77", 8, 1),
			texto(95, 108, 80, "Item de teste um"), texto(95, 120, 56, "Item dois")]
	var sem: Dictionary = medir(ui, base.call(), false)
	ck(int(sem["cruza"]) >= 2, "controle: sem a correção, linhas cruzam a borda das janelas (%d)" % int(sem["cruza"]))
	var com: Dictionary = medir(ui, base.call(), true)
	ck(int(com["cruza"]) == 0, "com a correção nenhuma linha cruza a borda de janela (%d)" % int(com["cruza"]))
	ck(int(com["n"]) == 5, "as 5 linhas continuam desenhadas (%d)" % int(com["n"]))
	# 2) título grande sobre uma data, em janela baixa (a lista de jogos salvos)
	var lista := func() -> Array:
		var r: Array = [painel(87, 41, 32, 32), painel(119, 41, 192, 32), painel(87, 73, 32, 32), painel(119, 73, 192, 32)]
		for k in 2:
			r.append(texto(95, 53 + 32 * k, 16, str(k + 1), 12, 2))
			r.append(texto(151, 53 + 32 * k, 0, "Título de teste longo", 12))
			r.append(texto(151, 67 + 32 * k, 128, "--/--/---- --:--"))
		return r
	var sem2: Dictionary = medir(ui, lista.call(), false)
	var com2: Dictionary = medir(ui, lista.call(), true)
	ck(int(sem2["encosta"]) > 0 or int(sem2["cruza"]) > 0, "controle: título e data se tocam sem a correção (%d, %d)" % [int(sem2["encosta"]), int(sem2["cruza"])])
	ck(int(com2["encosta"]) == 0 and int(com2["cruza"]) == 0, "lista de jogos: nada se toca nem cruza (%d, %d)" % [int(com2["encosta"]), int(com2["cruza"])])
	# 3) a mesma coluna fica com o mesmo tamanho (as duas linhas de título)
	var tams := {}
	for m in ui.medidas:
		if String(m["txt"]).begins_with("Título"): tams[m["tam"]] = true
	ck(tams.size() == 1, "os títulos da mesma coluna têm o mesmo tamanho (%s)" % str(tams.keys()))
	# 4) tela sem problema nenhum fica igual (nada encolhe sem necessidade)
	var calma: Array = [painel(87, 16, 224, 192), texto(95, 24, 80, "Título"), texto(95, 48, 80, "Linha"), texto(95, 72, 80, "Outra")]
	var r4: Dictionary = medir(ui, calma, true)
	var igual := true
	for r in calma:
		if int(r["t"]) == 2 and r.has("esc"): igual = false
	ck(igual and int(r4["cruza"]) == 0 and int(r4["encosta"]) == 0, "tela sem colisão: nenhuma linha encolhida")
	ui.free()
	print("TEXTO_JANELAS: %d checks, %d failures" % [checks, failures])
	quit(0 if failures == 0 else 1)
