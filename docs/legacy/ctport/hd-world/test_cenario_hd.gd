extends SceneTree
# HD-World (capacidade "cenario_hd" dos mods; motor: CT_CENARIO_HD). Só lógica e imagens sintéticas; confere também o módulo
# do repositório (mods/hd_world) quando ele está ao lado do projeto.
#   TRS_DADOS=/tmp/trs-hd-XXXX  godot --headless --path abalone/project -s res://test_cenario_hd.gd
const Mods = preload("res://mods.gd")
const Bridge = preload("res://mods_nativo.gd")
const TXT := "# teste\narea 2 304 40 a.txt a.png\nsolido 2 384,145 400,145 400,160\n"
const MARCAS := "marcas 8 8\n0123456789abcdef\n"
var checks := 0
var failures := 0

func ck(ok: bool, label: String) -> void:
	checks += 1
	if not ok:
		failures += 1
		printerr("FAIL: " + label)

func gravar(path: String, b: PackedByteArray) -> void:
	DirAccess.make_dir_recursive_absolute(path.get_base_dir())
	var f := FileAccess.open(path, FileAccess.WRITE)
	f.store_buffer(b)
	f.close()

func manifesto(id: String) -> Dictionary:
	return {"id": id, "name": "HD", "options": [{"id": "original", "name": "Desligado", "patches": []},
		{"id": "ligado", "name": "Ligado", "patches": [], "cenario_hd": "cenario_hd"}]}

func modulo(raiz: String, id: String, txt: String, png: PackedByteArray) -> Dictionary:
	var m := manifesto(id)
	gravar(raiz.path_join(id + "/mod.json"), JSON.stringify(m).to_utf8_buffer())
	gravar(raiz.path_join(id + "/cenario_hd/cenario.txt"), txt.to_utf8_buffer())
	gravar(raiz.path_join(id + "/cenario_hd/a.txt"), MARCAS.to_utf8_buffer())
	if not png.is_empty():
		gravar(raiz.path_join(id + "/cenario_hd/a.png"), png)
	m["_dir"] = raiz.path_join(id)
	return m

func _init() -> void:
	var raiz := OS.get_environment("TRS_DADOS").path_join("mods")
	var im := Image.create(192, 256, false, Image.FORMAT_RGBA8)
	im.fill(Color(0.2, 0.5, 0.4, 1))
	var png := im.save_png_to_buffer()
	var bom := modulo(raiz, "bom", TXT, png)
	var dois := modulo(raiz, "dois", TXT, png)
	var sem := modulo(raiz, "sem", TXT, PackedByteArray())
	var fora := modulo(raiz, "fora", TXT.replace("a.png", "../a.png"), png)
	var falso := modulo(raiz, "falso", TXT, "isto nao e um png, so texto comprido o bastante para passar do tamanho".to_utf8_buffer())
	ck(Mods._validate(manifesto("bom")) == "", "manifesto aceito")
	var ativo := manifesto("bom")
	ativo["options"].reverse()
	ck(Mods._validate(ativo) != "", "ativo por padrao recusado")
	ck(Mods.cenario_hd_instalado(raiz, "bom=ligado") == raiz.path_join("bom/cenario_hd").simplify_path(), "pasta do modulo")
	ck(Mods.cenario_hd_instalado(raiz, "bom=original") == "", "opcao neutra nao tem pasta")
	ck(Mods.cenario_hd_instalado(raiz, "sem=ligado") == "", "folha ausente recusada")
	ck(Mods.cenario_hd_instalado(raiz, "fora=ligado") == "", "folha fora da pasta recusada")
	ck(Mods.cenario_hd_instalado(raiz, "falso=ligado") == "", "arquivo que nao e PNG recusado")
	ck(Mods.cenario_hd_opcoes(raiz, "bom") == PackedStringArray(["ligado"]), "opcoes do modulo")
	ck(Mods.cenario_hd_opcoes(raiz, "../bom").is_empty(), "id fora da raiz sem opcoes")
	modulo(raiz, "torto", TXT + "solido 2 1,1 2,2\n", png)
	ck(Mods.cenario_hd_instalado(raiz, "torto=ligado") == "", "parede com dois pontos recusada")
	modulo(raiz, "marca", TXT, png)
	gravar(raiz.path_join("marca/cenario_hd/a.txt"), "marcas 8 8\n<svg>nao sao marcas</svg>\n".to_utf8_buffer())
	ck(Mods.cenario_hd_instalado(raiz, "marca=ligado") == "", "arquivo de marcas invalido recusado")
	var real := OS.get_environment("TRS_HD_WORLD")
	if real != "":
		ck(Mods.cenario_hd_instalado(real, "hd_world=ligado") == real.path_join("hd_world/cenario_hd").simplify_path(), "modulo HD-World do repositorio aceito")
		ck(Mods.cenario_hd_instalado(real, "hd_world=original") == "", "HD-World desligado nao tem pasta")
	var plano: Dictionary = Bridge.planejar([bom], {"bom": "ligado"}, raiz, OS.get_environment("TRS_DADOS"))
	ck(plano.get("env", {}).get("CT_CENARIO_HD", "") == raiz.path_join("bom/cenario_hd").simplify_path(), "ligado: pasta vai ao motor " + str(plano.get("erro", "")))
	plano = Bridge.planejar([bom], {"bom": "original"}, raiz, OS.get_environment("TRS_DADOS"))
	ck(plano.get("env", {}).get("CT_CENARIO_HD", "x") == "", "desligado: motor sem pasta")
	plano = Bridge.planejar([bom, dois], {"bom": "ligado", "dois": "ligado"}, raiz, OS.get_environment("TRS_DADOS"))
	ck(not plano.has("env") or plano["env"].is_empty() or not plano.get("ok", true), "dois conjuntos recusados")
	ck(Bridge.conflitos_escolha([bom, dois], {"bom": "ligado", "dois": "ligado"}).has("cenario_multiple"), "aviso de dois conjuntos")
	ck(sem.size() > 0 and fora.size() > 0 and falso.size() > 0, "modulos criados")
	print("cenario_hd: %d testes, %d falhas" % [checks, failures])
	quit(1 if failures else 0)
