extends Label
## F3 durante a partida: qual placa desenha e quanto custa cada quadro. Sem placa de vídeo funcionando, avisa sozinho.
const Idioma = preload("res://interface_language.gd")
const SEM_PLACA := ["llvmpipe", "softpipe", "swrast", "software rasterizer", "swiftshader", "microsoft basic render", "gdi generic"]
const AVISO_MS := 12000
static var _sem := -1

var ligado := false
var leve := false          # partida desenhada em 720 linhas e ampliada, sem VSync: só quando não há placa
var _aviso_ate := 0
var _t0 := 0
var _telas := 0
var _novos := 0
var _gasto_us := 0
var _seq0 := -1
var _seq := -1

static func nome_sem_placa(nome: String) -> bool:
	var n := nome.to_lower()
	for s in SEM_PLACA:
		if n.contains(s): return true
	return false

## O driver de vídeo é um substituto: quem desenha é o processador.
static func sem_placa() -> bool:
	if _sem < 0: _sem = int(nome_sem_placa(RenderingServer.get_video_adapter_name()))
	return _sem == 1

func _init() -> void:
	mouse_filter = Control.MOUSE_FILTER_IGNORE
	add_theme_font_size_override("font_size", 18)
	add_theme_color_override("font_color", Color(0.96, 0.84, 0.46))
	add_theme_color_override("font_shadow_color", Color.BLACK)
	add_theme_constant_override("shadow_offset_x", 2)
	add_theme_constant_override("shadow_offset_y", 2)
	position = Vector2(20, 52)
	hide()

func comecar() -> void:
	_zerar(-1)
	_aviso_ate = Time.get_ticks_msec() + AVISO_MS if sem_placa() else 0
	_modo_leve(sem_placa())

func terminar() -> void:
	hide()
	_modo_leve(false)

## Cada ponto da tela custa tempo de processador: em 1080p a partida caía a 30 quadros por segundo. Os menus não mudam.
func _modo_leve(sim: bool) -> void:
	if sim == leve or not is_inside_tree() or DisplayServer.get_name() == "headless": return
	leve = sim
	get_window().content_scale_mode = Window.CONTENT_SCALE_MODE_VIEWPORT if sim else Window.CONTENT_SCALE_MODE_CANVAS_ITEMS

func alternar() -> void:
	ligado = not ligado
	_aviso_ate = 0
	_medir(ligado)
	_zerar(_seq)
	text = Idioma.compose("Medindo…") if ligado else ""

func _medir(sim: bool) -> void:
	if is_inside_tree(): RenderingServer.viewport_set_measure_render_time(get_viewport().get_viewport_rid(), sim)

func _zerar(seq: int) -> void:
	_t0 = Time.get_ticks_msec(); _telas = 0; _novos = 0; _gasto_us = 0; _seq0 = seq; _seq = seq

## Uma vez por quadro da tela, com o número do quadro do motor que está nela e o tempo gasto pela interface.
func quadro(seq: int, gasto_us: int) -> void:
	var agora := Time.get_ticks_msec()
	if not ligado:
		var avisar := agora < _aviso_ate
		if avisar and not visible:
			text = Idioma.compose("Sem placa de vídeo: o processador está desenhando. Instale o driver da placa ou use uma janela menor (F11). F3: detalhes.")
		visible = avisar
		return
	show()
	_telas += 1
	_gasto_us += gasto_us
	if _seq0 < 0: _seq0 = seq
	if seq != _seq: _novos += 1
	_seq = seq
	if agora - _t0 < 1000: return
	var s := (agora - _t0) / 1000.0
	text = resumo(RenderingServer.get_video_adapter_name(), sem_placa(), _telas / s, (_seq - _seq0) / s, _novos / s,
		RenderingServer.viewport_get_measured_render_time_gpu(get_viewport().get_viewport_rid()), _gasto_us / 1000.0 / _telas)
	_zerar(seq)

static func resumo(placa: String, sem: bool, telas: float, motor: float, mostrados: float, placa_ms: float, interface_ms: float) -> String:
	var a := Idioma.compose("Sem placa de vídeo: o processador está desenhando") if sem else Idioma.compose("Placa: %s") % placa
	var b := Idioma.compose("Tela: %d por segundo · Jogo: %d por segundo · Não mostrados: %d") % [roundi(telas), roundi(motor), maxi(0, roundi(motor - mostrados))]
	# (sem placa, o tempo "da placa" é o do processador fingindo ser uma: não diz nada)
	var c := Idioma.compose("Interface: %s ms por quadro") % ("%.1f" % interface_ms) if sem else Idioma.compose("Placa: %s ms · Interface: %s ms por quadro") % ["%.1f" % placa_ms, "%.1f" % interface_ms]
	return a + "\n" + b + "\n" + c
