extends Control
## Tela inicial e configurações do app no tema Rebirth: o cenário atrás dos textos e botões do menu (menu.gd), que
## continua dono do conteúdo, da navegação e do lugar de cada coisa. Fora do Rebirth fica escondido.
const D = preload("res://rebirth/design.gd")
const Menu = preload("res://rebirth/menu.gd")
const ELENCO := [[1, 610.0], [0, 800.0], [2, 985.0]]     # personagem e onde pisa, na medida do menu (1280 x 720)
const CHAO := 458.0
const ALTURA := 330.0
var menu                                                 # o menu do app
var _visto := []

func _init(dono) -> void:
	menu = dono
	name = "InicioRebirth"
	mouse_filter = Control.MOUSE_FILTER_IGNORE
	set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	hide()

func _figuras():
	var ui = menu.host.get("ui_abalone") if menu.host != null else null
	return ui.personagens if ui != null else null

## As figuras do jogador ocupam o lugar do emblema; sem todas elas, fica o emblema.
func com_elenco() -> bool:
	var f = _figuras()
	if f == null: return false
	for e in ELENCO:
		if not f._imagens.has(e[0]): return false
	return true

func _process(_dt: float) -> void:
	if not visible: return
	var agora := [menu.palco.position, menu.palco.scale, size, menu.na_casa, menu.play_screen, menu.cena_visivel, com_elenco()]
	if agora == _visto: return
	_visto = agora
	menu.rebirth_emblema()
	queue_redraw()

func _draw() -> void:
	var k: float = menu.palco.scale.x
	var o: Vector2 = menu.palco.position
	var u := k * 720.0 / 224.0                           # um pixel do jogo, a medida dos painéis
	var em := func(x: float, y: float, w: float, h: float) -> Rect2: return Rect2(o + Vector2(x, y) * k, Vector2(w, h) * k)
	if not menu.cena_visivel: Menu.fundo(self, Rect2(Vector2.ZERO, size))
	var faixa := 480.0 if menu.na_casa else (690.0 if menu.play_screen else 400.0)
	Menu.painel(self, Rect2(0, 0, o.x + faixa * k, size.y), 1, u)
	Menu.painel(self, Rect2(0, o.y + 668.0 * k, size.x * 0.8, size.y - o.y - 668.0 * k), 3, u)
	if menu.na_casa:
		Menu.painel(self, em.call(20, 133, 230, 34), 5, u)
		if not menu.cena_visivel and com_elenco():
			for e in ELENCO: _figuras().desenhar(self, e[0], o + Vector2(e[1], CHAO) * k, ALTURA * k)
		Menu.painel(self, em.call(414, 476, 826, 176), 3, u)
	elif menu.play_screen:
		Menu.painel(self, em.call(634, 181, 606, 473), 0, u)
	else:
		Menu.painel(self, em.call(20, 131, 200, 32), 5, u)
		Menu.painel(self, em.call(392, 122, 848, 40), 3, u)           # o que é a aba
		Menu.painel(self, em.call(400, 164, 840, 396), 0, u)
		Menu.painel(self, em.call(400, 574, 840, 74), 3, u)           # a descrição da opção escolhida

## O título de um grupo de ajustes: só um fio embaixo dele.
static func grupo(c: Control) -> void:
	c.draw_rect(Rect2(0, c.size.y - 1.0, c.size.x, 1.0), Color(Menu.ROTULO, 0.45))

## A faixa de uma opção: `lista` = linha de ajustes (prateada) ou, falso, opção sobre a faixa azul.
static func linha(c: Control, escolhida: bool, lista: bool, informativa: bool, k: float) -> void:
	var r := Rect2(Vector2.ZERO, c.size)
	if escolhida: Menu.painel(c, r, 4, 720.0 / 224.0 * k)
	elif lista: Menu.painel(c, r, 6 if informativa else 2, 720.0 / 224.0 * k)
