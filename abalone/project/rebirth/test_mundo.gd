extends SceneTree
## Teste sintético do mapa-múndi do Rebirth: liga e desliga o efeito conforme o plano que o motor manda.
const Mundo = preload("res://rebirth/mundo.gd")
const Filtros = preload("res://filtros_video.gd")
var falhas := 0
var feitos := 0

func ok(certo: bool, nome: String) -> void:
	feitos += 1
	if not certo:
		falhas += 1
		print("FALHOU: ", nome)

func plano(w: int, h: int, mundo: int, x_nuvem: int) -> PackedByteArray:
	var b := PackedByteArray()
	b.resize(Mundo.bytes(w, h))
	var o := w * h * 4
	b[o] = 1; b[o + 1] = 1; b[o + 2] = 15; b[o + 3] = mundo; b[o + 4] = 255
	b.encode_u16(o + 8, 100); b.encode_u16(o + 10, 50); b.encode_u16(o + 12, x_nuvem); b.encode_u16(o + 14, 50)
	return b

func _init() -> void:
	var w := 16; var h := 8
	for estilo in ["nitido", "suave"]:
		var m := Filtros.material(estilo, Vector2(w, h)) as ShaderMaterial
		ok(m != null, estilo + ": material")
		ok(not m.get_shader_parameter("mundo"), estilo + ": começa desligado")
		Mundo.aplicar(m, w, h, plano(w, h, 0, 100))
		ok(m.get_shader_parameter("mundo") == true, estilo + ": liga com o plano")
		ok(m.get_shader_parameter("agua") == 1.0, estilo + ": mar em 1000 d.C.")
		ok(is_equal_approx(m.get_shader_parameter("claridade"), 1.0), estilo + ": claridade")
		Mundo.aplicar(m, w, h, plano(w, h, 5, 100))
		ok(m.get_shader_parameter("agua") == 0.0, estilo + ": sem mar em Zeal")
		Mundo.aplicar(m, w, h, PackedByteArray())
		ok(m.get_shader_parameter("mundo") == false, estilo + ": desliga sem o plano")
		Mundo.aplicar(m, w, h, plano(w, h, 0, 100))
		var novo := Filtros.material(estilo, Vector2(w, h)) as ShaderMaterial
		Mundo.repor(novo)
		ok(novo.get_shader_parameter("mundo") == true, estilo + ": troca de filtro mantém o efeito")
		var outro := plano(w, h, 0, 100)
		outro[w * h * 4] = 9
		Mundo.aplicar(m, w, h, outro)
		ok(m.get_shader_parameter("mundo") == false, estilo + ": versão desconhecida não liga")
		Mundo.aplicar(m, w, h, plano(w, h, 0, 100).slice(0, 40))
		ok(m.get_shader_parameter("mundo") == false, estilo + ": plano cortado não liga")
	Mundo.aplicar(null, w, h, plano(w, h, 0, 100))
	ok(Mundo.suavizar(Vector2(10, 0)) == Vector2.ZERO, "nuvem: começa no lugar")
	var f := Mundo.suavizar(Vector2(11, 0))
	ok(f.x < 0.0 and f.x > -1.0, "nuvem: o passo de um pixel vira deslize")
	ok(Mundo.suavizar(Vector2(500, 0)) == Vector2.ZERO, "nuvem: salto grande não desliza")
	print("test_mundo: %d verificações, %d falhas" % [feitos, falhas])
	quit(1 if falhas else 0)
