extends SceneTree
# 1.1.0: retratos e figuras novos dos personagens (retratos.gd, capacidade "retratos" dos mods) e ícones próprios das
# interfaces novas no menu do Y (icones_interface.gd). Só lógica e imagens sintéticas geradas aqui: nada do jogo, nenhuma
# ilustração do pacote. Cada regra tem um controle negativo.
#   TRS_DADOS=/tmp/trs-retratos-XXXX  godot --headless --path abalone/project -s res://test_retratos.gd
const Retratos = preload("res://retratos.gd")
const Icones = preload("res://icones_interface.gd")
const Mods = preload("res://mods.gd")
const Bridge = preload("res://mods_nativo.gd")
var checks := 0
var failures := 0


func ck(ok: bool, label: String) -> void:
	checks += 1
	if not ok:
		failures += 1
		printerr("FAIL: " + label)


func png(w: int, h: int, rgba: bool, cor: Color) -> PackedByteArray:
	var im := Image.create(w, h, false, Image.FORMAT_RGBA8 if rgba else Image.FORMAT_RGB8)
	im.fill(cor)
	return im.save_png_to_buffer()


func gravar(path: String, b: PackedByteArray) -> void:
	DirAccess.make_dir_recursive_absolute(path.get_base_dir())
	var f := FileAccess.open(path, FileAccess.WRITE)
	f.store_buffer(b)
	f.close()


const MANIFESTO := {"id": "retratos_novos", "name": "Retratos e figuras novos", "options": [
	{"id": "original", "name": "Desligado", "patches": []},
	{"id": "ligado", "name": "Ligado", "patches": [], "retratos": "retratos"}]}


# As 15 imagens sintéticas (retratos 256 px, figuras 128×256 com alfa), cada personagem com uma cor.
func conjunto() -> Dictionary:
	var out := {}
	for f in Retratos.arquivos():
		var i := Retratos.NOMES.find(f.get_file().get_basename())
		var cor := Color.from_hsv(i / 8.0, 0.8, 0.9)
		out[f] = png(256, 256, false, cor) if f.contains("/rosto/") else png(128, 256, true, cor)
	return out


func modulo(raiz: String, id: String, manifesto: Dictionary, arquivos: Dictionary) -> String:
	var d := raiz.path_join(id)
	var m := manifesto.duplicate(true)
	m["id"] = id
	gravar(d.path_join("mod.json"), JSON.stringify(m).to_utf8_buffer())
	for f in arquivos:
		gravar(d.path_join(f), arquivos[f])
	return d


func pacote(caminho: String, arquivos: Dictionary) -> void:
	var z := ZIPPacker.new()
	z.open(caminho)
	z.start_file("pacote.json")
	z.write_file(JSON.stringify({"formato": "trsmod/1", "nome": "Teste", "versao": "1", "mods": ["retratos_novos"]}).to_utf8_buffer())
	z.close_file()
	z.start_file("retratos_novos/mod.json")
	z.write_file(JSON.stringify(MANIFESTO).to_utf8_buffer())
	z.close_file()
	for f in arquivos:
		z.start_file("retratos_novos/" + f)
		z.write_file(arquivos[f])
		z.close_file()
	z.close()


func _initialize() -> void:
	var base := OS.get_environment("TRS_DADOS")
	if not base.begins_with("/tmp/trs-retratos-") or DirAccess.dir_exists_absolute(base.path_join("mods")):
		printerr("Use TRS_DADOS=/tmp/trs-retratos-XXXX, pasta nova")
		quit(2)
		return
	DirAccess.make_dir_recursive_absolute(base)

	# ---- 1. cabeçalho PNG ------------------------------------------------------------------------------------------
	ck(Retratos.png_valido(png(256, 256, false, Color.RED), true), "retrato 256 RGB aceito")
	ck(Retratos.png_valido(png(1024, 1024, true, Color.RED), true), "retrato 1024 RGBA aceito")
	ck(not Retratos.png_valido(png(300, 256, false, Color.RED), true), "retrato que não é quadrado recusado")
	ck(not Retratos.png_valido(png(128, 128, false, Color.RED), true), "retrato pequeno demais recusado")
	ck(not Retratos.png_valido(png(1100, 1100, false, Color.RED), true), "retrato grande demais recusado")
	ck(Retratos.png_valido(png(128, 256, true, Color.RED), false), "figura RGBA aceita")
	ck(not Retratos.png_valido(png(128, 256, false, Color.RED), false), "figura sem transparência recusada")
	ck(not Retratos.png_valido("não é png".to_utf8_buffer(), true), "arquivo que não é PNG recusado")
	var torto := png(256, 256, false, Color.RED)
	torto[12] = 0x58
	ck(not Retratos.png_valido(torto, true), "PNG sem IHDR recusado")
	var lista := Retratos.arquivos()
	var unicos := {}
	for f in lista: unicos[f] = true
	ck(lista.size() == 15 and unicos.size() == 15 and lista.has("retratos/rosto/epoch.png") and not lista.has("retratos/corpo/epoch.png"), "15 arquivos: 8 retratos e 7 figuras (o Epoch só retrato)")

	# ---- 2. carregar o conjunto ------------------------------------------------------------------------------------
	var raiz := base.path_join("mods")
	var arqs := conjunto()
	var pasta := modulo(raiz, "retratos_novos", MANIFESTO, arqs)
	var imgs := Retratos.carregar(pasta)
	ck(imgs.size() == 23, "conjunto completo: 8 retratos + 8 rostinhos + 7 figuras (%d)" % imgs.size())
	var r0: Image = imgs.get("rosto:0")
	ck(r0 != null and r0.get_pixel(0, 0).a < 0.05 and r0.get_pixel(128, 128).a > 0.99 and r0.get_pixel(128, 0).a > 0.99, "retrato com os cantos arredondados, o resto intacto")
	var rp: Image = imgs.get("rostinho:3")
	ck(rp != null and rp.get_width() == Retratos.ROSTINHO, "rostinho reduzido para %d px" % Retratos.ROSTINHO)
	var c6: Image = imgs.get("corpo:6")
	ck(c6 != null and c6.get_size() == Vector2i(128, 256) and not imgs.has("corpo:7"), "figuras do Crono ao Magus, nenhuma do Epoch")
	ck(Retratos.carregar("relativo/retratos").is_empty() and Retratos.carregar("").is_empty(), "pasta relativa ou vazia: nada")
	var falta := modulo(raiz, "sem_figura", MANIFESTO, arqs)
	DirAccess.remove_absolute(falta.path_join("retratos/corpo/frog.png"))
	ck(Retratos.carregar(falta).is_empty(), "controle negativo: faltando uma figura, nada carrega (arte do jogo)")
	var atalho := modulo(raiz, "com_atalho", MANIFESTO, arqs)
	DirAccess.remove_absolute(atalho.path_join("retratos/rosto/marle.png"))
	OS.execute("ln", ["-s", pasta.path_join("retratos/rosto/marle.png"), atalho.path_join("retratos/rosto/marle.png")])
	ck(Retratos.carregar(atalho).is_empty(), "controle negativo: atalho no lugar de um retrato recusado")

	# ---- 3. manifesto, módulo instalado e pacote --------------------------------------------------------------------
	ck(Mods._validate(MANIFESTO) == "", "manifesto válido")
	var m1 := MANIFESTO.duplicate(true)
	m1["options"][0]["retratos"] = "retratos"
	ck(Mods._validate(m1) != "", "retratos na opção inicial (ligado por padrão) recusado")
	var m2 := MANIFESTO.duplicate(true)
	m2["options"][1]["retratos"] = "outra"
	ck(Mods._validate(m2) != "", "pasta de retratos diferente recusada")
	var m3 := MANIFESTO.duplicate(true)
	m3["options"][1]["extra"] = 1
	ck(Mods._validate(m3) != "", "opção de retratos com campo a mais recusada")
	ck(Mods.retratos_instalados(raiz, "retratos_novos=ligado") == pasta, "módulo instalado devolve a pasta")
	ck(Mods.retratos_instalados(raiz, "retratos_novos=original") == "", "opção neutra não aponta pasta")
	ck(Mods.retratos_instalados(raiz, "sem_figura=ligado") == "", "controle negativo: módulo sem uma figura recusado")
	ck(Mods.retratos_instalados(raiz, "../retratos_novos=ligado") == "" and Mods.retratos_instalados(raiz, "retratos_novos") == "", "seleção malformada recusada")
	var zbom := base.path_join("bom.trsmod")
	pacote(zbom, arqs)
	var rb: Dictionary = Mods.pacote_conferir(zbom)
	ck(rb["ok"] and rb["mods"].has("retratos_novos"), "pacote com os 15 PNG aceito (%s)" % str(rb.get("erros", [])))
	var menos := arqs.duplicate()
	menos.erase("retratos/rosto/epoch.png")
	var zruim := base.path_join("ruim.trsmod")
	pacote(zruim, menos)
	var rr: Dictionary = Mods.pacote_conferir(zruim)
	ck(not rr["ok"] and str(rr["erros"]).contains("retratos/rosto/epoch.png"), "controle negativo: pacote sem o retrato do Epoch recusado")

	# ---- 4. plano da partida ---------------------------------------------------------------------------------------
	var m := MANIFESTO.duplicate(true)
	m["_dir"] = pasta
	var dados := base.path_join("dados")
	DirAccess.make_dir_recursive_absolute(dados)
	var plano: Dictionary = Bridge.planejar([m], {"retratos_novos": "ligado"}, raiz, dados)
	ck(plano["ok"] and plano["env"].get("TRS_RETRATOS_MOD", "") == "retratos_novos=ligado", "ligado: o plano leva o módulo (%s)" % str(plano.get("erro", "")))
	var neutro: Dictionary = Bridge.planejar([m], {}, raiz, dados)
	ck(neutro["ok"] and neutro["env"].get("TRS_RETRATOS_MOD", "?") == "", "desligado: nenhum módulo de retratos")
	var mf := MANIFESTO.duplicate(true)
	mf["id"] = "sem_figura"
	mf["_dir"] = falta
	var quebrado: Dictionary = Bridge.planejar([mf], {"sem_figura": "ligado"}, raiz, dados)
	ck(not quebrado["ok"], "controle negativo: módulo incompleto recusa a partida com aviso")
	var dois := [m, mf]
	ck(Bridge.conflitos_escolha(dois, {"retratos_novos": "ligado", "sem_figura": "ligado"}).has("retratos_multiple"), "dois conjuntos de retratos ao mesmo tempo: conflito")
	ck(not Bridge.conflitos_escolha(dois, {"retratos_novos": "ligado"}).has("retratos_multiple"), "um conjunto só: sem conflito")

	# ---- 5. ícones próprios ----------------------------------------------------------------------------------------
	var codigos: Array[int] = []
	for k in Icones.FITA_N:
		if k == 6:
			continue   # 0x36/0x3E: o antigo Missões, apagado do código
		codigos.append(Icones.FITA + k)
		codigos.append(Icones.FITA_SEL + k)
	for k in 10:
		codigos.append(Icones.AJUSTE + k)
	codigos.append_array([Icones.CAIXA, Icones.CAIXA_ON, Icones.VELOZ, Icones.LENTO])
	var todos := true
	var diferentes := true
	for c in codigos:
		if not Icones.conhece(c):
			todos = false
			continue
		var tam := Icones.caixa(c) * 3.0
		var vistos: Array[PackedByteArray] = []
		for estilo in Icones.ESTILOS:
			var im := Icones.imagem(c, estilo, int(tam.y), int(tam.x))
			if im == null or im.get_size() != Vector2i(tam) or im.is_invisible():
				todos = false
				continue
			var dado := im.get_data()
			if vistos.has(dado):
				diferentes = false
			vistos.append(dado)
	ck(todos and codigos.size() == 28, "28 ícones desenhados nos três estilos (Abalone, Madrepérola, retrô)")
	ck(diferentes, "cada estilo tem a sua cara (nenhum ícone igual entre os estilos)")
	var sel := Icones.imagem(Icones.FITA + 1, "abalone", 48, 48).get_data() != Icones.imagem(Icones.FITA_SEL + 1, "abalone", 48, 48).get_data()
	ck(sel, "ícone escolhido diferente do normal")
	ck(not Icones.conhece(0x36) and not Icones.conhece(0x3E) and Icones.conhece(0x37) and Icones.FITA_N == 8, "a fita: seis comandos e o Equipar (37); o 36 (antigo Missões) não existe")
	var nenhum := true
	for c in [0x1F, 0x36, 0x3E, 0x50, 0xFF]:
		if Icones.conhece(c) or Icones.imagem(c, "abalone", 48) != null:
			nenhum = false
	ck(nenhum, "controle negativo: códigos fora da tabela não têm desenho")
	ck(Icones.caixa(Icones.VELOZ) == Vector2(16, 8) and Icones.caixa(Icones.AJUSTE) == Vector2(16, 16), "caixas 16×16 e 16×8 nas pontas da régua")

	# o recorte dos retratos nas páginas da Abalone (pé desfeito) e do Time Egg (disco)
	var cheia := Image.create_empty(200, 200, false, Image.FORMAT_RGBA8)
	cheia.fill(Color.RED)
	var UiA = load("res://ui_abalone.gd")
	var disco: Image = UiA._recorte(cheia.duplicate(), true, false)
	ck(disco.get_pixel(0, 0).a == 0.0 and disco.get_pixel(199, 199).a == 0.0 and disco.get_pixel(100, 100).a == 1.0 and disco.get_pixel(100, 2).a == 1.0 and disco.get_pixel(197, 100).a == 1.0, "disco: cantos fora, o resto inteiro")
	var pe: Image = UiA._recorte(cheia.duplicate(), false, true)
	ck(pe.get_pixel(100, 150).a == 1.0 and pe.get_pixel(100, 178).a < 0.6 and pe.get_pixel(100, 199).a < 0.05, "pé desfeito só embaixo")
	print("1.1.0 retratos e ícones: %d checks, %d failures" % [checks, failures])
	quit(0 if failures == 0 else 1)
