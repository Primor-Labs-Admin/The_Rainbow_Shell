extends SceneTree
## Painel de recursos (F3): leitura do que o motor publica, contas, tradução e o painel ligado e desligado sem partida.
const Painel = preload("res://painel_recursos.gd")
const Perfil = preload("res://perfil.gd")
const Memoria = preload("res://memoria.gd")
const Diagnostico = preload("res://diagnostico.gd")
const Desenho = preload("res://painel_desenho.gd")
const Idioma = preload("res://interface_language.gd")
var falhas := 0
var feitos := 0

class Conversor:
	var pid_jogo := -1
	var session_dir := ""
	var memoria_guardas := false
class Motor:
	static func motor() -> String: return ""
class Dono:
	var Converter = Motor
	var converter = Conversor.new()
	var data := ""
	var root := ""
	var mods: Array = []
	var choices := {}
	var game_mode := "rainbow_shell"
	func _game_running() -> bool: return false
	func _embed_marker(_n: String) -> bool: return true

class ConversorJogando extends Conversor:
	func sessao_pausada() -> bool: return false
class DonoJogando extends Dono:
	var pedidos: Array = []
	func _init() -> void: converter = ConversorJogando.new()
	func _game_running() -> bool: return true
	func _embed_marker(n: String) -> bool:
		pedidos.append(n)
		return true

func ok(certo: bool, nome: String) -> void:
	feitos += 1
	if not certo:
		falhas += 1
		print("FALHOU: ", nome)

func _mod(id: String, chave: String) -> Dictionary:
	return {"id": id, "name": "Voz da Lucca" if chave == "mapa_voz" else id, "options": [{"id": "desligado", "name": "Desligado"}, {"id": "ligado", "name": "Ligado", chave: 1}]}

func _initialize() -> void:
	var texto := "TRSREC1\njanela 1000\nquadros 60\npulados 1\nparadas 0\ntrabalho 9.500\np99 14\npior 15.200\nparte.logica 2.000\nparte.salas 6.500\nparte.vozes 1.000\nparte.25d 0.000\npior.salas 9.000\nlista 95,152,80\ncena 27\narq.consultas 25.0\narq.espera 7.50\n"
	var m: Dictionary = Painel.ler_motor(texto)
	ok(m.get("quadros") == 60.0 and m["partes"]["salas"] == 6.5, "lê o arquivo do motor")
	ok(m["nopior"]["salas"] == 9.0 and m["cena"] == 27.0 and m["arq"]["consultas"] == 25.0 and m["lista"].size() == 3 and is_equal_approx(m["lista"][1], 15.2), "pior quadro, cena e lista de quadros")
	ok(Painel.ler_motor("").is_empty() and Painel.ler_motor("TRSREC2\nquadros 1\n").is_empty(), "recusa outro formato")
	ok(Painel.ler_motor(texto.substr(0, 60)).is_empty(), "recusa arquivo cortado")
	ok(Painel.ler_motor(texto + "parte.nova 1.0\n") == m, "parte desconhecida é ignorada")
	ok(Painel.ler_vigia("10.0 5.0 2097152 1000.0\r").size() == 4, "linha do processo, com fim de linha do Windows")
	ok(Painel.ler_vigia("10.0 5.0").is_empty() and Painel.ler_vigia("a b c d").is_empty(), "linha ruim do processo")
	var c: Dictionary = Painel.consumo(PackedFloat64Array([0, 0, 0, 1000]), PackedFloat64Array([340, 650, 2097152, 2000]))
	ok(is_equal_approx(c["usuario"], 34.0) and is_equal_approx(c["sistema"], 65.0) and is_equal_approx(c["mb"], 2.0), "processador em % de um núcleo")
	ok(Painel.consumo(PackedFloat64Array(), PackedFloat64Array([1, 1, 1, 1])).is_empty(), "uma leitura só não basta")
	ok(Painel.tempo_do_mod({"mapa_voz": 1}, m["partes"]) == 1.0, "mod de voz usa a parte das vozes")
	ok(Painel.tempo_do_mod({"mundo_25d": 1}, m["partes"]) == 6.5, "mod com duas partes soma as que vieram")
	ok(Painel.tempo_do_mod({"textos_jogo": 1}, m["partes"]) == -1.0, "mod sem parte própria")
	for k in Painel.PARTE_DO_MOD:
		for p in Painel.PARTE_DO_MOD[k]: ok(Painel.PARTES.has(p), "parte existe: " + k)
	var g := {"telas": 60.0, "pior": 17.0, "script": 1.0, "desenho": 2.0, "placa": 3.0, "video_mb": 100.0, "chamadas": 50.0}
	var mods := [{"nome": "Textos", "opcao": {"textos_jogo": 1}, "bytes": 999999}, {"nome": "Salas", "opcao": {"cenario_hd": 1}, "bytes": 10}]
	for lingua in ["pt", "en"]:
		Idioma.apply(lingua)
		var l: Array = Painel.montar(g, c, true, c, m, false, mods)
		var nomes := l.map(func(x): return x[1])
		ok(nomes.has(Idioma.compose("Textos")) and nomes.has(Idioma.compose("Quadro do motor")), lingua + ": partes e mods em árvore")
		ok(l.filter(func(x): return x[0] == "no" and x[4]["cor"] >= 0).size() == 3, lingua + ": só as partes que gastaram algo")
		ok(l.any(func(x): return x[0] == "cartoes" and x[4][0]["valor"] == "99%" and x[4][0]["estado"] == 2), lingua + ": processador somado")
		ok(Desenho.altura(l) > 300.0 and l.all(func(x): return x.size() >= 4), lingua + ": linhas completas")
		ok(l.all(func(x): return not String(x[2]).contains("%d") and not String(x[2]).contains("%.")), lingua + ": valores preenchidos")
		ok(Painel.montar(g, {}, false, {}, {}, false, []).size() >= 5, lingua + ": sem partida e sem medida")
	Idioma.apply("en")
	var am: Dictionary = Painel.arvore_dos_mods([{"nome": "V1", "opcao": {"mapa_voz": 1}, "bytes": 10}, {"nome": "V2", "opcao": {"mapa_voz": 1}, "bytes": 30}, {"nome": "M", "opcao": {"layout_menu": 1}, "bytes": 5}], {"vozes": 2.0})
	ok(am["f"][0]["f"].map(func(x): return x["n"]) == ["V2", "V1"] and am["f"][0]["t"] == 2.0 and am["f"][1]["t"] == -1.0 and am["v"] == 45.0, "mods por tipo: o tempo da parte conta uma vez")
	# a árvore: começa onde se divide, abre o que pesa, obedece ao clique
	var raiz := {"n": "motor", "v": 100.0, "s": 0.0, "f": [{"n": "main", "v": 100.0, "s": 5.0, "f": [
		{"n": "a", "v": 70.0, "s": 0.0, "f": [{"n": "x", "v": 70.0, "s": 70.0, "f": []}]}, {"n": "b", "v": 25.0 - 5.0, "s": 0.0, "f": [{"n": "x", "v": 20.0, "s": 20.0, "f": []}]}]}]}
	var g1: Array = Painel.galhos(raiz, {})
	ok(g1.map(func(x): return x["no"]["n"]) == ["main", "a", "x", "b"] and g1[2]["nivel"] == 2, "árvore: abre só o que pesa")
	var g2: Array = Painel.galhos(raiz, {g1[1]["chave"]: false, g1[3]["chave"]: true})
	ok(g2.map(func(x): return x["no"]["n"]) == ["main", "a", "b", "x"] and g2[3]["chave"] != g1[2]["chave"], "árvore: o clique manda, e galhos iguais não se confundem")
	ok(Painel.galhos({"n": "motor", "v": 0.0, "s": 0.0, "f": []}, {}).size() == 1, "árvore vazia")
	var mem_arv: Dictionary = Memoria.arvore([{"vivos": 30.0, "pilha": PackedStringArray(["f", "main"])}, {"vivos": 10.0, "pilha": PackedStringArray(["g", "main"])}])
	ok(mem_arv["v"] == 40.0 and mem_arv["f"][0]["n"] == "main" and mem_arv["f"][0]["f"][0]["n"] == "f", "árvore da memória")
	var quadro := Rect2(10, 20, 300, 120)
	var pecas: Array = Desenho.ladrilhos([50.0, 30.0, 12.0, 5.0, 2.0, 1.0], quadro)
	var area := 0.0
	for q in pecas: area += q.size.x * q.size.y
	ok(pecas.size() == 6 and absf(area - 36000.0) < 1.0 and is_equal_approx(pecas[0].size.x * pecas[0].size.y, 18000.0), "mapa de blocos: a área é o tamanho")
	ok(pecas.all(func(q): return quadro.grow(0.1).encloses(q)) and Desenho.ladrilhos([], quadro).is_empty(), "mapa de blocos: tudo dentro")
	for p in Painel.PARTES: ok(p in Painel.GRUPOS[Painel.grupo_da_parte(p)][1], "a parte tem cor: " + p)
	for t in Painel.PARTES.values(): ok(Idioma.compose(t) != t, "traduzido: " + t)
	Idioma.apply("pt")
	# main -> lenta (2 pontos de chamada) -> pinta.part.0; main -> volta -> volta (recursão); main -> SDL2 -> SDL2
	var bruto := "TRSPERF1\nms 1000.0\nespera 400.0\namostras 600\nperdidas 0\ncortadas 0\nm 0 motor\nm 1 SDL2.dll\n" \
		+ "n -1 0 1010 10.00\nn 0 0 2010 50.00\nn 1 0 3010 200.00\nn 0 0 2050 40.00\nn 3 0 3020 100.00\nn 0 0 4001 30.00\nn 5 0 4001 70.00\nn 0 1 10 60.00\nn 7 1 99 40.00\n"
	var sim: Dictionary = Perfil.ler_simbolos("1000 main\n2000 lenta\n3000 pinta.part.0\n4000 volta.constprop.0.isra.1\n")
	var r: Dictionary = Perfil.resumir(Perfil.ler(bruto), sim)
	var por := {}
	for f in r["funcoes"]: por[f[0]] = [f[1], f[2]]
	ok(is_equal_approx(r["trabalho"], 600.0) and r["funcoes"][0][0] == "pinta", "perfil: a função mais cara vem primeiro")
	ok(por.get("pinta") == [300.0, 300.0] and por.get("lenta") == [90.0, 390.0], "perfil: junta os pontos de chamada")
	ok(por.get("volta") == [100.0, 100.0], "perfil: recursão não conta duas vezes")
	ok(por.get("[SDL2.dll]") == [100.0, 100.0] and por["main"][1] == 600.0, "perfil: biblioteca é um degrau só")
	ok(r["arvore"]["f"][0]["f"][0]["n"] == "lenta", "perfil: quem chamou quem")
	ok(Perfil.nome_de(Perfil.ler(bruto), {}, 0, 0x2010) == "motor+0x2010" and Perfil.nome_de(Perfil.ler(bruto), sim, 0, 0x2000) == "lenta", "perfil: nomes")
	ok(Perfil.ler("TRSPERF1\nn 5 0 10 1.0\n").is_empty() and Perfil.ler("x").is_empty(), "perfil: recusa arquivo ruim")
	var pagina_html: String = Perfil.html(Perfil.ler(bruto), r, "a</script>b")
	ok(not pagina_html.contains(Perfil.MARCA) and pagina_html.count("</script>") == 1, "perfil: relatório preenchido e seguro")
	var outra := "TRSPERF1\nms 1000.0\nespera 900.0\namostras 100\nperdidas 0\ncortadas 0\nm 0 motor\nm 1 ntdll.dll\nn -1 0 1010 10.00\nn 0 1 77 90.00\n"
	var v1: Dictionary = Perfil.vivo(bruto, [], 3, "", sim)
	var v2: Dictionary = Perfil.vivo(outra, v1["janelas"], 3, "", sim)
	var soma := {}
	for f in v2["funcoes"]: soma[f[0]] = f[2]
	ok(v2["ms"] == 2000.0 and is_equal_approx(v2["trabalho"], 700.0) and soma["main"] == 700.0 and soma["[ntdll.dll]"] == 90.0 and soma["[SDL2.dll]"] == 100.0, "ao vivo: soma os segundos, cada um com as suas bibliotecas")
	for i in 5: v2 = Perfil.vivo(outra, v2["janelas"], 3, "", sim)
	ok(v2["janelas"].size() == 3 and is_equal_approx(v2["trabalho"], 300.0), "ao vivo: o que passou sai da conta")
	ok(Perfil.ler(Perfil.escrever(v1["tudo"])) == Perfil.ler(bruto) and Perfil.vivo("x", [], 3, "", sim).is_empty(), "ao vivo: grava o mesmo perfil que leu")
	for lingua in ["pt", "en"]:
		Idioma.apply(lingua)
		var f: Array = Painel.montar_funcoes({"trabalho": 600.0, "ms": 1000.0, "funcoes": r["funcoes"], "html": "x", "simbolos": true}, "")
		ok(f.any(func(x): return x[1] == "pinta" and x[2].begins_with("50.0%|")) and f.any(func(x): return x[1] == "lenta" and x[2].begins_with("65.0%|")) and f.filter(func(x): return x[1] == "main").size() == 1, lingua + ": página de funções")
		ok(Painel.montar_funcoes({}, "").size() == 3, lingua + ": página de funções sem perfil")
	Idioma.apply("pt")
	var mapa := "TRSMEM1\nmodo 2\nvarreu 1\nbytes 5000\nblocos 6\npico 9000\nreservas 100\nsolturas 94\nalheios 0\nsegundos 10.0\nmarca 2.0\nincompleto 0\n" \
		+ "l 0 1000 1 0 0 0 0 1000 1 1000 0:2010,0:1010\nl 3 4000 5 800 1 3200 4 4000 5 4000 0:3010,0:2050,0:1010\nm 0 motor\n" \
		+ "e 2 ff10 0 0 3\nx 1 9008 0 ff10 0 3\nx 0 3 16 ff20 0 3\nb aa00 1000 5.0 0 0 1\nb bb00 800 1.0 3 1 0\n"
	var simbolos := "1000 main\n2000 lenta\n3000 pinta.part.0\n= 9000 64 g_sala\n= 9040 4096 g_vetor\n"
	var mm: Dictionary = Memoria.resumir(Memoria.ler(mapa), Perfil.ler_simbolos(simbolos), Memoria.ler_globais(simbolos))
	ok(Memoria.maiores(mm, "perdidos", 5).size() == 1 and Memoria.curto(Memoria.maiores(mm, "perdidos", 5)[0]["pilha"]) == "pinta ← lenta", "memória: quem perdeu o bloco")
	ok(mm["pontas"][0]["onde"] == "g_sala+8" and mm["pontas"][1]["onde"] == "bloco de pinta ← lenta, byte 16", "memória: quem guarda o ponteiro solto")
	ok(mm["erros"][0]["reservou"][0] == "lenta" and mm["erros"][0]["soltou"][0] == "pinta", "memória: free repetido, com as duas pilhas")
	ok(mm["totais"]["fixa"] == 4160 and mm["globais"][0][0] == "g_vetor", "memória: variáveis globais")
	ok(Memoria.ler("TRSMEM1\nmodo 2\n").is_empty() and Memoria.ler(mapa + "l 1 2\n").is_empty() and Memoria.ler("x").is_empty(), "memória: recusa arquivo ruim")
	for lingua in ["pt", "en"]:
		Idioma.apply(lingua)
		var lm: Array = Painel.montar_memoria(mm, "", true, 300.0, false, true)
		ok(lm.filter(func(x): return x[0] in ["mal", "aviso"]).size() == 3 and lm.any(func(x): return String(x[1]).begins_with("pinta") and String(x[2]).begins_with("3.1 KB")), lingua + ": página da memória")
		ok(Painel.montar_memoria({}, "", false, 0.0, true, false).size() == 4, lingua + ": memória sem partida")
	Idioma.apply("pt")
	# o diagnóstico: cada regra, e o "não sei"
	var base_m := {"trabalho": 6.0, "pior": 9.0, "arq": {}}
	var partes_d := [["Regras", 3.0, 3.5], ["Entrega", 2.0, 2.2]]
	var calmo := {"placa": 1.0, "script": 1.0}
	var arv := func(nome: String, v: float) -> Dictionary: return {"n": "motor", "v": 100.0, "s": 0.0, "f": [{"n": "main", "v": 100.0, "s": 100.0 - v, "f": [{"n": nome, "v": v, "s": v, "f": [{"n": "CtEmbedWrite", "v": v / 2.0, "s": v / 2.0, "f": []}]}]}]}
	var pd := {"ms": 6000.0, "trabalho": 100.0, "arvore": arv.call("CtPresentEmbedFlush", 60.0), "funcoes": [["main", 40.0, 100.0]]}
	var d: Array = Diagnostico.avaliar(base_m, pd, calmo, {}, partes_d)
	ok(d.size() == 2 and d[0]["nivel"] == 0 and d[1]["nivel"] == 3 and d[1]["frase"].begins_with("60%") and d[1]["onde"].begins_with("CtPresentEmbedFlush · motor/src/present.c"), "diagnóstico: folga, e a troca de arquivos contada uma vez")
	d = Diagnostico.avaliar({"trabalho": 6.0, "pior": 30.0, "arq": {}}, pd, calmo, {}, [["Regras", 3.0, 3.5], ["Entrega", 2.0, 14.0]])
	ok(d[0]["nivel"] == 1 and d[0]["frase"].contains("\"Entrega\" levou 14.0") and d[1]["nivel"] == 1, "diagnóstico: o culpado do engasgo")
	d = Diagnostico.avaliar({"trabalho": 20.0, "pior": 30.0, "arq": {"falhas": 2.0, "espera": 9.0}}, pd, calmo, {}, partes_d)
	ok(d.size() == 3 and d[0]["nivel"] == 2 and d[0]["frase"].contains("2") and d[1]["frase"].contains("3.3 ms"), "diagnóstico: o grave vem primeiro, no máximo três")
	pd["arvore"] = arv.call("pinta", 30.0)
	pd["funcoes"] = [["main", 40.0, 100.0], ["pinta", 30.0, 30.0]]
	ok(Diagnostico.avaliar(base_m, pd, calmo, {}, partes_d)[1]["frase"].contains("pinta"), "diagnóstico: uma função pesada")
	pd["funcoes"] = [["main", 40.0, 100.0], ["pinta", 5.0, 5.0]]
	ok(Diagnostico.avaliar(base_m, pd, calmo, {}, [["A", 2.0, 2.0], ["B", 1.9, 2.0]])[1]["nivel"] == 3, "diagnóstico: nada se destaca")
	d = Diagnostico.avaliar({"trabalho": 6.0, "pior": 9.0, "arq": {}}, {}, calmo, {}, partes_d)
	ok(d.size() == 2 and d[1]["frase"].contains("Regras") and not d[1]["frase"].contains("%"), "diagnóstico: sem o perfil, fala só da parte")
	pd["ms"] = 1000.0
	ok(Diagnostico.avaliar(base_m, pd, calmo, {}, partes_d)[1]["certeza"] == "", "diagnóstico: pouco tempo, não acusa")
	d = Diagnostico.avaliar({}, {}, calmo, {"usuario": 40.0, "sistema": 57.0}, [])
	ok(d.size() == 1 and d[0]["frase"].contains("97%") and Diagnostico.avaliar({}, {}, calmo, {}, [])[0]["nivel"] == 0, "diagnóstico: sem partida")
	# 60 telas de 9,8 ms com 8,3 ms de envio e espera: o launcher não está lento, e o painel não pode dizer que está
	var se: Array = Painel.separar_espera(588000, 498000, 60)
	ok(is_equal_approx(se[0], 1.5) and is_equal_approx(se[1], 8.3) and Painel.separar_espera(1000, 5000, 1) == [0.0, 1.0] and Painel.separar_espera(0, 0, 0) == [0.0, 0.0], "a espera pela tela fica fora dos scripts")
	ok(not Diagnostico.avaliar({}, {}, {"script": se[0], "envio": se[1]}, {}, []).any(func(x): return x["frase"].contains("scripts")), "diagnóstico: esperar a tela não é lentidão")
	ok(Diagnostico.avaliar({}, {}, {"script": 9.8}, {}, []).any(func(x): return x["frase"].contains("9.8")), "diagnóstico: scripts pesados de verdade aparecem")
	var l1 := {"trabalho": 6.0, "pior": 30.0, "partes": {"som": 1.0}, "nopior": {"som": 20.0}, "arq": {"falhas": 1.0, "espera": 0.0}}
	var l2 := {"trabalho": 8.0, "pior": 9.0, "partes": {"som": 3.0}, "nopior": {"som": 3.0}, "arq": {"falhas": 0.0, "espera": 6.0}}
	var jl: Dictionary = Painel.juntar_leituras([l1, l2])
	ok(jl["trabalho"] == 7.0 and jl["partes"]["som"] == 2.0 and jl["pior"] == 30.0 and jl["nopior"]["som"] == 20.0 and jl["arq"]["falhas"] == 1.0 and jl["arq"]["espera"] == 6.0 and l2["pior"] == 9.0, "diagnóstico: olha os últimos segundos, e o engasgo não some")
	ok(Painel.juntar_leituras([]).is_empty(), "diagnóstico: sem leitura")
	# a página mais cheia cabe na tela, e a largura nunca muda
	var cheio := {"trabalho": 30.0, "pior": 40.0, "p99": 30.0, "quadros": 60.0, "pulados": 1.0, "paradas": 1.0, "cena": 1.0, "partes": {}, "nopior": {}}
	for p in Painel.PARTES: cheio["partes"][p] = 3.0
	var cem := []
	for i in 100: cem.append({"nome": "m%d" % i, "opcao": {"mapa_voz": 1}, "bytes": 1000})
	ok(Desenho.altura(Painel.montar(g, c, true, c, cheio, false, cem, {}, {}, {}, [d[0], d[0], d[0]])) <= Desenho.ALTO and Desenho.altura(Painel.montar(g, c, false, {}, {}, false, cem, {}, {}, {}, [d[0], d[0], d[0]])) <= Desenho.ALTO, "recursos: cabe na tela")
	var muitos := {"n": "motor", "v": 0.0, "s": 0.0, "f": []}
	var fs := []
	for i in 100:
		muitos["f"].append({"n": "f%d" % i, "v": 1.0, "s": 1.0, "f": []})
		muitos["v"] += 1.0
		fs.append(["f%d" % i, 1.0, 1.5])
	var pf := {"trabalho": 100.0, "ms": 1000.0, "funcoes": fs, "html": "", "simbolos": false, "arvore": muitos}
	ok(Desenho.altura(Painel.montar_funcoes(pf, "", {}, true, false, true, {}, [d[0], d[0], d[0]])) <= Desenho.ALTO and Desenho.altura(Painel.montar_funcoes(pf, "", {}, true, false, false, {}, [d[0], d[0], d[0]])) <= Desenho.ALTO, "funções: cabe na tela")
	pf["tudo"] = {"amostras": 100, "perdidas": 40}
	ok(Painel.montar_funcoes(pf, "").any(func(x): return x[0] == "nota" and x[1].begins_with("40%")), "funções: avisa o que não coube")
	ok(Painel.montar_memoria({}, "", true, 0.0, false, false, {}, false, {}, true).any(func(x): return String(x[1]).contains("CT_DEV_MEMORIA")), "memória: diz como ter o mapa")
	var mc: Dictionary = mm.duplicate()
	mc["arvore"] = muitos
	for i in 9:
		mc["erros"] = mc["erros"] + [mm["erros"][0]]
		mc["pontas"] = mc["pontas"] + [mm["pontas"][0]]
		mc["lugares"] = mc["lugares"] + [mm["lugares"][1]]
	ok(Desenho.altura(Painel.montar_memoria(mc, "", true, 1.0, false, true, {}, true)) <= Desenho.ALTO and Desenho.altura(Painel.montar_memoria(mc, "", true, 1.0, false, true, {}, false)) <= Desenho.ALTO, "memória: cabe na tela")
	var base := OS.get_environment("TRS_DADOS")
	if base.is_empty(): base = OS.get_cache_dir().path_join("trs-painel-%d" % OS.get_process_id())
	DirAccess.make_dir_recursive_absolute(base.path_join("mods/voz"))
	var f := FileAccess.open(base.path_join("mods/voz/a.bin"), FileAccess.WRITE)
	f.store_buffer(PackedByteArray([1, 2, 3, 4, 5]))
	f.close()
	ok(Painel.bytes_da_pasta(base.path_join("mods")) == 5, "tamanho da pasta")
	# com partida: cada página pede ao motor só o que é dela
	var jogo := DonoJogando.new()
	jogo.data = base
	jogo.converter.pid_jogo = OS.get_process_id() + 1
	jogo.converter.session_dir = base.path_join("sess")
	DirAccess.make_dir_recursive_absolute(jogo.converter.session_dir)
	var pj := Painel.new(jogo)
	root.add_child(pj)
	await process_frame
	pj.alternar()
	for pag in [0, 1, 2]:
		pj.pagina = pag
		jogo.pedidos.clear()
		for i in 3: pj._colher(Time.get_ticks_msec())
		var quer_perfil: bool = jogo.pedidos.has("perfil-vivo")
		var quer_mapa: bool = jogo.pedidos.has("memoria-quer")
		ok(quer_perfil == (pag == 1) and quer_mapa == (pag == 2) and jogo.pedidos.has("recursos-quer"), "página %d: só pede o que mostra" % pag)
	pj.congelado = true
	pj.pagina = 1
	jogo.pedidos.clear()
	pj._colher(Time.get_ticks_msec())
	ok(not jogo.pedidos.has("perfil-vivo"), "congelado: não pede mais nada")
	pj.alternar()
	pj.queue_free()
	DirAccess.remove_absolute(jogo.converter.session_dir)
	DirAccess.remove_absolute(base.path_join(Painel.ARQUIVO))
	var dono := Dono.new()
	dono.data = base
	dono.root = base.path_join("mods")
	dono.mods = [_mod("voz", "mapa_voz"), _mod("outro", "textos_jogo")]
	dono.choices = {"voz": "ligado"}
	var p := Painel.new(dono)
	root.add_child(p)
	await process_frame   # (a tela só existe depois do primeiro quadro)
	ok(not p.visible and not FileAccess.file_exists(base.path_join(Painel.ARQUIVO)), "desligado não grava")
	p.alternar()
	p._medir_um_mod()
	p._colher(Time.get_ticks_msec())
	ok(p.visible and p.linhas.any(func(x): return x[0] == "no" and x[1] == "Voz da Lucca" and x[2] == "5 B"), "mostra só o mod ligado")
	ok(not p.linhas.any(func(x): return x[1] == "outro"), "mod desligado não aparece")
	ok(p.tecla(KEY_F4) and p.pagina == 1 and not p.congelado and p.tecla(KEY_F4) and p.congelado and p.tecla(KEY_F4) and p.tecla(KEY_F5) and p.pagina == 2 and not p.tecla(KEY_F9), "teclas do painel, sem partida")
	ok(p.tecla(KEY_F4) and dono.converter.memoria_guardas and p.tecla(KEY_F5) and p.pagina == 0, "F4 na página da memória, sem partida, liga as guardas")
	# o mouse: o painel desenhado, clique nas abas, roda, arrastar e o que fica de fora
	var muitas := []
	for i in 40: muitas.append(["f%d" % i, 40.0 - i, 50.0 - i])
	p._modo["funcoes"] = 0
	p.perfil = {"trabalho": 900.0, "ms": 1000.0, "funcoes": muitas, "html": "", "simbolos": true}
	p._colher(Time.get_ticks_msec())
	p._area = {"origem": Vector2(600, 8), "esc": 0.5, "alto": 400.0, "zonas": [
		{"r": Rect2(10, 0, 60, 36), "acao": "aba:1", "dica": "", "lista": "", "total": 0}, {"r": Rect2(0, 0, 620, 36), "acao": "arrasta", "dica": "", "lista": "", "total": 0},
		{"r": Rect2(16, 100, 580, 24), "acao": "", "dica": "x", "lista": "proprio", "total": 40}, {"r": Rect2(16, 360, 80, 24), "acao": "tecla:F5", "dica": "", "lista": "", "total": 0}]}
	var toque := func(pos: Vector2, botao: int, apertado: bool) -> bool:
		var e := InputEventMouseButton.new()
		e.position = pos
		e.button_index = botao
		e.pressed = apertado
		return p.mouse(e)
	ok(not toque.call(Vector2(100, 100), MOUSE_BUTTON_LEFT, true), "clique fora segue para o jogo")
	ok(toque.call(Vector2(615, 20), MOUSE_BUTTON_LEFT, true) and p.pagina == 1, "clique na aba")
	ok(p.linhas.any(func(x): return x[1] == "f0") and not p.linhas.any(func(x): return x[1] == "f20"), "lista longa começa do começo")
	for i in 20: toque.call(Vector2(700, 64), MOUSE_BUTTON_WHEEL_DOWN, true)
	ok(p.linhas.any(func(x): return x[1] == "f39") and p._rola["proprio"] == 29, "a roda vai até o fim da lista e para")
	toque.call(Vector2(700, 64), MOUSE_BUTTON_WHEEL_UP, true)
	ok(p._rola["proprio"] == 26, "a roda volta")
	ok(toque.call(Vector2(620, 192), MOUSE_BUTTON_LEFT, true) and p.pagina == 2, "clique num botão vale a tecla")
	toque.call(Vector2(800, 12), MOUSE_BUTTON_LEFT, true)
	var anda := InputEventMouseMotion.new()
	anda.position = Vector2(700, 62)
	anda.button_mask = MOUSE_BUTTON_MASK_LEFT
	ok(p._arrasta and p.mouse(anda) and p._lugar == Vector2(-100, 50), "arrasta pelo topo")
	ok(toque.call(Vector2(700, 62), MOUSE_BUTTON_LEFT, false) and not p._arrasta, "solta")
	p.pagina = 0
	p.perfil = {}
	p._colher(Time.get_ticks_msec())
	var rel: String = p.relatorio_sessao()
	ok(FileAccess.get_file_as_string(rel).contains("\"tipo\":\"sessao\""), "relatório da sessão")
	DirAccess.remove_absolute(rel)
	DirAccess.remove_absolute(base.path_join("perfis"))
	p.alternar()
	ok(not p.tecla(KEY_F4), "fechado, não pega as teclas")
	var csv := FileAccess.get_file_as_string(base.path_join(Painel.ARQUIVO)).strip_edges().split("\n")
	ok(not p.visible and csv.size() >= 2 and csv[0].split(";").size() == csv[1].split(";").size(), "relatório com as mesmas colunas")
	p.queue_free()
	for a in ["mods/voz/a.bin", "mods/voz", "mods", Painel.ARQUIVO]: DirAccess.remove_absolute(base.path_join(a))
	print("painel de recursos: %d conferências, %d falhas" % [feitos, falhas])
	quit(1 if falhas else 0)
