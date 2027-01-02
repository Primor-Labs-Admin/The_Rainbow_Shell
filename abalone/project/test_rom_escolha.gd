extends SceneTree
# Primeira abertura: o seletor de ROM explica por que um arquivo não serve e acha o certo sozinho.
# Uso: TRS_DADOS=/tmp/trs-rom-XXXX godot --headless --path abalone/project -s res://test_rom_escolha.gd
const LocalRom = preload("res://rom_local.gd")
var checks := 0
var failures := 0
func ck(ok: bool, label: String):
	checks += 1
	if not ok:
		failures += 1; printerr("FAIL: " + label)
func _initialize(): call_deferred("run")
func escreve(p: String, n: int):
	var f := FileAccess.open(p, FileAccess.WRITE)
	var b := PackedByteArray(); b.resize(n); f.store_buffer(b); f.close()
func run():
	var d := OS.get_environment("TRS_DADOS")
	if not d.begins_with("/tmp/trs-rom-"): quit(2); return
	DirAccess.make_dir_recursive_absolute(d)
	var t := d + "-pasta"
	DirAccess.make_dir_recursive_absolute(t.path_join("sub"))
	escreve(t.path_join("Chrono Trigger (USA).zip"), 100)
	escreve(t.path_join("ct.sfc"), 4194304)          # tamanho certo, conteúdo errado
	escreve(t.path_join("curta.sfc"), 2097152)
	escreve(t.path_join("jogo.srm"), 8192)
	escreve(t.path_join("sub/outra.smc"), 4194304 + 512)
	escreve(t.path_join("nota.txt"), 10)
	var z: String = LocalRom.diagnose(t.path_join("Chrono Trigger (USA).zip"))
	ck(z.contains("compactado") and z.contains("Extraia"), "zip: " + z)
	var c: String = LocalRom.diagnose(t.path_join("ct.sfc"))
	ck(c.contains("tamanho certo") and c.contains("USA"), "conteúdo errado: " + c)
	var s: String = LocalRom.diagnose(t.path_join("curta.sfc"))
	ck(s.contains("2.00 MiB") and s.contains("4 MiB"), "tamanho: " + s)
	ck(LocalRom.diagnose(t.path_join("jogo.srm")).contains("save"), "save")
	ck(LocalRom.diagnose(t.path_join("nota.txt")).contains("renomeie"), "extensão")
	ck(LocalRom.diagnose(t.path_join("nao.sfc")).contains("Não achei"), "inexistente")
	ck(LocalRom.diagnose(t).contains("pasta"), "pasta")
	var ie: Dictionary = LocalRom.import_file(t.path_join("ct.sfc"), d); ck(String(ie["erro"]).contains("conteúdo"), "import_file usa o diagnóstico: " + str(ie))
	var r: Dictionary = LocalRom.procurar([t])
	ck(r["achou"] == "" and (r["recusados"] as Array).size() == 2 and (r["compactados"] as Array).size() == 1, "procurar: " + str(r))
	# launcher: lista de lugares, pasta anterior volta ao início, linha de procura
	var h = load("res://launcher.tscn").instantiate(); root.add_child(h); await process_frame
	h._choose("rom")
	ck(h.browser_dir == "", "começa na lista de lugares")
	var ids: Array = h._browser_rows().map(func(l): return l["id"])
	ck("browser_auto" in ids, "linha Procurar sozinho")
	h.browser_dir = t
	var nomes: Array = h._browser_entries().map(func(e): return e["name"])
	ck("Chrono Trigger (USA).zip" in nomes and "ct.sfc" in nomes and "nota.txt" not in nomes and "jogo.srm" not in nomes, "lista: " + str(nomes))
	h.browser_dir = "/tmp"
	h._browser_action("browser_parent"); h._browser_action("browser_parent")
	ck(h.browser_dir == "", "subir até o início: '" + h.browser_dir + "'")
	h._rom_procurar([t])
	ck(h.status_raw.contains("Não achei") and h.status_raw.contains("recusado"), "mensagem da procura: " + h.status_raw)
	h._rom_escolhida(t.path_join("Chrono Trigger (USA).zip"))
	ck(h.status_raw.contains("compactado"), "escolher zip explica: " + h.status_raw)
	print("checks=", checks, " failures=", failures)
	quit(1 if failures > 0 else 0)
