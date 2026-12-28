extends SceneTree
## Combate do tema Rebirth, sem dados do jogo: quais registros se inclinam, em que sentido, e que os outros temas não mudam.
const Combate = preload("res://rebirth/combate.gd")
const Ui = preload("res://ui_abalone.gd")
var falhas := 0
var total := 0

func ck(ok: bool, nome: String) -> void:
	total += 1
	if not ok:
		falhas += 1
		print("FAIL: ", nome)

func topo_troca() -> Array:
	return Combate.grupos([{"t": 1, "a": 5, "x": 8, "y": 95, "w": 100, "h": 91}], 256.0)

func _init() -> void:
	var s := Vector2(4, 4)
	var recs := [
		{"t": 1, "a": 5, "x": 144, "y": 144, "w": 104, "h": 2},      # fio sobre a equipe
		{"t": 1, "a": 5, "x": 8, "y": 148, "w": 100, "h": 9},        # faixa da lista
	]
	var g: Array = Combate.grupos(recs, 256.0)
	ck(g.size() == 2, "dois grupos")
	var equipe := Combate.transformacao(g, {"x": 136, "y": 168}, s)
	var lista := Combate.transformacao(g, {"x": 20, "y": 170}, s)
	ck(equipe.x.y > 0.0, "a equipe desce para a direita")
	ck(lista.x.y < 0.0, "a lista sobe para a direita")
	ck(is_equal_approx(equipe.x.x, Combate.ESCALA) and is_equal_approx(lista.y.y, Combate.ESCALA), "os dois grupos na mesma escala")
	ck((lista * Vector2(8 * 4, 207 * 4)).is_equal_approx(Vector2(8 * 4, 207 * 4)), "a lista encolhe para o canto de baixo, à esquerda")
	ck(is_equal_approx((equipe * Vector2(248 * 4, 600)).x, 248.0 * 4), "a equipe encolhe para a direita")
	for r in [{"t": 3, "a": 2}, {"t": 3, "a": 1}, {"t": 2, "a": 12, "c": 2}]:
		r.merge({"x": 150, "y": 170})
		ck(Combate.transformacao(g, r, s) == Transform2D.IDENTITY, "a cena não encolhe, mesmo sobre o grupo: %s" % r)
	ck(Combate.transformacao(g, {"x": 60, "y": 60}, s) == Transform2D.IDENTITY, "mira e números ficam retos, no ponto do jogo")
	var alta: Array = Combate.grupos([{"t": 1, "a": 5, "x": 8, "y": 112, "w": 100, "h": 86}], 256.0)
	ck(Combate.transformacao(alta, {"x": 111, "y": 182}, s).x.y < 0.0, "a lista de seis linhas inclina inteira, com os rostos")
	var cheia: Array = Combate.grupos([{"t": 1, "a": 5, "x": 8, "y": 95, "w": 100, "h": 91}], 256.0)
	ck(is_equal_approx(float(cheia[0]["d"]), Combate.BASE), "a lista de seis linhas embaixo fica presa à base da tela")
	ck(Combate.transformacao(cheia, {"x": 13, "y": 199}, s).x.y < 0.0, "a segunda linha da descrição inclina com a lista")
	ck(Combate.transformacao(topo_troca(), {"x": 8, "y": 80}, s).x.y < 0.0, "a troca de personagem inclina com a lista")
	var membros: Array = Combate.grupos([{"t": 1, "a": 9, "x": 144, "y": 137, "w": 104, "h": 70}, {"t": 1, "a": 0, "x": 136, "y": 188, "w": 104, "h": 19}], 256.0)
	ck(membros.size() == 1 and is_equal_approx(float(membros[0]["d"]), Combate.BASE) and Combate.transformacao(membros, {"x": 136, "y": 188}, s).x.y > 0.0, "o painel da equipe inclina com os cartões, preso à base")
	var topo: Array = Combate.grupos([{"t": 1, "a": 5, "x": 8, "y": 5, "w": 100, "h": 91}], 256.0)
	ck(is_equal_approx(float(topo[0]["d"]), 5.0), "a lista em cima fica presa à primeira linha")
	ck(Combate.grupos([{"t": 1, "a": 2, "x": 8, "y": 160, "w": 60, "h": 48}], 256.0).is_empty(), "menu clássico: nada inclina")
	var janela := {"t": 1, "a": 3, "x": 8, "y": 8, "w": 240, "h": 24}
	var gm: Array = Combate.grupos(recs + [janela], 256.0)
	var tm := Combate.transformacao(gm, janela, s)
	ck(is_equal_approx(tm.x.x, Combate.ESCALA) and tm.x.y == 0.0 and (tm * Vector2(32, 32)).is_equal_approx(Vector2(32, 32)), "a mensagem encolhe reta, no canto dela")
	ck(Combate.transformacao(gm, {"t": 2, "a": 12, "c": 0, "x": 18, "y": 14}, s) == tm, "o texto acompanha a janela")
	ck(Combate.transformacao(gm, {"t": 2, "a": 12, "c": 2, "x": 60, "y": 14}, s) == Transform2D.IDENTITY, "um número sob a mensagem não se move")
	var ui = Ui.new()
	# Rostos ao lado das técnicas conjuntas: retratos quadrados do mod; sem eles, nada é desenhado.
	var mods := OS.get_cache_dir().path_join("trs-rostos-%d" % OS.get_process_id())
	var pasta := mods.path_join("retratos_novos/retratos/rosto")
	DirAccess.make_dir_recursive_absolute(pasta)
	ui.personagens.carregar(mods)
	ck(ui.personagens.tira(0, 32) == null, "sem retratos: sem rostos")
	Image.create_empty(64, 64, false, Image.FORMAT_RGB8).save_png(pasta.path_join("crono.png"))
	Image.create_empty(64, 32, false, Image.FORMAT_RGB8).save_png(pasta.path_join("marle.png"))
	ui.personagens.corpos = "res://nada"
	ck(ui.personagens.carregar(mods) == "", "rosto não conta como figura de corpo")
	ck(ui.personagens.tira(0, 32) != null and ui.personagens.tira(0, 32).get_size() == Vector2(32, 22), "rosto recortado na proporção da lista")
	ck(ui.personagens.tira(1, 32) == null and ui.personagens.tira(7, 32) == null, "retrato que não é quadrado e lugar vazio ficam de fora")
	for r in ui.personagens.ROSTO:
		ck(r.x + r.z <= 1.0 and r.y + r.z * ui.personagens.TIRA.y / ui.personagens.TIRA.x <= 1.0, "o recorte cabe no retrato: %s" % r)
	for nome in ["crono.png", "marle.png"]: DirAccess.remove_absolute(pasta.path_join(nome))
	for d in [pasta, pasta.get_base_dir(), pasta.get_base_dir().get_base_dir(), mods]: DirAccess.remove_absolute(d)
	for tema in ["abalone", "madreperola", "rebirth"]:
		ui.aplicar_tema(tema)
		ui.atual = {"tela": Ui.TELA_COMBATE, "recs": [], "w": 256, "h": 224}
		ck(ui.combate_rebirth() == (tema == "rebirth"), "desenho próprio só no Rebirth: " + tema)
	for caso in [["rebirth", 4, false, true], ["rebirth", 4, true, false], ["rebirth", 2, false, true], ["rebirth", 2, true, false], ["rebirth", 5, false, false], ["abalone", 4, false, false]]:
		ui.aplicar_tema(caso[0])
		ui.atual = {"tela": Ui.TELA_COMBATE, "recs": [{"t": 1, "a": caso[1], "x": 8, "y": 20, "w": 90, "h": 11, "b": 255}], "w": 256, "h": 224}
		ui.efeitos_reduzidos = caso[2]
		ck(ui._anima == caso[3], "a linha escolhida e o cartão de quem age só se movem no Rebirth e sem \"Reduzir efeitos\": %s" % str(caso))
	ui.efeitos_reduzidos = false
	ui.aplicar_tema("rebirth")
	for caso in [[2, true], [0, false], [3, false]]:
		ui.atual = {"tela": Ui.TELA_COMBATE, "recs": [{"t": 4, "a": caso[0], "x": 8, "y": 20, "w": 61, "h": 3, "v1": 9, "v2": 32}], "w": 256, "h": 224}
		ui._redesenhar()
		ck(ui._anima == caso[1], "das barras, só a de ação se move: %s" % str(caso))
	var paradas := [Color.RED, Color.BLUE]
	var luz := Combate._luz(paradas, 1.0)
	ck(luz[0].g < 0.01 and luz[-1].g < 0.01 and luz[0].r > 0.99 and luz[-1].b > 0.99 and luz[8].r > 0.9 and luz[8].g > 0.9, "a luz fica no meio da barra e não chega às pontas")
	var apagada: Color = Combate._acao(0.0)[8]
	var acesa: Color = Combate._acao(1.0)[8]
	ck(acesa.get_luminance() - apagada.get_luminance() > 0.35, "o pulso da barra cheia se vê: o meio vai do azul ao branco")
	ck(absf(Combate._acao(0.0)[0].g - Combate._acao(1.0)[0].g) < 0.01, "as pontas não piscam")
	ck(Combate._halo(0.5)[8].a > 0.45 and Combate._halo(0.5)[0].a < 0.01 and Combate._halo(0.0)[8].a == 0.0, "o clarão sai só do meio e apaga por inteiro")
	ui.atual = {"tela": Ui.TELA_CAMPO, "recs": [], "w": 256, "h": 224}
	ck(not ui.combate_rebirth(), "fora da luta não vale")
	ui.free()
	var jogo = load("res://rebirth/personagens.gd").new()    # sem o mod: os retratos do jogo, que o motor deixa na sessão
	var sessao := OS.get_cache_dir().path_join("trs-rostos-jogo-%d" % OS.get_process_id())
	DirAccess.make_dir_recursive_absolute(sessao)
	jogo.usar_sessao(sessao)
	var bytes := "TRF1".to_ascii_buffer()
	for c in 7:
		for i in 48 * 48: bytes.append_array(PackedByteArray([255, 0, 0] if i % 2 == 0 else [0, 0, 255]))
	ck(jogo.retratos_do_jogo(bytes.slice(0, 100)).is_empty(), "arquivo cortado: nenhum retrato")
	var arq := FileAccess.open(sessao.path_join("rostos"), FileAccess.WRITE)
	arq.store_buffer(bytes)
	arq.close()                                               # (gravado depois de a sessão abrir)
	var grande: Texture2D = jogo.tira(6, 320)
	ck(grande != null and grande.get_size() == Vector2(320, 220), "retrato do jogo, no recorte de sempre")
	var puros := 0
	for x in range(100, 200):
		var c := grande.get_image().get_pixel(x, 100)
		if c.r > 0.97 and c.b < 0.03 or c.b > 0.97 and c.r < 0.03: puros += 1
	ck(puros > 50, "ampliado em pixels nítidos, sem borrar")
	jogo.usar_sessao("")
	ck(jogo.tira(6, 320) == null, "outra sessão: não sobra retrato do jogo anterior")
	DirAccess.remove_absolute(sessao.path_join("rostos"))
	DirAccess.remove_absolute(sessao)
	var p = load("res://rebirth/personagens.gd").new()       # o rosto na faixa do nome
	ck(p.faixa(0, Vector2i(56, 28)) == null, "sem retrato, sem rosto na faixa")
	var foto := Image.create_empty(64, 64, false, Image.FORMAT_RGBA8)
	foto.fill(Color.RED)
	p._rostos[0] = foto
	var tira: Image = p.faixa(0, Vector2i(56, 28)).get_image()
	ck(tira.get_size() == Vector2i(56, 28) and tira.get_pixel(0, 14).a < 0.05 and tira.get_pixel(12, 14).a < 0.6 and tira.get_pixel(55, 14).a > 0.9, "o rosto esmaece para a esquerda")
	var ponta: Image = p.faixa(0, Vector2i(56, 28), true).get_image()
	ck(ponta.get_pixel(55, 14).a < 0.05 and ponta.get_pixel(36, 14).a > 0.85, "na etiqueta, some também à direita")
	var C = load("res://rebirth/combate.gd")
	ck(range(3, 7).all(func(n): return C.cabeca(14.0 + 12.0 * n) == 9.0 and C.cabeca(19.0 + 12.0 * n) == 14.0), "cabeçalho do submenu, sem e com rosto")
	ck(p.faixa(0, Vector2i(56, 28)) == p.faixa(0, Vector2i(56, 28)), "recorte pronto é reaproveitado")
	for tipo in [4, 5, 6]: ck(C.transformacao([{"r": Rect2(0, 0, 256, 224), "a": Vector2.ZERO, "d": 0.0, "k": 0.035}], {"t": 4, "a": tipo, "x": 20, "y": 20}, Vector2(4, 4)) == Transform2D.IDENTITY, "nome da técnica e ganhos: pertence à cena: não se inclina com o menu")
	print("REBIRTH_COMBATE: %d checks, %d failures" % [total, falhas])
	quit(1 if falhas else 0)
