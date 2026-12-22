extends SceneTree
# 22/12 — relações entre mods (requer / conflita) no mod.json: ligar um mod liga o que ele pede e desliga o que conflita;
# desligar um mod desliga quem depende dele; pacotes antigos (sem os campos) não mudam.
#   Godot --headless --path abalone/project --script res://test_mods_relacoes.gd
const Mods = preload("res://mods.gd")
var checks := 0
var failures := 0

func ck(ok: bool, msg: String) -> void:
	checks += 1
	if not ok:
		failures += 1
		printerr("FAIL: " + msg)

func mod(id: String, extra: Dictionary = {}) -> Dictionary:
	var m := {"id": id, "name": id.to_upper(), "options": [{"id": "off", "name": "Desligado", "patches": []}, {"id": "on", "name": "Ligado", "patches": []}]}
	m.merge(extra)
	return m

func _initialize() -> void:
	var mods := [
		mod("a", {"requer": ["b"]}), mod("b"), mod("c", {"conflita": ["a"]}), mod("d"), mod("e", {"conflita": ["d"]}),
		mod("x", {"requer": ["y"]}), mod("y", {"conflita": ["x"]}), mod("z", {"requer": ["nao_instalado"]}), mod("legado"),
	]
	var ch := {}
	var r := Mods.resolver(mods, ch, "a", "on")
	ck(r["bloqueado"] == "" and r["choices"].get("a") == "on" and r["choices"].get("b") == "on", "ligar A liga B (requer)")
	ck(r["avisos"].size() == 1 and r["avisos"][0]["a"] == "B", "aviso diz que B foi ligado")
	ch = r["choices"]
	r = Mods.resolver(mods, ch, "b", "off")
	ck(r["choices"].get("b") == "off" and r["choices"].get("a") == "off", "desligar B desliga A (que depende dele)")
	ch = Mods.resolver(mods, {}, "a", "on")["choices"]
	r = Mods.resolver(mods, ch, "c", "on")
	ck(r["choices"].get("c") == "on" and r["choices"].get("a") == "off", "ligar C (conflita com A) desliga A")
	ck(r["choices"].get("b") == "on", "B continua ligado (só A saiu)")
	r = Mods.resolver(mods, {"e": "on"}, "d", "on")
	ck(r["choices"].get("d") == "on" and r["choices"].get("e") == "off", "conflito declarado só de um lado vale nos dois sentidos")
	r = Mods.resolver(mods, {}, "z", "on")
	ck(String(r["bloqueado"]).begins_with("REQUER_AUSENTE") and not r["choices"].has("z"), "requer mod ausente: bloqueia e nada muda")
	r = Mods.resolver(mods, {}, "x", "on")
	ck(String(r["bloqueado"]).begins_with("CONTRADIZ"), "regras que se contradizem: bloqueia")
	r = Mods.resolver(mods, {"d": "on"}, "legado", "on")
	ck(r["bloqueado"] == "" and r["choices"] == {"d": "on", "legado": "on"} and r["avisos"].is_empty(), "mod sem relações não mexe nos outros")
	r = Mods.resolver(mods, {"legado": "on"}, "legado", "off")
	ck(r["choices"].get("legado") == "off", "desligar mod comum funciona")
	ck(Mods.relacoes_validas({"id": "m", "requer": ["b"], "conflita": ["c"]}) == "", "relações válidas")
	ck(Mods.relacoes_validas({"id": "m"}) == "", "sem campos: válido (compatível com pacotes antigos)")
	ck(Mods.relacoes_validas({"id": "m", "requer": ["m"]}) != "", "recusa requerer a si mesmo")
	ck(Mods.relacoes_validas({"id": "m", "requer": ["B maiusculo"]}) != "", "recusa id inválido")
	ck(Mods.relacoes_validas({"id": "m", "requer": "b"}) != "", "recusa não-lista")
	ck(Mods.relacoes_validas({"id": "m", "requer": ["b"], "conflita": ["b"]}) != "", "recusa o mesmo mod nas duas listas")
	var t := Mods.relacoes_texto(mods, mods[0], "Precisa de:", "Conflita com:")
	ck(t.contains("Precisa de: B.") and t.contains("Conflita com: C."), "texto da linha de A (inclui conflito declarado por C)")
	ck(Mods._validate(mod("ok", {"conflita": ["a"]})) == "", "_validate aceita mod com relações")
	ck(Mods._validate(mod("ruim", {"requer": ["ruim"]})) != "", "_validate recusa relação inválida")
	# regras dos mods oficiais (tabela REGRAS_OFICIAIS, sem mexer nos pacotes publicados)
	var of := [mod("apresentacao_widescreen"), mod("menus_amplos"), mod("regras_sequencias"), mod("ajustes_mapas"), mod("magias_rapidas"), mod("temporizacao")]
	r = Mods.resolver(of, {}, "regras_sequencias", "on")
	ck(r["choices"].get("apresentacao_widescreen") == "on", "oficial: sequências ligam a apresentação widescreen")
	r = Mods.resolver(of, {}, "ajustes_mapas", "on")
	ck(r["choices"] == {"ajustes_mapas": "on"} and r["avisos"].is_empty(), "oficial: ajustes de mapas não dependem de nada")
	r = Mods.resolver(of, {"magias_rapidas": "on"}, "temporizacao", "on")
	ck(r["choices"].get("magias_rapidas") == "off", "oficial: temporização desliga magias rápidas")
	r = Mods.resolver(of, {"temporizacao": "on"}, "magias_rapidas", "on")
	ck(r["choices"].get("temporizacao") == "off" and r["choices"].get("magias_rapidas") == "on", "oficial: magias rápidas desligam a temporização")
	print("MODS_RELACOES: %d checks, %d failures" % [checks, failures])
	quit(1 if failures > 0 else 0)
