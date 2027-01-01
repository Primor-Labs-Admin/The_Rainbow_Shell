extends RefCounted
# The Rainbow Shell: o importador de ROM que a tela "Importar ROM" (main.gd, aba ROM) chama.
# Desenho em docs/PRIMEIRA_EXECUCAO.md. Ele só ORQUESTRA: quem confere a ROM, extrai os dados e confere o hash é o
# extrator tools/primeira_execucao.py, rodado num processo à parte (numa thread, para a tela não travar).
# Nunca apaga nada do usuário: apagar a ROM é da tela (dois A seguidos, lixeira).
#
# Interface combinada com a tela:
#   iniciar(rom, pasta_dados) -> {"ok", "erro"}       começa a conversão (volta na hora; o trabalho anda numa thread)
#   etapas() -> [{"nome", "estado": falta|andando|feito|erro}]
#   terminou() -> bool       resultado() -> {"ok", "erro"}
#   guardar_sombra(rom, pasta) -> {"ok", "erro"}       cópia conferida em pasta/sombra/ct_usa.sfc (só o modo sombra usa)
#   jogar() -> bool                                    abre o motor nativo com os dados convertidos (false se não houver)
#
# Onde acha o extrator (o primeiro que existir):
#   1. pacote: <pasta do executável>/setup/python/bin/python3 (Windows: setup\python\python.exe) e
#      <pasta do executável>/setup/kit/tools/primeira_execucao.py, com o oráculo em setup/oraculo/ct(.exe)
#   2. desenvolvimento: variáveis TRS_PYTHON e TRS_EXTRATOR, ou python3 do sistema + tools/primeira_execucao.py do
#      repositório (godot/project/../../tools)
# Sem nenhum dos dois, iniciar() devolve o erro "falta o extrator" e nada é lido.

const ETAPAS := ["Conferir a ROM", "Extrair os dados", "Validar", "Extrair os sprites", "Concluir"]

var _estado: Array = []
var _fim := false
var _res := {"ok": false, "erro": ""}
var _thread: Thread = null
var _mutex := Mutex.new()
var _dados := ""
var _progresso := ""
var _log: PackedStringArray = []


func _init() -> void:
	_zera()


func _zera() -> void:
	_estado = []
	for n in ETAPAS:
		_estado.append({"nome": n, "estado": "falta"})
	_fim = false
	_res = {"ok": false, "erro": ""}
	_progresso = ""
	_log = PackedStringArray()


# ---- onde está o extrator ---------------------------------------------------------------------------------------

static func _pasta_exe() -> String:
	return OS.get_executable_path().get_base_dir()


static func extrator() -> Dictionary:
	var base := _pasta_exe().path_join("setup")
	var py := base.path_join("python").path_join("python.exe" if OS.get_name() == "Windows" else "bin/python3")
	var kit := base.path_join("kit").path_join("tools").path_join("primeira_execucao.py")
	# Linux DEV kit uses the system Python and builds the oracle locally.
	if OS.get_name() == "Linux" and FileAccess.file_exists(kit) and FileAccess.file_exists(base.path_join("kit/motor-fonte.json")) and FileAccess.file_exists(base.path_join("kit/motor-fonte.tar")):
		var system_py := OS.get_environment("TRS_PYTHON")
		return {"python": py if FileAccess.file_exists(py) else (system_py if system_py != "" else "python3"), "script": kit, "oraculo": "", "pacote": true}
	if FileAccess.file_exists(py) and FileAccess.file_exists(kit):
		var orac := base.path_join("oraculo").path_join("ct.exe" if OS.get_name() == "Windows" else "ct")
		return {"python": py, "script": kit, "oraculo": orac if FileAccess.file_exists(orac) else "", "pacote": true}
	var py_dev := python()
	var sc_dev := OS.get_environment("TRS_EXTRATOR")
	if sc_dev == "":
		sc_dev = ProjectSettings.globalize_path("res://").path_join("../../tools/primeira_execucao.py").simplify_path()
	# Windows: o pacote traz o oráculo pronto (sem compilador na máquina do jogador); o lançador o indica aqui.
	var orac_dev := OS.get_environment("TRS_ORACULO")
	if orac_dev != "" and not FileAccess.file_exists(orac_dev):
		orac_dev = ""
	if FileAccess.file_exists(sc_dev):
		return {"python": py_dev, "script": sc_dev, "oraculo": orac_dev, "pacote": false}
	return {}


# O Python dos ajudantes: TRS_PYTHON (o do pacote: no Windows, o embutido em kit/setup/python), senão o do sistema.
static func python() -> String:
	var p := OS.get_environment("TRS_PYTHON")
	if p != "":
		return p
	return "python" if OS.get_name() == "Windows" else "python3"


static func pasta_trabalho() -> String:
	return OS.get_cache_dir().path_join("the-rainbow-shell").path_join("extrator")


# ---- conversão --------------------------------------------------------------------------------------------------

func iniciar(rom: String, pasta_dados: String) -> Dictionary:
	if pid_preparo > 0:
		return {"ok": false, "erro": "conclua a preparação de mods primeiro"}
	if _thread != null and _thread.is_alive():
		return {"ok": false, "erro": "já há uma conversão andando"}
	if _thread != null:
		_thread.wait_to_finish()
		_thread = null
	_zera()
	var ex := extrator()
	if ex.is_empty():
		return {"ok": false, "erro": "falta o extrator do pacote (pasta setup/ ao lado do programa). Nenhum arquivo foi lido."}
	if not FileAccess.file_exists(rom):
		return {"ok": false, "erro": "não achei o arquivo " + rom}
	_dados = pasta_dados
	var args := PackedStringArray(["-I", ex["script"], "--rom", rom, "--dados", pasta_dados,
		"--sombra", pasta_dados.path_join("sombra"), "--trabalho", pasta_trabalho()])
	if ex["oraculo"] != "":
		args.append_array(["--oraculo", ex["oraculo"]])
	_marca(0, "andando")
	_thread = Thread.new()
	_thread.start(_roda.bind(ex["python"], args))
	return {"ok": true, "erro": ""}


func _marca(i: int, e: String) -> void:
	_mutex.lock()
	_estado[i]["estado"] = e
	_mutex.unlock()


func _atual() -> int:
	for i in _estado.size():
		if _estado[i]["estado"] == "andando":
			return i
	return -1


# Roda na thread: lê as linhas do extrator e move as etapas.
func _roda(python: String, args: PackedStringArray) -> void:
	var p := OS.execute_with_pipe(python, args, false)
	if p.is_empty():
		_termina(false, "não consegui abrir o extrator (" + python + ")")
		return
	var io: FileAccess = p["stdio"]
	var pid: int = p["pid"]
	var recusa := ""
	while true:
		var linha := io.get_line()
		if linha == "" and io.get_error() != OK:
			if not OS.is_process_running(pid):
				break
			OS.delay_msec(50)
			continue
		_mutex.lock()
		_log.append(linha)
		_mutex.unlock()
		if linha.begins_with("primeira: 2/6"):
			_marca(0, "feito"); _marca(1, "andando")
		elif linha.begins_with("primeira: 3/6"):
			_marca(1, "feito"); _marca(2, "andando")
		elif linha.begins_with("primeira: 5/6"):
			_marca(2, "feito"); _marca(3, "andando")
			_mutex.lock(); _progresso = ""; _mutex.unlock()
		elif linha.begins_with("primeira: 6/6"):
			_marca(3, "feito"); _marca(4, "andando")
		elif linha.begins_with("progresso: "):
			_mutex.lock(); _progresso = linha.substr(11); _mutex.unlock()
		elif linha.contains("ROM RECUSADA: "):
			recusa = linha.split("ROM RECUSADA: ", true, 1)[1]
		elif linha.contains("HASH DIFERENTE"):
			recusa = "os dados gerados saíram diferentes do esperado; nada foi instalado. Avise o desenvolvedor."
		elif linha.contains("SPRITES NÃO CONFERIRAM"):
			recusa = "os sprites em PNG não conferiram; os dados ficaram instalados e o jogo usa os sprites originais. Importe de novo ou avise o desenvolvedor."
		elif linha.begins_with("primeira: ERRO: ") and recusa == "":
			recusa = linha.substr(16)
		elif linha.contains("EXTRAÇÃO FALHOU") and recusa == "":
			recusa = "a extração falhou; o registro ficou em extracao-falhou.log, ao lado da pasta de dados."
	while OS.is_process_running(pid):
		OS.delay_msec(50)
	var cod := OS.get_process_exit_code(pid)
	var msg := {0: "", 1: "esta não é a ROM certa (Chrono Trigger americano): " + recusa, 2: recusa,
		3: recusa, 5: "pastas inválidas", 6: recusa}
	_termina(cod == 0, "" if cod == 0 else String(msg.get(cod, "o extrator parou (código %d)" % cod)))


func _termina(ok: bool, erro: String) -> void:
	_mutex.lock()
	var i := _atual()
	if ok:
		for e in _estado:
			e["estado"] = "feito"
	elif i >= 0:
		_estado[i]["estado"] = "erro"
	else:
		_estado[0]["estado"] = "erro"
	_res = {"ok": ok, "erro": erro}
	_fim = true
	_mutex.unlock()


func etapas() -> Array:
	_mutex.lock()
	var c := _estado.duplicate(true)
	if _progresso != "" and c[1]["estado"] == "andando":
		c[1]["nome"] = "Extrair os dados (%s)" % _progresso
	elif _progresso != "" and c[3]["estado"] == "andando":
		c[3]["nome"] = "Extrair os sprites (%s)" % _progresso
	_mutex.unlock()
	return c


func terminou() -> bool:
	_mutex.lock()
	var f := _fim
	_mutex.unlock()
	if f and _thread != null:
		_thread.wait_to_finish()
		_thread = null
	return f


func resultado() -> Dictionary:
	_mutex.lock()
	var r := _res.duplicate()
	_mutex.unlock()
	return r


func registro() -> PackedStringArray:
	_mutex.lock()
	var l := _log.duplicate()
	_mutex.unlock()
	return l


# ---- cópia para o modo sombra (síncrona: ~4 MB, menos de 1 s) ---------------------------------------------------

func guardar_sombra(rom: String, pasta: String) -> Dictionary:
	var ex := extrator()
	if ex.is_empty():
		return {"ok": false, "erro": "falta o extrator do pacote (pasta setup/ ao lado do programa)"}
	var saida := []
	var cod := OS.execute(ex["python"], PackedStringArray(["-I", ex["script"], "--copia-sombra", "--rom", rom,
		"--dados", pasta, "--sombra", pasta.path_join("sombra")]), saida, true)
	if cod == 0:
		return {"ok": true, "erro": ""}
	var t := "".join(saida)
	if t.contains("ROM RECUSADA: "):
		return {"ok": false, "erro": "esta não é a ROM certa: " + t.split("ROM RECUSADA: ", true, 1)[1].strip_edges()}
	return {"ok": false, "erro": "a cópia não foi guardada (código %d)" % cod}


func sombra_caminho(pasta: String) -> String:
	return pasta.path_join("sombra").path_join("ct_usa.sfc")


# ---- jogar ------------------------------------------------------------------------------------------------------

# O motor nativo compilado sem tabelas dentro (CT_DATAFREE), que vai no pacote ao lado do programa.
static func motor() -> String:
	var nome := "TheRainbowShell-motor" + (".exe" if OS.get_name() == "Windows" else "")
	var p := _pasta_exe().path_join("motor").path_join(nome)
	if FileAccess.file_exists(p):
		return p
	var dev := OS.get_environment("TRS_MOTOR")
	return dev if dev != "" and FileAccess.file_exists(dev) else ""


# Preparador confiável instalado separadamente: nunca carregar scripts de mod importado.
# Sem ferramenta ou recibo, o motor original continua disponível.
var pid_preparo := -1
var _preparo_margens := false


func preparar_mods(conjunto: String, raiz: String, rom: String) -> Dictionary:
	if pid_preparo > 0:
		return {"ok": false, "erro": "Já há uma preparação de mods em andamento."}
	if pid_jogo > 0 and OS.is_process_running(pid_jogo):
		return {"ok": false, "erro": "Feche o motor antes de preparar mods."}
	if _thread != null and _thread.is_alive():
		return {"ok": false, "erro": "A conversão original ainda está em andamento."}
	var rx := RegEx.new()
	rx.compile("^[a-z0-9_]{1,40}=[a-zA-Z0-9_-]{1,64}(\\+[a-z0-9_]{1,40}=[a-zA-Z0-9_-]{1,64})*$")
	if conjunto.length() > 250 or rx.search(conjunto) == null:
		return {"ok": false, "erro": "Seleção de preparação inválida."}
	if _dados == "" or not FileAccess.file_exists(_dados.path_join("motor-base.json")):
		return {"ok": false, "erro": "Esta base ainda não tem recibo de preparação do motor (trsbase/1)."}
	if not FileAccess.file_exists(rom):
		return {"ok": false, "erro": "ROM original local indisponível para preparar a seleção."}
	if not DirAccess.dir_exists_absolute(raiz):
		return {"ok": false, "erro": "Pasta de mods instalados indisponível."}
	var script := OS.get_environment("TRS_PREPARADOR")
	if script == "" or not script.is_absolute_path() or not FileAccess.file_exists(script):
		return {"ok": false, "erro": "Ferramenta de preparação externa não configurada (TRS_PREPARADOR)."}
	pid_preparo = OS.create_process(python(), PackedStringArray(["-I", script, "montar", conjunto,
		"--rom", rom, "--base", _dados, "--mods-dir", raiz]))
	return {"ok": pid_preparo > 0, "erro": "" if pid_preparo > 0 else "Não foi possível iniciar o preparador."}

# Trusted, separately distributed extractor. Never execute files inside imported mods.
func preparar_margens(selecao: String, raiz: String) -> Dictionary:
	if pid_preparo > 0 or (pid_jogo > 0 and OS.is_process_running(pid_jogo)) or (_thread != null and _thread.is_alive()):
		return {"ok":false,"erro":"Conclua a operação em andamento."}
	var parts := selecao.split("=")
	var re_id := RegEx.new()
	re_id.compile("^[a-z0-9_]{1,40}$")
	var re_opt := RegEx.new()
	re_opt.compile("^[a-zA-Z0-9_-]{1,64}$")
	if parts.size() != 2 or re_id.search(parts[0]) == null or re_opt.search(parts[1]) == null or raiz.is_empty():
		return {"ok":false,"erro":"Seleção de margens inválida."}
	var rel := String(parts[0]) + "/mod.json"
	var fmt = preload("res://mods.gd")
	if not preload("res://mods_audio.gd").arquivo_seguro(raiz, rel):
		return {"ok":false,"erro":"Extensão de margens ausente."}
	var m = JSON.parse_string(FileAccess.get_file_as_string(raiz.path_join(rel)))
	if fmt._validate(m) != "" or m.get("id") != parts[0]:
		return {"ok":false,"erro":"Manifesto de margens inválido."}
	var chosen := false
	for o in m["options"]:
		if o["id"] == parts[1] and o.get("margens_locais") == "CTWD/3":
			chosen = true
	if not chosen or _dados.is_empty() or not FileAccess.file_exists(_dados.path_join("ct_assets.dat")):
		return {"ok":false,"erro":"Margens não selecionadas ou base local indisponível."}
	if fmt.margens_locais_validas(_dados):
		return {"ok":false,"erro":"Recurso local já válido; selecione JOGAR."}
	var script := OS.get_environment("TRS_WIDE_EXTRACTOR")
	if script.is_empty() or not script.is_absolute_path() or not FileAccess.file_exists(script):
		return {"ok":false,"erro":"Configure o extrator externo confiável TRS_WIDE_EXTRACTOR."}
	var d := DirAccess.open(_dados)
	var pending := _dados.path_join("ct_wide.pending")
	if d == null or d.is_link("ct_wide.pending") or d.is_link("ct_wide.dat") or d.dir_exists("ct_wide.pending") or d.dir_exists("ct_wide.dat"):
		return {"ok":false,"erro":"Destino de margens inseguro."}
	if FileAccess.file_exists(pending) and DirAccess.remove_absolute(pending) != OK:
		return {"ok":false,"erro":"Não foi possível limpar o arquivo temporário."}
	pid_preparo = OS.create_process(python(), PackedStringArray(["-I",script,"-o",pending]))
	_preparo_margens = pid_preparo > 0
	return {"ok":_preparo_margens,"erro":"" if _preparo_margens else "Não foi possível iniciar o extrator."}

func preparo_resultado() -> Dictionary:
	if pid_preparo <= 0:
		return {"fim": true, "ok": false, "erro": "Nenhuma preparação iniciada."}
	if OS.is_process_running(pid_preparo):
		return {"fim": false, "ok": false, "erro": ""}
	var rc := OS.get_process_exit_code(pid_preparo)
	pid_preparo = -1
	if _preparo_margens:
		_preparo_margens = false
		var tmp := _dados.path_join("ct_wide.pending")
		var d := DirAccess.open(_dados)
		var valid := rc == 0 and d != null and not d.is_link("ct_wide.dat") and preload("res://mods.gd").margens_locais_validas(_dados,"ct_wide.pending")
		if valid and DirAccess.rename_absolute(tmp, _dados.path_join("ct_wide.dat")) == OK:
			return {"fim":true,"ok":true,"erro":""}
		if FileAccess.file_exists(tmp):
			DirAccess.remove_absolute(tmp)
		return {"fim":true,"ok":false,"erro":"Extração local recusada: saída inválida ou fonte indisponível."}
	return {"fim": true, "ok": rc == 0, "erro": "" if rc == 0 else "Preparação recusada (código %d). Consulte o registro local." % rc}

var pid_jogo := -1
var session_dir := ""
var embedded := false
var pular_quadros := "auto"   # video_display.gd PULAR
var som_recente := false      # o motor guarda os últimos segundos de som para o chamado
func fechar_sessao() -> void:
	if session_dir.is_empty():
		return
	for marker in ["mini-on","mini-off","paused","paused.tmp","pause-kind","pause-kind.tmp","resume","pause","quit","save-state","save-state-2","save-state-3","save-result","save-result.tmp","input","input.tmp","frame","frame.tmp","frame.lnk","fq0","fq1","fq2","fq3","fq0.tmp","fq1.tmp","fq2.tmp","fq3.tmp","world-map","world-map.tmp","battle-hud","battle-hud.tmp","start-pause","f6","f7","f9","f10","f12","fast-status","fast-status.tmp","ui","ui.tmp","ui-theme","ui-theme.tmp","ui-janela","ui-janela.tmp","rostos","rostos.tmp","som-recente.wav","som-recente.wav.tmp"]:
		DirAccess.remove_absolute(session_dir.path_join(marker))
	DirAccess.remove_absolute(session_dir)
	session_dir = ""
func sessao_pausada() -> bool:
	return not session_dir.is_empty() and FileAccess.file_exists(session_dir.path_join("paused"))
func pedir_retomada() -> bool:
	if not sessao_pausada():
		return false
	var f := FileAccess.open(session_dir.path_join("resume"),FileAccess.WRITE)
	if f == null:
		return false
	f.store_string("1")
	f.close()
	return true
var erro_jogo := ""
var auto_checkpoint := false
var quick_checkpoint := false
var map_history := false
var minimapa := true          # o mapinha do mundo no canto; a caixa do Start liga e desliga durante a partida
var tema_visual := "abalone"
var adaptive_render := false
var mmpx := false
var interface_language := "pt"   # native launcher interface language, separate from content
var personagens := ""     # personagens com figura no tema Rebirth, um algarismo cada (rebirth/personagens.gd)
var ui_abalone := true   # DEV09: interface Abalone no jogo (TUI1); o motor só registra quando integrado
var menu_batalha_compacto := true   # 13/12/2026 (opção A): menu de combate ao lado de quem age; requer a interface Abalone
var crono_falante := false
var cinematicas := false   # 01/01/2027: cinemáticas fora do jogo até segunda ordem do produtor (abertura, demonstração, choque e sumiço da Marle). true = voltam, com a opção em Geral; os arquivos e a preferência de cada jogador ficam guardados
const ABERTURA := "res://video/introducao.ogv"   # 01/01/2027: a abertura do jogo novo, no lugar do sobrevoo do mapa; independe de `cinematicas` (docs/ABERTURA_VIDEO.md)
const INTRO_VIDEO := "res://video/abertura.ogv"
const CINE_MARLE := "res://video/marle_sumico.ogv"   # 30/12: cinemática do sumiço da Marle no Telepod (720p), motor: TRS_CINE_MARLE
const CINE_CHOQUE := "res://video/choque_marle.ogv"   # 31/12: Crono esbarra na Marle na Feira (AiGamime), motor: TRS_CINE_CHOQUE
const DEMO_VIDEO := "res://video/demonstracao.ogv"   # 30/12: toca no lugar da demonstração (attract) da tela inicial parada; créditos: AIGamime
var videos_aigamime := true   # 30/12: a abertura de um jogo novo é o vídeo do canal AiGamime res://video/abertura.ogv (motor: TRS_INTRO_VIDEO); fora do modo clássico
var nomes_originais := false   # 29/12: com o jogo em português, nomes de itens, técnicas, inimigos e lugares ficam como no original (motor: CT_TEXTO_MANTER)
var cursor_segue := true   # 1.0.7: na luta, o cursor vai para quem acabou de ficar pronto (motor: TRS_CURSOR_SEGUE)
var balanceamento := 0   # 25/12: 0 original, 1 equilibrado, 2 desafiador (motor: TRS_BALANCO); fora do modo clássico (docs/BALANCEAMENTO.md)
var texto_veloc := 2   # 23/12: letras por quadro nos diálogos (1 = cartucho; motor: TRS_TEXTO_VELOC); só com a interface moderna
var mapa_hd := false   # 26/12: os sete personagens redesenhados no mapa-múndi (motor: CT_SPRITES_MUNDO; arte em mapa_mundi/)
var barra_inimigo := 0  # na luta, a vida de cada inimigo numa barra sob ele: 0 não, 1 sempre, 2 só quem já foi derrotado (motor: TRS_BARRA_INIMIGO; docs/BARRA_INIMIGO.md)
var ataque_auto := false   # 1.1.4: na luta, quem fica pronto e não é tocado ataca sozinho (motor: TRS_ATAQUE_AUTO); o jogador assume apertando qualquer tecla
# 1.1.0: imagens dos retratos e figuras novos da última partida aberta (Retratos.carregar); {} = arte do jogo.
# O launcher entrega estas imagens à interface Abalone; o motor só deixa o lugar livre com TRS_UI_RETRATOS=1.
var retratos_imagens: Dictionary = {}
var native_effect := ""
var native_wide := ""
var native_depth := ""
var native_voxel := false
# R07: uma sessão em modo visual seguro depois de o motor fechar de forma inesperada. Só esta sessão: as escolhas
# gravadas (native_*, mmpx) não mudam, e a próxima volta a usá-las.
var visual_seguro := false

# Native options are separate from the external mod whitelist.
# Lightweight build: locks off 2.5D depth, voxel diorama, MMPX and >1x/interpolated CPU effects.
func native_visual_env(classic: bool, recovery: bool, env: Dictionary) -> Dictionary:
	var out := {"CT_TE_NATIVE_EFFECT":"", "CT_TE_NATIVE_WIDE":"", "CT_TE_NATIVE_DEPTH":"", "CT_TE_MMPX":"0", "CT_TE_NATIVE_VOXEL":"0"}
	if classic or recovery or visual_seguro: return out
	if String(env.get("CT_EFFECT_MOD", "")).is_empty() and String(env.get("CT_EFFECT_PROFILE", "")).is_empty():
		var eff: String = native_effect if native_effect in ["", "original", "scanlines", "v1_000", "v1_001", "v1_100", "v1_101"] else "original"
		out["CT_TE_NATIVE_EFFECT"] = eff
	if String(env.get("CT_PRESENT_MOD", "")).is_empty() and String(env.get("CT_PRESENT_PROFILE", "")).is_empty():
		out["CT_TE_NATIVE_WIDE"] = native_wide
	return out

# Reopen already validated local data without requiring a ROM on every launch.
func usar_dados_existentes(pasta: String) -> bool:
	if pid_preparo > 0 or (_thread != null and _thread.is_alive()):
		return false
	if not pasta.is_absolute_path() or not FileAccess.file_exists(pasta.path_join("ct_assets.dat")):
		return false
	_dados = pasta
	return true

func dados_atuais() -> String:
	return _dados

func jogar(recovery: bool = false, boot_pick: String = "", boot_sha: String = "") -> bool:
	return jogar_com_mods({},recovery,boot_pick,boot_sha,true)

func jogar_com_mods(mod_env: Dictionary, recovery: bool = false, boot_pick: String = "", boot_sha: String = "", classic: bool = false) -> bool:
	erro_jogo = ""
	if not boot_pick.is_empty() and (recovery or (boot_pick != "new" and (boot_pick not in ["1","2","3","4","5","6","7","8","9","mais1","mais2","mais3","mais4","mais5","mais6","mais7","mais8","mais9","estado","estado2","estado3"] or boot_sha.length()!=64))):
		erro_jogo = "Seleção de início inválida."
		return false
	if pid_preparo > 0:
		erro_jogo = "Conclua a preparação de mods antes de jogar."
		return false
	if pid_jogo > 0 and OS.is_process_running(pid_jogo):
		erro_jogo = "O motor já está aberto."
		return false
	var exe := motor()
	var dat := _dados.path_join("ct_assets.dat")
	if exe == "" or _dados == "" or not FileAccess.file_exists(dat):
		erro_jogo = "Motor ou dados convertidos indisponíveis."
		return false
	var env := {"CT_DATA_DIR": _dados, "CT_SETTINGS": _dados.path_join("ct_settings.ini"),
		"CT_MODS": "", "CT_MODS_DIR": "", "CT_MODS_DADOS": _dados.path_join("mods"),
		"CT_MODS_LOG": _dados.path_join("mods-motor.log"), "CT_MODS_REQUIRE_CTMD": "1",
		"CT_SPRITES_MODS": "", "CT_SPRITE_MOD": "", "CT_SPRITES_DIR": "", "CT_SPRITES_EDITADOS": "", "CT_VOZES": "0", "CT_VOZ_MAPA": "", "CT_VOZ_RAIZ": "",
		"CT_IDIOMA_CATALOGO": "", "CT_TEXTO_JOGO": "", "CT_TEXTO_ABALONE": "", "CT_NOMES_EN": "", "CT_IDIOMA": "en", "CT_MAPEDITS": "", "CT_WIDE_DAT": "", "CT_WIDE_MOD": "", "CT_PRESENT_MOD": "", "CT_PRESENT_PROFILE": "", "CT_EFFECT_MOD": "", "CT_EFFECT_PROFILE": "", "CT_SCENE_MOD": "", "CT_SCENE_RULES": "", "CT_TIMING_MOD": "", "CT_TIMING_PROFILE": "", "CT_DEPTH_MOD": "", "CT_DEPTH_PROFILE": "", "CT_SIDE_MOD": "", "CT_SIDE_PROFILE": "", "CT_MENU_MOD": "", "CT_AUDIO_MOD": "", "CT_FX_MOD": "", "CT_ORQ_MOD": "", "TRS_RETRATOS_MOD": "", "CT_SPRITES_HD": "", "CT_CENARIO_HD": "", "CT_CENARIO_25D": "", "CT_MAPA_25D": "", "CT_SPRITES_MUNDO": "", "CT_AUDIO_GAINS": "", "CT_UI_MOD": "", "CT_UI_PROFILE": "", "CT_TECH_MOD": "", "CT_TECH_PROFILE": "", "CT_SEQ_MOD": "", "CT_SEQ_RULES": "", "CT_SPRITES": "0"}
	for k in mod_env:
		if not env.has(k) or k in ["CT_DATA_DIR", "CT_SETTINGS", "CT_MODS_REQUIRE_CTMD", "CT_SPRITES", "CT_SPRITES_DIR", "CT_SPRITES_EDITADOS"]:
			erro_jogo = "Configuração de extensão não permitida."
			return false
		env[k] = String(mod_env[k])
	if interface_language == "en":
		env["CT_IDIOMA"] = "en"
		# Interface em inglês vale também para os menus dentro do jogo (menu do Y no Abalone e na Madrepérola): sem a
		# tabela de textos em português (nomes, menus, combate) nem o catálogo do motor, o motor manda o texto original
		# em inglês. Os diálogos (texto_nativo) não são afetados.
		env["CT_TEXTO_JOGO"] = ""
		env["CT_IDIOMA_CATALOGO"] = ""
	if env["CT_MODS_DADOS"] != _dados.path_join("mods") or env["CT_MODS_LOG"] != _dados.path_join("mods-motor.log"):
		erro_jogo = "Caminho de montagem ou relatório não permitido."
		return false
	var local_dir := DirAccess.open(_dados)
	if local_dir == null or local_dir.is_link("mods") or local_dir.is_link("mods-motor.log") or local_dir.dir_exists("mods-motor.log") or local_dir.is_link("ct_settings.ini"):
		erro_jogo = "Caminho local inseguro."
		return false
	if env["CT_SPRITE_MOD"] != "" or env["CT_SPRITES_MODS"] != "":
		var selected := String(env["CT_SPRITE_MOD"]).split("=")
		if selected.size() != 2 or env["CT_MODS"] != "":
			erro_jogo = "Seleção de sprites inválida ou incompatível com CTMD."
			return false
		var sprite_path := preload("res://mods.gd").sprite_dir_validado(String(env["CT_MODS_DIR"]),selected[0],selected[1],_dados)
		if sprite_path == "" or env["CT_SPRITES_MODS"] != sprite_path:
			erro_jogo = "Perfil de sprites removido, inválido ou alterado."
			return false
		env["CT_SPRITES"] = "selected"
	if env["CT_EFFECT_MOD"] != "" or env["CT_EFFECT_PROFILE"] != "":
		var selected := String(env["CT_EFFECT_MOD"]).split("=")
		var root := String(env["CT_MODS_DIR"])
		var id_re := RegEx.new()
		id_re.compile("^[a-z0-9_]{1,40}$")
		var opt_re := RegEx.new()
		opt_re.compile("^[a-zA-Z0-9_-]{1,64}$")
		if selected.size() != 2 or id_re.search(selected[0]) == null or opt_re.search(selected[1]) == null or root.is_empty():
			erro_jogo = "Seleção de efeitos de vídeo inválida."
			return false
		var mod_file := String(selected[0]) + "/mod.json"
		if not preload("res://mods_audio.gd").arquivo_seguro(root, mod_file):
			erro_jogo = "Extensão de efeitos de vídeo não instalada."
			return false
		var m = JSON.parse_string(FileAccess.get_file_as_string(root.path_join(mod_file)))
		var fmt = preload("res://mods.gd")
		if fmt._validate(m) != "" or m.get("id") != selected[0]:
			erro_jogo = "Manifesto de efeitos de vídeo inválido."
			return false
		var chosen := false
		for o in m["options"]:
			if o["id"] == selected[1] and o.has("efeitos_video") and fmt.efeitos_video_token(o["efeitos_video"]) == env["CT_EFFECT_PROFILE"]:
				chosen = true
		if not chosen:
			erro_jogo = "Perfil de efeitos de vídeo inválido ou incompatível."
			return false
	if env["CT_PRESENT_MOD"] != "" or env["CT_PRESENT_PROFILE"] != "":
		var selected := String(env["CT_PRESENT_MOD"]).split("=")
		var root := String(env["CT_MODS_DIR"])
		var id_re := RegEx.new()
		id_re.compile("^[a-z0-9_]{1,40}$")
		var opt_re := RegEx.new()
		opt_re.compile("^[a-zA-Z0-9_-]{1,64}$")
		if selected.size() != 2 or id_re.search(selected[0]) == null or opt_re.search(selected[1]) == null or root.is_empty():
			erro_jogo = "Seleção de apresentação inválida."
			return false
		var mod_file := String(selected[0]) + "/mod.json"
		if not preload("res://mods_audio.gd").arquivo_seguro(root, mod_file):
			erro_jogo = "Extensão de apresentação não instalada."
			return false
		var m = JSON.parse_string(FileAccess.get_file_as_string(root.path_join(mod_file)))
		var fmt = preload("res://mods.gd")
		if fmt._validate(m) != "" or m.get("id") != selected[0]:
			erro_jogo = "Manifesto de apresentação inválido."
			return false
		var chosen := false
		for o in m["options"]:
			if o["id"] == selected[1] and o.has("apresentacao") and fmt.apresentacao_token(o["apresentacao"]) == env["CT_PRESENT_PROFILE"]:
				chosen = true
		if not chosen or (env["CT_WIDE_MOD"] != "" and String(env["CT_PRESENT_PROFILE"]).begins_with("off,")):
			erro_jogo = "Perfil de apresentação inválido ou incompatível."
			return false
	if env["CT_WIDE_MOD"] != "" or env["CT_WIDE_DAT"] != "":
		erro_jogo = "Margens externas descontinuadas permanentemente."
		return false
	if env["CT_SEQ_MOD"] != "" or env["CT_SEQ_RULES"] != "":
		if (String(env["CT_PRESENT_PROFILE"]).begins_with("off,") or (env["CT_PRESENT_MOD"] == "" and env["CT_WIDE_MOD"] == "")) or not preload("res://mods.gd").sequencias_instaladas(String(env["CT_MODS_DIR"]),String(env["CT_SEQ_MOD"]),String(env["CT_SEQ_RULES"])):
			erro_jogo = "Regras de sequência inválidas, removidas ou sem widescreen."
			return false
	if env["CT_UI_MOD"] != "" or env["CT_UI_PROFILE"] != "":
		if not preload("res://mods.gd").ui_instalada(String(env["CT_MODS_DIR"]),String(env["CT_UI_MOD"]),String(env["CT_UI_PROFILE"])):
			erro_jogo = "Opacidade de janelas inválida ou removida."
			return false
	if env["CT_TECH_MOD"] != "" or env["CT_TECH_PROFILE"] != "":
		if env["CT_TIMING_MOD"] != "" or env["CT_TIMING_PROFILE"] != "" or not preload("res://mods.gd").tech_instalada(String(env["CT_MODS_DIR"]),String(env["CT_TECH_MOD"]),String(env["CT_TECH_PROFILE"])):
			erro_jogo = "Tech experimental inválida, removida ou incompatível."
			return false
	if env["CT_AUDIO_MOD"] != "" and not preload("res://mods.gd").audio_instalado(String(env["CT_MODS_DIR"]),String(env["CT_AUDIO_MOD"])):
		erro_jogo = "Áudio externo inválido ou removido."
		return false
	if env["CT_FX_MOD"] != "" and not preload("res://mods.gd").audio_instalado(String(env["CT_MODS_DIR"]),String(env["CT_FX_MOD"])):
		env["CT_FX_MOD"] = ""   # opcional: sem o pacote, só não dá para ligar na partida
	if env["CT_ORQ_MOD"] != "" and not preload("res://mods.gd").orquestra_instalada(String(env["CT_MODS_DIR"]),String(env["CT_ORQ_MOD"])):
		erro_jogo = "Instrumentos da orquestra inválidos ou removidos."
		return false
	# 1.1.0: retratos e figuras novos. Só valem com a interface Abalone no jogo; o conjunto inteiro precisa carregar,
	# senão a partida não abre com a arte pela metade.
	retratos_imagens = {}
	var do_25d := false   # Dobra Viva: as cinco pastas vêm juntas, do mesmo módulo instalado, conferido de novo aqui
	if env["CT_CENARIO_25D"] != "" or env["CT_MAPA_25D"] != "" or env["CT_SPRITES_MUNDO"] != "":
		var base_25d := String(env["CT_MAPA_25D"]).get_base_dir()
		var id_25d := base_25d.get_base_dir().get_file()
		do_25d = base_25d != "" and preload("res://mods.gd").mundo_25d_instalado(String(env["CT_MODS_DIR"]),id_25d+"=ligado") == base_25d
		for k25 in preload("res://mods.gd").mundo_25d_ambiente(base_25d):
			do_25d = do_25d and env[k25] == preload("res://mods.gd").mundo_25d_ambiente(base_25d)[k25]
		if not do_25d:
			erro_jogo = "Dobra Viva inválida ou ausente."
			return false
	if env["CT_SPRITES_HD"] != "":   # só a pasta de um módulo instalado, conferida de novo aqui
		var hd_id := String(env["CT_SPRITES_HD"]).trim_suffix("/").get_base_dir().get_file()
		var hd_ok := false
		for hd_op in preload("res://mods.gd").personagens_hd_opcoes(String(env["CT_MODS_DIR"]),hd_id):
			hd_ok = hd_ok or preload("res://mods.gd").personagens_hd_instalados(String(env["CT_MODS_DIR"]),hd_id+"="+hd_op) == String(env["CT_SPRITES_HD"])
		if not hd_ok:
			erro_jogo = "Personagens em HD inválidos ou ausentes."
			return false
	if env["CT_CENARIO_HD"] != "" and not do_25d:   # HD-World: idem
		var cen_id := String(env["CT_CENARIO_HD"]).trim_suffix("/").get_base_dir().get_file()
		var cen_ok := false
		for cen_op in preload("res://mods.gd").cenario_hd_opcoes(String(env["CT_MODS_DIR"]),cen_id):
			cen_ok = cen_ok or preload("res://mods.gd").cenario_hd_instalado(String(env["CT_MODS_DIR"]),cen_id+"="+cen_op) == String(env["CT_CENARIO_HD"])
		if not cen_ok:
			erro_jogo = "Cenários em HD inválidos ou ausentes."
			return false
	if env["TRS_RETRATOS_MOD"] != "":
		var pasta_retratos := String(preload("res://mods.gd").retratos_instalados(String(env["CT_MODS_DIR"]),String(env["TRS_RETRATOS_MOD"])))
		if pasta_retratos.is_empty():
			erro_jogo = "Retratos novos inválidos ou removidos."
			return false
		if embedded and ui_abalone and not classic:
			retratos_imagens = preload("res://retratos.gd").carregar(pasta_retratos)
			if retratos_imagens.is_empty():
				erro_jogo = "Retratos novos inválidos ou removidos."
				return false
	# 1.1.0: sem o mod, o tema Rebirth traz os retratos e figuras embutidos (rebirth/rosto, rebirth/corpo). Opcional:
	# faltando qualquer arquivo, carregar_tema devolve {} e vale a arte do jogo, como sempre.
	if retratos_imagens.is_empty() and embedded and ui_abalone and not classic and tema_visual == "rebirth":
		retratos_imagens = preload("res://retratos.gd").carregar_tema()
	if env["CT_MENU_MOD"] != "":
		if not preload("res://mods.gd").menus_instalados(String(env["CT_MODS_DIR"]),String(env["CT_MENU_MOD"])):
			erro_jogo = "Layout de menu inválido ou alterado."
			return false
	if env["CT_SIDE_MOD"] != "" or env["CT_SIDE_PROFILE"] != "":
		if (String(env["CT_PRESENT_PROFILE"]).begins_with("off,") or (env["CT_PRESENT_MOD"] == "" and env["CT_WIDE_MOD"] == "")) or not preload("res://mods.gd").laterais_instaladas(String(env["CT_MODS_DIR"]),String(env["CT_SIDE_MOD"]),String(env["CT_SIDE_PROFILE"])):
			erro_jogo = "Objetos laterais inválidos, alterados ou sem widescreen."
			return false
	if env["CT_DEPTH_MOD"] != "" or env["CT_DEPTH_PROFILE"] != "":
		if not preload("res://mods.gd").profundidade_instalada(String(env["CT_MODS_DIR"]),String(env["CT_DEPTH_MOD"]),String(env["CT_DEPTH_PROFILE"])) or (not String(env["CT_EFFECT_PROFILE"]).is_empty() and String(env["CT_EFFECT_PROFILE"]).split(",")[2] == "1"):
			erro_jogo = "Profundidade inválida, alterada ou incompatível com interpolação."
			return false
	if env["CT_TIMING_MOD"] != "" or env["CT_TIMING_PROFILE"] != "":
		if not preload("res://mods.gd").temporizacao_instalada(String(env["CT_MODS_DIR"]),String(env["CT_TIMING_MOD"]),String(env["CT_TIMING_PROFILE"])):
			erro_jogo = "Temporização inválida ou alterada."
			return false
	if env["CT_SCENE_MOD"] != "" or env["CT_SCENE_RULES"] != "":
		if (String(env["CT_PRESENT_PROFILE"]).begins_with("off,") or (env["CT_PRESENT_MOD"] == "" and env["CT_WIDE_MOD"] == "")) or not preload("res://mods.gd").regras_cenario_instaladas(String(env["CT_MODS_DIR"]),String(env["CT_SCENE_MOD"]),String(env["CT_SCENE_RULES"])):
			erro_jogo = "Regras de cenário inválidas, alteradas ou sem widescreen."
			return false
	if env["CT_MAPEDITS"] != "":
		var map_path := String(env["CT_MAPEDITS"])
		var root := String(env["CT_MODS_DIR"]).simplify_path()
		var rel := map_path.trim_prefix(root + "/")
		if root == "" or rel == map_path or rel.split("/").size() != 2 or rel.get_base_dir() in [".", ".."] or rel.get_file() != "mapa.ctme" or not preload("res://mods_audio.gd").arquivo_seguro(root, rel) or not preload("res://mods.gd").mapa_edicoes_valido(FileAccess.get_file_as_bytes(map_path)):
			erro_jogo = "Edições de mapa externas inválidas."
			return false
	# Separate native composition evidence, never a caller-supplied arbitrary path.
	var wide_report := _dados.path_join("margens-motor.log")
	var report_dir := DirAccess.open(_dados)
	if report_dir == null or report_dir.is_link("margens-motor.log") or report_dir.dir_exists("margens-motor.log"):
		erro_jogo = "Destino de relatório de margens inseguro."
		return false
	if FileAccess.file_exists(wide_report) and DirAccess.remove_absolute(wide_report) != OK:
		erro_jogo = "Não foi possível limpar o relatório de margens."
		return false
	env["CT_WIDE_REPORT"] = wide_report if env["CT_WIDE_MOD"] != "" else ""
	# Limpar relatório de execução anterior antes de iniciar; nunca mostrar confirmação antiga.
	var log_path := String(env["CT_MODS_LOG"])
	if FileAccess.file_exists(log_path) and DirAccess.remove_absolute(log_path) != OK:
		erro_jogo = "Não foi possível limpar o relatório de mods anterior."
		return false
	if not preparar_pasta_save(_dados):
		erro_jogo = "Pasta de salvamento indisponível ou insegura."
		return false
	var save_dir := DirAccess.open(pasta_save(_dados))
	var battery := "ct_sram.recovery.srm" if recovery else "ct_sram.srm"
	var battery_names: Array[String] = [battery, battery+".bak"]
	if not recovery:
		for suffix in [".page2", ".page3"]:
			battery_names.append(battery+suffix)
			battery_names.append(battery+suffix+".bak")
	for name_ in battery_names:
		if save_dir.is_link(name_) or save_dir.dir_exists(name_):
			erro_jogo = "Caminho de salvamento inseguro. Nenhum save foi alterado."
			return false
	var battery_path := pasta_save(_dados).path_join(battery)
	if recovery:
		var f := FileAccess.open(battery_path,FileAccess.READ)
		if f == null or f.get_length()!=8192:
			erro_jogo = "Sessão de recuperação ausente ou inválida."
			return false
	env["CT_SRAM"] = battery_path
	env["CT_TE_SAVE_PAGES"] = "0" if recovery else "1"
	env["CT_TE_AUTOSAVE"] = "1" if auto_checkpoint and not recovery and not classic else "0"
	env["CT_TE_QUICKSAVE"] = "1" if quick_checkpoint and not recovery and not classic else "0"
	env["CT_TE_MAP_PERSIST"] = "1" if map_history and not recovery and not mod_env.is_empty() else "0"
	env["CT_MINIMAPA"] = "1" if minimapa and not classic and not recovery and not mod_env.is_empty() else "0"
	env.merge(native_visual_env(classic,recovery,env),true)
	env["CT_TE_ADAPTIVE"] = "0"
	env["CT_PULAR_QUADROS"] = pular_quadros if pular_quadros in ["0","1","2","3"] else ""
	env["CT_SOM_RECENTE"] = "1" if som_recente else ""
	# Set only for the child, after the mod environment whitelist.
	env["TRS_ABALONE_SESSION"] = "1"
	env["TRS_BOOT_PICK"] = boot_pick.trim_prefix("mais")
	env["TRS_NOVO_JOGO_MAIS"] = "1" if boot_pick.begins_with("mais") else ""
	env["TRS_BOOT_SLOT_SHA"] = boot_sha
	fechar_sessao()
	var session_base := _dados
	if embedded and OS.get_name() in ["Windows","macOS"]:
		# macOS (experimental): também sem /dev/shm; a mesma regra, em ~/Library/Caches/the-rainbow-shell.
		# Windows: sem /dev/shm; a sessão fica na pasta local do usuário (%LOCALAPPDATA%\the-rainbow-shell), fora dos
		# saves. Os arquivos da sessão são trocados por nome e marcados como temporários: o Windows os
		# mantém no cache de memória.
		session_base = OS.get_cache_dir().path_join("the-rainbow-shell")
		if DirAccess.make_dir_recursive_absolute(session_base) != OK:
			erro_jogo="Pasta local indisponível para a janela integrada."
			return false
	elif embedded:
		# Frame transport stays in RAM on Linux, not in the saves directory.
		session_base = "/dev/shm"
		if not DirAccess.dir_exists_absolute(session_base):
			session_base = OS.get_environment("XDG_RUNTIME_DIR")
		if not DirAccess.dir_exists_absolute(session_base):
			erro_jogo="Área temporária de memória indisponível para a janela integrada."
			return false
	var candidate := session_base.path_join(".trs-session-"+Crypto.new().generate_random_bytes(16).hex_encode())
	if DirAccess.make_dir_absolute(candidate)!=OK:
		erro_jogo="Não foi possível criar a sessão segura."
		return false
	session_dir=candidate
	if embedded and OS.get_name() != "Windows" and OS.execute("chmod",["700",session_dir])!=0:
		fechar_sessao()
		erro_jogo="Não foi possível proteger a sessão integrada."
		return false
	env["TRS_SESSION_DIR"]=session_dir
	env["TRS_EMBEDDED"]="1" if embedded else "0"
	# Windows: cada imagem é gravada uma vez (fq0..fq3) e "frame" só aponta para ela; no Linux "frame" já é um atalho.
	env["TRS_FRAME_FILA"]="1" if embedded and OS.get_name() == "Windows" else ""
	# DEV09: interface Abalone (TUI1) — o motor registra janelas e letras e o Abalone desenha; modo clássico fica como
	# antes. Com ela ligada o painel antigo do combate (TBH1) não é pedido: um menu só.
	env["TRS_UI_ABALONE"]="1" if embedded and ui_abalone and not classic else ""
	env["TRS_UI_THEME"]=tema_visual if tema_visual in ["madreperola","timeegg","rebirth"] and env["TRS_UI_ABALONE"]=="1" else ""
	env["TRS_CRONO_FALANTE"]="1" if crono_falante and env["TRS_UI_ABALONE"]=="1" else ""
	# 1.1.0: ícones próprios das interfaces novas no menu do Y (desenhados pelo Abalone, sem arte do jogo) e, com o
	# módulo de retratos ligado e carregado, retratos e figuras novos no lugar da arte dos personagens (docs/TUI1.md).
	env["TRS_UI_ICONES"]="1" if env["TRS_UI_ABALONE"]=="1" else ""
	env["TRS_UI_RETRATOS"]="1" if env["TRS_UI_ABALONE"]=="1" and not retratos_imagens.is_empty() else ""
	env["TRS_UI_PERSONAGENS"]=personagens if env["TRS_UI_ABALONE"]=="1" else ""   # as figuras do tema Rebirth, com ou sem o módulo
	if env["TRS_UI_RETRATOS"]!="1":
		retratos_imagens = {}
	# 1.0.7: na luta, a barra de um personagem enche e o cursor está parado no card de outro em que o jogador ainda não
	# mexeu: o cursor passa para quem acabou de ficar pronto. Desligado (e no modo clássico): a regra do original.
	env["TRS_CURSOR_SEGUE"]="1" if embedded and cursor_segue and not classic else ""
	# Ataque automático (opcional, desligado por padrão; vale também no modo clássico): o personagem pronto que o jogador não toca ataca sozinho com o ataque físico; qualquer tecla devolve o comando.
	env["TRS_TEXTO_VELOC"]=str(texto_veloc) if embedded and env["TRS_UI_ABALONE"]=="1" and not classic and texto_veloc > 1 else ""
	env["TRS_ATAQUE_AUTO"]="1" if embedded and ataque_auto else ""
	env["TRS_BARRA_INIMIGO"]=str(barra_inimigo) if embedded and barra_inimigo > 0 and env["TRS_UI_ABALONE"]=="1" and not classic else ""
	# Personagens em HD no mapa-múndi: a arte vem com o Abalone; o motor confere a pasta e, com qualquer erro nela, deixa os bonecos do jogo.
	if not do_25d or recovery:   # (a Dobra Viva traz os seus)
		env["CT_SPRITES_MUNDO"]=ProjectSettings.globalize_path("res://mapa_mundi") if embedded and mapa_hd and not classic and not recovery and not visual_seguro else ""
	env["TRS_BALANCO"]=str(balanceamento) if embedded and not classic and balanceamento > 0 else ""
	# Menu de combate compacto (docs/MENU_BATALHA_COMPACTO.md): cartões da equipe no canto e lista ao lado de quem age.
	# 30/12: comparação normalizada; o motor também procura textos_abalone.txt ao lado de CT_TEXTO_JOGO com TRS_UI_ABALONE=1.
	# Textos sem o limite de letras do jogo: só na interface Abalone (o modo clássico fica com os nomes curtos).
	env["CT_TEXTO_ABALONE"]=""
	if env["TRS_UI_ABALONE"]=="1" and String(env["CT_TEXTO_JOGO"]).simplify_path() == String(env["CT_MODS_DIR"]).path_join("idioma_textos_jogo/textos_jogo.txt").simplify_path() and preload("res://mods_audio.gd").arquivo_seguro(String(env["CT_MODS_DIR"]), "idioma_textos_jogo/textos_abalone.txt"):
		env["CT_TEXTO_ABALONE"] = String(env["CT_MODS_DIR"]).path_join("idioma_textos_jogo/textos_abalone.txt")
	# 27/12: nomes de técnicas em inglês (Thunderstorm, Glacier Fall...) nas interfaces novas, com o jogo em inglês e sem a
	# tabela PT. Modo Original e clássico (sem Abalone) ficam com os nomes da ROM.
	# 29/12: "Nomes originais": textos e descrições em português, mas itens, técnicas, inimigos e lugares com os nomes do jogo.
	env["CT_TEXTO_MANTER"]="ITEM,TECNICA,INIMIGO,LUGAR" if nomes_originais and String(env["CT_TEXTO_JOGO"]) != "" else ""
	env["CT_NOMES_EN"]=""
	if env["TRS_UI_ABALONE"]=="1" and String(env["CT_TEXTO_JOGO"]) == "" and String(env["CT_IDIOMA"]) == "en" and String(env["CT_MODS_DIR"]) != "" and preload("res://mods_audio.gd").arquivo_seguro(String(env["CT_MODS_DIR"]), "idioma_textos_jogo/textos_en.txt"):
		env["CT_NOMES_EN"] = String(env["CT_MODS_DIR"]).path_join("idioma_textos_jogo/textos_en.txt")
	env["TRS_UI_BATALHA"]="compacto" if menu_batalha_compacto and env["TRS_UI_ABALONE"]=="1" else ""
	# O catálogo opcional pertence ao módulo de textos instalado do pacote Idioma.
	env["TRS_CRONO_CATALOGO"]=""
	if env["TRS_CRONO_FALANTE"]=="1":
		var crono_root := String(env["CT_MODS_DIR"])
		var crono_rel := "idioma_textos_jogo/crono.txt"
		if String(env["CT_TEXTO_JOGO"]) == crono_root.path_join("idioma_textos_jogo/textos_jogo.txt") and preload("res://mods_audio.gd").arquivo_seguro(crono_root, crono_rel):
			env["TRS_CRONO_CATALOGO"] = crono_root.path_join(crono_rel)
		# 1.1.2: jogo em inglês (nenhum texto do Idioma ativo): o catálogo com as mesmas falas em inglês, do mesmo módulo.
		elif String(env["CT_TEXTO_JOGO"]).is_empty() and preload("res://mods_audio.gd").arquivo_seguro(crono_root, "idioma_textos_jogo/crono_en.txt"):
			env["TRS_CRONO_CATALOGO"] = crono_root.path_join("idioma_textos_jogo/crono_en.txt")
	env["TRS_MODERN_BHUD"]="1" if embedded and not mod_env.is_empty() and env["TRS_UI_ABALONE"]!="1" else ""
	env["TRS_HOST_FILTERS"]="1" if embedded else ""
	env["TRS_INTRO_VIDEO"]="1" if embedded and not classic and not recovery else ""   # sem o arquivo, o launcher responde na hora: o mapa não volta
	env["TRS_DEMO_VIDEO"]="1" if cinematicas and embedded and videos_aigamime and not classic and not recovery and ResourceLoader.exists(DEMO_VIDEO) else ""
	env["TRS_CINE_VIDEO"]="1" if cinematicas and embedded and videos_aigamime and not classic and not recovery and (ResourceLoader.exists(CINE_MARLE) or ResourceLoader.exists(CINE_CHOQUE)) else ""   # 31/12: cinemáticas da Feira (choque e sumiço da Marle), vídeos do AiGamime: seguem a opção
	env["TRS_FRAME_NATIVO"]="1" if embedded else ""  # DEV09: quadro nativo (TAF2), ampliado pelo Abalone
	env["TRS_HOST_PID"]=str(OS.get_process_id()) if embedded else ""
	var anterior := {}
	for k in env:
		anterior[k] = OS.get_environment(k) if OS.has_environment(k) else null
		OS.set_environment(k, env[k])
	# CT_SRAM_FRESH is presence-based in the native host; even "" forces a blank cart.
	# Clear only for the child, restoring the caller's environment afterwards.
	var fresh: Variant = OS.get_environment("CT_SRAM_FRESH") if OS.has_environment("CT_SRAM_FRESH") else null
	OS.unset_environment("CT_SRAM_FRESH")
	# Cold boot is required to scan SRAM and show the original load menu.
	pid_jogo = OS.create_process(exe, PackedStringArray(["--assets", dat, "--boot"]))
	if fresh != null:
		OS.set_environment("CT_SRAM_FRESH",String(fresh))
	for k in anterior:
		if anterior[k] == null:
			OS.unset_environment(k)
		else:
			OS.set_environment(k, anterior[k])
	if pid_jogo <= 0:
		fechar_sessao()
		erro_jogo = "Não foi possível abrir o motor nativo."
		return false
	return true

# The Rainbow Shell keeps its battery saves in their own folder; the original extracted data stay shared.
# Until 11/12/2026 the folder was named PASTA_SAVES_ANTIGA. The first preparation copies it (never moves or deletes it)
# to PASTA_SAVES; while the new folder does not exist, the old one keeps being used, so a failed copy loses nothing.
const PASTA_SAVES := "saves"
const PASTA_SAVES_ANTIGA := "saves-time-egg"

static func pasta_save(base: String) -> String:
	var d := DirAccess.open(base)
	if d != null and not d.dir_exists(PASTA_SAVES) and not d.is_link(PASTA_SAVES) and d.dir_exists(PASTA_SAVES_ANTIGA) and not d.is_link(PASTA_SAVES_ANTIGA):
		return base.path_join(PASTA_SAVES_ANTIGA)
	return base.path_join(PASTA_SAVES)

static func preparar_pasta_save(base: String) -> bool:
	var mods = preload("res://mods.gd")
	if not mods.native_root_safe(base):
		return false
	var d := DirAccess.open(base)
	if d == null or d.is_link(PASTA_SAVES) or d.file_exists(PASTA_SAVES):
		return false
	if not d.dir_exists(PASTA_SAVES):
		if d.dir_exists(PASTA_SAVES_ANTIGA) and not d.is_link(PASTA_SAVES_ANTIGA):
			preload("res://migrar_pasta.gd").copiar(base.path_join(PASTA_SAVES_ANTIGA), base.path_join(PASTA_SAVES))
		elif d.make_dir(PASTA_SAVES) != OK:
			return false
	return mods.native_root_safe(pasta_save(base))
