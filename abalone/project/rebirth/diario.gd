extends Control
## Diário de aventura do tema Rebirth, em página inteira. Só desenho: os textos são os do diário comum
## (diario_aventura.gd), que continua dono do conteúdo, da dica e dos comandos.
signal dica
signal voltar
const CONCLUIDOS := 4        # quantos capítulos passados cabem na coluna
const D = preload("res://rebirth/design.gd")
const Menu = preload("res://rebirth/menu.gd")
const APAGADO := Color("#A9B9CC")
var dono                                 # o diário: chapter, objective, summary, hint e tip
var escala := 1.0
var area_dica := Rect2()
var area_voltar := Rect2()

func _init() -> void:
	name = "DiarioRebirth"
	mouse_filter = Control.MOUSE_FILTER_STOP
	hide()

func _gui_input(e: InputEvent) -> void:
	if not (e is InputEventMouseButton and e.pressed and e.button_index == MOUSE_BUTTON_LEFT): return
	if area_dica.has_point(e.position): dica.emit()
	elif area_voltar.has_point(e.position): voltar.emit()
	accept_event()

func _linha(o: Vector2, txt: String, tam: float, cor: Color, u: float) -> void:
	var px := maxi(roundi(tam * u), 8)
	draw_string(D.heading_font(), o * u + Vector2(0, px * 0.80), txt, HORIZONTAL_ALIGNMENT_LEFT, -1, px, cor)

## Texto corrido; devolve a altura usada, em pixels do jogo. Encolhe se não couber em `alt`.
func _corrido(o: Vector2, larg: float, alt: float, txt: String, tam: float, cor: Color, u: float) -> float:
	var f := D.heading_font()
	var px := maxi(roundi(tam * escala * u), 8)
	var t := f.get_multiline_string_size(txt, HORIZONTAL_ALIGNMENT_LEFT, larg * u, px)
	while t.y > alt * u and px > 9:
		px -= 1
		t = f.get_multiline_string_size(txt, HORIZONTAL_ALIGNMENT_LEFT, larg * u, px)
	draw_multiline_string(f, o * u + Vector2(0, f.get_ascent(px)), txt, HORIZONTAL_ALIGNMENT_LEFT, larg * u, px, -1, cor)
	return t.y / u

func _etiqueta(o: Vector2, larg: float, txt: String, u: float) -> void:
	Menu.painel(self, Rect2(o * u, Vector2(larg, 13.0) * u), 5, u)
	var px := maxi(roundi(7.6 * u), 8)
	var l := D.heading_font().get_string_size(txt, HORIZONTAL_ALIGNMENT_LEFT, -1, px).x
	draw_string(D.heading_font(), Vector2((o.x + larg * 0.5) * u - l * 0.5, (o.y + 6.5) * u + px * 0.36), txt, HORIZONTAL_ALIGNMENT_LEFT, -1, px, D.GOLD)

func _draw() -> void:
	if dono == null or size.y < 32.0: return
	var u := size.y / 224.0
	var larg := size.x / u
	var faixa := clampf(larg * 0.40, 104.0, 164.0)
	Menu.fundo(self, Rect2(Vector2.ZERO, size))
	Menu.painel(self, Rect2(0, 0, (faixa + 26.0) * u, size.y), 1, u)
	Menu.icone(self, 6, Vector2(12, 9) * u, 13.0 * u, true)
	_linha(Vector2(31, 9), tr("Diário de aventura"), 12.0 if faixa > 150.0 else 9.0, Color.WHITE, u)
	var y := 34.0                            # à esquerda, as listas
	_linha(Vector2(14, y), tr("Principais"), 7.0, Menu.ROTULO, u)
	var linha := Rect2(8, y + 11.0, faixa - 8.0, 30.0)
	Menu.painel(self, Rect2(linha.position * u, linha.size * u), 4, u)
	_corrido(linha.position + Vector2(10, 4), linha.size.x - 16.0, 14.0, tr(dono.chapter.text), 9.0, Color.WHITE, u)
	_linha(linha.position + Vector2(10, 19), tr("Em andamento"), 6.6, Color("#D6EBFF"), u)
	y += 54.0
	var feitos: Array = dono.done_list.get_children().slice(0, CONCLUIDOS)      # os capítulos passados, o último primeiro
	var nomes := feitos.map(func(l): return l.text.trim_prefix("✓").strip_edges())
	for par in [["Secundárias", "Nenhuma cadastrada", []], ["Concluídas", "Sem etapas verificadas", nomes]]:
		var itens: Array = par[2]
		_linha(Vector2(14, y), tr(par[0]), 7.0, Menu.ROTULO, u)
		Menu.painel(self, Rect2(Vector2(8, y + 11.0) * u, Vector2(faixa - 8.0, 17.0 + 11.0 * maxi(itens.size() - 1, 0)) * u), 6, u)
		if itens.is_empty(): _linha(Vector2(18, y + 16.0), tr(par[1]), 7.4, APAGADO, u)
		for i in itens.size(): _linha(Vector2(18, y + 16.0 + 11.0 * i), itens[i], 7.4, Color.WHITE, u)
		y += 40.0
	var x := faixa + 20.0                    # à direita, a etapa atual
	var w := larg - x - 12.0
	_etiqueta(Vector2(x, 12), minf(120.0, w), tr("Objetivo atual"), u)
	var h := _corrido(Vector2(x + 6, 33), w - 12.0, 44.0, tr(dono.objective.text), 11.5, Color.WHITE, u)
	y = 33.0 + h + 8.0
	var tem: bool = not dono.hint.is_empty()
	var aberta: bool = tem and dono.tip.visible
	area_dica = Rect2()
	if tem:
		var b := Rect2(Vector2(x, y) * u, Vector2(minf(132.0, w), 15.0) * u)
		area_dica = b
		Menu.painel(self, b, 2, u)
		_linha(Vector2(x + 8, y + 4.0), tr("Ocultar dica") if aberta else tr("Ver dica adicional"), 7.6, Menu.TINTA, u)
		y += 20.0
		if aberta:
			var alt := 34.0
			Menu.painel(self, Rect2(Vector2(x, y) * u, Vector2(w, alt) * u), 0, u)
			_corrido(Vector2(x + 8, y + 5.0), w - 16.0, alt - 10.0, tr(dono.tip.text), 8.2, Color("#E9F3FF"), u)
			y += alt + 5.0
	y = maxf(y + 3.0, 104.0)
	_etiqueta(Vector2(x, y), minf(120.0, w), tr("O que aconteceu"), u)
	_corrido(Vector2(x + 6, y + 19.0), w - 12.0, 192.0 - y - 19.0, tr(dono.summary.text), 8.6, Color("#DCE8F5"), u)
	Menu.painel(self, Rect2(0, 200.0 * u, larg * 0.6 * u, 24.0 * u), 3, u)
	area_voltar = Rect2(8.0 * u, 202.0 * u, 110.0 * u, 20.0 * u)
	_linha(Vector2(14, 208), tr("B: voltar ao jogo") + ("      " + tr("A: dica") if tem else ""), 7.4, Color.WHITE, u)
