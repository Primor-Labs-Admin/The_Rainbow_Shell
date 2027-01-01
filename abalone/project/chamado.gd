extends "res://painel_abalone.gd".Confirmacao
const Menu = preload("res://menu.gd")
const Estilo = preload("res://painel_abalone.gd")
# Chamado do público (31/12/2026): a pessoa escreve aqui e, ao escolher Enviar, o texto vai para o formulário do canal.
# Só sai do computador o que está na tela, mais a versão e o sistema (mostrados no rodapé). Nada é enviado sozinho.
# Os números são os campos do formulário do Google: mudam se uma pergunta for apagada e recriada.
const FORM := "https://docs.google.com/forms/d/e/1FAIpQLScNBmVo8Fjp4-NdSiTkD9Cwpil22WdODYInx9wR3gnjDIMZFQ/"
const C_PROJETO := "entry.1635085587"
const C_TIPO := "entry.1318057612"
const C_VERSAO := "entry.689280065"
const C_SISTEMA := "entry.867248565"
const C_REPETIR := "entry.2133763396"
const C_TITULO := "entry.3489572"
const C_DESCRICAO := "entry.2046803998"
const C_APELIDO := "entry.216322668"
const RECEBIDO := "Chamado recebido"               # começo da mensagem de confirmação do formulário
const TIPOS := ["Relatar um bug", "Sugerir uma alteração", "Pedir uma inclusão", "Outro assunto"]
signal enviado
static var rascunho := {}                           # o que foi escrito continua ao fechar e abrir de novo
var versao := ""
var sistema := ""
var tipo := 0
var campos: Array[Control] = []                     # tipo, título, descrição, como repetir, apelido
var rotulos: Array[Label] = []
var campo := 0                                      # campo em uso; -1 = nos botões
var enviando := false
var _http: HTTPRequest
var _t: Callable = func(s: String) -> String: return s

func preparar(versao_: String, sistema_: String, traduz: Callable) -> void:
	versao = versao_
	sistema = sistema_
	_t = traduz
	title = _t.call("Enviar chamado")
	dialog_text = _t.call("Achou um bug ou tem uma ideia? Escreva aqui. Todos são lidos, mas nem tudo poderá ser feito.")
	ok_button_text = _t.call("Enviar")
	cancel_button_text = _t.call("Voltar")
	adicionar_botao(_t.call("Abrir no navegador"), "navegador")
	var caixa := GridContainer.new()
	caixa.columns = 2
	caixa.add_theme_constant_override("h_separation", 14)
	caixa.add_theme_constant_override("v_separation", 7)
	for d in [["Tipo", 0, 0], ["Título", 100, 1], ["Descrição", 2000, 3], ["Como repetir o erro", 1500, 2], ["Apelido (opcional)", 40, 1]]:
		var r := Menu._rotulo(_t.call(d[0]), 15, Menu.AZUL)
		r.size_flags_vertical = Control.SIZE_SHRINK_BEGIN if d[2] > 1 else Control.SIZE_SHRINK_CENTER
		caixa.add_child(r)
		rotulos.append(r)
		var c: Control
		if d[2] == 0:
			var b := Button.new()
			b.focus_mode = Control.FOCUS_NONE
			b.pressed.connect(func(): _ir(0); _trocar_tipo(1))
			c = b
		elif d[2] == 1:
			var l := LineEdit.new()
			l.max_length = d[1]
			c = l
		else:
			var x := TextEdit.new()
			x.wrap_mode = TextEdit.LINE_WRAPPING_BOUNDARY
			var maximo: int = d[1]
			x.text_changed.connect(func():
				if x.text.length() > maximo:
					var lin := x.get_caret_line()
					var col := x.get_caret_column()
					x.text = x.text.left(maximo)
					x.set_caret_line(mini(lin, x.get_line_count() - 1))
					x.set_caret_column(col))
			c = x
		c.custom_minimum_size = Vector2(0, 36 if d[2] < 2 else 28 + 25 * int(d[2]))
		c.size_flags_horizontal = Control.SIZE_EXPAND_FILL
		var i := campos.size()
		if d[2] > 0: c.focus_entered.connect(func(): _marcar(i))
		campos.append(c)
		caixa.add_child(c)
	var col := _corpo.get_parent()
	col.add_child(caixa)
	col.move_child(caixa, _linha.get_index())
	(_dica.get_parent() as Control).remove_child(_dica)
	_dica.queue_free()
	_dica = Estilo.dica([["Tab", "próximo campo"], ["← →", "mudar o tipo"], ["B · Esc", "voltar"], [(versao if not versao.is_empty() else "?") + " · " + sistema, "vão junto"]])
	_dica.set_meta("fixa", true)                     # o tema Rebirth não troca as setas desta dica
	col.add_child(_dica)
	painel.custom_minimum_size.x = 820
	_corpo.custom_minimum_size.x = 750
	tipo = int(rascunho.get("tipo", 0))
	for i in range(1, 5): campos[i].set("text", rascunho.get(i, ""))
	_trocar_tipo(0)

func aplicar_aparencia() -> void:
	super()
	_vestir()

func _vestir() -> void:
	var claro := tema_visual == "madreperola"
	for i in campos.size():
		var c := campos[i]
		var aceso := i == campo
		var s := StyleBoxFlat.new()
		s.bg_color = Color("#FFFDF6") if claro else Color("#0B1524")
		s.border_color = Color(("#1E7F78" if claro else "#5FE0D0") if aceso else ("#B9A583" if claro else "#4A6484"))
		s.set_border_width_all(2 if aceso else 1)
		s.set_corner_radius_all(5)
		s.set_content_margin_all(7)
		for n in ["normal", "focus", "hover", "pressed", "read_only"]: c.add_theme_stylebox_override(n, s)
		for n in ["font_color", "font_hover_color", "font_pressed_color", "font_focus_color"]: c.add_theme_color_override(n, Color("#2B2A33" if claro else "#EAF2FF"))
		c.add_theme_color_override("caret_color", Color("#1E7F78" if claro else "#5FE0D0"))
		c.add_theme_font_size_override("font_size", 18)

func _marcar(i: int) -> void:
	campo = i
	_vestir()

func _visiveis() -> Array:
	return [0, 1, 2, 3, 4] if tipo == 0 else [0, 1, 2, 4]

func _ir(i: int) -> void:
	_marcar(i)
	if i > 0: campos[i].grab_focus()
	else: get_viewport().gui_release_focus()

func _andar(passo: int) -> void:
	var v := _visiveis()
	if campo < 0:
		if passo < 0: _ir(v[-1])
		else: _ir(v[0])
		return
	var k := v.find(campo) + passo
	if k < 0 or k >= v.size():
		get_viewport().gui_release_focus()
		_marcar(-1)
		escolher(0)
	else: _ir(v[k])

func _trocar_tipo(passo: int) -> void:
	tipo = posmod(tipo + passo, TIPOS.size())
	(campos[0] as Button).text = "‹   %s   ›" % _t.call(TIPOS[tipo])
	campos[3].visible = tipo == 0
	rotulos[3].visible = tipo == 0
	for i in range(9, 11): (_dica.get_child(i) as Control).visible = tipo == 0   # versão e sistema só vão no bug
	if is_inside_tree(): _centralizar()

func avisar(s: String) -> void:
	_corpo.text = _t.call(s)
	_centralizar()

func texto(i: int) -> String:
	return String(campos[i].get("text")).strip_edges()

func guardar() -> void:
	rascunho = {"tipo": tipo}
	for i in range(1, 5): rascunho[i] = campos[i].get("text")

func _pares() -> Array:
	var p := [[C_PROJETO, "Rainbow Shell"], [C_TIPO, TIPOS[tipo]], [C_TITULO, texto(1)], [C_DESCRICAO, texto(2)]]
	if not texto(4).is_empty(): p.append([C_APELIDO, texto(4)])
	if tipo == 0:                                   # a versão e o sistema só existem na página do bug
		p.append_array([[C_VERSAO, versao if not versao.is_empty() else "não sei"], [C_SISTEMA, sistema], [C_REPETIR, texto(3)]])
	return p

static func juntar(pares: Array) -> String:
	return "&".join(PackedStringArray(pares.map(func(x): return String(x[0]) + "=" + String(x[1]).uri_encode())))

func link() -> String:                              # o formulário no navegador, já preenchido com o que foi escrito
	return FORM + "viewform?usp=pp_url&" + juntar(_pares().filter(func(x): return not String(x[1]).is_empty()))

func falta() -> int:
	for i in ([1, 2, 3] if tipo == 0 else [1, 2]):
		if texto(i).is_empty(): return i
	return -1

func enviar() -> void:
	if enviando: return
	var f := falta()
	if f > 0:
		avisar("Preencha o título, a descrição e, se for bug, como repetir o erro.")
		_ir(f)
		return
	guardar()
	if _http == null:
		_http = HTTPRequest.new()
		_http.timeout = 20.0
		_http.max_redirects = 0
		_http.body_size_limit = 4 * 1024 * 1024
		add_child(_http)
		_http.request_completed.connect(_resposta)
	var url := FORM + "formResponse"
	var teste := OS.get_environment("TRS_CHAMADO_TESTE")
	if teste.begins_with("http://127.0.0.1:"): url = teste
	var corpo := _pares()
	corpo.append_array([["fvv", "1"], ["pageHistory", "0,1,2" if tipo == 0 else "0,2"]])
	enviando = true
	avisar("Enviando…")
	if _http.request(url, ["Content-Type: application/x-www-form-urlencoded", "User-Agent: The-Rainbow-Shell-Launcher", "Accept-Language: pt-BR"], HTTPClient.METHOD_POST, juntar(corpo)) != OK:
		enviando = false
		avisar("Não foi enviado. Confira a internet ou use Abrir no navegador. Seu texto continua aqui.")

func _resposta(resultado: int, codigo: int, _c: PackedStringArray, corpo: PackedByteArray) -> void:
	enviando = false
	if resultado == HTTPRequest.RESULT_SUCCESS and codigo == 200 and corpo.get_string_from_utf8().contains(RECEBIDO):
		rascunho = {}
		enviado.emit()
	elif resultado == HTTPRequest.RESULT_TIMEOUT:
		avisar("O formulário demorou a responder e não dá para saber se o chamado chegou. Seu texto continua aqui.")
	else:
		avisar("Não foi enviado. Confira a internet ou use Abrir no navegador. Seu texto continua aqui.")

## Num campo de texto as letras são do campo: aqui só Tab, Esc, as setas do campo de uma linha e o controle.
func entrada(ev: InputEvent, host) -> bool:
	if not visible: return false
	if ev is InputEventMouse: return false
	if enviando: return true
	if campo < 0:
		if ev is InputEventKey and ev.pressed and not ev.echo and ev.physical_keycode in [KEY_UP, KEY_TAB]:
			_andar(-1 if ev.physical_keycode == KEY_UP or ev.shift_pressed else 1)
			return true
		if ev is InputEventJoypadButton and ev.pressed and ev.button_index == JOY_BUTTON_DPAD_UP:
			_andar(-1)
			return true
		return super(ev, host)
	if ev is InputEventKey:
		if not ev.pressed: return false
		match ev.physical_keycode:
			KEY_ESCAPE: canceled.emit(); return true
			KEY_TAB: _andar(-1 if ev.shift_pressed else 1); return true
			KEY_ENTER, KEY_KP_ENTER:
				if campos[campo] is TextEdit: return false
				_andar(1); return true
			KEY_UP, KEY_DOWN:
				if campos[campo] is TextEdit: return false
				_andar(-1 if ev.physical_keycode == KEY_UP else 1); return true
			KEY_LEFT, KEY_RIGHT:
				if campo == 0:
					_trocar_tipo(-1 if ev.physical_keycode == KEY_LEFT else 1)
					return true
		return campo == 0
	if ev is InputEventJoypadButton:
		if ev.pressed:
			match ev.button_index:
				JOY_BUTTON_DPAD_UP: _andar(-1)
				JOY_BUTTON_DPAD_DOWN, JOY_BUTTON_A: _andar(1)
				JOY_BUTTON_DPAD_LEFT: if campo == 0: _trocar_tipo(-1)
				JOY_BUTTON_DPAD_RIGHT: if campo == 0: _trocar_tipo(1)
				JOY_BUTTON_B: canceled.emit()
		return true
	return ev is InputEventJoypadMotion
