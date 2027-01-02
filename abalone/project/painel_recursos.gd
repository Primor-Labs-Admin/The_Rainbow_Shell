extends Control
## F3 em qualquer tela: onde o processador, a memória e a placa estão sendo gastos (docs/PAINEL_DE_RECURSOS.md).
## Três fontes: o próprio Godot (launcher), o motor (arquivo "recursos" da sessão) e o sistema (motor --recursos-de PID,
## porque o Godot não sabe dizer quanto processador um programa gasta). Só mede: desligado, não lê nem grava nada.
const Idioma = preload("res://interface_language.gd")
const Mods = preload("res://mods.gd")
const Perfil = preload("res://perfil.gd")
const Memoria = preload("res://memoria.gd")
const Desenho = preload("res://painel_desenho.gd")
const Diagnostico = preload("res://diagnostico.gd")
const INTERVALO_MS := 1000
const VELHO_MS := 3000          # sem notícia do motor há mais que isto: pausado
# Quantas linhas cada lista mostra antes de rolar: a página mais cheia cabe em Desenho.ALTO.
const MAX_MODS := 14
const MAX_MODS_JOGO := 4
const MAX_PARTES := 7
const MAX_FUNCOES := 11
const MAX_LUGARES := 4
const MAX_GALHOS := 28
const MAX_PROBLEMAS := 3
const PERFIL_VALE_MS := 120000
const MEMORIA_MS := 3000       # de quanto em quanto tempo a página da memória pede o mapa
const PERFIL_S := 10            # quantos segundos a página das funções soma
const MAX_HIST := 300          # os últimos quadros do gráfico (5 s)
const MAX_SERIE := 60           # os minigráficos: o último minuto
const MAX_SESSAO := 7200       # o relatório da sessão: as últimas duas horas
const ARQUIVO := "recursos.csv" # uma linha por segundo, na pasta de dados; recomeça cada vez que o painel abre
const QUADRO_MS := 1000.0 / 60.0

## O último _process do quadro: fecha a conta que o painel, o primeiro, abriu.
class Fim extends Node:
	func _process(_dt: float) -> void:
		get_parent().fim_do_quadro()

## As partes que o motor mede (motor/src/ct_recursos.h).
const PARTES := {
	"logica": "Regras e montagem da tela", "mapa": "Mapa do cenário", "imagem": "Imagem e personagens", "25d": "Modo 2.5D",
	"mundo": "Mapa-múndi em HD", "salas": "Salas em HD", "som": "Som e música", "vozes": "Vozes", "entrega": "Entrega da imagem",
}
## Que parte do motor faz o trabalho de um mod, pela chave da opção escolhida. O tempo é da parte inteira: dois mods da
## mesma parte mostram o mesmo número. Chave fora daqui: o custo está diluído e o painel diz que não há medida própria.
const PARTE_DO_MOD := {
	"profundidade": ["25d"], "mapa_voz": ["vozes"], "audio_externo": ["som"], "orquestra": ["som"], "trilha": ["som"],
	"cenario_hd": ["salas"], "mundo_25d": ["salas", "mundo"], "personagens_hd": ["imagem"], "sprites_hd": ["imagem"],
	"mapa_edicoes": ["mapa"], "efeitos_video": ["imagem"],
}

var host
var ligado := false
var linhas: Array = []          # [tipo, nome, valor, fração da barra (-1 = sem barra), extra]: painel_desenho.gd
var _series := {}              # nome -> PackedFloat32Array, um valor por segundo
var _sessao: Array = []        # as linhas do recursos.csv, para o relatório
var _vigias := {}               # pid -> {"pipe", "filho", "resto", "ultima", "cpu"}
var _prox := 0
var _quadros := 0
var _pior_ms := 0.0
var _t0 := 0
var _ini_us := 0               # o começo e a soma dos _process de um quadro: o contador do Godot (TIME_PROCESS) inclui a espera da tela
var _script_us := 0
var _envio_us := 0             # quanto disso foi entregar a imagem à placa (launcher_nativo.gd embed_envio_us): o driver espera a tela ali
var _motor := {}
var _motor_ms := -1
var _ultimos: Array = []       # as últimas 5 leituras do motor: o diagnóstico olha o mesmo tempo que o gráfico
var _tamanho := {}              # id do mod -> bytes
var _csv: FileAccess
var _dados: Array = []         # a última coleta, para remontar a página na hora de um clique
var _lugar := Vector2.ZERO     # quanto o painel foi arrastado
var _mouse := Vector2.INF
var _arrasta := false
var _area := {}                # onde o painel foi desenhado e o que responde ao mouse (painel_desenho.gd)
var _modo := {"funcoes": 1, "memoria": 1}   # 0 lista, 1 árvore
var _abertos := {}             # chave do galho -> aberto; sem chave, vale o automático
var _rola := {}                # nome da lista -> a primeira linha mostrada
var _hist := PackedFloat32Array()   # ms de trabalho de cada quadro do motor
var pagina := 0                # 0 recursos, 1 funções, 2 memória
var memoria := {}              # o último mapa (memoria.gd)
var _mem_html := ""
var _mem_ms := -1              # quando o mapa foi pedido; -1 = nenhum pedido no ar
var _mem_varre := false
var _mem_prox := 0
var _mem_marcou := false
var perfil := {}               # as funções dos últimos segundos (perfil.gd, vivo)
var congelado := false         # a página das funções parada, para ler
var _perfil_ms := -1           # quando e em que cena: fora da página das funções, o diagnóstico só usa o que ainda vale
var _perfil_cena := -1
var _pid_motor := -1
var _sem_mapa := false         # este motor foi compilado sem o mapa da memória
var _vivo_ms := -1             # a última notícia do perfil ao vivo
var _fio: Thread
var _aviso := ""

func _init(dono = null) -> void:
	host = dono
	name = "PainelRecursos"
	mouse_filter = Control.MOUSE_FILTER_IGNORE
	process_priority = -4096
	var fim := Fim.new()
	fim.process_priority = 4096
	add_child(fim)
	hide()

func alternar() -> void:
	ligado = not ligado
	visible = ligado
	if is_inside_tree(): RenderingServer.viewport_set_measure_render_time(get_viewport().get_viewport_rid(), ligado)
	if not ligado:
		_soltar()
		return
	_motor = {}
	_motor_ms = -1
	_hist.clear()
	_dados.clear()
	_area = {}
	_mouse = Vector2.INF
	_arrasta = false
	_zerar()
	_prox = Time.get_ticks_msec() + 250   # (um quarto de segundo de medida antes de mostrar)
	_csv = FileAccess.open(String(host.data).path_join(ARQUIVO), FileAccess.WRITE) if host != null and not String(host.data).is_empty() else null
	if _csv != null: _csv.store_line("segundo;launcher_cpu_usuario;launcher_cpu_sistema;launcher_mb;telas_s;pior_ms;motor_cpu_usuario;motor_cpu_sistema;motor_mb;motor_quadros;motor_ms;motor_p99;cena;" + ";".join(PARTES.keys()))
	_sessao.clear()
	_series.clear()

func _exit_tree() -> void:
	_soltar()
	if _fio != null: _fio.wait_to_finish()
	_fio = null

## Com o painel aberto: F4 congela as funções ou pede o mapa da memória, F5 troca de página, F8 abre o relatório da página.
func tecla(codigo: int) -> bool:
	if not ligado or codigo not in [KEY_F4, KEY_F5, KEY_F8]: return false
	if codigo == KEY_F5:
		pagina = (pagina + 1) % 3
		_aviso = ""
		congelado = false
	elif codigo == KEY_F8:
		var html: String = relatorio_sessao() if pagina == 0 else _salvar_perfil() if pagina == 1 else _mem_html
		if not html.is_empty(): OS.shell_open(html)
	elif pagina == 2: _pedir_memoria()
	elif pagina == 1: congelado = not congelado
	else: pagina = 1
	_remontar()
	return true

## O mouse no painel: abas e teclas clicáveis, arrastar pelo topo, roda nas listas, detalhes ao passar por cima. Devolve true
## quando o evento é do painel; fora dele, segue para o menu ou para o jogo.
func mouse(e: InputEvent) -> bool:
	if not ligado or not e is InputEventMouse or _area.is_empty(): return false
	var dentro: bool = Rect2(_area["origem"], Vector2(Desenho.LARGURA, _area["alto"]) * _area["esc"]).has_point(e.position)
	if e is InputEventMouseMotion:
		if _arrasta and not (e.button_mask & MOUSE_BUTTON_MASK_LEFT): _arrasta = false
		if _arrasta: _lugar += e.position - _mouse
		if dentro or _mouse.is_finite(): queue_redraw()
		_mouse = e.position if dentro or _arrasta else Vector2.INF
		return dentro or _arrasta
	if not e is InputEventMouseButton: return dentro
	if e.button_index == MOUSE_BUTTON_LEFT and not e.pressed and _arrasta:
		_arrasta = false
		_lugar = _area["origem"] - Vector2(get_viewport_rect().size.x - Desenho.LARGURA * _area["esc"] - 8.0, 8.0)   # (o que passou da borda não conta)
		return true
	if not dentro: return false
	_mouse = e.position
	if e.pressed:
		if e.button_index in [MOUSE_BUTTON_WHEEL_UP, MOUSE_BUTTON_WHEEL_DOWN]:
			var z := _zona_em(e.position, "lista")
			if not z.is_empty():
				_rola[z["lista"]] = maxi(0, _rola.get(z["lista"], 0) + (3 if e.button_index == MOUSE_BUTTON_WHEEL_DOWN else -3))
				_remontar()
		elif e.button_index == MOUSE_BUTTON_LEFT:
			_agir(String(_zona_em(e.position, "acao").get("acao", "")))
	queue_redraw()
	return true

func _zona_em(p: Vector2, campo: String) -> Dictionary:
	if _area.is_empty() or not p.is_finite(): return {}
	var q: Vector2 = (p - _area["origem"]) / _area["esc"]
	for z in _area["zonas"]:
		if not String(z[campo]).is_empty() and z["r"].has_point(q): return z
	return {}

func _agir(acao: String) -> void:
	if acao == "arrasta": _arrasta = true
	elif acao.begins_with("aba:"):
		pagina = acao.trim_prefix("aba:").to_int()
		_aviso = ""
		congelado = false
		_remontar()
	elif acao.begins_with("funcoes:") or acao.begins_with("memoria:"):
		_modo[acao.get_slice(":", 0)] = acao.get_slice(":", 1).to_int()
		_remontar()
	elif acao.begins_with("no:"):
		var chave := acao.trim_prefix("no:")
		for l in linhas:
			if l[0] == "no" and l[4]["chave"] == chave: _abertos[chave] = not l[4]["aberto"]
		_remontar()
	elif acao == "tecla:F3":
		if host != null and host.has_method("_painel_alternar"): host._painel_alternar()
		else: alternar()
	elif acao.begins_with("tecla:F"): tecla(KEY_F1 + acao.trim_prefix("tecla:F").to_int() - 1)

func _salvar_perfil() -> String:
	if perfil.is_empty() or host == null: return ""
	var nome := Time.get_datetime_string_from_system().replace("T", "_").replace(":", "-")
	var cena := int(_motor.get("cena", -1))
	var com := perfil.duplicate()
	com["diag"] = diagnostico()
	return Perfil.salvar(com, String(host.data).path_join("perfis"), nome, "Perfil do motor · %s%s" % [nome, " · cena %d" % cena if cena >= 0 else ""])

func _pedir_memoria() -> void:
	if host == null: return
	if not host._game_running():
		host.converter.memoria_guardas = not host.converter.memoria_guardas
		_aviso = "A próxima partida abre com guardas." if host.converter.memoria_guardas else "A próxima partida abre sem guardas."
	elif not _mem_varre and host._embed_marker("memoria-varre"):
		_mem_varre = true
		_mem_ms = Time.get_ticks_msec()
		_aviso = ""

func _memoria_andamento(agora: int, jogando: bool) -> void:
	if pagina != 2: _mem_marcou = false   # (fora da página o motor desliga o mapa em 10 s)
	if not jogando:
		_mem_ms = -1
		_mem_varre = false
		_mem_marcou = false
		return
	var caminho: String = String(host.converter.session_dir).path_join("memoria")
	if _mem_ms >= 0 and _fio == null and FileAccess.file_exists(caminho):
		var texto := FileAccess.get_file_as_string(caminho)
		DirAccess.remove_absolute(caminho)
		_mem_ms = -1
		_mem_prox = agora + MEMORIA_MS
		if _mem_varre and not texto.contains("\nvarreu 1\n"): _mem_ms = agora   # (a resposta de um pedido comum: o relatório ainda vem)
		if texto.begins_with("TRSMEM0"):
			_sem_mapa = true
			return
		var varreu := texto.contains("\nvarreu 1\n")
		var nome := "memoria_" + Time.get_datetime_string_from_system().replace("T", "_").replace(":", "-")
		if varreu:
			_mem_varre = false
			host._embed_marker("memoria-marca")   # o próximo "cresceu" conta a partir deste relatório
		_fio = Thread.new()
		_fio.start(Memoria.relatorio.bind(texto, String(host.Converter.motor()).get_base_dir().path_join("simbolos.txt"),
			String(host.data).path_join("perfis") if varreu else "", nome, "Memória do motor · " + nome.trim_prefix("memoria_")))
	elif pagina == 2 and not _sem_mapa and _mem_ms < 0 and _fio == null and agora >= _mem_prox and not host.converter.sessao_pausada():
		if not _mem_marcou: _mem_marcou = host._embed_marker("memoria-marca")
		if host._embed_marker("memoria-quer"): _mem_ms = agora
	elif _mem_ms >= 0 and agora - _mem_ms > 60000 and not host.converter.sessao_pausada():
		_mem_ms = -1
		_mem_varre = false
		_aviso = "O motor não respondeu ao pedido do mapa."

## A página das funções anda sozinha: enquanto ela está aberta o motor manda um perfil por segundo, e aqui se somam os últimos 10.
func _perfil_andamento(agora: int, jogando: bool) -> void:
	if _fio != null:
		if _fio.is_alive(): return
		var r: Dictionary = _fio.wait_to_finish()
		_fio = null
		if r.has("totais"):
			memoria = r
			if not String(r["html"]).is_empty(): _mem_html = r["html"]
		elif r.has("janelas"):
			if not congelado:
				perfil = r
				_perfil_ms = agora
				_perfil_cena = int(_motor.get("cena", -1))
		elif r.is_empty(): _aviso = "O relatório veio vazio. Tente de novo."
	if not jogando:
		_vivo_ms = -1
		return
	if pagina != 1 or congelado or host.converter.sessao_pausada():   # (só nesta página: amostrar interrompe o jogo mil vezes por segundo)
		_vivo_ms = -1
		return
	var caminho: String = String(host.converter.session_dir).path_join("perfil")
	if _vivo_ms < 0:                       # (acabou de abrir: o que houver lá é velho)
		DirAccess.remove_absolute(caminho)
		_vivo_ms = agora
	elif _fio == null and FileAccess.file_exists(caminho):
		var texto := FileAccess.get_file_as_string(caminho)
		DirAccess.remove_absolute(caminho)
		_vivo_ms = agora
		_aviso = "Este sistema não permite o perfil por funções." if texto.begins_with("TRSPERF0") else ""
		if _aviso.is_empty():
			_fio = Thread.new()
			_fio.start(Perfil.vivo.bind(texto, perfil.get("janelas", []), PERFIL_S, String(host.Converter.motor()).get_base_dir().path_join("simbolos.txt"), perfil.get("sim", {})))
	elif agora - _vivo_ms > 8000: _aviso = "O motor não está mandando o perfil."
	host._embed_marker("perfil-vivo")

func _soltar() -> void:
	for pid in _vigias.keys(): _largar(pid)
	if _csv != null: _csv.close()
	_csv = null

func _largar(pid: int) -> void:
	var v: Dictionary = _vigias[pid]
	if v["filho"] > 0 and OS.is_process_running(v["filho"]): OS.kill(v["filho"])
	_vigias.erase(pid)

func _zerar() -> void:
	_quadros = 0
	_script_us = 0
	_envio_us = host.embed_envio_us if host != null and "embed_envio_us" in host else 0
	_pior_ms = 0.0
	_t0 = Time.get_ticks_msec()

func _process(dt: float) -> void:
	if not ligado: return
	_quadros += 1
	_pior_ms = maxf(_pior_ms, dt * 1000.0)
	var agora := Time.get_ticks_msec()
	_medir_um_mod()
	if agora >= _prox:
		_prox = agora + INTERVALO_MS
		_colher(agora)
	_ini_us = Time.get_ticks_usec()   # (o trabalho do painel fica fora)

func fim_do_quadro() -> void:
	if ligado and _ini_us > 0: _script_us += Time.get_ticks_usec() - _ini_us
	_ini_us = 0

## O tempo dos scripts por tela, em ms, sem o envio da imagem à placa: [scripts, envio e espera].
static func separar_espera(tudo_us: int, envio_us: int, telas: int) -> Array:
	var envio := clampi(envio_us, 0, maxi(0, tudo_us))
	return [(tudo_us - envio) / 1000.0 / maxi(1, telas), envio / 1000.0 / maxi(1, telas)]

# ---- leitura (funções puras: test_painel_recursos.gd) ----

static func ler_motor(texto: String) -> Dictionary:
	var l := texto.split("\n", false)
	if l.is_empty() or l[0] != "TRSREC1": return {}
	var r := {"partes": {}, "nopior": {}, "arq": {}}
	for i in range(1, l.size()):
		var c := l[i].split(" ")
		if c.size() == 2 and c[0] == "lista":
			var q := PackedFloat32Array()
			for x in c[1].split(","): q.append(x.to_float() / 10.0)
			r["lista"] = q
			continue
		if c.size() != 2 or not c[1].is_valid_float(): return {}
		if c[0].begins_with("parte."):
			if PARTES.has(c[0].substr(6)): r["partes"][c[0].substr(6)] = c[1].to_float()
		elif c[0].begins_with("arq."): r["arq"][c[0].substr(4)] = c[1].to_float()
		elif c[0].begins_with("pior."):
			if PARTES.has(c[0].substr(5)): r["nopior"][c[0].substr(5)] = c[1].to_float()
		else: r[c[0]] = c[1].to_float()
	for k in ["quadros", "pulados", "paradas", "trabalho", "p99", "pior"]:
		if not r.has(k): return {}
	return r

## Uma linha de --recursos-de: [usuario_ms, sistema_ms, bytes, relogio_ms], ou vazio.
static func ler_vigia(linha: String) -> PackedFloat64Array:
	var c := linha.strip_edges().split(" ", false)
	if c.size() != 4: return PackedFloat64Array()
	var r := PackedFloat64Array()
	for x in c:
		if not x.is_valid_float(): return PackedFloat64Array()
		r.append(x.to_float())
	return r

## Duas leituras seguidas -> {"usuario", "sistema"} em % de UM núcleo e "mb".
static func consumo(antes: PackedFloat64Array, depois: PackedFloat64Array) -> Dictionary:
	if antes.size() != 4 or depois.size() != 4 or depois[3] <= antes[3]: return {}
	var t := depois[3] - antes[3]
	return {"usuario": maxf(0.0, depois[0] - antes[0]) * 100.0 / t, "sistema": maxf(0.0, depois[1] - antes[1]) * 100.0 / t, "mb": depois[2] / 1048576.0}

static func partes_do_mod(opcao: Dictionary) -> Array:
	var r := []
	for k in PARTE_DO_MOD:
		if opcao.has(k):
			for p in PARTE_DO_MOD[k]:
				if not r.has(p): r.append(p)
	return r

static func tempo_do_mod(opcao: Dictionary, partes: Dictionary) -> float:
	var t := 0.0
	var achou := false
	for p in partes_do_mod(opcao):
		if partes.has(p):
			t += partes[p]
			achou = true
	return t if achou else -1.0

static func bytes_da_pasta(pasta: String, fundo: int = 0) -> int:
	var d := DirAccess.open(pasta)
	if d == null or fundo > 8: return 0
	var n := 0
	for f in d.get_files():
		var a := FileAccess.open(pasta.path_join(f), FileAccess.READ)
		if a != null: n += a.get_length()
	for s in d.get_directories():
		if not d.is_link(s): n += bytes_da_pasta(pasta.path_join(s), fundo + 1)
	return n

# ---- coleta, uma vez por segundo ----

func _vigiar(pid: int) -> Dictionary:
	if pid <= 0: return {}
	if not _vigias.has(pid):
		var exe: String = host.Converter.motor() if host != null else ""
		var p := OS.execute_with_pipe(exe, PackedStringArray(["--recursos-de", str(pid)]), false) if not exe.is_empty() else {}
		_vigias[pid] = {"pipe": p.get("stdio"), "filho": int(p.get("pid", -1)), "resto": "", "ultima": PackedFloat64Array(), "cpu": {}}
	var v: Dictionary = _vigias[pid]
	if v["pipe"] == null: return {}
	v["resto"] += (v["pipe"] as FileAccess).get_buffer(4096).get_string_from_ascii()
	var l := String(v["resto"]).split("\n")
	v["resto"] = l[-1]
	for i in l.size() - 1:
		var n := ler_vigia(l[i])
		if n.is_empty(): continue
		var c := consumo(v["ultima"], n)
		if not c.is_empty(): v["cpu"] = c
		v["ultima"] = n
	return v["cpu"]

func _medir_um_mod() -> void:
	if host == null: return
	for m in host.mods:
		if not _tamanho.has(m["id"]) and Mods.ativo(m, host.choices):
			_tamanho[m["id"]] = bytes_da_pasta(String(host.root).path_join(m["id"]))
			return

func _colher(agora: int) -> void:
	var eu := OS.get_process_id()
	var pid_motor: int = host.converter.pid_jogo if host != null and host._game_running() else -1
	for pid in _vigias.keys():
		if pid != eu and pid != pid_motor: _largar(pid)
	if pid_motor > 0 and pid_motor != _pid_motor:   # (outra partida: as medidas da anterior não valem)
		_pid_motor = pid_motor
		perfil = {}
		memoria = {}
		_sem_mapa = false
		_mem_prox = 0
	if pid_motor > 0 and not String(host.converter.session_dir).is_empty():
		var f := FileAccess.open(String(host.converter.session_dir).path_join("recursos"), FileAccess.READ)
		var lido := ler_motor(f.get_as_text()) if f != null else {}
		if f != null: f.close()
		if not lido.is_empty() and lido != _motor:
			_motor = lido
			_motor_ms = agora
			_ultimos.append(lido)
			if _ultimos.size() > 5: _ultimos.pop_front()
			_hist.append_array(lido.get("lista", PackedFloat32Array()))
			if _hist.size() > MAX_HIST: _hist = _hist.slice(_hist.size() - MAX_HIST)
		host._embed_marker("recursos-quer")
	elif pid_motor <= 0:
		_motor = {}
		_motor_ms = -1
		_ultimos.clear()
		_hist.clear()
	_perfil_andamento(agora, pid_motor > 0)
	_memoria_andamento(agora, pid_motor > 0)
	var s := maxf(0.001, (agora - _t0) / 1000.0)
	var vp := get_viewport().get_viewport_rid()
	var gasto := separar_espera(_script_us, (host.embed_envio_us if host != null and "embed_envio_us" in host else 0) - _envio_us, _quadros - 1)   # (o quadro de agora ainda não acabou)
	var godot := {
		"telas": _quadros / s, "pior": _pior_ms,
		"script": gasto[0], "envio": gasto[1],
		"desenho": RenderingServer.viewport_get_measured_render_time_cpu(vp) + RenderingServer.get_frame_setup_time_cpu(),
		"placa": RenderingServer.viewport_get_measured_render_time_gpu(vp),
		"video_mb": Performance.get_monitor(Performance.RENDER_VIDEO_MEM_USED) / 1048576.0,
		"chamadas": Performance.get_monitor(Performance.RENDER_TOTAL_DRAW_CALLS_IN_FRAME),
	}
	_zerar()
	var c_eu := _vigiar(eu)
	var c_motor := _vigiar(pid_motor)
	var parado := _motor_ms >= 0 and agora - _motor_ms > VELHO_MS
	_serie("cpu_eu", c_eu, ["usuario", "sistema"])
	_serie("mb_eu", c_eu, ["mb"])
	_serie("cpu_motor", c_motor, ["usuario", "sistema"])
	_serie("mb_motor", c_motor, ["mb"])
	if not parado: _serie("ms", _motor, ["trabalho"])
	_series["quadros"] = _hist
	_dados = [godot, c_eu, pid_motor > 0, c_motor, parado]
	_remontar()
	_gravar(agora, godot, c_eu, c_motor)

## As leituras dos últimos segundos numa só: a média do trabalho e das partes, e o pior quadro de todos, com as partes dele.
static func juntar_leituras(l: Array) -> Dictionary:
	if l.is_empty(): return {}
	var r: Dictionary = l[-1].duplicate(true)
	for k in ["trabalho"]: r[k] = l.reduce(func(a, x): return a + x[k], 0.0) / l.size()
	for p in r["partes"]: r["partes"][p] = l.reduce(func(a, x): return a + x["partes"].get(p, 0.0), 0.0) / l.size()
	for x in l:
		if x["pior"] > r["pior"]:
			r["pior"] = x["pior"]
			r["nopior"] = x["nopior"]
	for k in ["falhas", "espera"]:
		if r["arq"].has(k): r["arq"][k] = l.reduce(func(a, x): return maxf(a, x["arq"].get(k, 0.0)), 0.0)
	return r

func diagnostico() -> Array:
	if _dados.is_empty(): return []
	var m := juntar_leituras(_ultimos)
	var partes := []
	for p in m.get("partes", {}): partes.append([Idioma.compose(PARTES[p]), m["partes"][p], m["nopior"].get(p, 0.0)])
	var vale: bool = _dados[2] and not perfil.is_empty() and (pagina == 1 or (Time.get_ticks_msec() - _perfil_ms < PERFIL_VALE_MS and _perfil_cena == int(_motor.get("cena", -1))))
	return Diagnostico.avaliar(m if _dados[2] else {}, perfil if vale else {}, _dados[0], _dados[1], partes)

func _remontar() -> void:
	if _dados.is_empty(): return
	match pagina:
		0: linhas = montar(_dados[0], _dados[1], _dados[2], _dados[3], _motor, _dados[4], _lista_mods(), _series, _rola, _abertos, diagnostico())
		1: linhas = montar_funcoes(perfil, _andamento(), _rola, _dados[2], congelado, _modo["funcoes"] == 1, _abertos, diagnostico() if _dados[2] else [])
		_: linhas = montar_memoria(memoria, _andamento(), _dados[2], _dados[3].get("mb", 0.0), host != null and host.converter.get("memoria_guardas") == true, not _mem_html.is_empty(), _rola, _modo["memoria"] == 1, _abertos, _sem_mapa)
	queue_redraw()

func _andamento() -> String:
	if _mem_varre: return Idioma.compose("Seguindo os ponteiros…")
	if pagina == 1 and congelado: return Idioma.compose("congelado")
	if pagina == 1 and _aviso.is_empty() and _vivo_ms >= 0: return Idioma.compose("ao vivo · últimos %d s") % maxi(1, perfil.get("janelas", []).size())
	return Idioma.compose(_aviso)

func _lista_mods() -> Array:
	var r := []
	if host == null: return r
	var original: bool = host.game_mode == "original"
	for m in host.mods:
		if original or not Mods.ativo(m, host.choices): continue
		r.append({"nome": Idioma.compose(String(m["name"])), "opcao": Mods.chosen(m, host.choices), "bytes": _tamanho.get(m["id"], -1)})
	return r

func _serie(nome: String, c: Dictionary, chaves: Array) -> void:
	if c.is_empty(): return
	var v := 0.0
	for k in chaves: v += c.get(k, 0.0)
	var s: PackedFloat32Array = _series.get(nome, PackedFloat32Array())
	s.append(v)
	_series[nome] = s.slice(maxi(0, s.size() - MAX_SERIE))

## O relatório da sessão: o mesmo que está no recursos.csv, em linhas no tempo. Devolve o caminho, ou "".
func relatorio_sessao() -> String:
	if _sessao.size() < 2 or host == null: return ""
	var pasta := String(host.data).path_join("perfis")
	if DirAccess.make_dir_recursive_absolute(pasta) != OK: return ""
	var nome := Time.get_datetime_string_from_system().replace("T", "_").replace(":", "-")
	var colunas := ["segundo", "launcher_cpu_usuario", "launcher_cpu_sistema", "launcher_mb", "telas_s", "pior_ms", "motor_cpu_usuario", "motor_cpu_sistema", "motor_mb", "motor_quadros", "motor_ms", "motor_p99", "cena"]
	colunas.append_array(PARTES.keys())
	var f := FileAccess.open(pasta.path_join("sessao_" + nome + ".html"), FileAccess.WRITE)
	if f == null: return ""
	f.store_string(Perfil.preencher({"tipo": "sessao", "titulo": "Sessão · " + nome, "colunas": colunas, "linhas": _sessao, "grupos": GRUPOS, "diag": diagnostico()}))
	f.close()
	return pasta.path_join("sessao_" + nome + ".html")

func _gravar(agora: int, g: Dictionary, a: Dictionary, b: Dictionary) -> void:
	if _csv == null: return
	var v := [agora / 1000, a.get("usuario"), a.get("sistema"), a.get("mb"), g["telas"], g["pior"], b.get("usuario"), b.get("sistema"), b.get("mb"),
		_motor.get("quadros"), _motor.get("trabalho"), _motor.get("p99"), _motor.get("cena")]
	for p in PARTES: v.append(_motor.get("partes", {}).get(p))
	_sessao.append(v)
	if _sessao.size() > MAX_SESSAO: _sessao.pop_front()
	_csv.store_line(";".join(v.map(func(x): return "" if x == null else ("%.2f" % x if x is float else str(x)))))
	_csv.flush()

# ---- o que cada página mostra: linhas [tipo, nome, valor, fração, extra], desenhadas por painel_desenho.gd ----

const GRUPOS := [["Regras e montagem da tela", ["logica"]], ["Mapa do cenário", ["mapa"]], ["Cenários em HD", ["salas", "mundo", "25d"]],
	["Imagem e personagens", ["imagem"]], ["Som e vozes", ["som", "vozes"]], ["Entrega da imagem", ["entrega"]]]

static func grupo_da_parte(p: String) -> int:
	for i in GRUPOS.size():
		if p in GRUPOS[i][1]: return i
	return 0

static func _tam(b: float) -> String:
	return "%.1f MB" % (b / 1048576.0) if b >= 1048576.0 else "%.1f KB" % (b / 1024.0) if b >= 1024.0 else "%d B" % int(b)

static func _abas(ativa: int, estado: String) -> Array:
	return ["abas", "", estado, -1.0, {"nomes": [Idioma.compose("Recursos"), Idioma.compose("Funções"), Idioma.compose("Memória")], "ativa": ativa}]

static func _teclas(t: Array) -> Array:
	return ["teclas", "", "", -1.0, t.map(func(x): return [x[0], Idioma.compose(x[1])])]

static func _cartao(nome: String, valor: String, nota := "", serie := PackedFloat32Array(), estado := 0) -> Dictionary:
	return {"nome": Idioma.compose(nome), "valor": valor, "nota": nota, "serie": serie, "estado": estado}

static func _cartao_cpu(c: Dictionary, serie: PackedFloat32Array) -> Dictionary:
	if c.is_empty(): return _cartao("Processador", "—", Idioma.compose("sem medida"))
	var v: float = c["usuario"] + c["sistema"]
	return _cartao("Processador", "%d%%" % roundi(v), Idioma.compose("de um núcleo"), serie, 2 if v > 90.0 else 1 if v > 70.0 else 0)

static func _cartao_mb(c: Dictionary, serie: PackedFloat32Array) -> Dictionary:
	return _cartao("Memória", "—" if c.is_empty() else "%d MB" % roundi(c["mb"]), Idioma.compose("sem medida") if c.is_empty() else "", serie)

## O pedaço de uma lista que aparece, pela roda do mouse: {"de", "ate", "texto"}. Corrige a posição que passou do fim.
static func _pedaco(rola: Dictionary, nome: String, total: int, cabem: int) -> Dictionary:
	var de := clampi(rola.get(nome, 0), 0, maxi(0, total - cabem))
	if rola.has(nome): rola[nome] = de
	var ate := mini(total, de + cabem)
	return {"de": de, "ate": ate, "texto": Idioma.compose("%d a %d de %d") % [de + 1, ate, total] if total > cabem else ""}

static func _linhas_diag(diag: Array) -> Array:
	return diag.map(func(d): return ["diag", d["frase"], d["certeza"], -1.0, {"nivel": d["nivel"], "onde": d["onde"]}, {"dica": d["frase"] + ("\n" + d["onde"] if not String(d["onde"]).is_empty() else "")}])

static func _modos(acao: String, arvore: bool, nota := "") -> Array:
	return ["modos", "", nota, -1.0, {"nomes": [Idioma.compose("Lista"), Idioma.compose("Árvore")], "ativa": int(arvore), "acao": acao}]

## A árvore em linhas, a partir de onde ela se divide (o caminho único até lá não diz nada). Cada galho: {"no", "nivel", "chave",
## "aberto"}. Sem escolha do usuário, abre sozinho o que pesa mais de um quarto do total.
static func galhos(raiz: Dictionary, abertos: Dictionary, minimo := 0.001) -> Array:
	var no := raiz
	while minimo > 0.0 and no["f"].size() > 0 and no["f"][0]["v"] >= 0.98 * raiz["v"] and no["f"][0]["f"].size() > 0: no = no["f"][0]
	var r := []
	_galho(no, "", 0, maxf(raiz["v"], 0.001), abertos, r, minimo)
	return r

static func _galho(no: Dictionary, caminho: String, nivel: int, total: float, abertos: Dictionary, r: Array, minimo: float) -> void:
	var chave := (caminho + "/" + String(no["n"])).md5_text().left(16)
	var aberto: bool = abertos.get(chave, no["v"] >= 0.25 * total or nivel == 0) and no["f"].size() > 0
	r.append({"no": no, "nivel": nivel, "chave": chave, "aberto": aberto})
	if not aberto: return
	for f in no["f"]:
		if f["v"] >= minimo * total: _galho(f, chave, nivel + 1, total, abertos, r, minimo)

static func _linhas_da_arvore(raiz: Dictionary, abertos: Dictionary, rola: Dictionary, lista: String, colunas: Callable, dica: Callable, cabem := MAX_GALHOS, minimo := 0.001) -> Array:
	var g := galhos(raiz, abertos, minimo)
	var vista := _pedaco(rola, lista, g.size(), cabem)
	var r := []
	for x in g.slice(vista["de"], vista["ate"]):
		var no: Dictionary = x["no"]
		r.append(["no", no["n"], colunas.call(no), no["v"] / maxf(raiz["v"], 0.001), {"nivel": x["nivel"], "filhos": no["f"].size() > 0, "aberto": x["aberto"], "chave": x["chave"], "cor": no.get("cor", -1)},
			{"lista": lista, "total": g.size(), "dica": dica.call(no)}])
	return [vista["texto"], r]

static func _estado_ms(ms: float) -> int:
	return 2 if ms > QUADRO_MS else 1 if ms > QUADRO_MS * 0.75 else 0

## O quadro do motor como árvore: grupos (com a cor) e, dentro, as partes que gastaram algo. "p" é o tempo no pior quadro.
static func arvore_do_quadro(m: Dictionary) -> Dictionary:
	var raiz := {"n": Idioma.compose("Quadro do motor"), "v": m["trabalho"], "p": m["pior"], "s": 0.0, "f": []}
	for i in GRUPOS.size():
		var g := {"n": Idioma.compose(GRUPOS[i][0]), "v": 0.0, "p": 0.0, "s": 0.0, "f": [], "cor": i}
		for p in GRUPOS[i][1]:
			var v: float = m["partes"].get(p, 0.0)
			if v < 0.005: continue
			g["v"] += v
			g["p"] += m["nopior"].get(p, 0.0)
			g["f"].append({"n": Idioma.compose(PARTES[p]), "v": v, "p": m["nopior"].get(p, 0.0), "s": v, "f": [], "cor": i})
		if g["f"].size() == 1: g = g["f"][0]   # (um galho só não ajuda)
		if g["v"] > 0.0: raiz["f"].append(g)
	_por_peso(raiz)
	return raiz

static func _por_peso(no: Dictionary) -> void:
	no["f"].sort_custom(func(a, b): return a["v"] > b["v"])
	for f in no["f"]: _por_peso(f)

const TIPOS := [["Vozes", ["mapa_voz"]], ["Som e música", ["audio_externo", "orquestra", "trilha"]], ["Textos", ["texto_nativo", "textos_jogo", "catalogo_interface"]],
	["Imagem e cenários", ["cenario_hd", "mundo_25d", "personagens_hd", "sprites_hd", "retratos", "mapa_edicoes", "laterais_objetos", "efeitos_video", "profundidade"]]]

## Os mods ligados por tipo. "v" é o tamanho em disco; "t", o tempo das partes do motor que o galho usa (sem repetir parte).
static func arvore_dos_mods(mods: Array, partes: Dictionary) -> Dictionary:
	var raiz := {"n": Idioma.compose("Mods ligados: %d") % mods.size(), "v": 0.0, "s": 0.0, "t": -1.0, "usa": "", "f": []}
	var tipos := {}
	for x in mods:
		var tipo := "Regras, menus e telas"
		for t in TIPOS:
			if t[1].any(func(k): return x["opcao"].has(k)): tipo = t[0]
		if not tipos.has(tipo): tipos[tipo] = {"n": Idioma.compose(tipo), "v": 0.0, "s": 0.0, "t": -1.0, "usa": "", "f": [], "partes": {}}
		var g: Dictionary = tipos[tipo]
		var usa := partes_do_mod(x["opcao"])
		for p in usa: g["partes"][p] = true
		var bytes := maxf(0.0, x["bytes"])
		g["v"] += bytes
		raiz["v"] += bytes
		g["f"].append({"n": x["nome"], "v": bytes, "s": bytes, "t": tempo_do_mod(x["opcao"], partes), "usa": ", ".join(usa.map(func(p): return Idioma.compose(PARTES[p]))), "f": []})
	for g in tipos.values():
		for p in g["partes"]:
			if partes.has(p): g["t"] = maxf(0.0, g["t"]) + partes[p]
		raiz["f"].append(g)
	_por_peso(raiz)
	return raiz

static func montar(g: Dictionary, c_eu: Dictionary, jogando: bool, c_motor: Dictionary, m: Dictionary, parado: bool, mods: Array, h: Dictionary = {}, rola: Dictionary = {}, abertos: Dictionary = {}, diag: Array = []) -> Array:
	var nada := PackedFloat32Array()
	var r := [_abas(0, "")]
	r.append_array(_linhas_diag(diag))
	if jogando:
		var cena := Idioma.compose("cena %d") % int(m["cena"]) if m.get("cena", -1.0) >= 0 else ""
		r.append(["titulo", Idioma.compose("Motor (o jogo)"), Idioma.compose("Partida parada: últimos números.") if parado else cena, -1.0])
		var cartoes := [_cartao_cpu(c_motor, h.get("cpu_motor", nada)), _cartao_mb(c_motor, h.get("mb_motor", nada))]
		if m.is_empty():
			r.append(["cartoes", "", "", -1.0, cartoes])
			r.append(["nota", Idioma.compose("Esperando a primeira medida do motor…"), "", -1.0])
		else:
			cartoes.append(_cartao("Trabalho por quadro", "%.1f ms" % m["trabalho"], "", h.get("ms", nada), _estado_ms(m["trabalho"])))
			cartoes.append(_cartao("Pior quadro", "%.1f ms" % m["pior"], Idioma.compose("99%% até %d ms") % int(m["p99"]), nada, _estado_ms(m["pior"])))
			r.append(["cartoes", "", "", -1.0, cartoes])
			r.append(["grafico", "", "", -1.0, {"ms": h.get("quadros", nada), "max": MAX_HIST, "limite": "16,7", "dica": Idioma.compose("%.1f ms, há %.1f s"), "acima": Idioma.compose("%d quadros atrasados")}])
			var somas := []
			for i in GRUPOS.size():
				var s := 0.0
				for p in GRUPOS[i][1]: s += m["partes"].get(p, 0.0)
				somas.append([i, s])
			var falhou := ""
			if m["pulados"] + m["paradas"] > 0: falhou = Idioma.compose(" · sem imagem: %d · pausas: %d") % [int(m["pulados"]), int(m["paradas"])]
			r.append(["orcamento", "", "", -1.0, {"partes": somas, "total": Idioma.compose("%.1f de 16,7 ms usados") % m["trabalho"] + falhou, "livre": Idioma.compose("livre: %.1f ms") % maxf(0.0, QUADRO_MS - m["trabalho"])}])
			var quadro := arvore_do_quadro(m)
			var a := _linhas_da_arvore(quadro, abertos, rola, "partes", func(no): return "%.2f ms|%.1f ms" % [no["v"], no["p"]],
				func(no): return String(no["n"]) + "\n" + Idioma.compose("%.1f%% do quadro de 16,7 ms") % (100.0 * no["v"] / QUADRO_MS), MAX_PARTES, 0.0)
			r.append(["colunas", Idioma.compose("Parte do quadro") + ("  ·  " + a[0] if not String(a[0]).is_empty() else ""), Idioma.compose("média|no pior"), -1.0])
			r.append_array(a[1])
	r.append(["titulo", Idioma.compose("Launcher (menus e interface)"), Idioma.compose("vídeo: %d MB · %d desenhos por tela") % [roundi(g["video_mb"]), int(g["chamadas"])]
		+ (Idioma.compose(" · envio e espera: %.1f ms") % g["envio"] if g.get("envio", 0.0) > 0.0 else ""), -1.0])
	r.append(["cartoes", "", "", -1.0, [_cartao_cpu(c_eu, h.get("cpu_eu", nada)), _cartao_mb(c_eu, h.get("mb_eu", nada)),
		_cartao("Telas por segundo", str(roundi(g["telas"])), Idioma.compose("pior intervalo: %.1f ms") % g["pior"]),
		_cartao("Placa por tela", "%.1f ms" % g["placa"], Idioma.compose("scripts: %.2f ms") % g["script"], nada, _estado_ms(g["placa"]))]])
	var lista := arvore_dos_mods(mods, m.get("partes", {}))
	var b := _linhas_da_arvore(lista, abertos, rola, "mods", func(no): return (_tam(no["v"]) if no["v"] >= 0.0 else "…") + (("|" + ("%.2f ms" % no["t"] if no["t"] >= 0.0 else "—")) if jogando else ""),
		func(no): return String(no["n"]) + ("\n" + Idioma.compose("trabalha em: %s") % no["usa"] if not String(no["usa"]).is_empty() else ""), MAX_MODS_JOGO if jogando else MAX_MODS, -1.0)
	r.append(["colunas", Idioma.compose("Mods") + ("  ·  " + b[0] if not String(b[0]).is_empty() else ""), Idioma.compose("em disco|por quadro") if jogando else Idioma.compose("em disco"), -1.0])
	r.append_array(b[1])
	r.append(_teclas([["F3", "fecha"], ["F4", "funções ao vivo"], ["F5", "próxima página"], ["F8", "relatório da sessão"]]))
	return r

static func montar_funcoes(p: Dictionary, andamento: String, rola: Dictionary = {}, jogando := true, parada := false, arvore := false, abertos: Dictionary = {}, diag: Array = []) -> Array:
	var r := [_abas(1, andamento)]
	r.append_array(_linhas_diag(diag))
	if p.is_empty():
		r.append(["nota", Idioma.compose("Lendo as funções do motor…") if jogando else Idioma.compose("As funções aparecem aqui, ao vivo, durante a partida."), "", -1.0])
		r.append(_teclas([["F3", "fecha"], ["F5", "próxima página"]]))
		return r
	var t := maxf(0.001, p["trabalho"])
	var q: float = QUADRO_MS / p["ms"]   # de ms gravados para ms por quadro
	var cara: Array = p["funcoes"][0] if not p["funcoes"].is_empty() else ["—", 0.0, 0.0]
	r.append(["cartoes", "", "", -1.0, [_cartao("Trabalho por quadro", "%.1f ms" % (t * q), Idioma.compose("de 16,7 ms"), PackedFloat32Array(), _estado_ms(t * q)),
		_cartao("Motor ocupado", "%d%%" % roundi(100.0 * t / p["ms"]), Idioma.compose("o resto é espera")), _cartao("Mais cara", String(cara[0]), "%.1f%%" % (100.0 * cara[1] / t))]])
	var amostras: int = p.get("tudo", {}).get("amostras", 0)
	var perdidas: int = p.get("tudo", {}).get("perdidas", 0)
	if perdidas * 100 > amostras: r.append(["nota", Idioma.compose("%d%% das amostras não couberam: os números abaixo são só das outras.") % roundi(100.0 * perdidas / maxi(1, amostras)), "", -1.0])
	if not p["simbolos"]: r.append(["nota", Idioma.compose("Sem simbolos.txt ao lado do motor: só endereços."), "", -1.0])
	if arvore and p.has("arvore"):
		var a := _linhas_da_arvore(p["arvore"], abertos, rola, "arvore", func(no): return "%.1f%%|%.2f ms" % [100.0 * no["v"] / t, no["v"] * q],
			func(no): return String(no["n"]) + "\n" + Idioma.compose("nela mesma: %.2f ms por quadro") % (no["s"] * q) + "\n" + Idioma.compose("com o que chama: %.2f ms por quadro") % (no["v"] * q), MAX_GALHOS - 2 * diag.size())
		r.append(_modos("funcoes", true, a[0]))
		r.append(["colunas", Idioma.compose("Quem chama quem"), Idioma.compose("do trabalho|por quadro"), -1.0])
		r.append_array(a[1])
		r.append(_teclas([["F3", "fecha"], ["F4", "continua" if parada else "congela"], ["F5", "próxima página"], ["F8", "gráfico das chamadas"]]))
		return r
	r.append(_modos("funcoes", false))
	# as que gastam nelas mesmas; e as que pesam pelo que chamam (sem main e o resto do caminho até o quadro)
	var chamam: Array = p["funcoes"].filter(func(f): return f[2] < 0.98 * t and f[2] > f[1] * 1.05 and not String(f[0]).begins_with("["))
	chamam.sort_custom(func(a, b): return a[2] > b[2])
	for bloco in [["Gastam nelas mesmas", p["funcoes"], 1, "proprio"], ["Pesam com tudo o que chamam", chamam, 2, "total"]]:
		var lista: Array = bloco[1].filter(func(f): return f[bloco[2]] >= 0.0005 * t)
		var vista := _pedaco(rola, bloco[3], lista.size(), MAX_FUNCOES - diag.size())
		r.append(["titulo", Idioma.compose(bloco[0]), vista["texto"], -1.0])
		r.append(["colunas", Idioma.compose("Função do motor"), Idioma.compose("do trabalho|por quadro"), -1.0])
		for i in range(vista["de"], vista["ate"]):
			var f: Array = lista[i]
			var v: float = f[bloco[2]]
			r.append(["parte", f[0], "%.1f%%|%.2f ms" % [100.0 * v / t, v * q], v / t, null, {"lista": bloco[3], "total": lista.size(),
				"dica": "%s\n" % f[0] + Idioma.compose("nela mesma: %.2f ms por quadro") % (f[1] * q) + "\n" + Idioma.compose("com o que chama: %.2f ms por quadro") % (f[2] * q)}])
	r.append(_teclas([["F3", "fecha"], ["F4", "continua" if parada else "congela"], ["F5", "próxima página"], ["F8", "gráfico das chamadas"]]))
	return r

static func _dica_pilha(x: Dictionary) -> String:
	return Idioma.compose("%s em %d blocos · pico %s") % [_tam(x["vivos"]), x["blocos"], _tam(x["pico"])] + "\n" + "\n".join(Array(x["pilha"]).slice(0, 12).map(func(f): return "← " + f))

static func montar_memoria(m: Dictionary, andamento: String, jogando: bool, mb: float, guardas: bool, relatorio: bool, rola: Dictionary = {}, arvore := false, abertos: Dictionary = {}, sem_mapa := false) -> Array:
	var r := [_abas(2, andamento)]
	if sem_mapa:
		r.append(["nota", Idioma.compose("Este motor não tem o mapa da memória: é ferramenta de desenvolvimento."), "", -1.0])
		r.append(["nota", Idioma.compose("Compile o motor com -DCT_DEV_MEMORIA=ON para usar esta página."), "", -1.0])
		r.append(_teclas([["F3", "fecha"], ["F5", "próxima página"]]))
		return r
	if not jogando:
		r.append(["titulo", Idioma.compose("Guardas na próxima partida"), Idioma.compose("Ligado" if guardas else "Desligado"), -1.0])
		r.append(["nota", Idioma.compose("As guardas acham escrita fora do bloco, free repetido e ponteiro solto. O jogo fica mais lento."), "", -1.0])
	if m.is_empty():
		if jogando: r.append(["nota", Idioma.compose("Esperando o primeiro mapa…"), "", -1.0])
	else:
		var t: Dictionary = m["totais"]
		var com: bool = int(t["modo"]) == 2
		var problemas: int = m["erros"].size() + m["pontas"].size()
		r.append(["cartoes", "", "", -1.0, [_cartao("Memória viva", _tam(t["bytes"]), Idioma.compose("%d blocos") % int(t["blocos"])), _cartao("Variáveis globais", _tam(t["fixa"]), Idioma.compose("fixas")),
			_cartao("Reservas por segundo", str(roundi(t["reservas"] / maxf(1.0, t["segundos"]))), Idioma.compose("processo: %d MB") % roundi(mb) if jogando and mb > 0.0 else ""),
			_cartao("Problemas", str(problemas) if com else "—", Idioma.compose("erros e ponteiros soltos") if com else Idioma.compose("sem guardas"), PackedFloat32Array(), 2 if not m["erros"].is_empty() else 1 if problemas > 0 else 0)]])
		if not com: r.append(["nota", Idioma.compose("Sem guardas: conta só o que foi reservado depois de abrir esta página."), "", -1.0])
		for e in m["erros"].slice(0, MAX_PROBLEMAS):
			r.append(["mal", Memoria.curto(e["reservou"]), Idioma.compose(["escreveu depois do fim", "free repetido", "escreveu depois do free"][clampi(e["tipo"] - 1, 0, 2)]), -1.0])
		for x in m["pontas"].slice(0, MAX_PROBLEMAS): r.append(["aviso", x["onde"], Idioma.compose("ponteiro solto"), -1.0])
		var total := maxf(1.0, t["bytes"])
		var galho := _linhas_da_arvore(m["arvore"], abertos, rola, "arvore_mem", func(no): return "%.1f%%|%s" % [100.0 * no["v"] / total, _tam(no["v"])],
			func(no): return String(no["n"]) + "\n" + Idioma.compose("reservou direto: %s") % _tam(no["s"]) + "\n" + Idioma.compose("com o que chama: %s") % _tam(no["v"]), 18 - ceili(1.1 * (mini(MAX_PROBLEMAS, m["erros"].size()) + mini(MAX_PROBLEMAS, m["pontas"].size())))) if arvore and m.has("arvore") else []
		r.append(_modos("memoria", arvore, galho[0] if not galho.is_empty() else ""))
		if not galho.is_empty():
			r.append(["colunas", Idioma.compose("Quem chama quem"), Idioma.compose("da memória|vivos"), -1.0])
			r.append_array(galho[1])
		var donos: Array = Memoria.maiores(m, "vivos", 40) if galho.is_empty() else []
		if not donos.is_empty():
			r.append(["titulo", Idioma.compose("Quem ocupa a memória"), Idioma.compose("a área é o tamanho"), -1.0])
			r.append(["mapa", "", "", -1.0, donos.map(func(x): return [x["pilha"][0] if not x["pilha"].is_empty() else "?", x["vivos"], _tam(x["vivos"]), _dica_pilha(x)])])
		for bloco in [["Perdida: ninguém alcança", "perdidos", "bperdidos"], ["Cresceu desde a marca", "novos", "bnovos"]]:
			var l: Array = Memoria.maiores(m, bloco[1], 1000)
			if l.is_empty(): continue
			var vista := _pedaco(rola, bloco[1], l.size(), MAX_LUGARES if galho.is_empty() else 3)
			r.append(["titulo", Idioma.compose(bloco[0]), vista["texto"], -1.0])
			r.append(["colunas", Idioma.compose("Quem reservou"), Idioma.compose("tamanho|blocos"), -1.0])
			for x in l.slice(vista["de"], vista["ate"]): r.append(["parte", Memoria.curto(x["pilha"]), "%s|%d" % [_tam(x[bloco[1]]), x[bloco[2]]], x[bloco[1]] / maxf(1.0, l[0][bloco[1]]), null,
				{"lista": bloco[1], "total": l.size(), "dica": _dica_pilha(x)}])
	var t2 := [["F3", "fecha"], ["F4", "segue os ponteiros e marca" if jogando else "liga ou desliga as guardas"], ["F5", "próxima página"]]
	if relatorio: t2.append(["F8", "relatório"])
	r.append(_teclas(t2))
	return r

func _draw() -> void:
	if linhas.is_empty(): return
	var tela := get_viewport_rect().size
	_area = Desenho.desenhar(self, get_theme_default_font(), linhas, tela, _lugar, _mouse)
	var z := _zona_em(_mouse, "dica") if not _arrasta else {}
	if not z.is_empty(): Desenho.dica(self, get_theme_default_font(), z["dica"], _mouse, tela)
