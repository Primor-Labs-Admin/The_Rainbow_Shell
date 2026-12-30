extends SceneTree
# Equipe e botão do menu na exploração do tema Rebirth. Dados sintéticos: sem ROM, sem jogo e sem saves.
const Campo = preload("res://rebirth/campo.gd")
const Ui = preload("res://ui_abalone.gd")
var total := 0
var falhas := 0

func ck(ok: bool, nome: String) -> void:
	total += 1
	if not ok:
		falhas += 1
		printerr("FAIL: " + nome)

func reg(t: int, a: int, x: int, y: int, v1: int, v2: int, txt := "") -> PackedByteArray:
	var b := PackedByteArray()
	b.resize(20)
	b[0] = t; b[1] = a; b[2] = 255
	b.encode_s16(4, x); b.encode_s16(6, y); b.encode_s16(8, 60); b.encode_s16(10, 16)
	b.encode_u16(12, v1); b.encode_u16(14, v2); b.encode_u16(16, txt.length())
	return b + txt.to_ascii_buffer()

func pacote(tela: int, regs: Array) -> PackedByteArray:
	var b := "TUI1".to_ascii_buffer()
	b.resize(24)
	b.encode_u32(4, 7); b.encode_u16(8, 398); b.encode_u16(10, 224)
	b[12] = tela; b[13] = 1; b.encode_u16(14, regs.size()); b[16] = 16
	for r in regs: b += r
	return b

func _initialize() -> void:
	_rodar.call_deferred()

func _rodar() -> void:
	var trio := [reg(8, 0, 31, 99, 914, 999, "Crono"), reg(8, 1, 5, 5, 0, 70, "Marle"), reg(8, 2, 0, 0, 8, 80, "Lucca")]
	var parado := Ui.ler(pacote(0, trio))
	var e := Campo.ler(parado["recs"])
	ck(e.size() == 3 and e[0] == {"nome": "Crono", "hp": 914, "hp_max": 999, "mp": 31, "mp_max": 99}, "vida e magia do registro 8")
	ck(Campo.ler(Ui.ler(pacote(0, [reg(8, 3, 0, 0, 1, 1), reg(8, 0, 0, 0, 1, 0)]))["recs"]).is_empty(), "lugar ou máximo inválido não desenha")
	ck(Campo.linha_livre(parado["recs"], 398.0) == Campo.BASE, "sem nome de lugar, o botão fica embaixo")
	ck(Campo.linha_livre(Ui.ler(pacote(0, [reg(1, 5, 6, 192, 0, 0)]))["recs"], 398.0) == 186.0, "com nome de lugar, sobe")
	ck(Campo.linha_livre(Ui.ler(pacote(0, [reg(1, 5, 300, 192, 0, 0)]))["recs"], 398.0) == Campo.BASE, "painel à direita não empurra")
	var cb := Campo.new()                        # a base acompanha a altura do quadro: 224 no campo, 240 no worldmap
	cb._altura = 224.0
	ck(cb._base() == Campo.BASE, "quadro de 224: base em 205")
	cb._altura = 240.0
	ck(cb._base() == 221.0 and Campo.linha_livre(parado["recs"], 398.0, cb._base()) == 221.0, "worldmap de 240: base segue a borda de baixo, não sobe")
	ck(Campo.linha_livre(Ui.ler(pacote(0, [reg(1, 5, 8, 184, 0, 0)]))["recs"], 398.0, 221.0) == 221.0, "placard do ano (y 184) não empurra: botão na base, ano acima")
	ck(Campo.linha_livre(Ui.ler(pacote(0, [reg(1, 5, 8, 210, 0, 0)]))["recs"], 398.0, 221.0) == 204.0, "nome de lugar que desce até o botão ainda sobe o botão")
	cb.free()

	root.size = Vector2i(1280, 720)          # a janela do modo headless é minúscula e os fios viravam polígonos nulos
	var ui := Ui.new()
	var quadro := TextureRect.new()
	quadro.size = Vector2(1194, 672)
	quadro.stretch_mode = TextureRect.STRETCH_SCALE
	root.add_child(quadro)
	ui.instalar(quadro)
	ui.aplicar_tema("rebirth")
	var c: Control = ui.campo
	c.definir_botao("Backspace")
	ck(c.modulate.a == 0.0, "começa invisível")
	await _mostra(ui, parado)
	ck(c.visivel and c.is_processing(), "parado: começa a aparecer")
	c._process(0.1)
	ck(c.visible and c.modulate.a > 0.0 and c.modulate.a < 1.0, "aparece aos poucos")
	c._process(1.0)
	ck(c.modulate.a == 1.0 and not c.is_processing(), "cheio, para de gastar quadros")
	await _mostra(ui, Ui.ler(pacote(0, [])))
	ck(not c.visivel and c.equipe.size() == 3, "andou: some com o último conteúdo")
	c._process(1.0)
	ck(c.modulate.a == 0.0 and not c.visible, "sumiu")
	await _mostra(ui, parado)
	c._process(1.0)
	await _mostra(ui, Ui.ler(pacote(1, trio)))
	ck(c.modulate.a == 0.0, "menu aberto: some na hora")
	await _mostra(ui, Ui.ler(pacote(2, trio)))
	ck(c.modulate.a == 0.0 and not c.visivel, "na luta não aparece")
	ui.aplicar_tema("madreperola")
	await _mostra(ui, parado)
	ck(not c.visivel, "nos outros temas não aparece")
	quadro.queue_free()
	print("test_campo: %d verificações, %d falhas" % [total, falhas])
	quit(1 if falhas else 0)

func _mostra(ui: Control, u: Dictionary) -> void:
	ui.atual = u
	ui.campo.set_process(false)
	ui._redesenhar()
	ui.notification(CanvasItem.NOTIFICATION_DRAW)
	await process_frame
