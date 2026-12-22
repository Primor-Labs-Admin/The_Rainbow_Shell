extends SceneTree
# Minimapa e Diário do tema Rebirth. Dados sintéticos: sem ROM, sem jogo e sem saves.
const Mapa = preload("res://rebirth/mapa.gd")
const Ui = preload("res://ui_abalone.gd")
var total := 0
var falhas := 0

func ck(ok: bool, nome: String) -> void:
	total += 1
	if not ok:
		falhas += 1
		printerr("FAIL: " + nome)

func pacote(tipo: int, modo: int, x: int, y: int, txt: String) -> PackedByteArray:
	var b := PackedByteArray()
	b.resize(44)
	b.fill(0)
	for i in 4: b[i] = "TUI1".unicode_at(i)
	b.encode_u32(4, 7); b.encode_u16(8, 398); b.encode_u16(10, 224)
	b[13] = 1; b.encode_u16(14, 1); b[16] = 16
	b[24] = tipo; b[25] = modo
	b.encode_u16(36, x); b.encode_u16(38, y); b.encode_u16(40, txt.length())
	return b + txt.to_ascii_buffer()

func _gravar(caminho: String, b: PackedByteArray) -> void:
	var f := FileAccess.open(caminho, FileAccess.WRITE)
	f.store_buffer(b)
	f.close()

func _initialize() -> void:
	_rodar.call_deferred()

func _rodar() -> void:
	var txt := "8" + "0".repeat(11) + "1" + "0".repeat(370) + "1"     # áreas (0,0), (3,1) e (47,31)
	var u := Ui.ler(pacote(7, 1, 100, 200, txt))
	ck(u.get("recs", []).size() == 1, "o registro 7 é lido")
	var m := Mapa.ler(u["recs"][0])
	ck(m.get("pos") == Vector2(100, 200) / 32.0 and m.get("amplo") == false, "posição e modo")
	ck(Mapa.visto(txt, 0, 0) and Mapa.visto(txt, 3, 1) and Mapa.visto(txt, 47, 31), "áreas exploradas")
	ck(not Mapa.visto(txt, 1, 0) and not Mapa.visto(txt, 0, 1) and not Mapa.visto(txt, 46, 31), "o resto fica escondido")
	ck(Mapa.visto(txt, -1, -1) and Mapa.visto(txt, 48, 32), "o mundo dá a volta nas bordas")
	ck(Mapa.ler(Ui.ler(pacote(7, 2, 0, 0, txt))["recs"][0]).get("amplo") == true, "ampliado")
	for ruim in [[1, 1536, 0, txt], [1, 0, 1024, txt], [0, 0, 0, txt], [3, 0, 0, txt], [1, 0, 0, txt.left(383)], [1, 0, 0, "g" + txt.substr(1)]]:
		ck(Mapa.ler(Ui.ler(pacote(7, ruim[0], ruim[1], ruim[2], ruim[3]))["recs"][0]).is_empty(), "registro inválido não desenha: %s" % [ruim.slice(0, 3)])
	ck(Ui.ler(pacote(8, 1, 0, 0, "")).get("recs", [0]).is_empty(), "tipo desconhecido continua ignorado")

	ck(m["solo"] == 0 and not Mapa._carregar(0), "sem terreno, azul liso")
	var b7 := pacote(7, 1, 100, 200, txt)
	b7[26] = 7
	ck(Mapa.ler(Ui.ler(b7)["recs"][0])["solo"] == 7, "a série do terreno vem no registro")
	var pasta := OS.get_user_data_dir().path_join("teste-mapa-%d" % OS.get_process_id())
	DirAccess.make_dir_recursive_absolute(pasta)
	var arq := pasta.path_join("world-map")
	Mapa.sessao = pasta
	ck(not Mapa._carregar(7), "sem arquivo, azul liso")
	var cab := "TWM1".to_ascii_buffer() + PackedByteArray([128, 1, 0, 1, 7, 0, 0, 0])
	var rgb := PackedByteArray()
	rgb.resize(384 * 256 * 3)
	rgb[0] = 200                                         # o primeiro ponto do mundo
	for caso in [["curto", cab + rgb.slice(1)], ["outro formato", "TWM2".to_ascii_buffer() + cab.slice(4) + rgb], ["outra série", cab.slice(0, 8) + PackedByteArray([8, 0, 0, 0]) + rgb]]:
		_gravar(arq, caso[1])
		ck(not Mapa._carregar(7), "terreno recusado: " + caso[0])
	_gravar(arq, cab + rgb)
	ck(Mapa._carregar(7), "terreno inteiro aceito")
	var chao: Image = Mapa._chao(Vector2i(-1, -1), Vector2i(3, 3)).get_image()
	ck(chao.get_size() == Vector2i(24, 24) and chao.get_pixel(8, 8).r8 == 200 and chao.get_pixel(0, 0).r8 == 0, "o terreno dá a volta nas bordas")
	DirAccess.remove_absolute(arq)
	DirAccess.remove_absolute(pasta)
	var so := "0".repeat(12 * 10 + 5) + "8" + "0".repeat(384 - 126)      # só a área (20,10)
	var v := Mapa.vistas(so, Vector2i.ZERO, Vector2i(48, 32))
	ck(v[10 * 48 + 20] == 255 and v[10 * 48 + 23] == 255 and v[13 * 48 + 20] == 255, "abre 3 áreas à volta")
	ck(v[10 * 48 + 24] == 0 and v[14 * 48 + 20] == 0 and v[13 * 48 + 23] == 0 and v.count(255) == 37, "e nada além disso")
	var nev: Image = Mapa._nevoa(so, Vector2i.ZERO, Vector2i(48, 32)).get_image()
	var vaza := 0
	for y in nev.get_height():
		for x in nev.get_width():
			if v[(y / 3) * 48 + x / 3] == 0 and nev.get_pixel(x, y).a < 1.0: vaza += 1
	ck(vaza == 0, "a névoa é cheia em tudo o que não foi visto (%d)" % vaza)
	ck(nev.get_pixel(20 * 3 + 1, 10 * 3 + 1).a == 0.0, "e aberta onde pisou")

	var d = load("res://diario_aventura.gd").new()
	root.add_child(d)
	d.aplicar_tema("abalone")
	ck(d.pagina == null and d._colunas.visible and d.offset_left == 24, "Abalone fica com as três colunas")
	d.aplicar_tema("rebirth", 115)
	ck(d.pagina.visible and not d._colunas.visible and d.offset_left == 0, "Rebirth troca pela página inteira")
	d.show_packet(PackedByteArray())
	ck(d.visible and d.hint.is_empty(), "etapa sem orientação")
	d.toggle_hint()
	ck(not d.tip.visible, "sem dica, nada abre")
	d.hint = "x"
	d.pagina.dica.emit()
	ck(d.tip.visible, "o clique na dica abre")
	var voltou := [false]
	d.voltar.connect(func(): voltou[0] = true)
	d.pagina.voltar.emit()
	ck(voltou[0], "o clique em voltar volta")
	d.aplicar_tema("madreperola")
	ck(not d.pagina.visible and d._colunas.visible and d.offset_right == -24, "Madrepérola volta às colunas")
	print("REBIRTH_MAPA: %d checks, %d failures" % [total, falhas])
	quit(1 if falhas else 0)
