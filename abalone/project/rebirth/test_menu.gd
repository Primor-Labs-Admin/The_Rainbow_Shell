extends SceneTree
## Menu do tema Rebirth, sem dados do jogo: letra escura só sobre prata, lista vertical, e os outros temas não mudam.
const MenuRebirth = preload("res://rebirth/menu.gd")
const Ui = preload("res://ui_abalone.gd")
var falhas := 0
var total := 0

func ck(ok: bool, nome: String) -> void:
	total += 1
	if not ok:
		falhas += 1
		print("FAIL: ", nome)

func fonte_c_menu() -> String:
	return FileAccess.get_file_as_string(ProjectSettings.globalize_path("res://").path_join("../../motor/src/menu_wide.c"))

func _init() -> void:
	var linha := {"t": 1, "a": 2, "x": 11, "y": 42, "w": 168, "h": 14}
	var barra := {"t": 1, "a": 4, "x": 11, "y": 42, "w": 168, "h": 14}
	var vidro := {"t": 1, "a": 0, "x": 8, "y": 39, "w": 180, "h": 155}
	var texto := {"t": 2, "a": 8, "x": 33, "y": 45, "w": 80, "h": 8}
	ck(MenuRebirth.sobre_prata([vidro, linha, texto], texto), "letra escura sobre a linha prateada")
	ck(not MenuRebirth.sobre_prata([vidro, texto], texto), "letra clara sobre o vidro")
	ck(not MenuRebirth.sobre_prata([vidro, linha, barra, texto], texto), "letra clara quando a barra azul cobre a linha")
	ck(not MenuRebirth.sobre_prata([linha], {"t": 2, "x": 33, "y": 60, "h": 8}), "fora da linha, letra clara")
	var janela := {"t": 1, "a": 0, "x": 60, "y": 90, "w": 120, "h": 40}
	var vizinha := {"t": 1, "a": 0, "x": 188, "y": 39, "w": 60, "h": 155}
	ck(MenuRebirth.cobre([vidro, janela], janela), "janela sobre outra tapa o que está embaixo")
	ck(not MenuRebirth.cobre([vidro, janela], vidro), "a de baixo continua translúcida")
	ck(not MenuRebirth.cobre([vidro, vizinha], vizinha), "janelas vizinhas não se tapam")
	var ui = Ui.new()
	var faixa := {"t": 1, "a": 1, "x": 0, "y": 0, "w": 142, "h": 224}
	for tema in ["abalone", "madreperola", "rebirth"]:
		ui.aplicar_tema(tema)
		ui.atual = {"tela": Ui.TELA_MENU, "recs": [faixa], "w": 398, "h": 224}
		ck(ui.menu_rebirth() == (tema == "rebirth"), "desenho próprio só no Rebirth: " + tema)
	ui.atual["recs"] = [vidro]
	for tela in [Ui.TELA_CAMPO, Ui.TELA_COMBATE]:
		ui.atual = {"tela": tela, "recs": [faixa], "w": 398, "h": 224}
		ck(not ui.menu_rebirth(), "fora do menu, nada muda")
	ck(MenuRebirth.sobra(Rect2(0, 10, 100, 50), 1, -30.0) == Rect2(-30, 10, 30, 50), "janela larga: a faixa vai até a borda")
	ck(MenuRebirth.sobra(Rect2(0, 10, 100, 50), 1, 0.0).size.x == 0.0 and MenuRebirth.sobra(Rect2(0, 10, 100, 50), 2, -30.0).size.x == 0.0, "janela 16:9, ou outra peça: nada a mais")
	ck(MenuRebirth.etiqueta_da_borda(Rect2(0, 10, 80, 11), 1.0, -30.0) == Rect2(6, 10, 74, 11), "janela larga: a etiqueta fica junto do conteúdo, sem ir até a borda")
	ck(MenuRebirth.etiqueta_da_borda(Rect2(0, 10, 80, 11), 1.0, -2.0) == Rect2(-2, 10, 82, 11) and MenuRebirth.etiqueta_da_borda(Rect2(0, 10, 80, 11), 1.0, 0.0) == Rect2(0, 10, 80, 11), "encostada na janela, a etiqueta nasce na borda")
	if fonte_c_menu() != "":
		ck(fonte_c_menu().contains("RB_ICON_STAT = 0x50, RB_ICON_ATK = 0x57, RB_ICON_DEF, RB_ICON_TIME, RB_ICON_GOLD"), "motor e app concordam nos ícones dos atributos, do tempo e do ouro")
	var aro := {"t": 4, "a": 2, "x": 100, "y": 100, "w": 30, "h": 30}
	ck(MenuRebirth.selo_do_texto([aro], {"x": 107, "y": 107, "w": 16, "h": 5}) == aro, "o nível é desenhado dentro do medalhão")
	ck(MenuRebirth.selo_do_texto([aro], {"x": 134, "y": 107, "w": 16, "h": 7}).is_empty(), "o PV ao lado, não")
	var fonte_c := fonte_c_menu()
	if fonte_c != "": ck(fonte_c.contains("RB_ICON_ELEM = 0x78") and MenuRebirth.ELEMENTOS.size() == 4, "motor e app concordam nos quatro elementos")
	if fonte_c != "":
		ck(fonte_c.contains("RB_ICON_ITEM = 0x5B, RB_ICON_KEY, RB_ICON_USE, RB_ICON_SORT, RB_ICON_GEAR") and fonte_c.contains("RB_BEAM = 10, RB_DIAL, RB_MEDAL, RB_DISC, RB_TAG, RB_NAME, RB_DISC_OFF, RB_ARC, RB_ROW, RB_KEY, RB_DOT, RB_DOT_ON") and fonte_c.contains("RB_ICON_TECH = 0x7C, RB_ICON_SETUP, RB_ICON_PARTY, RB_ICON_SAVE"), "motor e app concordam nas peças das páginas")
		ck(fonte_c.contains("passo[4] = { 0, 7, 20, 36 }") and fonte_c.contains("CtUiMPanel(ax, 106, 36, 72, RB_ARC)"), "os discos das peças estão onde o teste do arco os confere")
	for i in 4: ck(MenuRebirth.arco(Rect2(0, 0, 36, 72), i / 3.0).distance_to(Vector2([0, 7, 20, 36][i], 24 * i)) < 0.6, "o arco passa pelo disco %d" % i)
	ck(MenuRebirth.sobra(Rect2(0, 10, 100, 12), 10, -30.0) == Rect2(-30, 10, 30, 12), "o feixe da opção escolhida nasce na borda da janela")
	for t in [0.0, 0.3, 0.6, 1.0]:
		var c: Vector2 = MenuRebirth.corte(Rect2(0, 0, 194, 224), 1.0, t)
		ck(c.x < c.y and c.y < 194.0, "a fatia transparente fica por fora do corte, dentro da faixa (%.1f)" % t)
	ck(MenuRebirth.FAIXA_FIM.a < MenuRebirth.FAIXA_MEIO.a and MenuRebirth.FAIXA_MEIO.a < MenuRebirth.FAIXA.a, "a faixa clareia em direção à borda")
	if fonte_c != "": ck(fonte_c.contains("CtUiMPanel(4, 5, 19, 18, RB_DIAL)") and fonte_c.contains("CtUiMIcon(9, y - 1, (i == s->opt"), "o círculo do título tem o centro na coluna dos losangos")
	var Luzes = Ui.LuzesRebirth
	var pagina := [{"t": 1, "a": 1, "x": 0, "y": 0, "w": 140, "h": 224}, {"t": 1, "a": 12, "x": 8, "y": 2, "w": 18, "h": 18}, {"t": 1, "a": 0, "x": 8, "y": 37, "w": 120, "h": 156},
		{"t": 1, "a": 2, "x": 11, "y": 51, "w": 110, "h": 13}, {"t": 1, "a": 4, "x": 11, "y": 65, "w": 110, "h": 13}, {"t": 1, "a": 12, "x": 200, "y": 7, "w": 18, "h": 18}]
	var pecas: Array = Luzes.do_quadro(pagina, Vector2.ONE, -30.0)
	ck(pecas.map(func(p): return p[0]) == [12, 4], "movem-se só o título e a linha escolhida")
	ck(pecas[0][3] == Rect2(-30, 0, 150, 37), "as órbitas do título param antes da lista")
	var feixe: Array = Luzes.do_quadro([{"t": 1, "a": 10, "x": 0, "y": 25, "w": 150, "h": 11}, {"t": 5, "a": 0, "v1": 0x71, "x": 9, "y": 26, "w": 8, "h": 8}], Vector2.ONE, -30.0)
	ck(feixe.size() == 1 and feixe[0][1] == Rect2(-30, 25, 180, 11) and feixe[0][3] == Rect2(9, 26, 9, 9), "o feixe vai da borda da janela e o pulso sai do ícone")
	ck(is_equal_approx(Luzes.pulso(0.0), 1.0) and Luzes.pulso(1.0) < 0.25 and Luzes.pulso(1.72) < 0.01 and is_equal_approx(Luzes.pulso(Luzes.PULSO), 1.0), "o pulso acende, apaga e recomeça")
	var disco := {"t": 1, "a": 13, "x": 10, "y": 38, "w": 12, "h": 12}
	var titulo := {"t": 5, "a": 0, "v1": 0xE800 | 16 << 4 | 8 | 1, "x": 9, "y": 3, "w": 8, "h": 8}
	feixe = Luzes.do_quadro([titulo, {"t": 1, "a": 10, "x": 0, "y": 38, "w": 150, "h": 12}, disco], Vector2.ONE, 0.0)
	ck(feixe.size() == 1 and feixe[0][3].get_center() == Vector2(16, 44), "o pulso é do disco sobre o feixe, não do rosto do título")
	ck(is_equal_approx(feixe[0][3].size.x * MenuRebirth.ARO, 6.0), "o aro do pulso nasce na beira do disco")
	var lateral := {"t": 1, "a": 1, "x": 0, "y": 0, "w": 194, "h": 224}
	var medalha := {"t": 1, "a": 12, "x": 8, "y": 2, "w": 18, "h": 18}
	var etiqueta := {"t": 1, "a": 5, "x": 0, "y": 24, "w": 88, "h": 11}
	var quad: Array = Luzes.do_quadro([lateral, medalha, titulo, etiqueta], Vector2.ONE, -30.0)
	ck(quad.size() == 1 and quad[0][0] == Luzes.QUADRADOS and quad[0][4] == 1, "com um rosto no título, saem dele os quadrados")
	ck(quad[0][3][2].size() == 2 and quad[0][3][2][1] == PackedVector2Array([Vector2(6, 24), Vector2(88, 24), Vector2(88, 35), Vector2(6, 35)]), "a etiqueta tapa os quadrados só onde está")
	ck(Luzes.do_quadro([lateral, medalha, etiqueta], Vector2.ONE, 0.0)[0][0] == 12, "sem rosto, ficam as órbitas")
	for k in Luzes.QUANTOS - 1: ck(Luzes.quadrado(k)[0].length() < Luzes.quadrado(k + 1)[0].length(), "cada quadrado é maior que o anterior (%d)" % k)
	ck(Luzes.quadrado(Luzes.QUANTOS - 1)[0].normalized().distance_to(Vector2.DOWN) < 0.001, "o último fica de pé, em losango")
	var luz: Control = ui.luzes
	ck(luz.get_parent() == ui.fundo, "as luzes ficam atrás das letras")
	ck(not luz.is_processing(), "sem menu, as luzes ficam paradas")
	luz.mostrar(pecas, true)
	ck(not luz.is_processing(), "efeitos reduzidos: desenhadas e paradas")
	luz.mostrar(pecas)
	ck(luz.is_processing(), "com menu, movem-se")
	luz.mostrar([])
	ck(not luz.is_processing(), "saiu do menu: as luzes param")
	var orb = ui.orbitas
	ck(not orb.is_processing(), "sem medalhão, as órbitas ficam paradas")
	orb.mostrar([[Vector2(50, 50), 20.0, 1.0]])
	ck(orb.is_processing(), "com medalhão, giram")
	var a0: Vector2 = orb.angulos(1.0)
	var a1: Vector2 = orb.angulos(2.0)
	ck(a1.x > a0.x and a1.y < a0.y, "as duas órbitas giram em sentidos opostos")
	orb.mostrar([])
	ck(not orb.is_processing(), "saiu do menu: param")
	# As figuras são do tema: valem sem o mod, e as do mod não entram no lugar delas.
	var P = Ui.Personagens
	var mods := OS.get_cache_dir().path_join("trs-personagens-%d" % OS.get_process_id())
	var pasta := mods.path_join("retratos_novos/retratos/corpo")
	ck(ui.personagens.carregar(mods) == "0123456", "sem o mod, os sete têm figura")
	DirAccess.make_dir_recursive_absolute(pasta)
	var img := Image.create(32, 64, false, Image.FORMAT_RGBA8)
	img.fill_rect(Rect2i(8, 0, 16, 64), Color.RED)
	img.save_png(pasta.path_join("crono.png"))
	ui.personagens.carregar(mods)
	ck(ui.personagens._figura(0).get_height() > 1000, "com o mod, a figura continua a do tema")
	for i in 7:
		var f: Image = ui.personagens._figura(i)
		var n: String = P.NOMES[i]
		ck(f != null and f.detect_alpha() != Image.ALPHA_NONE and f.get_height() > 1000, "%s: figura com transparência" % n)
		if f == null: continue
		var alto := roundi(f.get_height() * 0.08)
		var base := f.get_region(Rect2i(0, f.get_height() - alto, f.get_width(), alto))
		for y in alto:
			for x in base.get_width():
				if base.get_pixel(x, y).a < 0.5: base.set_pixel(x, y, Color(0, 0, 0, 0))
		var pes := base.get_used_rect()
		ck(pes.end.y >= alto - 4 and absf(pes.get_center().x / float(f.get_width()) - P.PES[i]) < 0.02, "%s: pés na borda de baixo e no ponto do chão" % n)
	ui.personagens.corpos = mods.path_join("figuras")
	DirAccess.make_dir_recursive_absolute(ui.personagens.corpos)
	img.save_webp(ui.personagens.corpos.path_join("crono.webp"))
	var ruim := FileAccess.open(ui.personagens.corpos.path_join("magus.webp"), FileAccess.WRITE)
	ruim.store_string("nada")
	ruim.close()
	ck(ui.personagens.carregar(mods) == "06", "só quem tem arquivo entra, na ordem do jogo")
	ck(ui.personagens.textura(0, 32).get_size() == Vector2(16, 32), "figura reduzida na proporção dela")
	ck(ui.personagens.textura(0, 500).get_height() == 64, "a figura nunca passa do tamanho do arquivo")
	var esticado := Control.new()
	root.add_child(esticado)
	var antes: float = P.nitidez(esticado)
	esticado.scale = Vector2(3, 3)
	ck(is_equal_approx(P.nitidez(esticado), antes * 3.0), "desenho esticado 3x: imagem com 3x os pixels")
	esticado.free()
	ck(ui.personagens.textura(6, 32) == null and ui.personagens.textura(1, 32) == null and ui.personagens.textura(7, 32) == null, "arquivo ruim ou ausente não é desenhado")
	for n in ["retratos_novos/retratos/corpo/crono.png", "figuras/crono.webp", "figuras/magus.webp", "figuras", "retratos_novos/retratos/corpo", "retratos_novos/retratos", "retratos_novos", ""]: DirAccess.remove_absolute(mods.path_join(n).trim_suffix("/"))
	ui.free()
	print("REBIRTH_MENU: %d checks, %d failures" % [total, falhas])
	quit(1 if falhas else 0)
