extends Control
## Tela inicial e configurações do app no tema Rebirth: o cenário atrás dos textos e botões do menu (menu.gd), que
## continua dono do conteúdo, da navegação e do lugar de cada coisa. Fora do Rebirth fica escondido.
const D = preload("res://rebirth/design.gd")
const Menu = preload("res://rebirth/menu.gd")
const Luzes = preload("res://rebirth/luzes.gd")
const ICONES := [7, 3, 12, 5, 9, 8]                      # jogar, configurações, Dobra Viva, chamado, sair, atualização
const ELENCO := [[1, 610.0], [0, 800.0], [2, 985.0]]     # personagem e onde pisa, na medida do menu (1280 x 720)
const CHAO := 458.0
const ALTURA := 330.0
const CORPO := Color("#DCE8F5")
const ICONE_JOGAR := Vector2(22.0, 25.0)                 # centro e lado do ícone de uma opção de Jogar, na linha dela
var menu                                                 # o menu do app
var _visto := []
var luzes := Luzes.new()                                 # as órbitas do título e o feixe da opção escolhida

func _init(dono) -> void:
	menu = dono
	name = "InicioRebirth"
	mouse_filter = Control.MOUSE_FILTER_IGNORE
	set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	add_child(luzes)
	hide()

func _figuras():
	var ui = menu.host.get("ui_abalone") if menu.host != null else null
	return ui.personagens if ui != null else null

## As figuras do jogador ocupam o lugar do emblema; sem todas elas, fica o emblema.
func com_elenco() -> bool:
	var f = _figuras()
	if f == null: return false
	for e in ELENCO:
		if not f.tem(e[0]): return false
	return true

func _process(_dt: float) -> void:
	if not visible: return
	var agora := [menu.palco.position, menu.palco.scale, size, menu.na_casa, menu.play_screen, menu.cena_visivel, com_elenco(), menu.fundo_img.texture, menu.casa_cursor, menu.aba, menu.foco_abas, menu.efeitos_reduzidos,
		menu.cursor, _feixe(),
		menu.casa_nos.map(func(n): return n["caixa"].visible), menu.abas_nos[menu.aba]["caixa"].global_position]
	if agora == _visto: return
	_visto = agora
	menu.rebirth_emblema()
	luzes.mostrar(_pecas(), menu.efeitos_reduzidos)
	queue_redraw()

## Na tela inicial: a caixa da opção `i` na medida da janela, o feixe dela e o quadrado do ícone.
func _caixa(i: int) -> Rect2:
	var c: Control = menu.casa_nos[i]["caixa"]
	return Rect2(menu.palco.position + c.position * menu.palco.scale.x, c.size * menu.palco.scale.x)
func _feixe() -> Rect2:
	var k: float = menu.palco.scale.x
	if menu.play_screen and not menu.na_casa:            # a opção escolhida, se não saiu da lista ao rolar
		if menu.cursor < 0 or menu.cursor >= menu.linhas_nos.size(): return Rect2()
		var l: Control = menu.linhas_nos[menu.cursor]["caixa"]
		var y: float = l.global_position.y - global_position.y + l.size.y * 0.5 * k
		var lista := Rect2(menu.lista_scroll.global_position - global_position, menu.lista_scroll.size * k)
		if y < lista.position.y or y > lista.end.y: return Rect2()
		return Rect2(0, y - 18.0 * k, menu.palco.position.x + 670.0 * k, 36.0 * k)
	if not menu.na_casa:                                 # a categoria aberta das configurações
		var c: Control = menu.abas_nos[menu.aba]["caixa"]
		return Rect2(0, c.global_position.y - global_position.y + (c.size.y * 0.5 - 14.0) * k, menu.palco.position.x + 420.0 * k, 28.0 * k)
	var q := _caixa(menu.casa_cursor)
	return Rect2(0, q.get_center().y - 18.0 * k, menu.palco.position.x + 500.0 * k, 36.0 * k)
func _icone(i: int) -> Rect2:
	var lado: float = 29.0 * menu.palco.scale.x
	return Rect2(menu.palco.position.x + 36.0 * menu.palco.scale.x - lado * 0.5, _caixa(i).get_center().y - lado * 0.5, lado, lado)
func _mostrador() -> Rect2:                              # atrás da primeira letra do título
	var k: float = menu.palco.scale.x
	return Rect2(menu.palco.position + Vector2(71.0 - 31.0, 54.0 - 31.0) * k, Vector2(62, 62) * k)
func _pecas() -> Array:
	var k: float = menu.palco.scale.x
	var u := k * 720.0 / 224.0
	var faixa := 460.0 if menu.na_casa else (670.0 if menu.play_screen else 380.0)
	var out := [[11, _mostrador(), u, Rect2(0, 0, menu.palco.position.x + faixa * k, menu.palco.position.y + 130.0 * k)]]
	if menu.play_screen and not menu.na_casa:
		var f := _feixe()
		var lado := ICONE_JOGAR.y * k
		if f.size.x > 0.0: out.append([10, f, u, Rect2(menu.palco.position.x + (menu.lista_scroll.position.x + ICONE_JOGAR.x) * k - lado * 0.5, f.get_center().y - lado * 0.5, lado, lado)])
	elif menu.na_casa or menu.foco_abas: out.append([10, _feixe(), u, _icone(menu.casa_cursor) if menu.na_casa else Rect2()])
	return out

func _draw() -> void:
	var k: float = menu.palco.scale.x
	var o: Vector2 = menu.palco.position
	var u := k * 720.0 / 224.0                           # um pixel do jogo, a medida dos painéis
	var em := func(x: float, y: float, w: float, h: float) -> Rect2: return Rect2(o + Vector2(x, y) * k, Vector2(w, h) * k)
	if not menu.cena_visivel and not menu.fundo_img.visible: Menu.fundo(self, Rect2(Vector2.ZERO, size))
	var faixa := 480.0 if menu.na_casa else (690.0 if menu.play_screen else 400.0)
	Menu.painel(self, Rect2(0, 0, o.x + faixa * k, size.y), 1, u)
	var arte: bool = menu.fundo_img.visible
	if arte:                                             # sobre a arte, a descrição e o rodapé pedem um fundo mais escuro
		draw_rect(em.call(414, 476, 826, 176), Color(0.01, 0.02, 0.07, 0.62))
		draw_rect(Rect2(0, o.y + 668.0 * k, size.x, size.y - o.y - 668.0 * k), Color(0.01, 0.02, 0.07, 0.66))
	Menu.painel(self, Rect2(0, o.y + 668.0 * k, size.x * (1.0 if arte else 0.8), size.y - o.y - 668.0 * k), 3, u)
	Menu._titulo(self, _mostrador(), u, 0.0)             # como o de "Menu principal"
	if menu.na_casa:
		Menu.painel(self, em.call(20, 133, 230, 34), 5, u)
		Menu.painel(self, _feixe(), 10, u)
		for i in menu.casa_nos.size():
			if not menu.casa_nos[i]["caixa"].visible: continue
			var q := _icone(i)
			if i == menu.casa_cursor: Menu.opcao(self, ICONES[i], q.position, q.size.x, true)
			else: Menu.icone(self, ICONES[i], q.position + q.size * 0.06, q.size.x * 0.88, false)
		if not menu.cena_visivel and not menu.fundo_img.visible and com_elenco():
			for e in ELENCO: _figuras().desenhar(self, e[0], o + Vector2(e[1], CHAO) * k, ALTURA * k)
		Menu.painel(self, em.call(414, 476, 826, 176), 3, u)
	elif menu.play_screen:
		Menu.painel(self, em.call(20, 131, 200, 32), 5, u)
		if _feixe().size.x > 0.0: Menu.painel(self, _feixe(), 10, u)
		Menu.painel(self, em.call(634, 181, 606, 473), 0, u)
	else:
		Menu.painel(self, em.call(20, 131, 200, 32), 5, u)
		Menu.painel(self, _feixe(), 10, u)
		Menu.painel(self, em.call(392, 122, 848, 40), 3, u)           # o que é a aba
		Menu.painel(self, em.call(400, 164, 840, 396), 0, u)
		Menu.painel(self, em.call(400, 574, 840, 74), 3, u)           # a descrição da opção escolhida

## O título de um grupo de ajustes: só um fio embaixo dele.
static func grupo(c: Control) -> void:
	c.draw_rect(Rect2(0, c.size.y - 1.0, c.size.x, 1.0), Color(Menu.ROTULO, 0.45))

## O ícone de uma opção de Jogar, com o aro na escolhida.
static func opcao(c: Control, qual: int, escolhida: bool, apagada: bool) -> void:
	var o := Vector2(ICONE_JOGAR.x, c.size.y * 0.5) - Vector2.ONE * ICONE_JOGAR.y * 0.5
	if escolhida: Menu.opcao(c, qual, o, ICONE_JOGAR.y, true)
	elif apagada: Menu._icone(c, qual, o, ICONE_JOGAR.y / 24.0, Color(CORPO, 0.4))
	else: Menu.icone(c, qual, o, ICONE_JOGAR.y, false)

## A faixa de uma linha de ajustes: azul a escolhida, prateadas as outras, escura a que só informa.
static func linha(c: Control, escolhida: bool, informativa: bool, k: float) -> void:
	var r := Rect2(Vector2.ZERO, c.size)
	if escolhida: Menu.painel(c, r, 4, 720.0 / 224.0 * k)
	else: Menu.painel(c, r, 6 if informativa else 2, 720.0 / 224.0 * k)
