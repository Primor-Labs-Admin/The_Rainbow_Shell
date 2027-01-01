# Menu do jogo (direcao visual Abalone: listas e paineis translucidos, sem tiles; turquesa ->
# azul -> magenta so nos destaques: titulo, escolha e bordas). Abre com F2, Select+Start por 1 s ou o botao Guia.
# Este arquivo so DESENHA e NAVEGA. Quem decide o que cada linha faz e o main.gd (funcoes _menu_*): o menu nunca toca o
# nucleo nem a ROM. Todo o desenho e original (formas simples); nada do jogo aparece aqui.
#
# Navegacao: abas a esquerda (Jogar, Mods, Tela, Controles, ROM) e linhas a direita.
#   Cima/Baixo escolhem, Esquerda/Direita mudam o valor, A/Enter confirma, B/Esc volta (das linhas para as abas; das abas fecha).
#   LB/RB ou Q/E trocam de aba em qualquer lugar. Start aplica e volta ao jogo. Mouse: passar por cima escolhe, clique muda
#   (botao direito muda para tras), roda do mouse tambem muda.
extends Control

const Nome := preload("res://nome.gd")
const Madre = preload("res://madreperola/design.gd")
const Icones = preload("res://icones_interface.gd")
const Temas = preload("res://temas.gd")
const Egg = preload("res://timeegg/janela.gd")
const Laca = preload("res://abalone_ui/janela.gd")
const InicioRebirth = preload("res://rebirth/inicio.gd")
const BASE := Vector2(1280, 720)           # o desenho e feito nesta medida e escalado para a janela (16:9 ou 4:3)
# Paleta "Abalone" (aprovada pelo produtor em 2026-12-06)
const FUNDO_ESCURO := Color("0c1522")
const MAR := Color("101b2b")               # azul-mar (degrade diagonal do fundo)
const VIOLETA := Color("17253a")           # violeta (degrade diagonal do fundo)
const TURQ := Color("e2c68d")
const AZUL_VIVO := Color("70d4c1")
const MAGENTA := Color("cbab6c")
const OURO := Color("ecd3a0")              # dourado: avisos e o bloco Sair
const TEXTO := Color("ebf0f4")
const AZUL := Color("aebcca")              # texto secundario (nome antigo mantido)
const EGG_NOITE := Color("0a0d1c")            # Time Egg: noite indigo
const EGG_MAR := Color("142040")
const EGG_VIOLETA := Color("1c2a4a")
const EGG_AMBAR := Color("e0b56e")
const EGG_OURO := Color("f2cd86")
const EGG_TEXTO := Color("f4ead4")
const EGG_AZUL := Color("c3b79c")
const EGG_CEU := Color("a9793c")
const CL_FUNDO := Color("f3ecde")             # Madrepérola (painéis claros, 22/12): creme perolado sob texto escuro
const CL_TEXTO := Color("2f241b")
const CL_SUAVE := Color("5f4f42")
const CL_BRONZE := Color("8a5a1c")
const CL_TITULO := Color("7a5320")
const CL_CEU := Color("6b5a4c")
const SHADER_ARCO := """
shader_type canvas_item;
uniform float largura = 600.0;
uniform vec4 c0 : source_color = vec4(0.922, 0.941, 0.957, 1.0);
uniform vec4 c1 : source_color = vec4(0.953, 0.918, 0.831, 1.0);
uniform vec4 c2 : source_color = vec4(0.886, 0.776, 0.553, 1.0);
varying float px;
void vertex() { px = VERTEX.x; }
void fragment() {
	float k = clamp(px / max(largura, 1.0), 0.0, 1.0);
	vec3 g = k < 0.5 ? mix(c0.rgb, c1.rgb, k * 2.0) : mix(c1.rgb, c2.rgb, k * 2.0 - 1.0);
	COLOR.rgb *= g;
}
"""
# Reorganizado em 21/12: uma aba por assunto, na ordem em que o jogador costuma procurar (geral, imagem, efeitos,
# interface, combate, som, controles). Ids antigos continuam valendo por ALIAS_ABAS (atalhos e testes antigos).
const ABAS := [
	{"id":"jogar","nome":"Jogar","icone":"jogar","desc":"Inicie ou retome a partida."},
	{"id":"geral","nome":"Geral","icone":"tela","desc":"Modo de jogo, tema e idioma."},
	{"id":"opcoes","nome":"Tela","icone":"tela","desc":"Janela, tela ampla e filtros de imagem."},
	{"id":"visual","nome":"Efeitos visuais","icone":"tela","desc":"Tela ampla, Sprites HD - Mapa e efeitos da imagem."},
	{"id":"interface","nome":"Interface","icone":"tela","desc":"Janelas, menu de combate, retratos e minimapa."},
	{"id":"combate","nome":"Combate","icone":"tela","desc":"Cursor, ataque automático e ritmo das lutas."},
	{"id":"audio","nome":"Som","icone":"tela","desc":"Vozes, trilhas e volumes."},
	{"id":"controles","nome":"Controles","icone":"controles","desc":"Teclas do teclado e botões do controle."},
	{"id":"acessibilidade","nome":"Acessibilidade","icone":"tela","desc":"Legibilidade e redução de efeitos."},
	{"id":"estados","nome":"Salvamentos","icone":"estado","desc":"Partidas, cópias de segurança e recuperação."},
	{"id":"rom","nome":"Mods","icone":"rom","desc":"Instalar e remover mods e pacotes."},
	{"id":"sobre","nome":"Sobre","icone":"tela","desc":"Versão, atualizações, créditos e licenças."},
]
const ALIAS_ABAS := {"idioma":"geral","teclado":"controles","gamepad":"controles"}

var tema_visual := "abalone"
var D: GDScript = Madre          # design do tema atual (temas.gd)
var _tema_base: Array[Dictionary] = []
var _grad_abalone: Texture2D
var _grad_madre: Texture2D
var _grad_egg: Texture2D
var _fonte_madre: Font
var host                                   # o main.gd
var aba := 0                               # abre em Jogar
var cursor := 0
var foco_abas := true                     # true: Cima/Baixo andam pelas abas
var linhas: Array = []                     # do host: {"id", "nome", "valor", "desc", "tipo": escolha|acao|info}
var eixo := Vector2i.ZERO                  # analogico esquerdo: conta so o primeiro empurrao
var t := 0.0
# TE-11 (acessibilidade, so a interface do Abalone; o texto do jogo nao muda). Padrao = desenho original.
var efeitos_reduzidos := false             # sem luzes subindo, sem arco-iris correndo/pulsando, sem fades
var escala_texto := 1.0                    # multiplica o tamanho das letras do menu (1.0, 1.15, 1.25)

var inicio_rebirth: InicioRebirth         # o cenário do tema Rebirth
var base_fundo: ColorRect
var fundo: TextureRect
var fundo_img: TextureRect
var rodape: ColorRect
var voltar_botao: Button
var detalhe_caixa: Panel                   # 22/12: caixa de descricao da opcao escolhida (estilo Octopath), no pe do painel da direita
var detalhe: Label
var cena_visivel := false
var casa_titulo: Label
var casa_nome: Label
var casa_secao: Label
var casa_credito: Label
var casa_canal: Label
var casa_coluna: Panel
var casa_quadro: Panel
var casa_sombra: TextureRect
var veu_abalone: ColorRect
var casa_hero: Label
var estudio_logo: TextureRect
var palco: Control
var concha_grande: Concha                  # concha de fundo do menu com abas (fica onde nao ha previa)
var concha: Concha                         # concha pequena embaixo, no centro, na tela inicial
var fase := 0.0                            # anda devagar: faz o arco-iris das bordas escolhidas "correr"
var luzes: Luzes
var abas_nos: Array = []                   # {"caixa", "rotulo", "icone"}
var lista: VBoxContainer
var lista_scroll: ScrollContainer
var linhas_nos: Array = []                 # {"caixa", "nome", "valor"}
var assinatura := ""
var desc: Label
var pendente: Label
var situacao: Label
var estilo_sel: StyleBoxFlat
var estilo_aba_sel: StyleBoxFlat
var previa: PanelContainer                 # foto do espaco de estado escolhido (a imagem do jogo do proprio jogador)
var previa_estilo: StyleBoxFlat
var previa_img: TextureRect
var paginas: Control                       # titulo pequeno, abas, linhas e dicas do menu com abas
var casa: Control                          # tela inicial: nome grande e 4 botoes
var casa_nos: Array = []                   # {"caixa", "rotulo", "icone"}
var casa_desc: Label
var casa_pend: Label
var casa_modo: Label                       # "Modo Original" / "Modo The Rainbow Shell" na tela inicial
var casa_cursor := 0
var play_screen := false
var play_context: Label
var play_heading: Label
var play_preview: TextureRect
var page_hints: HBoxContainer
var play_hints: HBoxContainer
var play_panel: Panel
var left_panel: Panel
var right_panel: Panel
var category_label: Label
var na_casa := false                       # mostrando a tela inicial
var inicio := false                        # menu aberto como tela inicial (ao abrir o jogo): B nas abas volta para a casa
const CASA := [
	{"id":"jogar","nome":"Jogar","icone":"jogar","desc":"Inicie a aventura, carregue uma partida ou prepare o jogo."},
	{"id":"geral","nome":"Configurações","icone":"tela","desc":"Tela, efeitos, som, controles, salvamentos e mods."},
	{"id":"hd_world","nome":"Dobra Viva","icone":"tela","desc":"Prévia dos cenários e personagens redesenhados. Por enquanto, só a região de Truce em 1000 A.D."},
	{"id":"chamado","nome":"Enviar chamado","icone":"estado","desc":"Relate um bug, dê uma sugestão ou peça uma inclusão. O texto vai direto para o canal, sem sair daqui."},
	{"id":"sair","nome":"Sair","icone":"sair","desc":"Fecha o programa."},
	{"id":"update_download","nome":"Baixar atualização","icone":"rom","desc":""},
]


func _init(h) -> void:
	host = h


func montar() -> void:
	visible = false
	set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	mouse_filter = Control.MOUSE_FILTER_STOP
	base_fundo = ColorRect.new()
	base_fundo.color = FUNDO_ESCURO
	base_fundo.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	base_fundo.mouse_filter = Control.MOUSE_FILTER_IGNORE
	add_child(base_fundo)
	fundo = TextureRect.new()
	var g := Gradient.new()
	g.offsets = PackedFloat32Array([0.0, 0.5, 1.0])
	g.colors = PackedColorArray([MAR, FUNDO_ESCURO, VIOLETA])
	var gt := GradientTexture2D.new()
	gt.gradient = g
	gt.fill = GradientTexture2D.FILL_LINEAR       # degrade diagonal: azul-mar no alto a esquerda, violeta embaixo a direita
	gt.fill_from = Vector2(0.0, 0.0)
	gt.fill_to = Vector2(1.0, 1.0)
	gt.width = 256
	gt.height = 256
	fundo.texture = gt
	fundo.expand_mode = TextureRect.EXPAND_IGNORE_SIZE
	fundo.stretch_mode = TextureRect.STRETCH_SCALE
	fundo.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	fundo.modulate.a = 1.0                # o jogo pausado aparece bem de leve por baixo
	fundo.mouse_filter = Control.MOUSE_FILTER_IGNORE
	add_child(fundo)
	fundo_img = TextureRect.new()                 # 22/12: arte de fundo de cada tema (fundos/menu_<tema>.png); sem arquivo, fica so o degrade
	fundo_img.expand_mode = TextureRect.EXPAND_IGNORE_SIZE
	fundo_img.stretch_mode = TextureRect.STRETCH_KEEP_ASPECT_COVERED
	fundo_img.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	fundo_img.mouse_filter = Control.MOUSE_FILTER_IGNORE
	fundo_img.visible = false
	add_child(fundo_img)
	_carregar_fundo("abalone")
	luzes = Luzes.new()
	luzes.set_anchors_preset(Control.PRESET_FULL_RECT)
	luzes.mouse_filter = Control.MOUSE_FILTER_IGNORE
	add_child(luzes)
	inicio_rebirth = InicioRebirth.new(self)
	add_child(inicio_rebirth)
	veu_abalone = ColorRect.new()                 # Abalone, ajustes: um véu sobre a arte, sem caixas
	veu_abalone.color = Color(FUNDO_ESCURO, 0.74)
	veu_abalone.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	veu_abalone.mouse_filter = Control.MOUSE_FILTER_IGNORE
	add_child(veu_abalone)
	palco = Control.new()
	palco.size = BASE
	palco.mouse_filter = Control.MOUSE_FILTER_IGNORE
	add_child(palco)
	rodape = ColorRect.new()                      # faixa escura sob as dicas de teclas: a arte clara (Madrepérola) nao apaga o texto
	rodape.color = Color(0.03, 0.04, 0.07, 0.55)
	rodape.position = Vector2(0, 668)
	rodape.size = Vector2(BASE.x, 52)
	rodape.mouse_filter = Control.MOUSE_FILTER_IGNORE
	palco.add_child(rodape)
	concha_grande = Concha.new()
	concha_grande.position = Vector2(820, 170)
	concha_grande.size = Vector2(380, 330)
	concha_grande.alfa = 0.16
	concha_grande.largura = 2.0
	concha_grande.mouse_filter = Control.MOUSE_FILTER_IGNORE
	palco.add_child(concha_grande)
	paginas = Control.new()
	paginas.size = BASE
	paginas.mouse_filter = Control.MOUSE_FILTER_IGNORE
	palco.add_child(paginas)
	var titulo := _titulo_arco(Nome.NOME.to_upper(), 34, 3)
	titulo.position = Vector2(60, 32)
	paginas.add_child(titulo)
	var sub := _rotulo(Nome.SUBTITULO, 14, AZUL, 5)
	sub.position = Vector2(64, 82)
	paginas.add_child(sub)
	# Painéis contínuos, não cartões independentes.
	left_panel=_painel(paginas, Rect2(0, 120, 372, 534), 0.70)     # 22/12: coluna de opcoes encostada na borda esquerda
	right_panel=_painel(paginas, Rect2(400, 120, 840, 534), 0.76)
	category_label = _rotulo("CATEGORIAS", 13, TURQ, 2)
	category_label.position = Vector2(34, 138)
	paginas.add_child(category_label)
	# abas
	estilo_aba_sel = _estilo_aba(true)    # a faixa/borda arco-iris vem de _desenhar_aba
	for i in ABAS.size():
		var cx := PanelContainer.new()
		cx.position = Vector2(0, 164 + (i-1) * 39)          # 21/12: 11 abas de ajustes cabem acima de "‹ Início"
		cx.custom_minimum_size = Vector2(372, 39)
		cx.add_theme_stylebox_override("panel", _estilo_aba(false))
		var hb := HBoxContainer.new()
		hb.add_theme_constant_override("separation", 14)
		var ic := Icone.new()
		ic.tipo = ABAS[i]["icone"]
		ic.custom_minimum_size = Vector2(22, 22)
		ic.size_flags_vertical = Control.SIZE_SHRINK_CENTER
		hb.add_child(ic)
		var rl := _rotulo(ABAS[i]["nome"], 19, AZUL)
		hb.add_child(rl)
		cx.add_child(hb)
		cx.mouse_filter = Control.MOUSE_FILTER_STOP
		cx.gui_input.connect(_clique_aba.bind(i))
		cx.draw.connect(_desenhar_aba.bind(cx, i))
		paginas.add_child(cx)
		abas_nos.append({"caixa": cx, "rotulo": rl, "icone": ic})
	# linhas
	estilo_sel = _caixa(Color(TURQ, 0.20), Color(0, 0, 0, 0), 0)        # a borda arco-iris vem de _desenhar_linha
	lista_scroll = ScrollContainer.new()
	lista_scroll.position = Vector2(420, 170)
	lista_scroll.size = Vector2(800, 350)
	lista_scroll.horizontal_scroll_mode = ScrollContainer.SCROLL_MODE_DISABLED
	paginas.add_child(lista_scroll)
	lista = VBoxContainer.new()
	lista.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	lista.add_theme_constant_override("separation",10)
	lista_scroll.add_child(lista)
	previa = PanelContainer.new()
	var pst := _caixa(Color(0, 0, 0, 0.6), Color(TURQ, 0.8), 2)
	pst.set_content_margin_all(6)
	previa_estilo = pst
	previa.add_theme_stylebox_override("panel", pst)
	previa.position = Vector2(960, 200)
	previa_img = TextureRect.new()
	previa_img.custom_minimum_size = Vector2(280, 245)
	previa_img.expand_mode = TextureRect.EXPAND_IGNORE_SIZE
	previa_img.stretch_mode = TextureRect.STRETCH_KEEP_ASPECT_CENTERED
	previa_img.texture_filter = CanvasItem.TEXTURE_FILTER_NEAREST
	previa.add_child(previa_img)
	previa.visible = false
	previa.mouse_filter = Control.MOUSE_FILTER_IGNORE
	paginas.add_child(previa)
	desc = _rotulo("", 17, AZUL)
	desc.position = Vector2(420, 134)
	desc.max_lines_visible = 1
	desc.custom_minimum_size = Vector2(800, 0)
	desc.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	paginas.add_child(desc)
	pendente = _rotulo("", 16, OURO)
	pendente.position = Vector2(420, 526)
	pendente.max_lines_visible = 2
	pendente.custom_minimum_size = Vector2(800, 0)
	pendente.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	paginas.add_child(pendente)
	detalhe_caixa = Panel.new()
	detalhe_caixa.position = Vector2(416, 574)
	detalhe_caixa.size = Vector2(808, 72)
	detalhe_caixa.add_theme_stylebox_override("panel", _caixa(Color(0, 0, 0, 0.42), Color(TURQ, 0.35), 1))
	detalhe_caixa.mouse_filter = Control.MOUSE_FILTER_IGNORE
	paginas.add_child(detalhe_caixa)
	detalhe = _rotulo("", 16, TEXTO)
	detalhe.position = Vector2(436, 580)
	detalhe.size = Vector2(768, 60)
	detalhe.max_lines_visible = 3
	detalhe.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	detalhe.mouse_filter = Control.MOUSE_FILTER_IGNORE
	paginas.add_child(detalhe)
	situacao = _rotulo("", 14, AZUL)
	situacao.position = Vector2(835, 681)
	situacao.custom_minimum_size = Vector2(405, 0)
	situacao.horizontal_alignment = HORIZONTAL_ALIGNMENT_RIGHT
	palco.add_child(situacao)
	page_hints = _dicas([["Setas", "navegar / ajustar"], ["Enter · A", "confirmar"], ["Esc · B", "voltar"], ["Q E · LB RB", "abas"], ["Start", "retomar"]])
	paginas.add_child(page_hints)
	play_hints = _dicas([["↑ ↓", "navegar"], ["Enter · A", "selecionar"], ["Esc · B", "voltar"]])
	paginas.add_child(play_hints)
	voltar_botao = Button.new()
	var voltar := voltar_botao
	voltar.text = "‹ Início"
	voltar.position = Vector2(30, 606)
	voltar.size = Vector2(300, 34)
	voltar.flat = true
	voltar.add_theme_color_override("font_color", AZUL)
	voltar.pressed.connect(func(): _mostrar_casa(true))
	paginas.add_child(voltar)
	play_panel=Panel.new()
	play_panel.position=Vector2(637,181)
	play_panel.size=Vector2(582,455)
	play_panel.add_theme_stylebox_override("panel",_caixa(Color("172936d9"),Color(TURQ,0.45),1))
	play_panel.mouse_filter=Control.MOUSE_FILTER_IGNORE
	paginas.add_child(play_panel)
	play_heading=_rotulo("Jogar",28,TEXTO)
	play_heading.position=Vector2(661,205)
	play_heading.size=Vector2(530,70)
	play_heading.autowrap_mode=TextServer.AUTOWRAP_WORD_SMART
	play_heading.mouse_filter=Control.MOUSE_FILTER_IGNORE
	paginas.add_child(play_heading)
	play_context=_rotulo("",19,AZUL)
	play_context.position=Vector2(661,290)
	play_context.size=Vector2(530,260)
	play_context.autowrap_mode=TextServer.AUTOWRAP_WORD_SMART
	play_context.mouse_filter=Control.MOUSE_FILTER_IGNORE
	paginas.add_child(play_context)
	play_preview=TextureRect.new()
	play_preview.position=Vector2(661,300)
	play_preview.size=Vector2(530,250)
	play_preview.expand_mode=TextureRect.EXPAND_IGNORE_SIZE
	play_preview.stretch_mode=TextureRect.STRETCH_KEEP_ASPECT_CENTERED
	play_preview.texture_filter=CanvasItem.TEXTURE_FILTER_NEAREST
	play_preview.mouse_filter=Control.MOUSE_FILTER_IGNORE
	paginas.add_child(play_preview)
	_montar_casa()
	_grad_abalone = fundo.texture
	_grad_madre = _gradiente_madre_claro()
	_grad_egg = _gradiente_egg()
	_fonte_madre = Madre.heading_font()
	_tema_guardar(palco)
	for entry in _tema_base:                      # os títulos do Abalone têm letra própria
		if entry.has("material"):
			entry["font"] = letra_tema("abalone")
			entry["node"].add_theme_font_override("font", entry["font"])
	resized.connect(_encaixar)
	_encaixar()


var subida := 0.0                          # deslocamento da animacao de abrir (px do desenho)
func _encaixar() -> void:
	if palco == null:
		return
	var area := size
	if area.x <= 0.0 or area.y <= 0.0:
		area = get_viewport_rect().size
	var s := minf(area.x / BASE.x, area.y / BASE.y)
	if s <= 0.0:
		s = 1.0
	palco.scale = Vector2(s, s)
	palco.position = ((area - BASE * s) / 2.0).floor() + Vector2(0, subida * s)


func indice_aba(id: String) -> int:
	id = ALIAS_ABAS.get(id, id)
	for i in ABAS.size():
		if ABAS[i]["id"] == id:
			return i
	return 0


func abrir(id: String = "jogar") -> void:
	aba = indice_aba(id)
	foco_abas = true
	cursor = 0
	eixo = Vector2i.ZERO
	assinatura = ""
	visible = true
	_encaixar()
	atualizar()
	cursor = _proxima(-1, 1)
	atualizar()
	if efeitos_reduzidos:
		modulate.a = 1.0
		subida = 0.0
		return
	modulate.a = 0.0
	subida = 14.0
	var tw := create_tween().set_parallel(true).set_trans(Tween.TRANS_CUBIC).set_ease(Tween.EASE_OUT)
	tw.tween_property(self, "modulate:a", 1.0, 0.22)
	tw.tween_property(self, "subida", 0.0, 0.28)


func fechar() -> void:
	visible = false
	inicio = false
	na_casa = false


# Abre o menu inicial, também usado sobre a partida pausada.
func abrir_inicio() -> void:
	play_screen=false
	host._play_reset()
	abrir("jogar")
	inicio = true
	casa_cursor = 0
	_mostrar_casa(true)


func _mostrar_casa(sim: bool) -> void:
	if sim and (host.converting or host.preparing): return
	if sim:
		play_screen=false
		host._play_reset()
	na_casa = sim
	_carregar_fundo(tema_visual)
	casa.visible = sim
	paginas.visible = not sim
	concha_grande.visible = not sim
	atualizar()


# Vai da casa para uma aba do menu (por id).
func ir_aba(id: String) -> void:
	if id=="jogar":
		abrir_jogar()
		return
	play_screen=false
	host._play_reset()
	if host.has_method("_aba_alias"): host._aba_alias(id)
	id = ALIAS_ABAS.get(id, id)
	for i in ABAS.size():
		if ABAS[i]["id"] == id:
			aba = i
	foco_abas = true
	cursor = -1
	lista_scroll.scroll_vertical = 0
	_mostrar_casa(false)
	cursor = _proxima(-1, 1)                # sem linha para escolher (ex.: conversao andando): fica -1 e volta sozinho
	atualizar()


func abrir_jogar(reset: bool=true) -> void:
	if reset:
		host._play_reset()
		host._check_play_ready()
	play_screen=true
	aba=indice_aba("jogar")
	foco_abas=false
	cursor=-1
	lista_scroll.scroll_vertical=0
	_mostrar_casa(false)
	cursor=_proxima(-1,1)
	atualizar()

func _casa_count() -> int:
	return CASA.size() if host.has_method("_update_available") and host._update_available() else CASA.size()-1

func _casa_ativar(i: int) -> void:
	if i<0 or i>=_casa_count(): return
	match CASA[i]["id"]:
		"jogar":
			host._home_play()
		"geral":
			ir_aba(CASA[i]["id"])
		"hd_world":
			host._home_hd_world()
		"chamado":
			host._menu_ativar("chamado_abrir")
		"sair":
			host._menu_ativar("sair")
		"update_download":
			host._menu_ativar("update_download")


func _clique_casa(e: InputEvent, i: int) -> void:
	if e is InputEventMouseMotion and casa_cursor != i:
		casa_cursor = i
		atualizar()
	elif e is InputEventMouseButton and e.pressed and e.button_index == MOUSE_BUTTON_LEFT:
		casa_cursor = i
		accept_event()
		_casa_ativar(i)


# Tela inicial: uma lista vertical sobre um único painel translúcido.
func _painel(pai: Control, r: Rect2, opacidade: float) -> Panel:
	var painel := Panel.new()
	painel.position = r.position
	painel.size = r.size
	painel.mouse_filter = Control.MOUSE_FILTER_IGNORE
	var st := _caixa(Color(FUNDO_ESCURO, opacidade), Color(AZUL_VIVO, 0.30), 1)
	st.set_corner_radius_all(3)
	st.shadow_color = Color(0, 0, 0, 0.28)
	st.shadow_size = 10
	painel.add_theme_stylebox_override("panel", st)
	pai.add_child(painel)
	painel.draw.connect(func():
		if tema_visual == "madreperola":
			Madre.draw_frame(painel, Rect2(Vector2.ZERO, painel.size))
		elif tema_visual == "timeegg":
			_moldura_egg(painel, painel.size))
	return painel

func definir_cena_visivel(ativa: bool) -> void:
	cena_visivel = ativa
	# DEV09: com a partida pausada por baixo, um véu firme (o jogo fica de fundo, calmo): os painéis do Abalone não
	# ficam transparentes por cima das janelas do jogo (antes 0.18/0.14: as duas interfaces se misturavam).
	base_fundo.color = Color(D.OBSIDIAN if tema_visual == "rebirth" else CL_FUNDO if tema_visual == "madreperola" else (EGG_NOITE if tema_visual == "timeegg" else FUNDO_ESCURO), 0.86 if ativa else 1.0)
	fundo.modulate.a = 0.55 if ativa else 1.0
	luzes.visible = not ativa and not efeitos_reduzidos and not Temas.com_design(tema_visual)
	if concha != null:
		concha.visible = not ativa and not fundo_img.visible
	if casa_hero != null:
		casa_hero.visible = not ativa and not fundo_img.visible
	if estudio_logo != null:
		estudio_logo.visible = not ativa
	rebirth_emblema()

# Rebirth: a arte da tela inicial, ou, sem ela, as figuras dos personagens, ou o emblema. Com a partida pausada, a cena do jogo.
func rebirth_emblema() -> void:
	if tema_visual != "rebirth" or concha == null or casa_hero == null: return
	fundo_img.visible = fundo_img.texture != null and not cena_visivel
	if rodape != null: rodape.visible = false              # o cenário tem o rodapé dele
	var livre: bool = not cena_visivel and fundo_img.texture == null and not inicio_rebirth.com_elenco()
	concha.visible = livre
	casa_hero.visible = livre

func _montar_casa() -> void:
	casa = Control.new()
	casa.size = BASE
	casa.mouse_filter = Control.MOUSE_FILTER_IGNORE
	casa.visible = false
	palco.add_child(casa)
	casa_sombra = TextureRect.new()               # Abalone: a sombra ao pé da arte, no lugar dos painéis
	var gs := Gradient.new()
	gs.offsets = PackedFloat32Array([0.0, 0.55, 1.0])
	gs.colors = PackedColorArray([Color(FUNDO_ESCURO, 0.0), Color(FUNDO_ESCURO, 0.72), Color(FUNDO_ESCURO, 0.94)])
	var ts := GradientTexture2D.new()
	ts.gradient = gs
	ts.fill_to = Vector2(0.0, 1.0)
	ts.width = 4
	ts.height = 128
	casa_sombra.texture = ts
	casa_sombra.expand_mode = TextureRect.EXPAND_IGNORE_SIZE
	casa_sombra.position = Vector2(-640, 360)
	casa_sombra.size = Vector2(BASE.x + 1280, 308)
	casa_sombra.mouse_filter = Control.MOUSE_FILTER_IGNORE
	casa.add_child(casa_sombra)
	casa_nome = _titulo_arco(Nome.NOME.to_upper(), 34, 3)
	casa_nome.position = Vector2(60, 32)
	casa.add_child(casa_nome)
	casa_modo = _rotulo("", 15, OURO, 1)
	casa_modo.position = Vector2(64, 82)
	casa.add_child(casa_modo)
	# Assinatura do estúdio: recurso próprio, sem tocar na identidade do jogo.
	estudio_logo = TextureRect.new()
	estudio_logo.name = "CapivaraEletricaLogo"
	# The portable Linux kit uses a loose project: do not require an editor import.
	var logo_path := "res://branding/capivara-eletrica-dark.png"
	var logo_image := Image.new()
	if FileAccess.file_exists(logo_path) and logo_image.load_png_from_buffer(FileAccess.get_file_as_bytes(logo_path)) == OK:
		estudio_logo.texture = ImageTexture.create_from_image(logo_image)
	elif ResourceLoader.exists(logo_path, "Texture2D"):
		estudio_logo.texture = load(logo_path) as Texture2D
	estudio_logo.expand_mode = TextureRect.EXPAND_IGNORE_SIZE
	estudio_logo.stretch_mode = TextureRect.STRETCH_KEEP_ASPECT_CENTERED
	estudio_logo.mouse_filter = Control.MOUSE_FILTER_IGNORE
	estudio_logo.position = Vector2(1012, 30)
	estudio_logo.size = Vector2(228, 120)
	estudio_logo.visible = not cena_visivel
	casa.add_child(estudio_logo)
	casa_coluna = _painel(casa, Rect2(0, 120, 372, 390), 0.70)          # 22/12: mesma coluna da esquerda dos ajustes (estilo Octopath)
	casa_secao = _rotulo("MENU PRINCIPAL", 13, TURQ, 2)
	casa_secao.position = Vector2(34, 144)
	casa.add_child(casa_secao)
	for i in CASA.size():
		var cx := PanelContainer.new()
		cx.position = Vector2(0, 186 + i * 53)
		cx.custom_minimum_size = Vector2(372, 56)
		var st := _caixa(Color.TRANSPARENT, Color.TRANSPARENT, 0)
		st.content_margin_top = 4
		st.content_margin_bottom = 4
		cx.add_theme_stylebox_override("panel", st)
		var hb := HBoxContainer.new()
		hb.mouse_filter = Control.MOUSE_FILTER_IGNORE
		hb.add_theme_constant_override("separation", 15)
		var ic := Icone.new()
		ic.tipo = CASA[i]["icone"]
		ic.cor = AZUL
		ic.custom_minimum_size = Vector2(23, 23)
		ic.size_flags_vertical = Control.SIZE_SHRINK_CENTER
		ic.mouse_filter = Control.MOUSE_FILTER_IGNORE
		hb.add_child(ic)
		var rl := _rotulo(CASA[i]["nome"], 24, TEXTO)
		hb.add_child(rl)
		cx.add_child(hb)
		cx.mouse_filter = Control.MOUSE_FILTER_STOP
		cx.gui_input.connect(_clique_casa.bind(i))
		cx.draw.connect(_desenhar_casa.bind(cx, i))
		casa.add_child(cx)
		casa_nos.append({"caixa": cx, "rotulo": rl, "icone": ic})
	# A cena fica livre à direita durante a pausa; somente a descrição ocupa um painel inferior.
	concha = Concha.new()
	concha.position = Vector2(740, 145)
	concha.size = Vector2(230, 196)
	concha.alfa = 0.62
	concha.largura = 2.0
	concha.mouse_filter = Control.MOUSE_FILTER_IGNORE
	casa.add_child(concha)
	casa_hero = _rotulo("RAINBOW SHELL", 37, TEXTO, 7)
	casa_hero.position = Vector2(620, 345)
	casa_hero.size = Vector2(470, 65)
	casa_hero.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	casa.add_child(casa_hero)
	casa_quadro = _painel(casa, Rect2(414, 470, 826, 184), 0.76)
	casa_titulo = _rotulo("", 26, TEXTO)
	casa_titulo.position = Vector2(440, 488)
	casa.add_child(casa_titulo)
	casa_desc = _rotulo("", 18, AZUL)
	casa_desc.position = Vector2(440, 529)
	casa_desc.custom_minimum_size = Vector2(770, 0)
	casa_desc.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	casa.add_child(casa_desc)
	casa_pend = _rotulo("", 15, OURO)
	casa_pend.position = Vector2(440, 587)
	casa_pend.custom_minimum_size = Vector2(770, 0)
	casa_pend.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	casa_pend.max_lines_visible = 2
	casa.add_child(casa_pend)
	casa_credito = _rotulo("Produção · Capivara Elétrica", 13, AZUL)
	casa_credito.position = Vector2(440, 630)
	casa.add_child(casa_credito)
	casa_canal = _rotulo("@CapivaraEletricaLab", 13, AZUL)
	casa_canal.position = Vector2(1010, 630)
	casa.add_child(casa_canal)
	casa.add_child(_dicas([["↑ ↓", "escolher"], ["Enter · A", "confirmar"], ["Home", "jogo / menu"]]))

## A letra de título das duas interfaces de 27/12, com o mesmo espaço do título antigo.
static var _letras := {}
static func letra_tema(tema: String) -> Font:
	if not _letras.has(tema):
		var fv := FontVariation.new()
		fv.base_font = load(Egg.FONTE_TITULO if tema == "timeegg" else Laca.FONTE_TITULO)
		fv.spacing_glyph = 2
		_letras[tema] = fv
	return _letras[tema]



## Abalone: onde começa e que largura tem cada opção da linha. Passo fixo; se a letra maior ou uma opção a mais
## não couber nele, as opções seguem a largura de cada texto e dividem a sobra, sem encostar nem sair da tela.
func _casa_faixa() -> Array:
	var n := _casa_count()
	var passo := 232.0 if n < CASA.size() else 200.0
	var larg := []
	var soma := 0.0
	var cabe := true
	for i in casa_nos.size():
		var t: float = casa_nos[i]["rotulo"].get_combined_minimum_size().x
		larg.append(t)
		if i < n:
			soma += t
			cabe = cabe and t + 46.0 <= passo
	var r := []
	var x := 56.0
	var vao := clampf((1180.0 - soma) / maxf(n - 1, 1), 16.0, 72.0)
	for i in casa_nos.size():
		if cabe:
			r.append(Vector2(56.0 + i * passo, passo - 8.0))
		else:
			r.append(Vector2(x, larg[i] + minf(vao, 46.0) - 2.0))
			x += larg[i] + vao
	return r

## A tela inicial tem uma disposição por interface: Madrepérola (e Rebirth) = coluna à esquerda e quadro embaixo;
## Abalone = sem painéis, as opções numa linha ao pé da arte; Time Egg = um só instrumento, com tudo na mesma placa.
func _layout_casa() -> void:
	if casa_nome == null: return
	var ab := tema_visual == "abalone"
	var egg := tema_visual == "timeegg"
	casa_sombra.visible = ab
	veu_abalone.visible = ab and not na_casa
	casa_coluna.visible = not ab
	casa_quadro.visible = not ab and not egg
	casa_secao.visible = not ab
	casa_titulo.visible = not ab
	casa_canal.visible = not egg
	casa_nome.position = Vector2(64, 452) if ab else Vector2(60, 32)
	casa_modo.position = Vector2(67, 502) if ab else Vector2(64, 82)
	casa_coluna.position = Vector2(56, 126) if egg else Vector2(0, 120)
	casa_coluna.size = Vector2(430, 528) if egg else Vector2(372, 390)
	casa_secao.position = Vector2(88, 150) if egg else Vector2(34, 144)
	var faixa := _casa_faixa() if ab else []
	for i in casa_nos.size():
		var cx: PanelContainer = casa_nos[i]["caixa"]
		var hb: HBoxContainer = cx.get_child(0)
		casa_nos[i]["icone"].visible = not ab
		casa_nos[i]["icone"].self_modulate.a = 0.0 if tema_visual == "rebirth" else 1.0   # lá o cenário os desenha
		hb.alignment = BoxContainer.ALIGNMENT_BEGIN
		if ab:
			cx.position = Vector2(faixa[i].x, 546)
			cx.custom_minimum_size = Vector2(faixa[i].y, 44)
		elif egg:
			cx.position = Vector2(76, 182 + i * 41)
			cx.custom_minimum_size = Vector2(390, 40)
		else:
			cx.position = Vector2(0, 186 + i * 53)
			cx.custom_minimum_size = Vector2(372, 50)
		cx.size = cx.custom_minimum_size
	var x := 68.0 if ab else (92.0 if egg else 440.0)
	var w := 1000.0 if ab else (358.0 if egg else 770.0)
	casa_titulo.position = Vector2(x, 432 if egg else 488)
	casa_desc.position = Vector2(x, 600 if ab else (470 if egg else 529))
	casa_pend.position = Vector2(x, 630 if ab else (558 if egg else 587))
	for l in [casa_desc, casa_pend]:
		l.custom_minimum_size = Vector2(w, 0)
		l.size.x = w
	casa_credito.position = Vector2(x if not ab else 1000.0, 616 if egg else (608 if ab else 630))
	casa_canal.position = Vector2(1000, 630) if ab else Vector2(1010, 630)
	casa_coluna.queue_redraw()


func _desenhar_casa(cx: Control, i: int) -> void:
	if tema_visual == "rebirth":
		return                                 # o feixe e o ícone são do cenário (rebirth/inicio.gd)
	if casa_cursor == i:
		_filete(cx, 4.0)
		if tema_visual in ["abalone", "timeegg"]: return
		var h := cx.size.y
		cx.draw_colored_polygon(PackedVector2Array([Vector2(cx.size.x, h * 0.5 - 12), Vector2(cx.size.x + 14, h * 0.5), Vector2(cx.size.x, h * 0.5 + 12)]), _tema_cor(TURQ))

# Time Egg: o mesmo aro de latão das janelas do jogo.
func _moldura_egg(c: CanvasItem, tam: Vector2) -> void:
	Egg.moldura(c, tam)


func _filete(cx: Control, largura: float) -> void:
	if tema_visual == "timeegg":
		Egg.painel(cx, Rect2(Vector2(4, 0), cx.size - Vector2(8, 0)), 4, 1.0, 720.0 / 224.0)
		return
	if Temas.com_design(tema_visual):
		D.draw_frame(cx, Rect2(Vector2.ZERO, cx.size), true)
		if cx.size.y > 12.0:
			cx.draw_line(Vector2(3,6),Vector2(3,cx.size.y-6),D.sheen(fase,efeitos_reduzidos),2.0,true)
		return
	# Abalone: um traço de ouro ao pé da linha, que se apaga para a direita
	var y := cx.size.y - 1.0
	cx.draw_polygon(PackedVector2Array([Vector2(0, 0), Vector2(cx.size.x, 0), cx.size, Vector2(0, cx.size.y)]), PackedColorArray([Color(TURQ, 0.05 * largura), Color(TURQ, 0), Color(TURQ, 0), Color(TURQ, 0.05 * largura)]))
	cx.draw_polyline_colors(PackedVector2Array([Vector2(0, y), Vector2(cx.size.x * 0.55, y), Vector2(cx.size.x, y)]), PackedColorArray([TURQ, Color(TURQ, 0.7), Color(TURQ, 0)]), 2.0, true)


func _dicas(lista_dicas: Array) -> HBoxContainer:
	var dicas := HBoxContainer.new()
	dicas.position = Vector2(40, 678)
	dicas.add_theme_constant_override("separation", 6)
	for d in lista_dicas:
		var tecla := PanelContainer.new()
		var st := _caixa(Color.TRANSPARENT, Color.TRANSPARENT, 0)
		st.set_corner_radius_all(6)
		st.content_margin_left = 2
		st.content_margin_right = 2
		st.content_margin_top = 1
		st.content_margin_bottom = 1
		tecla.add_theme_stylebox_override("panel", st)
		tecla.add_child(_rotulo(d[0], 14, TEXTO))
		dicas.add_child(tecla)
		dicas.add_child(_rotulo(d[1], 13, AZUL))   # no trailing spaces: the text is the translation key
		var folga := Control.new()
		folga.custom_minimum_size = Vector2(10, 0)
		dicas.add_child(folga)
	return dicas


# ---- navegacao ------------------------------------------------------------------------------------------
func _selecionavel(i: int) -> bool:
	return i >= 0 and i < linhas.size() and linhas[i].get("tipo", "") != "secao" and (play_screen or linhas[i].get("tipo", "") != "info")


# Proxima linha selecionavel a partir de `de` na direcao `dir` (com volta). -1 se nao ha nenhuma.
func _proxima(de: int, dir: int) -> int:
	var n := linhas.size()
	for k in range(1, n + 1):
		var i := ((de + dir * k) % n + n) % n
		if _selecionavel(i):
			return i
	return -1


func _mudar_aba(dir: int) -> void:
	host._video_cancel_candidate()
	aba = 1 + posmod(aba - 1 + dir, ABAS.size()-1)
	cursor = -1
	atualizar()
	cursor = _proxima(-1, 1)


func acao(a: String) -> void:
	if na_casa:
		var count := _casa_count()
		if casa_cursor>=count: casa_cursor=0
		match a:
			"up", "down", "left", "right":
				casa_cursor = (casa_cursor + (-1 if a in ["up", "left"] else 1) + count) % count
			"aba_esq":
				casa_cursor = (casa_cursor - 1 + count) % count
			"aba_dir":
				casa_cursor = (casa_cursor + 1) % count
			"accept":
				_casa_ativar(casa_cursor)
			"cancel":
				if host._game_running():
					host._menu_fechar()
			"start":
				_casa_ativar(0)
		if visible:
			atualizar()
		return
	if play_screen:
		if host.converting or host.preparing: return
		match a:
			"left", "right":
				if _selecionavel(cursor) and linhas[cursor].get("tipo", "") == "escolha": host._menu_mudar(linhas[cursor]["id"], -1 if a=="left" else 1)
			"up", "down": cursor=_proxima(cursor,-1 if a=="up" else 1)
			"accept":
				if _selecionavel(cursor):
					if linhas[cursor].get("tipo", "")=="escolha": host._menu_mudar(linhas[cursor]["id"],1)
					elif linhas[cursor].get("tipo", "")!="info": host._menu_ativar(linhas[cursor]["id"])
			"cancel":
				if host._play_back():
					cursor=-1
					host._msg("Seleção anterior.")
				else: _mostrar_casa(true); return
		if visible: atualizar()
		return
	var lin: Dictionary = linhas[cursor] if _selecionavel(cursor) else {}
	match a:
		"aba_esq":
			_mudar_aba(-1)                       # 22/12: Q/E e LB/RB trocam de aba tambem com o cursor na direita
		"aba_dir":
			_mudar_aba(1)
		"up", "down":
			var d := -1 if a == "up" else 1
			var horiz := tema_visual == "timeegg"        # Time Egg: abas no alto; Baixo entra na folha e Cima na primeira linha volta
			if foco_abas:
				if not horiz:
					_mudar_aba(d)
				elif d > 0 and _proxima(-1, 1) >= 0:
					foco_abas = false
					cursor = _proxima(-1, 1)
			elif cursor >= 0:
				if horiz and d < 0 and cursor == _proxima(-1, 1):
					foco_abas = true
				else:
					cursor = _proxima(cursor, d)
		"left", "right":
			var d := -1 if a == "left" else 1
			if foco_abas:
				if tema_visual == "timeegg":
					_mudar_aba(d)
				elif d > 0 and _proxima(-1, 1) >= 0:         # 22/12: Direita entra na lista de itens (como o Octopath)
					foco_abas = false
					cursor = _proxima(-1, 1)
			elif lin.get("tipo", "") in ["escolha", "estado"]:
				host._menu_mudar(lin["id"], d)
			elif d < 0 and tema_visual != "timeegg":
				host._video_cancel_candidate()          # Esquerda numa linha sem valor volta para as opcoes
				foco_abas = true
		"accept":
			if foco_abas:
				if _proxima(-1, 1) >= 0:
					foco_abas = false
					cursor = _proxima(-1, 1)
			elif lin.get("id", "") == "video_style":
				host._video_apply_candidate()
			elif lin.get("tipo", "") == "escolha":
				host._menu_mudar(lin["id"], 1)
			elif lin.get("tipo", "") in ["acao", "estado"]:
				host._menu_ativar(lin["id"])
		"cancel":
			host._video_cancel_candidate()
			if foco_abas:
				if inicio:
					_mostrar_casa(true)      # tela inicial: B nas abas volta para a casa (o jogo ainda nao comecou)
					return
				host._menu_fechar()
			else:
				foco_abas = true
		"start":
			if host._game_running(): host._menu_ativar("continuar")
	if visible:
		atualizar()


# Teclado e controle. Devolve true se tratou o evento (o mouse fica com os proprios nos).
func entrada(e: InputEvent) -> bool:
	var a := ""
	if e is InputEventKey and e.pressed:
		match e.physical_keycode:
			KEY_UP: a = "up"
			KEY_DOWN: a = "down"
			KEY_LEFT: a = "left"
			KEY_RIGHT: a = "right"
			KEY_Q, KEY_PAGEUP: a = "aba_esq" if not e.echo else ""
			KEY_E, KEY_PAGEDOWN, KEY_TAB: a = "aba_dir" if not e.echo else ""
			KEY_ENTER, KEY_KP_ENTER, KEY_SPACE, KEY_Z: a = "accept" if not e.echo else ""   # Z/X: o A/B do teclado no jogo
			KEY_ESCAPE, KEY_BACKSPACE, KEY_X: a = "cancel" if not e.echo else ""
	elif e is InputEventJoypadButton and e.pressed:
		match e.button_index:
			JOY_BUTTON_DPAD_UP: a = "up"
			JOY_BUTTON_DPAD_DOWN: a = "down"
			JOY_BUTTON_DPAD_LEFT: a = "left"
			JOY_BUTTON_DPAD_RIGHT: a = "right"
			JOY_BUTTON_LEFT_SHOULDER: a = "aba_esq"
			JOY_BUTTON_RIGHT_SHOULDER: a = "aba_dir"
			JOY_BUTTON_A: a = "accept"
			JOY_BUTTON_B: a = "cancel"
			JOY_BUTTON_START: a = "start"
			JOY_BUTTON_GUIDE: a = "fechar"
	elif e is InputEventJoypadMotion and (e.axis == JOY_AXIS_LEFT_X or e.axis == JOY_AXIS_LEFT_Y):
		var d := 0 if absf(e.axis_value) < 0.6 else (1 if e.axis_value > 0 else -1)
		if e.axis == JOY_AXIS_LEFT_X:
			if d != eixo.x and d != 0:
				a = "right" if d > 0 else "left"
			eixo.x = d
		else:
			if d != eixo.y and d != 0:
				a = "down" if d > 0 else "up"
			eixo.y = d
	if a == "":
		return false
	if a == "fechar":
		host._menu_fechar()
		return true
	acao(a)
	return true


func _clique_aba(e: InputEvent, i: int) -> void:
	if e is InputEventMouseButton and e.pressed and e.button_index == MOUSE_BUTTON_LEFT:
		host._video_cancel_candidate()
		aba = i
		atualizar()
		foco_abas = true
		cursor = _proxima(-1, 1)
		atualizar()
		accept_event()


func _clique_linha(e: InputEvent, i: int) -> void:
	if not _selecionavel(i):
		return
	if e is InputEventMouseMotion and not foco_abas and cursor != i:
		cursor = i
		atualizar()
	elif e is InputEventMouseButton and e.pressed:
		cursor = i
		foco_abas = false
		match e.button_index:
			MOUSE_BUTTON_LEFT: acao("accept")
			MOUSE_BUTTON_RIGHT: acao("left")
			MOUSE_BUTTON_WHEEL_DOWN, MOUSE_BUTTON_WHEEL_UP:
				return
		accept_event()


# ---- desenho --------------------------------------------------------------------------------------------
func atualizar() -> void:
	_layout_casa()
	if na_casa:
		var count := _casa_count()
		if casa_cursor>=count: casa_cursor=0
		for i in casa_nos.size():
			var no: Dictionary = casa_nos[i]
			no["caixa"].visible=i<count
			var sel := i == casa_cursor
			var st := _caixa(Color(TURQ, 0.22) if sel and not tema_visual in ["abalone", "timeegg"] else Color.TRANSPARENT, Color.TRANSPARENT, 0)
			st.content_margin_top = 4
			st.content_margin_bottom = 4
			no["caixa"].add_theme_stylebox_override("panel", st)
			no["caixa"].queue_redraw()
			no["rotulo"].add_theme_color_override("font_color", TEXTO if sel else AZUL)
			no["icone"].cor = TURQ if sel else AZUL
			no["icone"].sel = sel
			no["icone"].queue_redraw()
		casa_nos[0]["rotulo"].text = "Retomar partida" if host._game_running() else "Jogar"
		casa_nos[4]["rotulo"].text = "Sair da partida" if host._game_running() else "Sair"
		casa_nos[5]["rotulo"].text = tr("Baixar atualização")
		casa_titulo.text = casa_nos[casa_cursor]["rotulo"].text
		casa_desc.text = "Volte à partida aberta sem reiniciar." if casa_cursor == 0 and host._game_running() else ("Encerre somente após confirmar; salve antes de sair." if casa_cursor==4 and host._game_running() else CASA[casa_cursor]["desc"])
		if casa_cursor==5: casa_desc.text=host._update_description()
		casa_modo.text = tr(host._menu_modo_texto()).to_upper()
		casa_pend.text = host._menu_pendente()
		situacao.text = host._menu_situacao()
		_tema_dinamico(casa_nos)
		return
	left_panel.position.x=40 if play_screen else 0
	left_panel.size.x=580 if play_screen else 372
	if play_screen:
		right_panel.position = Vector2(634, 120)
		right_panel.size = Vector2(606, 534)
		left_panel.visible = true
	detalhe_caixa.visible=not play_screen
	detalhe.visible=not play_screen
	category_label.visible=not play_screen
	for i in abas_nos.size(): abas_nos[i]["caixa"].visible=not play_screen and i!=0
	page_hints.visible=not play_screen
	play_hints.visible=play_screen
	play_preview.visible=false
	play_panel.visible=play_screen
	play_heading.visible=play_screen
	play_context.visible=play_screen
	if play_screen:
		lista_scroll.position=Vector2(54,181)
		lista_scroll.size.x=550
		if tema_visual == "rebirth":                       # as opções na coluna do menu, com o ícone à esquerda da letra
			lista_scroll.position.x = 14
			lista_scroll.size.x = 600
	var coluna: bool = play_screen and tema_visual == "rebirth"
	desc.visible = not coluna
	category_label.text = tr("Jogar").to_upper() if coluna else "CATEGORIAS"
	if coluna: category_label.visible = true
	if not play_screen:
		_layout_tema()
	linhas = host._menu_linhas(ABAS[aba]["id"])
	var ids: String = ABAS[aba]["id"] + ("/layout3" if play_screen else "") + ":" + ",".join(linhas.map(func(l): return l["id"]))
	if ids != assinatura:
		var trocou_aba: bool = assinatura.get_slice(":", 0) != ABAS[aba]["id"]
		assinatura = ids
		_refazer_linhas(trocou_aba)
		if play_screen: cursor=-1
	if cursor >= linhas.size() or (cursor >= 0 and not _selecionavel(cursor)) or cursor < 0:
		cursor = _proxima(-1, 1)            # linhas mudaram (ex.: a conversao terminou): vai para a 1a que da para escolher
	for i in abas_nos.size():
		var no: Dictionary = abas_nos[i]
		var sel := i == aba
		no["caixa"].add_theme_stylebox_override("panel", estilo_aba_sel if sel else _estilo_aba(false))
		no["rotulo"].add_theme_color_override("font_color", TEXTO if sel else AZUL)
		no["icone"].cor = TURQ if sel else AZUL
		no["icone"].sel = sel
		no["icone"].queue_redraw()
		no["caixa"].queue_redraw()
	for i in linhas_nos.size():
		var l: Dictionary = linhas[i]
		var no: Dictionary = linhas_nos[i]
		var sel := i == cursor and not foco_abas
		var tipo: String = l.get("tipo", "")
		no["caixa"].add_theme_stylebox_override("panel", estilo_sel if sel else _estilo_linha(tipo))
		no["nome"].text = l["nome"]
		no["nome"].add_theme_color_override("font_color", TURQ if tipo == "secao" else (TEXTO if tipo != "info" else AZUL))
		var v: String = l.get("valor", "")
		if tipo == "escolha" or tipo == "estado":
			v = "<   " + v + "   >"
		elif tipo == "acao" and v == "":
			v = "›"
		no["valor"].text = v
		no["descricao"].text = l.get("desc", "")
		no["descricao"].visible = false        # 22/12: a descricao agora aparece so da opcao escolhida, na caixa do pe do painel
		# 8 a menos que a lista: a barra de rolagem cabe dentro dela. Com a largura toda, a barra a empurrava para fora e a
		# medida errada ficava até o tema trocar.
		no["caixa"].custom_minimum_size.x=0 if play_screen else (1112 if tema_visual == "timeegg" else 792)
		no["valor"].custom_minimum_size.x=(210 if coluna else 170) if play_screen else (420 if tema_visual == "timeegg" else 300)
		no["descricao"].add_theme_font_size_override("font_size", roundi(15 * escala_texto))
		no["descricao"].add_theme_color_override("font_color", _tema_cor(AZUL))
		no["valor"].add_theme_color_override("font_color", TURQ if tipo != "info" else TEXTO)
		no["caixa"].queue_redraw()
	var compacto := linhas.size() > 5
	lista.add_theme_constant_override("separation", 4 if compacto else 10)
	for no in linhas_nos:
		var st: StyleBoxFlat = no["caixa"].get_theme_stylebox("panel").duplicate()
		st.content_margin_top = 5 if (compacto or not play_screen) else 11
		st.content_margin_bottom = 5 if (compacto or not play_screen) else 11
		if coluna: st.content_margin_left = 46
		no["caixa"].add_theme_stylebox_override("panel", st)
		for k in ["nome", "valor"]:
			no[k].add_theme_font_size_override("font_size", roundi((18 if (compacto or not play_screen) else 21) * escala_texto))
	for i in linhas_nos.size():             # 21/12: título de grupo dentro da aba (tipo "secao"): letra menor, cor de destaque
		if linhas[i].get("tipo", "") == "secao":
			var sec: StyleBoxFlat = _caixa(Color(0, 0, 0, 0.45), Color.TRANSPARENT, 0)      # faixa escura de grupo, como "Attributes" no Octopath
			sec.content_margin_top = 3
			sec.content_margin_bottom = 3
			linhas_nos[i]["caixa"].add_theme_stylebox_override("panel", sec)
			linhas_nos[i]["nome"].add_theme_font_size_override("font_size", roundi(14 * escala_texto))
			linhas_nos[i]["nome"].text = String(linhas[i]["nome"]).to_upper()
	for i in linhas_nos.size():             # linha "grande" (ex.: JOGAR no fim da importacao): letra maior e caixa turquesa
		if linhas[i].get("grande", false):
			var g: StyleBoxFlat = estilo_sel.duplicate() if (i == cursor and not foco_abas) else _caixa(Color.TRANSPARENT, Color.TRANSPARENT, 0)
			g.content_margin_top = 16
			g.content_margin_bottom = 16
			linhas_nos[i]["caixa"].add_theme_stylebox_override("panel", g)
			linhas_nos[i]["nome"].add_theme_font_size_override("font_size", roundi(28 * escala_texto))
			linhas_nos[i]["nome"].add_theme_color_override("font_color", TEXTO)
	var show_preview: bool = not foco_abas and cursor >= 0 and linhas[cursor].get("id", "") == "video_style"
	var tx: Texture2D = host._menu_previa("video_style") if show_preview else null
	lista_scroll.size.y=144 if tx!=null else (372 if play_screen else (306 if tema_visual == "timeegg" else 350))   # DEV08: the play list stops above the status line
	previa.position=Vector2(500,338)
	previa_img.custom_minimum_size=Vector2(582,226)
	previa.visible = tx != null
	previa_img.texture = tx
	var mat: Material = host._menu_previa_mat(linhas[cursor]["id"]) if (tx != null) else null
	previa_img.material = mat
	previa_img.texture_filter = host._video_preview_filter() if tx != null else CanvasItem.TEXTURE_FILTER_NEAREST
	concha_grande.visible = false
	if foco_abas or cursor < 0:
		desc.text = tr(ABAS[aba]["desc"]) + "  ·  " + tr("A: entrar")
	else:
		desc.text = "← →: troca o filtro na hora (MMPX: A aplica, B cancela)" if show_preview else tr(ABAS[aba]["nome"]) + "  /  " + tr("← → para alterar" if linhas[cursor].get("tipo", "") == "escolha" else "Enter ou A para confirmar")
	if play_screen:
		desc.text="A: selecionar  ·  B: voltar"
		var selected: Dictionary=linhas[cursor] if cursor>=0 and cursor<linhas.size() else {}
		play_heading.text=selected.get("nome","Jogar")
		play_context.text=selected.get("desc","Selecione uma opção.")
		var live: Texture2D=host.embed_texture if selected.get("id", "")=="continuar" and host._game_running() else null
		var selected_id := String(selected.get("id", ""))
		if selected_id.begins_with("native_slot:") and host.has_method("_native_slot_preview"):
			live=host._native_slot_preview(int(selected_id.trim_prefix("native_slot:")))
			if live==null: play_context.text += "\n"+tr("Sem captura vinculada a este slot.")
		if selected_id.begins_with("pause_slot:") and host.has_method("_estado_previa_textura"):
			live=host._estado_previa_textura(int(selected_id.trim_prefix("pause_slot:")))
		if selected_id=="load_state" and host.has_method("_estado_latest"):
			var latest: Dictionary=host._estado_latest()
			if not latest.is_empty(): live=host._estado_previa_textura(int(latest["slot"]))
		play_preview.texture=live
		play_preview.visible=live!=null
		play_context.position.y=468 if live!=null else 290
		var altura := 174.0 if live!=null else 260.0
		play_preview.position.y=288
		play_preview.size.y=168
		if coluna and live!=null:                          # o título ocupa uma linha: a imagem sobe e sobra lugar para o texto
			play_preview.position.y=252
			play_context.position.y=432
			altura = 205.0
		_caber(play_context, altura)
	if play_screen: pendente.position=Vector2(64,556)
	pendente.max_lines_visible=2   # DEV08: long statuses were cut on the play screen
	if play_screen:
		pendente.custom_minimum_size.x=530
		pendente.size.x=530
	if foco_abas or cursor < 0:
		detalhe.text = tr(ABAS[aba]["desc"])
	else:
		detalhe.text = String(linhas[cursor].get("desc", ""))
	pendente.text = host._menu_pendente()
	pendente.tooltip_text = pendente.text
	situacao.text = host._menu_situacao()
	_tema_dinamico(abas_nos)
	_tema_dinamico(linhas_nos)
	if cursor >= 0 and cursor < linhas_nos.size() and not foco_abas:
		call_deferred("_garantir_visivel", linhas_nos[cursor]["caixa"].get_instance_id())


# Disposicao dos ajustes: Abalone e Madrepérola = opcoes a esquerda e itens a direita (Octopath);
# Time Egg = abas na horizontal no alto e uma unica folha larga embaixo (como o mostrador de um astrolabio).
func _layout_tema() -> void:
	var egg := tema_visual == "timeegg"
	var ab := tema_visual == "abalone"
	left_panel.self_modulate.a = 0.0 if ab else 1.0
	right_panel.self_modulate.a = 0.0 if ab else 1.0
	var n := abas_nos.size() - 1
	var larguras := PackedFloat32Array()
	var soma := 0.0
	for i in range(1, abas_nos.size()):
		var r0: Label = abas_nos[i]["rotulo"]
		var l := r0.get_theme_font("font").get_string_size(tr(r0.text), HORIZONTAL_ALIGNMENT_LEFT, -1, roundi(14 * escala_texto)).x
		larguras.append(l)
		soma += l
	var folga := maxf((1160.0 - soma) / n, 0.0)
	var x_aba := 60.0
	for i in range(1, abas_nos.size()):
		var cx: PanelContainer = abas_nos[i]["caixa"]
		var rl: Label = abas_nos[i]["rotulo"]
		var ic: Control = abas_nos[i]["icone"]
		var hb: HBoxContainer = cx.get_child(0)
		if egg:
			var w := folga + larguras[i - 1]             # cada aba do tamanho da sua palavra: a escolhida não cobre a vizinha
			cx.position = Vector2(x_aba, 104)
			x_aba += w
			cx.custom_minimum_size = Vector2(w, 34)
			cx.size = Vector2(w, 34)
			ic.visible = false
			hb.alignment = BoxContainer.ALIGNMENT_CENTER
			rl.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
			rl.add_theme_font_size_override("font_size", roundi(14 * escala_texto))
		else:
			cx.position = Vector2(0, 164 + (i - 1) * 39)
			cx.custom_minimum_size = Vector2(372, 39)
			ic.visible = not ab
			hb.alignment = BoxContainer.ALIGNMENT_BEGIN
			rl.horizontal_alignment = HORIZONTAL_ALIGNMENT_LEFT
			rl.add_theme_font_size_override("font_size", roundi(19 * escala_texto))
	left_panel.visible = not egg
	category_label.visible = not egg
	if egg:
		right_panel.position = Vector2(60, 142)
		right_panel.size = Vector2(1160, 518)
		lista_scroll.position = Vector2(80, 214)
		lista_scroll.size = Vector2(1120, 306)
		desc.position = Vector2(84, 170)
		desc.custom_minimum_size = Vector2(1100, 0)
		pendente.position = Vector2(84, 526)
		pendente.custom_minimum_size = Vector2(1100, 0)
		pendente.size.x = 1100
		detalhe_caixa.position = Vector2(76, 554)
		detalhe_caixa.size = Vector2(1128, 90)
		detalhe.position = Vector2(96, 560)
		detalhe.size = Vector2(1088, 78)
		voltar_botao.position = Vector2(1060, 66)
		voltar_botao.size = Vector2(160, 30)
	else:
		right_panel.position = Vector2(400, 120)
		right_panel.size = Vector2(840, 534)
		lista_scroll.position = Vector2(420, 170)
		lista_scroll.size = Vector2(800, 350)
		desc.position = Vector2(420, 134)
		desc.custom_minimum_size = Vector2(800, 0)
		pendente.position = Vector2(420, 526)
		pendente.custom_minimum_size = Vector2(800, 0)
		pendente.size.x = 800
		detalhe_caixa.position = Vector2(416, 556 if ab else 574)      # Abalone: cabem três linhas dentro da caixa
		detalhe_caixa.size = Vector2(808, 90 if ab else 72)
		detalhe.position = Vector2(436, 562 if ab else 580)
		detalhe.size = Vector2(768, 78 if ab else 60)
		voltar_botao.position = Vector2(30, 606)
		voltar_botao.size = Vector2(300, 34)


func _garantir_visivel(instance_id: int) -> void:
	# Aguarde o Container organizar os novos filhos antes de calcular a rolagem.
	await get_tree().process_frame
	await get_tree().process_frame
	if not is_instance_id_valid(instance_id): return
	var cx := instance_from_id(instance_id) as Control
	if not is_instance_valid(cx) or na_casa or foco_abas or not lista_scroll.is_ancestor_of(cx) or cursor < 0 or cursor >= linhas_nos.size() or linhas_nos[cursor]["caixa"] != cx:
		return
	if cursor == 0:
		lista_scroll.scroll_vertical = 0
	else:
		lista_scroll.ensure_control_visible(cx)

func _refazer_linhas(animar: bool) -> void:
	for no in linhas_nos:
		lista.remove_child(no["caixa"])
		no["caixa"].queue_free()
	linhas_nos = []
	for i in linhas.size():
		var cx := PanelContainer.new()
		cx.custom_minimum_size = Vector2(580, 0)
		var hb := HBoxContainer.new()
		var nm := _rotulo("", 21, TEXTO)
		nm.size_flags_horizontal = Control.SIZE_EXPAND_FILL
		nm.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
		var vl := _rotulo("", 21, TURQ)
		vl.horizontal_alignment = HORIZONTAL_ALIGNMENT_RIGHT
		vl.custom_minimum_size = Vector2(240,0)
		vl.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
		hb.add_child(nm)
		hb.add_child(vl)
		var vb := VBoxContainer.new()
		vb.add_theme_constant_override("separation",4)
		vb.mouse_filter = Control.MOUSE_FILTER_IGNORE
		hb.mouse_filter = Control.MOUSE_FILTER_IGNORE
		vb.add_child(hb)
		var detail := _rotulo("", 15, AZUL)
		detail.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
		detail.size_flags_horizontal = Control.SIZE_EXPAND_FILL
		detail.mouse_filter = Control.MOUSE_FILTER_IGNORE
		vb.add_child(detail)
		cx.add_child(vb)
		cx.mouse_filter = Control.MOUSE_FILTER_STOP
		cx.gui_input.connect(_clique_linha.bind(i))
		cx.draw.connect(_desenhar_linha.bind(cx, i))
		lista.add_child(cx)
		linhas_nos.append({"caixa": cx, "nome": nm, "valor": vl, "descricao": detail})
	if animar and is_inside_tree() and not efeitos_reduzidos:
		lista.modulate.a = 0.0
		var tw := create_tween().set_parallel(true).set_trans(Tween.TRANS_CUBIC).set_ease(Tween.EASE_OUT)
		tw.tween_property(lista, "modulate:a", 1.0, 0.2)


func _process(dt: float) -> void:
	if not visible:
		return
	t += dt
	fase = 0.0 if efeitos_reduzidos else (floorf(fmod(t,8.0)*12.0)/96.0 if Temas.com_design(tema_visual) else fmod(t * 0.12, 1.0))
	_encaixar()
	if not efeitos_reduzidos and not Temas.com_design(tema_visual):
		luzes.t = t
		luzes.queue_redraw()
	if na_casa:
		casa_nos[casa_cursor]["caixa"].queue_redraw()
		concha.fase = fase
		concha.queue_redraw()
		return
	concha_grande.fase = fase
	concha_grande.queue_redraw()
	if cursor >= 0 and cursor < linhas_nos.size():
		linhas_nos[cursor]["caixa"].queue_redraw()
	abas_nos[aba]["caixa"].queue_redraw()


# Um texto mais alto que o lugar dele fica com a letra menor, em vez de sair da caixa.
func _caber(l: Label, altura: float) -> void:
	var f := l.get_theme_font("font")
	var corpo := roundi(19 * escala_texto)
	while corpo > 12:
		var h := f.get_multiline_string_size(tr(l.text), HORIZONTAL_ALIGNMENT_LEFT, 530.0, corpo).y
		if h + h / f.get_height(corpo) * l.get_theme_constant("line_spacing") <= altura: break
		corpo -= 1
	l.add_theme_font_size_override("font_size", corpo)
	l.size = Vector2(530.0, altura)

# Rebirth, tela de Jogar: o ícone de cada opção (os números são os de rebirth/menu.gd).
func icone_de_jogar(id: String) -> int:
	var chave := id.get_slice(":", 0)
	if chave == "play_back": return 9
	if chave == "native_slots": return 6
	if chave in ["load_state", "pause_slot", "native_slot", "srm_commit", "srm_src", "srm_dst"]: return 5
	if "export" in chave: return 10
	if chave.begins_with("srm") or chave.begins_with("rsave") or chave == "importar_rom": return 8
	return 2 if chave.begins_with("new") else 7

# Filete nacarado estático da linha escolhida.
func _desenhar_linha(cx: Control, i: int) -> void:
	if tema_visual == "rebirth":
		if i < linhas.size() and linhas[i].get("tipo", "") == "secao":
			InicioRebirth.grupo(cx)
			return
		if play_screen:                                    # o feixe da escolhida é do cenário (rebirth/inicio.gd)
			if i < linhas.size(): InicioRebirth.opcao(cx, icone_de_jogar(linhas[i]["id"]), i == cursor and not foco_abas, linhas[i].get("tipo", "") == "info")
			return
		InicioRebirth.linha(cx, i == cursor and not foco_abas, i < linhas.size() and linhas[i].get("tipo", "") == "info", 0.5)
		return
	if i == cursor and not foco_abas:
		_filete(cx, 3.0)


# Aba escolhida: filete nacarado à esquerda.
func _desenhar_aba(cx: Control, i: int) -> void:
	if i != aba:
		return
	if tema_visual == "rebirth":
		return                                 # o feixe é do cenário
	if tema_visual == "timeegg":                  # abas no alto: sublinhado ambar com losango no meio
		Egg.painel(cx, Rect2(Vector2(2, 0), cx.size - Vector2(4, 2)), 4, 1.0 if foco_abas else 0.5, 720.0 / 224.0)
		return
	_filete(cx, 4.0 if foco_abas else 2.5)
	if tema_visual == "abalone": return
	var h := cx.size.y
	var seta := PackedVector2Array([Vector2(cx.size.x, h * 0.5 - 11), Vector2(cx.size.x + 14, h * 0.5), Vector2(cx.size.x, h * 0.5 + 11)])
	cx.draw_colored_polygon(seta, _tema_cor(TURQ) if foco_abas else Color(_tema_cor(TURQ), 0.45))


# TE-11: aplica as preferencias de acessibilidade do launcher (chamado pelo host; o main.gd antigo nao chama e fica igual).
# Escala so o texto dos rotulos do proprio menu; titulos com arco-iris (shader) ficam no tamanho original.
func aplicar_acessibilidade(reduzir: bool, escala: float) -> void:
	efeitos_reduzidos = reduzir
	escala_texto = clampf(escala, 1.0, 1.25)
	if luzes != null:
		luzes.visible = not reduzir and not cena_visivel and not Temas.com_design(tema_visual)
	if reduzir:
		fase = 0.0
		modulate.a = 1.0
		subida = 0.0
		if lista != null:
			lista.modulate.a = 1.0
	if palco != null:
		_escalar_rotulos(palco)
	_layout_casa.call_deferred()            # no fim do quadro, quando os textos já têm a medida nova
	assinatura = ""                         # refaz as linhas com o tamanho novo no proximo atualizar()


func _escalar_rotulos(n: Node) -> void:
	for c in n.get_children():
		if c is Label and c.has_meta("tam_base") and c.material == null and not c.has_meta("titulo_tema"):
			c.add_theme_font_size_override("font_size", roundi(int(c.get_meta("tam_base")) * escala_texto))
		_escalar_rotulos(c)


# Theme changes affect only the existing visual nodes. No menu reconstruction or input changes.
func _tema_cor(c: Color) -> Color:
	if tema_visual == "rebirth":
		var opaque := Color(c, 1.0)
		var mapped: Color = {FUNDO_ESCURO:D.OBSIDIAN, MAR:D.ABYSS, VIOLETA:D.VIOLET, TURQ:D.GOLD, AZUL_VIVO:D.BRONZE, MAGENTA:D.VIOLET, OURO:D.GOLD, TEXTO:D.PEARL, AZUL:D.SILVER, Color("172936"):D.ABYSS}.get(opaque, opaque)
		return Color(mapped, c.a)
	if tema_visual == "timeegg":
		var o := Color(c, 1.0)
		var m: Color = {FUNDO_ESCURO:EGG_NOITE, MAR:EGG_MAR, VIOLETA:EGG_VIOLETA, TURQ:EGG_AMBAR, AZUL_VIVO:EGG_CEU, MAGENTA:EGG_OURO, OURO:EGG_OURO, TEXTO:EGG_TEXTO, AZUL:EGG_AZUL, Color("172936"):EGG_MAR}.get(o, o)
		return Color(m, c.a)
	if tema_visual != "madreperola":
		return c
	var opaque := Color(c, 1.0)
	var mapped: Color = {FUNDO_ESCURO:CL_FUNDO, MAR:CL_FUNDO, VIOLETA:CL_FUNDO, TURQ:CL_BRONZE, AZUL_VIVO:CL_CEU, MAGENTA:CL_BRONZE, OURO:CL_BRONZE, TEXTO:CL_TEXTO, AZUL:CL_SUAVE, Color("172936"):CL_FUNDO}.get(opaque, opaque)
	return Color(mapped, c.a)

func _tema_caixa(original: StyleBoxFlat) -> StyleBoxFlat:
	if tema_visual == "rebirth":
		return _rebirth_caixa(original)
	if tema_visual == "timeegg":
		var e := original.duplicate() as StyleBoxFlat
		e.bg_color = _tema_cor(original.bg_color)
		e.border_color = _tema_cor(original.border_color)
		if original.border_color.a > 0.0:
			e.border_color = Color(EGG_AMBAR, maxf(original.border_color.a, 0.45))
		e.set_corner_radius_all(3)
		return e
	if tema_visual != "madreperola":
		return original
	var s := original.duplicate() as StyleBoxFlat
	var bg := original.bg_color
	s.bg_color = _tema_cor(bg)
	s.border_color = _tema_cor(original.border_color)
	if bg.a > 0.0 and Color(bg, 1.0) == TURQ:                          # linha/aba escolhida: lavado dourado com filete bronze
		s.bg_color = Color("e2b866", 0.45)
		s.border_color = Madre.BRONZE
		s.set_border_width_all(1)
	elif bg.a >= 0.6 and Color(bg, 1.0) == FUNDO_ESCURO:               # paineis: mais opacos para o texto escuro ler sobre a arte
		s.bg_color = Color(CL_FUNDO, 0.88)
	elif bg.a > 0.0 and bg.r < 0.1 and bg.g < 0.1 and bg.b < 0.1:      # faixas de grupo e caixa de descricao (preto translucido)
		s.bg_color = Color("8a6a3c", 0.16)
	if original.border_color.a > 0.0 and Color(bg, 1.0) != TURQ:
		s.border_color = Color(Madre.BRONZE, maxf(original.border_color.a, 0.65))
	s.set_corner_radius_all(2)
	return s

func _rebirth_caixa(original: StyleBoxFlat) -> StyleBoxFlat:
	var s := original.duplicate() as StyleBoxFlat
	if original != previa_estilo:   # o fundo de cada peça é desenhado (rebirth/inicio.gd)
		s.bg_color = Color.TRANSPARENT
		s.border_color = Color.TRANSPARENT
		s.shadow_size = 0
		return s
	s.bg_color = _tema_cor(original.bg_color)
	s.border_color = _tema_cor(original.border_color)
	if original.bg_color.a > 0.0 and Color(original.bg_color, 1.0) == TURQ:
		s.bg_color = Color(D.ABYSS, 0.94)
		s.border_color = D.GOLD
		s.set_border_width_all(1)
	elif original.border_color.a > 0.0:
		s.border_color = Color(D.BRONZE, maxf(original.border_color.a, 0.65))
	s.set_corner_radius_all(2)
	return s

func _tema_guardar(n: Node) -> void:
	for c in n.get_children():
		if c is Label or c is Button:
			var entry := {"node":c, "color":c.get_theme_color("font_color")}
			if c is Label:
				entry["sombra"] = c.get_theme_color("font_shadow_color")
			if c is Label and c.material is ShaderMaterial:
				entry["material"] = c.material
				entry["font"] = c.get_theme_font("font")
				c.set_meta("titulo_tema", true)
			_tema_base.append(entry)
		elif c is Panel or c is PanelContainer:
			var st: StyleBox = c.get_theme_stylebox("panel")
			if st is StyleBoxFlat:
				_tema_base.append({"node":c, "style":st})
		elif c is Icone or c is Concha:
			_tema_base.append({"node":c})
		_tema_guardar(c)

func _tema_dinamico(nodes: Array) -> void:
	for n in nodes:                                   # sombra do texto: some na Madrepérola clara, volta nos outros temas
		for k in ["rotulo", "nome", "valor", "descricao"]:
			if n.has(k) and n[k] is Label:
				n[k].add_theme_color_override("font_shadow_color", Color(0, 0, 0, 0) if tema_visual == "madreperola" else Color(0, 0, 0, 0.7))
	if tema_visual == "abalone":
		return
	for n in nodes:
		var cx: PanelContainer = n["caixa"]
		var original := cx.get_theme_stylebox("panel") as StyleBoxFlat
		if original != null:
			cx.add_theme_stylebox_override("panel", _tema_caixa(original))
		for k in ["rotulo", "nome", "valor", "descricao"]:
			if n.has(k):
				var label: Label = n[k]
				label.add_theme_color_override("font_color", _tema_cor(label.get_theme_color("font_color")))
		if n.has("icone"):
			var ic: Icone = n["icone"]
			ic.cor = _tema_cor(ic.cor)
			ic.queue_redraw()
	if tema_visual == "rebirth": _rebirth_letras(nodes)

# Rebirth: letra branca sobre o azul da escolha e escura sobre as linhas prateadas.
func _rebirth_letras(nodes: Array) -> void:
	for i in nodes.size():
		var n: Dictionary = nodes[i]
		if n.has("icone"):
			var acesa: bool = i == (casa_cursor if n in casa_nos else aba)
			n["icone"].cor = D.PEARL if acesa else D.SILVER
			continue
		var clara: bool = (i == cursor and not foco_abas) or linhas[i].get("tipo", "") == "info"
		if linhas[i].get("tipo", "") == "secao":
			n["nome"].add_theme_color_override("font_color", InicioRebirth.Menu.ROTULO)
			continue
		if play_screen:
			for k in ["nome", "valor", "descricao"]:
				n[k].add_theme_color_override("font_color", D.PEARL if i == cursor else Color(InicioRebirth.CORPO, 0.6 if linhas[i].get("tipo", "") == "info" else 1.0))
				n[k].add_theme_color_override("font_shadow_color", Color(0, 0, 0, 0.7))
			continue
		for k in ["nome", "valor", "descricao"]:
			var cor: Color = D.PEARL if clara else InicioRebirth.Menu.TINTA
			n[k].add_theme_color_override("font_color", Color(cor, 0.85 if k == "descricao" else 1.0))
			n[k].add_theme_color_override("font_shadow_color", Color(0, 0, 0, 0.7 if clara else 0.0))

func aplicar_tema(id: String) -> void:
	var target: String = Temas.valido(id)
	if target == tema_visual or palco == null:
		return
	tema_visual = target
	D = Temas.design(target)
	for c in [luzes, concha, concha_grande]:
		if c != null: c.iris = target in ["rebirth", "madreperola"]
	if rodape != null:
		rodape.color = Color(0.97, 0.94, 0.89, 0.72) if target == "madreperola" else Color(0.03, 0.04, 0.07, 0.55)
	var active := target != "abalone"
	var letra: Font = D.heading_font() if target == "rebirth" else (letra_tema("timeegg") if target == "timeegg" else _fonte_madre)
	fundo.texture = D.nacre_texture() if target == "rebirth" else _grad_madre if target == "madreperola" else (_grad_egg if target == "timeegg" else _grad_abalone)
	_carregar_fundo(target)
	inicio_rebirth.visible = target == "rebirth"
	rebirth_emblema()
	if target != "rebirth":                 # o que só o Rebirth muda volta ao que era
		for no in linhas_nos:
			for k in ["nome", "valor", "descricao"]: no[k].add_theme_color_override("font_shadow_color", Color(0, 0, 0, 0.7))
	for entry in _tema_base:
		var n: Control = entry["node"]
		if not is_instance_valid(n):
			continue
		if entry.has("color"):
			n.add_theme_color_override("font_color", _tema_cor(entry["color"]))
		if n is Label:
			n.add_theme_color_override("font_shadow_color", Color(0, 0, 0, 0) if target == "madreperola" else entry.get("sombra", Color(0, 0, 0, 0.7)))
		if entry.has("material"):
			n.material = null if active else entry["material"]
			n.add_theme_font_override("font", letra if active else entry["font"])
			if active:
				n.add_theme_color_override("font_color", D.PEARL if target == "rebirth" else EGG_AMBAR if target == "timeegg" else CL_TITULO)
		if entry.has("style"):
			n.add_theme_stylebox_override("panel", _tema_caixa(entry["style"]))
		if n is Icone or n is Concha:
			n.madre = target == "madreperola"
			if n is Icone:
				n.egg = target == "timeegg"
				n.rebirth = target == "rebirth"
		n.queue_redraw()
	definir_cena_visivel(cena_visivel)
	atualizar()
	_layout_casa.call_deferred()            # a linha de opções segue a largura dos textos: só no fim do quadro eles têm a do tema novo

# Arte de fundo do tema: fundos/menu_<tema>.png no projeto (res://) ou em user://fundos/. Sem o arquivo, so o degrade.
func _carregar_fundo(tema: String) -> void:
	if fundo_img == null:
		return
	var tex: Texture2D = null
	for nome in (["menu_%s_inicio", "menu_%s"] if na_casa else ["menu_%s"]):    # tela inicial: arte propria, senao a dos ajustes
		for raiz in ["user://", "res://"]:                       # arquivo na pasta do jogador troca a arte que vem no pacote
			for ext in ["png", "jpg"]:
				var rel: String = "fundos/%s.%s" % [String(nome) % tema, ext]
				if tex == null and FileAccess.file_exists(raiz + rel):
					var im := Image.new()
					var bytes := FileAccess.get_file_as_bytes(raiz + rel)    # sem importar no editor (o kit Linux usa projeto solto)
					if (im.load_jpg_from_buffer(bytes) if ext == "jpg" else im.load_png_from_buffer(bytes)) == OK:
						tex = ImageTexture.create_from_image(im)
		if tex != null:
			break
	fundo_img.texture = tex
	fundo_img.visible = tex != null
	if rodape != null:
		rodape.visible = tex != null
	if concha != null:                                  # com arte de fundo, a concha desenhada e o titulo grande saem de cena
		concha.visible = tex == null and not cena_visivel
		casa_hero.visible = tex == null and not cena_visivel
	rebirth_emblema()


func _gradiente_madre_claro() -> Texture2D:
	var g := Gradient.new()
	g.offsets = PackedFloat32Array([0.0, 0.5, 1.0])
	g.colors = PackedColorArray([Color("f6efe3"), Color("e9dfce"), Color("e8dcd8")])
	var gt := GradientTexture2D.new()
	gt.gradient = g
	gt.fill = GradientTexture2D.FILL_LINEAR
	gt.fill_from = Vector2(0.0, 0.0)
	gt.fill_to = Vector2(1.0, 1.0)
	gt.width = 256
	gt.height = 256
	return gt


func _gradiente_egg() -> Texture2D:
	var g := Gradient.new()
	g.offsets = PackedFloat32Array([0.0, 0.55, 1.0])
	g.colors = PackedColorArray([EGG_NOITE, EGG_MAR, EGG_VIOLETA])
	var gt := GradientTexture2D.new()
	gt.gradient = g
	gt.fill = GradientTexture2D.FILL_LINEAR
	gt.fill_from = Vector2(0.0, 0.0)
	gt.fill_to = Vector2(1.0, 1.0)
	gt.width = 256
	gt.height = 256
	return gt


func _estilo_linha(tipo: String) -> StyleBoxFlat:
	if tipo == "info":
		return _caixa(Color.TRANSPARENT, Color.TRANSPARENT, 0)
	return _caixa(Color.TRANSPARENT, Color.TRANSPARENT, 0)


static func _estilo_aba(sel: bool) -> StyleBoxFlat:
	var st := _caixa(Color(TURQ, 0.22) if sel else Color.TRANSPARENT, Color.TRANSPARENT, 0)
	st.content_margin_top = 3
	st.content_margin_bottom = 3
	return st


static func _caixa(bg: Color, borda: Color, largura: int) -> StyleBoxFlat:
	var s := StyleBoxFlat.new()
	s.bg_color = bg
	s.border_color = borda
	s.set_border_width_all(largura)
	s.set_corner_radius_all(2)
	s.content_margin_left = 22
	s.content_margin_right = 22
	s.content_margin_top = 11
	s.content_margin_bottom = 11
	s.anti_aliasing = true
	return s


static func _rotulo(texto: String, tam: int, cor: Color, espaco: int = 0) -> Label:
	var l := Label.new()
	l.text = texto
	l.set_meta("tam_base", tam)                # TE-11: base para a escala do texto do launcher
	l.add_theme_font_size_override("font_size", tam)
	l.add_theme_color_override("font_color", cor)
	l.add_theme_color_override("font_shadow_color", Color(0, 0, 0, 0.7))
	l.add_theme_constant_override("shadow_offset_x", 1)
	l.add_theme_constant_override("shadow_offset_y", 1)
	l.mouse_filter = Control.MOUSE_FILTER_IGNORE
	if espaco > 0:
		var fv := FontVariation.new()
		fv.base_font = ThemeDB.fallback_font
		fv.spacing_glyph = espaco
		l.add_theme_font_override("font", fv)
	return l


# Titulo com o filete de ouro (ouro -> perola -> ouro velho) da esquerda para a direita, por shader (o texto continua texto).
static func _titulo_arco(texto: String, tam: int, espaco: int) -> Label:
	var l := _rotulo(texto, tam, Color.WHITE, espaco)
	var sh := Shader.new()
	sh.code = SHADER_ARCO
	var m := ShaderMaterial.new()
	m.shader = sh
	m.set_shader_parameter("largura", l.get_minimum_size().x)
	l.material = m
	return l


# Estilo do painel de controles (F1), para combinar com o menu.
static func estilo_painel() -> StyleBoxFlat:
	var s := _caixa(Color(FUNDO_ESCURO, 0.96), Color(TURQ, 0.7), 2)
	s.content_margin_left = 24
	s.content_margin_right = 24
	s.content_margin_top = 18
	s.content_margin_bottom = 18
	return s


# Abertura: o nome aparece no centro por 3 s enquanto o jogo ja roda por baixo (so desenho, nao pausa nada).
static func abertura(pai: Control, antes: Node = null) -> void:
	var c := Control.new()
	c.set_anchors_preset(Control.PRESET_FULL_RECT)
	c.mouse_filter = Control.MOUSE_FILTER_IGNORE
	var caixa := VBoxContainer.new()
	caixa.set_anchors_preset(Control.PRESET_CENTER)
	caixa.grow_horizontal = Control.GROW_DIRECTION_BOTH
	caixa.grow_vertical = Control.GROW_DIRECTION_BOTH
	caixa.alignment = BoxContainer.ALIGNMENT_CENTER
	var n := _titulo_arco(Nome.NOME.to_upper(), 54, 10)
	n.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	n.add_theme_color_override("font_outline_color", Color(0, 0, 0, 0.85))
	n.add_theme_constant_override("outline_size", 10)
	caixa.add_child(n)
	var d := _rotulo("F2  ou  Select + Start: opções e mods", 18, TEXTO)
	d.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	d.add_theme_color_override("font_outline_color", Color(0, 0, 0, 0.85))
	d.add_theme_constant_override("outline_size", 6)
	caixa.add_child(d)
	c.add_child(caixa)
	pai.add_child(c)
	if antes != null:
		pai.move_child(c, antes.get_index())   # fica por baixo do menu, se o jogador abrir o menu logo
	c.modulate.a = 0.0
	var tw := c.create_tween()
	tw.tween_property(c, "modulate:a", 1.0, 0.6)
	tw.tween_interval(1.6)
	tw.tween_property(c, "modulate:a", 0.0, 0.8)
	tw.tween_callback(c.queue_free)


# ---- desenhos originais --------------------------------------------------------------------------------
# Desenhos de destaque usados pelo menu e pelos blocos (filete ouro -> perola -> ouro velho).
class Desenho:
	# Cor do filete (ouro -> perola -> ouro velho) em k de 0 a 1.
	# O arco-íris de sempre (turquesa -> azul -> magenta): a concha e as luzes do Rebirth.
	static func iris(k: float) -> Color:
		return Color("53d5b6").lerp(Color("79bfe8"), k * 2.0) if k < 0.5 else Color("79bfe8").lerp(Color("e595c5"), k * 2.0 - 1.0)

	static func arco(k: float, a: float = 1.0) -> Color:
		k = clampf(k, 0.0, 1.0)
		var c := Color("e2c68d").lerp(Color("f3e6c6"), k * 2.0) if k < 0.5 else Color("f3e6c6").lerp(Color("cbab6c"), k * 2.0 - 1.0)
		return Color(c, a)


	# Contorno de retangulo arredondado com o arco-iris correndo em volta (fase de 0 a 1).
	static func borda_arco(ci: CanvasItem, r: Rect2, raio: float, larg: float, fase_: float, a: float = 1.0) -> void:
		var pts := PackedVector2Array()
		var meio := larg / 2.0
		r = r.grow(-meio)
		raio = minf(raio, minf(r.size.x, r.size.y) / 2.0)
		var cantos := [[r.end - Vector2(raio, raio), 0.0], [Vector2(r.position.x + raio, r.end.y - raio), PI / 2.0], [r.position + Vector2(raio, raio), PI], [Vector2(r.end.x - raio, r.position.y + raio), PI * 1.5]]
		for c in cantos:
			for k in 7:
				var ang: float = c[1] + k * (PI / 2.0) / 6.0
				pts.append(c[0] + Vector2(cos(ang), sin(ang)) * raio)
		pts.append(pts[0])
		var cores := PackedColorArray()
		for p in pts:
			var u := ((p.x - r.position.x) / maxf(r.size.x, 1.0)) * 0.8 + ((p.y - r.position.y) / maxf(r.size.y, 1.0)) * 0.2
			cores.append(arco(absf(fposmod(u - fase_ * 2.0, 2.0) - 1.0), a))
		ci.draw_polyline_colors(pts, cores, larg, true)


# Concha (vieira) so de contorno, com o degrade ouro -> perola -> ouro velho. Desenho proprio: leque de costelas,
# borda ondulada e as duas "orelhas" junto da dobradica.
class Concha extends Control:
	var iris := false
	var madre := false
	var D: GDScript = Madre
	var fase := 0.0
	var alfa := 1.0
	var largura := 2.0
	const COSTELAS := 9

	func _cor(x: float) -> Color:
		var k := clampf(x / maxf(size.x, 1.0), 0.0, 1.0)
		var c := Desenho.iris(k) if iris else Desenho.arco(k)
		return Color(c, alfa * (0.85 + 0.15 * sin(TAU * fase + x * 0.02)))

	func _draw() -> void:
		if madre:
			var center := size * 0.5
			var radius := minf(size.x, size.y) * 0.40
			draw_arc(center, radius, 0, TAU, 96, Color(D.BRONZE, alfa), 2.0, true)
			draw_arc(center, radius * 0.79, 0, TAU, 96, Color(D.JADE, alfa), 1.0, true)
			draw_arc(center, radius * 0.64, TAU*fase, TAU*fase+PI*0.38, 16, Color(D.sheen(fase,false),alfa*0.65), 1.5, true)
			for k in 24:
				var d := Vector2.from_angle(TAU * k / 24.0)
				draw_line(center + d * radius * (0.86 if k % 6 == 0 else 0.93), center + d * radius, Color(D.GOLD, alfa), 1.5, true)
			var diamond := PackedVector2Array([center + Vector2(0,-radius*0.66), center + Vector2(radius*0.27,0), center + Vector2(0,radius*0.66), center + Vector2(-radius*0.27,0), center + Vector2(0,-radius*0.66)])
			draw_polyline_colors(diamond, PackedColorArray([D.JADE, D.VIOLET, D.GOLD, D.VIOLET, D.JADE]), 2.0, true)
			return
		var w := size.x
		var h := size.y
		var base := Vector2(w * 0.5, h * 0.80)          # dobradica
		var raio := minf(w * 0.48, h * 0.74)
		var a0 := PI + 0.42                              # leque de ~150 graus, aberto para cima
		var a1 := TAU - 0.42
		var borda := PackedVector2Array()
		var pontas := []
		for i in COSTELAS:
			var ia := a0 + (a1 - a0) * i / COSTELAS
			var fa := a0 + (a1 - a0) * (i + 1) / COSTELAS
			for k in 9:
				var f := k / 8.0
				var ang := lerpf(ia, fa, f)
				var rr := raio * (1.0 + 0.07 * sin(PI * f))   # cada costela termina numa ondinha
				borda.append(base + Vector2(cos(ang), sin(ang)) * rr)
			pontas.append(base + Vector2(cos(fa), sin(fa)) * raio)
		var cores := PackedColorArray()
		for p in borda:
			cores.append(_cor(p.x))
		draw_polyline_colors(borda, cores, largura, true)
		var esq := base + Vector2(cos(a0), sin(a0)) * raio
		draw_line(esq, base, _cor(esq.x), largura, true)
		draw_line(pontas[-1], base, _cor(pontas[-1].x), largura, true)
		for i in COSTELAS - 1:                           # costelas: do perto da dobradica ate a borda
			var p: Vector2 = pontas[i]
			var q := base + (p - base) * 0.18
			draw_line(q, p, _cor(p.x), largura * 0.7, true)
		var o := raio * 0.24                             # orelhas: uma asinha de cada lado da dobradica
		var e := raio * 0.10
		var ore := PackedVector2Array([base + Vector2(-o * 0.55, -e * 1.6), base + Vector2(-o, -e * 0.6), base + Vector2(-o * 0.8, e), base + Vector2(o * 0.8, e), base + Vector2(o, -e * 0.6), base + Vector2(o * 0.55, -e * 1.6)])
		var oc := PackedColorArray()
		for p in ore:
			oc.append(_cor(p.x))
		draw_polyline_colors(ore, oc, largura, true)


# Pontinhos de luz subindo devagar pela tela inteira.
class Luzes extends Control:
	var iris := false
	var t := 0.0

	func _draw() -> void:
		for i in 18:
			var fx := fmod(i * 0.6180339 + 0.13, 1.0)
			var vel := 0.012 + fmod(i * 0.3819, 1.0) * 0.02
			var fy := 1.0 - fmod(i * 0.4142 + t * vel, 1.0)
			var bx := sin(t * 0.7 + i) * 6.0
			var a := 0.15 + 0.35 * (0.5 + 0.5 * sin(t * 1.3 + i * 2.1))
			var k := fmod(i * 0.37, 1.0)            # cada luz com uma cor do arco-iris
			var c := Desenho.iris(k) if iris else Desenho.arco(k)
			draw_circle(Vector2(fx * size.x + bx, fy * size.y), 1.2 + fmod(i * 0.77, 1.0) * 1.4, Color(c, a * 0.35))


# Icones simples das abas (desenho proprio, formas basicas).
class Icone extends Control:
	var madre := false
	var egg := false
	var rebirth := false
	var sel := false
	var tipo := ""
	var cor := Color.WHITE

	# 1.1.5: os ícones do lançador usam o mesmo desenho vetorial das interfaces do jogo (icones_interface.gd).
	func _draw() -> void:
		var cod: int = {"jogar": 0x60, "mods": 0x61, "tela": 0x62, "controles": 0x63, "estado": 0x64, "sair": 0x65, "rom": 0x66}.get(tipo, 0x61)
		var est := "madreperola_claro" if madre else ("timeegg" if egg else ("madreperola" if rebirth else "abalone"))
		Icones.desenhar(self, cod, Rect2(Vector2.ZERO, size), est, sel)
