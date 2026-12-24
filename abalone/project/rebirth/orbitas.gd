extends Control
## As órbitas dos medalhões do menu Rebirth, girando sem parar. Camada à parte: a cada quadro só ela é redesenhada; o
## resto do menu continua parado até o jogo mudar alguma coisa. Sem medalhão na tela, não gasta nada.
const VOLTA_FORA := 16.0         # segundos por volta, no sentido do relógio
const VOLTA_DENTRO := 11.0       # ao contrário
const COR := Color(0.72, 0.86, 1.0, 0.38)
const PONTO := Color(0.85, 0.95, 1.0, 0.95)

var selos: Array = []            # [centro, raio, espessura do fio]

func _init() -> void:
	name = "OrbitasRebirth"
	mouse_filter = Control.MOUSE_FILTER_IGNORE
	set_process(false)

func mostrar(novos: Array) -> void:
	if novos.is_empty() and selos.is_empty(): return
	selos = novos
	set_process(not selos.is_empty())
	queue_redraw()

func _process(_dt: float) -> void:
	if is_visible_in_tree(): queue_redraw()

static func angulos(t: float) -> Vector2:        # x = a de fora, y = a de dentro
	return Vector2(fposmod(t / VOLTA_FORA, 1.0), -fposmod(t / VOLTA_DENTRO, 1.0)) * TAU

func _draw() -> void:
	var a := angulos(Time.get_ticks_msec() / 1000.0)
	for s in selos:
		_orbita(s[0], s[1] * 1.22, PI * 0.62 + a.x, PI * 1.42 + a.x, s[2])
		_orbita(s[0], s[1] * 1.10, -PI * 0.42 + a.y, PI * 0.80 + a.y, s[2])

func _orbita(c: Vector2, raio: float, de: float, ate: float, fio: float) -> void:
	draw_arc(c, raio, de, ate, 64, COR, fio, true)
	for a in [de, ate]: draw_circle(c + Vector2.from_angle(a) * raio, fio * 1.5, PONTO, true, -1.0, true)
