extends RefCounted
## DEV09 — pausa e confirmação no estilo Abalone (painel opaco, fonte lisa do launcher, foco visível), sem a Window
## cinza padrão do Godot e sem painel transparente por cima do menu do jogo. Desenho próprio, paleta do menu.gd.
const Menu = preload("res://menu.gd")
const Madre = preload("res://madreperola/design.gd")
const Temas = preload("res://temas.gd")
const Janela = preload("res://rebirth/janela.gd")
const Egg = preload("res://timeegg/janela.gd")
const Laca = preload("res://abalone_ui/janela.gd")

const PAINEL := Color("0b1a22")            # painel opaco (fundo do launcher, um tom acima do FUNDO_ESCURO)


## Véu de tela inteira por trás de um painel modal: escurece e acalma o quadro do jogo (o menu do jogo não briga com o
## painel) e segura o mouse, como um diálogo exclusivo.
class Veu extends Control:
	var opacidade := 0.86
	func _init() -> void:
		mouse_filter = Control.MOUSE_FILTER_STOP
		set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	func _draw() -> void:
		var r := Rect2(Vector2.ZERO, size)
		if Janela.ativo(self):
			Janela.veu(self, opacidade)
			return
		if get_meta("start_madre",false):
			draw_rect(r, Color(Menu.CL_FUNDO, minf(opacidade,0.80)))
			return
		if get_meta("start_egg",false):
			draw_rect(r, Color(Menu.EGG_NOITE, opacidade))
			draw_polygon(PackedVector2Array([r.position, Vector2(r.end.x, r.position.y), r.end, Vector2(r.position.x, r.end.y)]),
				PackedColorArray([Color(Menu.EGG_MAR, 0.35), Color(Menu.EGG_NOITE, 0.0), Color(Menu.EGG_VIOLETA, 0.35), Color(Menu.EGG_NOITE, 0.0)]))
			return
		draw_rect(r, Color(Menu.FUNDO_ESCURO, opacidade))
		# degradê diagonal do Abalone, bem leve, para o véu não ficar "preto chapado"
		draw_polygon(PackedVector2Array([r.position, Vector2(r.end.x, r.position.y), r.end, Vector2(r.position.x, r.end.y)]),
			PackedColorArray([Color(Menu.MAR, 0.35), Color(Menu.FUNDO_ESCURO, 0.0), Color(Menu.VIOLETA, 0.35), Color(Menu.FUNDO_ESCURO, 0.0)]))


## Estilos (numa classe interna: as outras classes internas deste arquivo também os usam).
class Estilo:
	static func estilo_painel() -> StyleBoxFlat:
		var s := Menu._caixa(PAINEL, Color(Menu.AZUL_VIVO, 0.38), 1)
		s.set_corner_radius_all(8)
		s.shadow_color = Color(0, 0, 0, 0.45)
		s.shadow_size = 18
		s.content_margin_left = 34
		s.content_margin_right = 34
		s.content_margin_top = 26
		s.content_margin_bottom = 22
		return s


	## Contorno arco-íris do painel (o realce do Abalone), desenhado por cima do estilo.
	static func contorno_arco(c: Control) -> void:
		if not c.has_meta("janela"): c.set_meta("janela","modal")
		c.draw.connect(func():
			if Janela.ativo(c): Janela.painel(c)
			elif c.get_meta("start_madre",false): moldura_clara(c,c.size)
			elif c.get_meta("start_egg",false): Egg.moldura(c,c.size)
			else: Laca.filete(c, Rect2(0, 0, c.size.x, 3), 1.0))

	## Madrepérola (igual ao menu do Y): fundo creme, borda dupla de bronze e uma pérola em cada canto.
	static func moldura_clara(c: CanvasItem, tam: Vector2) -> void:
		c.draw_rect(Rect2(0, 0, tam.x, tam.y), Color(Menu.CL_BRONZE, 0.95), false, 1.5)
		c.draw_rect(Rect2(5, 5, tam.x - 10, tam.y - 10), Color(Menu.CL_BRONZE, 0.40), false, 1.0)
		for p in [Vector2(2, 2), Vector2(tam.x - 2, 2), Vector2(2, tam.y - 2), Vector2(tam.x - 2, tam.y - 2)]:
			c.draw_circle(p, 4.5, Color("fbf6ea"))
			c.draw_arc(p, 4.5, 0.0, TAU, 16, Color(Menu.CL_BRONZE, 0.95), 1.2, true)

	## Botão no estilo das linhas do Abalone: transparente; escolhido = turquesa 16% + filete turquesa → magenta.
	static func estilizar_botao(b: Button, tamanho: int = 22) -> void:
		b.alignment = HORIZONTAL_ALIGNMENT_LEFT
		b.set_meta("start_botao", true)
		Janela.atras(b, "linha")
		b.add_theme_font_size_override("font_size", tamanho)
		var normal := Menu._caixa(Color.TRANSPARENT, Color.TRANSPARENT, 0)
		normal.content_margin_left = 22
		normal.content_margin_top = 8
		normal.content_margin_bottom = 8
		var sel := normal.duplicate() as StyleBoxFlat
		sel.bg_color = Color(Menu.TURQ, 0.16)
		for k in ["normal", "disabled"]: b.add_theme_stylebox_override(k, normal)
		for k in ["hover", "focus", "pressed", "hover_pressed"]: b.add_theme_stylebox_override(k, sel)
		b.add_theme_color_override("font_color", Menu.AZUL)
		for k in ["font_hover_color", "font_focus_color", "font_pressed_color", "font_hover_pressed_color"]:
			b.add_theme_color_override(k, Menu.TEXTO)
		b.add_theme_color_override("font_disabled_color", Color(Menu.AZUL, 0.42))
		b.add_theme_color_override("font_outline_color", Color(0, 0, 0, 0))
		b.draw.connect(func():
			if not Janela.ativo(b) and (b.has_focus() or b.get_meta("escolhido", false)):
				var colors := PackedColorArray([Menu.CL_BRONZE, Menu.CL_TITULO]) if b.get_meta("start_madre",false) else (PackedColorArray([Menu.EGG_AMBAR, Menu.EGG_OURO]) if b.get_meta("start_egg",false) else PackedColorArray([Menu.TURQ, Menu.TURQ]))
				b.draw_polyline_colors(PackedVector2Array([Vector2(2.0, 6), Vector2(2.0, b.size.y - 6)]), colors, 4.0, true))
		b.focus_entered.connect(b.queue_redraw)
		b.focus_exited.connect(b.queue_redraw)


	static func dica(pares: Array) -> HBoxContainer:
		var h := HBoxContainer.new()
		h.add_theme_constant_override("separation", 6)
		h.mouse_filter = Control.MOUSE_FILTER_IGNORE
		for p in pares:
			h.add_child(Menu._rotulo(String(p[0]), 15, Menu.TEXTO))
			h.add_child(Menu._rotulo(String(p[1]), 14, Menu.AZUL))   # no trailing spaces: the text is the translation key
			var folga := Control.new()
			folga.custom_minimum_size = Vector2(6, 0)
			folga.mouse_filter = Control.MOUSE_FILTER_IGNORE
			h.add_child(folga)
		return h


static func estilo_painel() -> StyleBoxFlat:
	return Estilo.estilo_painel()


static func contorno_arco(c: Control) -> void:
	Estilo.contorno_arco(c)


static func estilizar_botao(b: Button, tamanho: int = 22) -> void:
	Estilo.estilizar_botao(b, tamanho)


static func dica(pares: Array) -> HBoxContainer:
	return Estilo.dica(pares)


# Shared reversible presentation for all host panels and dialogs.
static func aplicar_start(n: Control, tema: String, escala: int) -> void:
	var madre := tema=="madreperola"
	var rb := tema=="rebirth"
	var D: GDScript=Temas.design(tema)
	var factor := float(escala if escala in [100,115,125] else 100)/100.0
	var egg := tema=="timeegg"
	n.set_meta("start_madre",madre)
	n.set_meta("start_egg",egg)
	n.set_meta("start_design",D)
	if n is PanelContainer:
		if not n.has_meta("start_panel_base"):
			n.set_meta("start_panel_base",n.get_theme_stylebox("panel"))
		var original: StyleBox=n.get_meta("start_panel_base")
		var style: StyleBox=original
		if madre or rb:
			style=original.duplicate() as StyleBox if original is StyleBoxFlat else D.panel_style(true)
			var flat := style as StyleBoxFlat
			if rb:
				flat.bg_color=D.OBSIDIAN
				flat.border_color=D.BRONZE
			else:
				flat.bg_color=Color(Menu.CL_FUNDO,0.97)
				flat.border_color=Color(Menu.CL_BRONZE,0.4)
			flat.set_corner_radius_all(2)
		elif egg and original is StyleBoxFlat:
			style=original.duplicate() as StyleBoxFlat
			(style as StyleBoxFlat).bg_color=Menu.EGG_NOITE
			(style as StyleBoxFlat).border_color=Color(Menu.EGG_AMBAR,0.5)
			(style as StyleBoxFlat).set_corner_radius_all(3)
		n.add_theme_stylebox_override("panel",style)
	if n is HSeparator:
		if not n.has_meta("start_separator_base"):
			n.set_meta("start_separator_base",n.get_theme_stylebox("separator"))
		var line:=StyleBoxLine.new()
		line.color=D.BRONZE if rb else (Menu.EGG_AMBAR if egg else Color(Menu.CL_BRONZE,0.6))
		line.thickness=1
		n.add_theme_stylebox_override("separator",line if (madre or rb) else n.get_meta("start_separator_base"))
	if n is Label or n is Button:
		if not n.has_meta("start_font_base"):
			n.set_meta("start_font_base",n.get_theme_font_size("font_size"))
			n.set_meta("start_color_base",n.get_theme_color("font_color"))
		var base: int=n.get_meta("start_font_base")
		n.add_theme_font_size_override("font_size",roundi(base*factor))
		if n is Label:
			if not n.has_meta("start_title_base") and n.material is ShaderMaterial:
				n.set_meta("start_title_base",n.material)
				n.set_meta("start_title_font",n.get_theme_font("font"))
			if n.has_meta("start_title_base"):
				n.material=null if (madre or rb or egg) else n.get_meta("start_title_base")
				n.add_theme_font_override("font",D.heading_font() if (madre or rb) else n.get_meta("start_title_font"))
				n.add_theme_color_override("font_color",D.GOLD if rb else (Menu.CL_TITULO if madre else (Menu.EGG_AMBAR if egg else n.get_meta("start_color_base"))))
				if n.material is ShaderMaterial: n.material.set_shader_parameter("largura",n.get_minimum_size().x)
			else:
				n.add_theme_color_override("font_color",D.SILVER if rb else (Menu.CL_SUAVE if madre else (Menu.EGG_AZUL if egg else n.get_meta("start_color_base"))))
		else:
			if not n.has_meta("start_button_base"):
				var styles: Dictionary={}
				var colors: Dictionary={}
				for k in ["normal","disabled","hover","focus","pressed","hover_pressed"]:
					styles[k]=n.get_theme_stylebox(k)
				for k in ["font_color","font_disabled_color","font_hover_color","font_focus_color","font_pressed_color","font_hover_pressed_color"]:
					colors[k]=n.get_theme_color(k)
				n.set_meta("start_button_base",styles)
				n.set_meta("start_button_colors",colors)
			var styles: Dictionary=n.get_meta("start_button_base")
			var colors: Dictionary=n.get_meta("start_button_colors")
			for k in styles:
				var st: StyleBox=styles[k]
				if madre or rb:
					var flat: StyleBoxFlat = st.duplicate() as StyleBoxFlat if st is StyleBoxFlat else D.box_style(Color.TRANSPARENT,Color.TRANSPARENT)
					if k not in ["normal","disabled"]:
						if rb:
							flat.bg_color=D.ABYSS
							flat.border_color=D.GOLD
						else:
							flat.bg_color=Color("ead9b0",0.96)
							flat.border_color=Color(Menu.CL_BRONZE,0.9)
						flat.set_border_width_all(1)
						flat.set_corner_radius_all(2)
					else:
						flat.bg_color=Color.TRANSPARENT
						flat.border_color=Color.TRANSPARENT
					st=flat
				elif egg and st is StyleBoxFlat and k not in ["normal","disabled"]:
					var fe := st.duplicate() as StyleBoxFlat
					fe.bg_color=Color(Menu.EGG_AMBAR,0.22)
					st=fe
				n.add_theme_stylebox_override(k,st)
			for k in colors:
				var color: Color=colors[k]
				if rb: color=Color(D.SILVER,0.42) if k=="font_disabled_color" else (D.SILVER if k=="font_color" else D.PEARL)
				elif madre: color=Color(Menu.CL_SUAVE,0.5) if k=="font_disabled_color" else (Menu.CL_SUAVE if k=="font_color" else Menu.CL_TEXTO)
				elif egg: color=Color(Menu.EGG_AZUL,0.42) if k=="font_disabled_color" else (Menu.EGG_AZUL if k=="font_color" else Menu.EGG_TEXTO)
				n.add_theme_color_override(k,color)
	Janela.vestir(n,Temas.no_jogo(tema)=="rebirth")
	for child in n.get_children():
		if child is Control: aplicar_start(child,tema,escala)
	n.queue_redraw()


## Linha fina arco-íris (no lugar do HSeparator cinza do Godot).
class Fio extends Control:
	func _init() -> void:
		custom_minimum_size = Vector2(0, 6)
		mouse_filter = Control.MOUSE_FILTER_IGNORE
	func _draw() -> void:
		if Janela.ativo(self):
			Janela.fio(self)
			return
		if get_meta("start_madre",false):
			draw_line(Vector2(0,size.y*0.5),Vector2(size.x,size.y*0.5),Color(Menu.CL_BRONZE,0.6),1.0,true)
			return
		if get_meta("start_egg",false):
			draw_line(Vector2(0,size.y*0.5),Vector2(size.x,size.y*0.5),Color(Menu.EGG_AMBAR,0.6),1.5,true)
			var m := Vector2(size.x*0.5,size.y*0.5)
			draw_colored_polygon(PackedVector2Array([m+Vector2(0,-3),m+Vector2(4,0),m+Vector2(0,3),m+Vector2(-4,0)]),Menu.EGG_OURO)
			return
		var pts := PackedVector2Array()
		var cores := PackedColorArray()
		for k in 9:
			var f := float(k) / 8.0
			pts.append(Vector2(size.x * f, size.y * 0.5))
			cores.append(Menu.Desenho.arco(f, 0.85 * (1.0 - f * 0.6)))
		draw_polyline_colors(pts, cores, 1.5, true)


## Confirmação modal no estilo Abalone (substitui o ConfirmationDialog cinza). Mesmos sinais e campos usados pelo
## launcher (confirmed, canceled, title, dialog_text, ok_button_text, cancel_button_text, popup_centered()).
## Não é uma Window: o teclado e o controle chegam ao _input do launcher, que repassa para entrada() — A/B do jogador
## (Z/X por padrão, ou os botões mapeados), Enter/Espaço/Esc e os A/B/direcional do controle.
class Confirmacao extends Control:
	signal confirmed
	signal canceled
	signal custom_action(acao: String)     # botões extras (adicionar_botao), entre o de confirmar e o de voltar
	var title := ""
	var dialog_text := ""
	var ok_button_text := "Confirmar"
	var cancel_button_text := "Voltar"
	var foco := 0                          # 0 confirmar, último voltar, no meio os extras
	var sem_voltar := false                # só um botão de saída (aviso): B/Esc ainda fecham pelo canceled
	var _extras: Array = []                # [[texto, ação], ...]
	var _linha: BoxContainer               # em pé no Rebirth
	var _fio: Control
	var _dica: HBoxContainer
	var painel: PanelContainer
	var botoes: Array[Button] = []
	var _titulo: Label
	var _corpo: Label
	var _eixo := 0
	var tema_visual := "abalone"
	var escala_visual := 100

	# Set before opening; reapply after dynamic buttons exist, before focus styling.
	func aplicar_tema(id: String, escala: int = 100) -> void:
		tema_visual=id
		escala_visual=escala
		if visible:
			aplicar_aparencia()

	func aplicar_aparencia() -> void:
		_aplicar_estilo()
		escolher(foco)
		_centralizar()

	func _aplicar_estilo() -> void:
		# Callback supplied by the launcher before any popup.
		if estilo_aplicar.is_valid(): estilo_aplicar.call(self,tema_visual,escala_visual)
		Janela.vestir_dialogo(self,Janela.ativo(painel))

	var estilo_aplicar: Callable

	func _init() -> void:
		name = "ConfirmacaoAbalone"
		set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
		mouse_filter = Control.MOUSE_FILTER_STOP
		visible = false
		var veu := Veu.new()
		veu.opacidade = 0.80
		add_child(veu)
		painel = PanelContainer.new()
		painel.add_theme_stylebox_override("panel", Estilo.estilo_painel())
		painel.custom_minimum_size = Vector2(640, 0)
		painel.mouse_filter = Control.MOUSE_FILTER_STOP
		Estilo.contorno_arco(painel)
		var col := VBoxContainer.new()
		col.add_theme_constant_override("separation", 14)
		painel.add_child(col)
		_titulo = Menu._titulo_arco("", 30, 2)
		col.add_child(_titulo)
		_fio = Fio.new()
		col.add_child(_fio)
		_corpo = Menu._rotulo("", 19, Menu.AZUL)
		_corpo.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
		_corpo.custom_minimum_size = Vector2(572, 0)
		col.add_child(_corpo)
		_linha = BoxContainer.new()
		_linha.add_theme_constant_override("separation", 12)
		_linha.alignment = BoxContainer.ALIGNMENT_CENTER
		for i in 2:
			_novo_botao()
		col.add_child(_linha)
		_dica = Estilo.dica([["A · Enter", "confirmar a escolha"], ["← →", "mudar"], ["B · Esc", "voltar"]])
		col.add_child(_dica)
		add_child(painel)

	func _novo_botao() -> Button:
		var i := botoes.size()
		var b := Button.new()
		b.focus_mode = Control.FOCUS_NONE          # o foco é do próprio painel (sem a navegação cinza do Godot)
		b.custom_minimum_size = Vector2(220, 50)
		Estilo.estilizar_botao(b, 22)
		b.mouse_entered.connect(func(): escolher(i))
		b.pressed.connect(func():
			foco = i
			_ativar())
		_linha.add_child(b)
		botoes.append(b)
		return b

	## Botão a mais (como o add_button do AcceptDialog): fica entre o de confirmar e o de voltar e emite custom_action.
	func adicionar_botao(texto: String, acao: String) -> void:
		_extras.append([texto, acao])

	func popup_centered(_tamanho: Variant = null) -> void:
		_titulo.text = title
		_titulo.visible = not title.is_empty()
		if _titulo.material is ShaderMaterial:
			(_titulo.material as ShaderMaterial).set_shader_parameter("largura", _titulo.get_minimum_size().x)
		_corpo.text = dialog_text
		var textos: Array = [ok_button_text]
		for e in _extras: textos.append(e[0])
		if not sem_voltar: textos.append(cancel_button_text)
		while botoes.size() < textos.size(): _novo_botao()
		for k in botoes.size():
			botoes[k].visible = k < textos.size()
			if k < textos.size(): botoes[k].text = textos[k]
		foco=0
		aplicar_aparencia()
		show()
		_centralizar.call_deferred()
		_centralizar()

	func _centralizar() -> void:
		if Janela.ativo(painel): Janela.vestir_dialogo(self, true)
		painel.reset_size()
		if _linha.vertical and size.y > 0.0 and painel.size.y > size.y - 16.0:   # texto longo: os botões em pé não cabem
			Janela.botoes_lado_a_lado(self)
			painel.reset_size()
		painel.position = ((size - painel.size) * 0.5).floor()

	func _notification(what: int) -> void:
		if what == NOTIFICATION_RESIZED and painel != null:
			_centralizar()

	func _n() -> int:
		return 1 + _extras.size() + (0 if sem_voltar else 1)

	func _mover(passo: int) -> void:
		escolher(posmod(foco + passo, _n()))

	func escolher(i: int) -> void:
		foco = clampi(i, 0, _n() - 1)
		for k in botoes.size():
			botoes[k].set_meta("escolhido", k == foco)
			botoes[k].add_theme_stylebox_override("normal", botoes[k].get_theme_stylebox("focus") if k == foco else botoes[k].get_theme_stylebox("disabled"))
			botoes[k].add_theme_color_override("font_color", (Menu.CL_TEXTO if k == foco else Menu.CL_SUAVE) if botoes[k].get_meta("start_madre",false) else ((Menu.EGG_TEXTO if k == foco else Menu.EGG_AZUL) if botoes[k].get_meta("start_egg",false) else (Menu.TEXTO if k == foco else Menu.AZUL)))
			if Janela.ativo(botoes[k]): botoes[k].add_theme_color_override("font_color", Janela.cor_letra(botoes[k], k == foco))
			botoes[k].queue_redraw()

	func _ativar() -> void:
		if foco == 0: confirmed.emit()
		elif foco <= _extras.size(): custom_action.emit(String(_extras[foco - 1][1]))
		else: canceled.emit()

	## Teclado e controle (chamado pelo _input do launcher). Modal: consome as teclas e os botões enquanto aberto.
	func entrada(ev: InputEvent, host) -> bool:
		if not visible: return false
		if host._start_pause_action(ev, "a"):
			_ativar(); return true
		if host._start_pause_action(ev, "b"):
			canceled.emit(); return true
		for d in ["left", "right", "up", "down"]:
			if host._start_pause_action(ev, d):
				_mover(-1 if d in ["left", "up"] else 1); return true
		if ev is InputEventKey:
			if ev.pressed and not ev.echo:
				match ev.physical_keycode:
					KEY_ENTER, KEY_KP_ENTER, KEY_SPACE: _ativar()
					KEY_ESCAPE, KEY_BACKSPACE: canceled.emit()
					KEY_LEFT, KEY_UP: _mover(-1)
					KEY_RIGHT, KEY_DOWN, KEY_TAB: _mover(1)
			return true
		if ev is InputEventJoypadButton:
			if ev.pressed:
				match ev.button_index:
					JOY_BUTTON_A: _ativar()
					JOY_BUTTON_B: canceled.emit()
					JOY_BUTTON_DPAD_LEFT, JOY_BUTTON_DPAD_UP: _mover(-1)
					JOY_BUTTON_DPAD_RIGHT, JOY_BUTTON_DPAD_DOWN: _mover(1)
			return true
		if ev is InputEventJoypadMotion and (ev.axis == JOY_AXIS_LEFT_X or ev.axis == JOY_AXIS_LEFT_Y):
			var d := 0 if absf(ev.axis_value) < 0.6 else (1 if ev.axis_value > 0 else -1)
			if d != 0 and _eixo == 0: _mover(d)
			_eixo = d
			return true
		return false
