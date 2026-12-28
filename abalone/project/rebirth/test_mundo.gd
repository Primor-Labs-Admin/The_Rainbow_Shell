extends SceneTree
## Teste sintético do mapa-múndi do Rebirth: liga e desliga o efeito conforme o plano que o motor manda.
const Mundo = preload("res://rebirth/mundo.gd")
const Desempenho = preload("res://desempenho.gd")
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
	var tab := Mundo.tabela_ruido().get_image()
	var soma := 0.0; var faixa := {}
	for i in range(0, 65536, 7):
		var v := tab.get_pixel(i & 255, i >> 8).r
		soma += v; faixa[int(v * 10.0)] = true
	ok(tab.get_size() == Vector2i(256, 256) and absf(soma / 9363.0 - 0.5) < 0.03 and faixa.size() >= 10, "ruído pronto: espalhado entre 0 e 1")
	ok(Filtros.codigo(true).contains("#define SEM_PLACA") and not Filtros.codigo(false).contains("#define SEM_PLACA"), "sem placa: ficam as contas")
	ok(Desempenho.nome_sem_placa("llvmpipe (LLVM 21.1.6, 256 bits)") and Desempenho.nome_sem_placa("Microsoft Basic Render Driver"), "reconhece quando não há placa")
	ok(not Desempenho.nome_sem_placa("Mesa Intel(R) Arc(tm) B570 Graphics (BMG G21)") and not Desempenho.nome_sem_placa("NVIDIA GeForce GT 710/PCIe/SSE2"), "placa de verdade não vira aviso")
	var t := Desempenho.resumo("GT 710", false, 60.0, 60.1, 58.0, 1.25, 0.7)
	ok(t.contains("GT 710") and t.contains("Não mostrados: 2") and t.contains("0.7"), "F3: texto com a placa")
	ok(not Desempenho.resumo("llvmpipe", true, 30.0, 60.0, 30.0, 0.1, 0.7).contains("llvmpipe"), "F3: texto sem a placa")
	print("test_mundo: %d verificações, %d falhas" % [feitos, falhas])
	quit(1 if falhas else 0)
