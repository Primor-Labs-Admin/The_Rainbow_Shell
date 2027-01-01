extends SceneTree
# Personagens em HD (capacidade "personagens_hd" dos mods; motor: CT_SPRITES_HD). Só lógica e imagens sintéticas.
#   TRS_DADOS=/tmp/trs-hd-XXXX  godot --headless --path abalone/project -s res://test_personagens_hd.gd
const Mods = preload("res://mods.gd")
const Bridge = preload("res://mods_nativo.gd")
const TXT := "# teste\nescala 4\ncelula 48 64 24 52\nfolha a.png\nquadro 0 0 0\n"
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
		{"id": "ligado", "name": "Ligado", "patches": [], "personagens_hd": "personagens_hd"}]}

func modulo(raiz: String, id: String, txt: String, png: PackedByteArray) -> Dictionary:
	var m := manifesto(id)
	gravar(raiz.path_join(id + "/mod.json"), JSON.stringify(m).to_utf8_buffer())
	gravar(raiz.path_join(id + "/personagens_hd/hd.txt"), txt.to_utf8_buffer())
	if not png.is_empty():
		gravar(raiz.path_join(id + "/personagens_hd/a.png"), png)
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
	ck(Mods.personagens_hd_instalados(raiz, "bom=ligado") == raiz.path_join("bom/personagens_hd").simplify_path(), "pasta do modulo")
	ck(Mods.personagens_hd_instalados(raiz, "bom=original") == "", "opcao neutra nao tem pasta")
	ck(Mods.personagens_hd_instalados(raiz, "sem=ligado") == "", "folha ausente recusada")
	ck(Mods.personagens_hd_instalados(raiz, "fora=ligado") == "", "folha fora da pasta recusada")
	ck(Mods.personagens_hd_instalados(raiz, "falso=ligado") == "", "arquivo que nao e PNG recusado")
	ck(Mods.personagens_hd_opcoes(raiz, "bom") == PackedStringArray(["ligado"]), "opcoes HD do modulo")
	ck(Mods.personagens_hd_opcoes(raiz, "../bom").is_empty(), "id fora da raiz sem opcoes")
	modulo(raiz, "anda", TXT + "anima 0 22 0 2 4 0\n", png)
	ck(Mods.personagens_hd_instalados(raiz, "anda=ligado") != "", "quadro animado aceito")
	modulo(raiz, "torto", TXT + "anima 0 22 0 2 4\n", png)
	ck(Mods.personagens_hd_instalados(raiz, "torto=ligado") == "", "quadro animado incompleto recusado")
	modulo(raiz, "volta", TXT + "celula 24 64 12 52\nfolha a.png\nquadro 1 0 0\n", png)
	ck(Mods.personagens_hd_instalados(raiz, "volta=ligado") != "", "mesma folha com outra celula aceita")
	var folhas := "escala 4\ncelula 48 64 24 52\n"
	for i in 100: folhas += "folha f%d.png\n" % i
	ck(Mods.personagens_hd_folhas(folhas.to_utf8_buffer()).size() == 100, "cem folhas aceitas")
	var salas := ""
	for i in 96: salas += "area %d 0 0 m%d.txt a%d.png\n" % [i, i, i]
	ck(Mods.cenario_hd_arquivos(salas.to_utf8_buffer()).size() == 192, "96 salas aceitas, como no motor")
	ck(Mods.cenario_hd_arquivos((salas + "area 97 0 0 m.txt a.png\n").to_utf8_buffer()).is_empty(), "97 salas recusadas")
	var plano: Dictionary = Bridge.planejar([bom], {"bom": "ligado"}, raiz, OS.get_environment("TRS_DADOS"))
	ck(plano.get("env", {}).get("CT_SPRITES_HD", "") == raiz.path_join("bom/personagens_hd").simplify_path(), "ligado: pasta vai ao motor " + str(plano.get("erro", "")))
	plano = Bridge.planejar([bom], {"bom": "original"}, raiz, OS.get_environment("TRS_DADOS"))
	ck(plano.get("env", {}).get("CT_SPRITES_HD", "x") == "", "desligado: motor sem pasta")
	plano = Bridge.planejar([bom, dois], {"bom": "ligado", "dois": "ligado"}, raiz, OS.get_environment("TRS_DADOS"))
	ck(not plano.has("env") or plano["env"].is_empty() or not plano.get("ok", true), "dois conjuntos recusados")
	ck(Bridge.conflitos_escolha([bom, dois], {"bom": "ligado", "dois": "ligado"}).has("hd_multiple"), "aviso de dois conjuntos")
	ck(sem.size() > 0 and fora.size() > 0 and falso.size() > 0, "modulos criados")
	print("personagens_hd: %d testes, %d falhas" % [checks, failures])
	quit(1 if failures else 0)
