extends RefCounted
## Mapa da memória do motor (motor/src/ct_memoria.c): lê, dá nome às pilhas e às variáveis globais e escreve o relatório.
## Sem nós da tela: pode rodar em outro fio.
const Perfil = preload("res://perfil.gd")
const TOTAIS := ["modo", "varreu", "bytes", "blocos", "pico", "reservas", "solturas", "alheios", "segundos", "marca", "incompleto"]

## {totais..., "lugares": {id: {"vivos","blocos","novos","bnovos","perdidos","bperdidos","pico","vezes","total","pilha": [[mod, end]...]}},
##  "modulos", "lista": [[end, bytes, idade, lugar, novo, alcançado]], "erros": [[tipo, end, bytes, reservou, soltou]],
##  "pontas": [[global, onde, desloc, alvo, reservou, soltou]]}, ou vazio.
static func ler(texto: String) -> Dictionary:
	var l := texto.split("\n", false)
	if l.is_empty() or l[0] != "TRSMEM1": return {}
	var r := {"lugares": {}, "modulos": {}, "lista": [], "erros": [], "pontas": []}
	for i in range(1, l.size()):
		var c := l[i].split(" ")
		if c.size() < 2: return {}
		if c[0] in TOTAIS: r[c[0]] = c[1].to_float()
		elif c[0] == "m": r["modulos"][c[1].to_int()] = " ".join(c.slice(2))
		elif c[0] == "l" and c.size() == 12:
			var pilha := []
			for x in c[11].split(",", false):
				var p := x.split(":")
				if p.size() == 2: pilha.append([p[0].to_int(), p[1].hex_to_int()])
			r["lugares"][c[1].to_int()] = {"vivos": c[2].to_float(), "blocos": c[3].to_int(), "novos": c[4].to_float(), "bnovos": c[5].to_int(),
				"perdidos": c[6].to_float(), "bperdidos": c[7].to_int(), "pico": c[8].to_float(), "vezes": c[9].to_float(), "total": c[10].to_float(), "pilha": pilha}
		elif c[0] == "b" and c.size() == 7: r["lista"].append([c[1], c[2].to_float(), c[3].to_float(), c[4].to_int(), c[5].to_int(), c[6].to_int()])
		elif c[0] == "e" and c.size() == 6: r["erros"].append([c[1].to_int(), c[2], c[3].to_float(), c[4].to_int(), c[5].to_int()])
		elif c[0] == "x" and c.size() == 7: r["pontas"].append([c[1].to_int(), c[2], c[3].to_int(), c[4], c[5].to_int(), c[6].to_int()])
		else: return {}
	for k in TOTAIS:
		if not r.has(k): return {}
	return r

## As variáveis globais do arquivo de símbolos ("= ENDERECO BYTES NOME"): {"ini", "tam", "nomes"}, em ordem.
static func ler_globais(texto: String) -> Dictionary:
	var ini := PackedInt64Array()
	var tam := PackedInt64Array()
	var nomes := PackedStringArray()
	for l in texto.split("\n", false):
		if not l.begins_with("= "): continue
		var c := l.split(" ")
		if c.size() != 4: continue
		ini.append(c[1].hex_to_int())
		tam.append(c[2].to_int())
		nomes.append(c[3].strip_edges())
	return {"ini": ini, "tam": tam, "nomes": nomes}

static func nome_global(g: Dictionary, endereco: int) -> String:
	var e: PackedInt64Array = g["ini"]
	var i := e.bsearch(endereco, false) - 1
	if i < 0 or endereco >= e[i] + g["tam"][i]: return "global+0x%x" % endereco
	return g["nomes"][i] + ("" if endereco == e[i] else "+%d" % (endereco - e[i]))

static func nomes_da_pilha(m: Dictionary, sim: Dictionary, id: int) -> PackedStringArray:
	var r := PackedStringArray()
	if not m["lugares"].has(id): return r
	for p in m["lugares"][id]["pilha"]:
		var n := Perfil.nome_de(m, sim, p[0], p[1])
		if r.is_empty() or r[-1] != n or not n.begins_with("["): r.append(n)
	return r

## "quem reservou ← quem o chamou": o bastante para reconhecer o lugar numa linha.
static func curto(pilha: PackedStringArray) -> String:
	return " ← ".join(pilha.slice(0, 2)) if not pilha.is_empty() else "?"

## Junta tudo com nomes: {"totais", "lugares": [{..., "pilha": nomes}], "erros", "pontas", "blocos", "globais"}.
static func resumir(m: Dictionary, sim: Dictionary, g: Dictionary) -> Dictionary:
	var pilhas := {}
	var lugares := []
	for id in m["lugares"]:
		pilhas[id] = nomes_da_pilha(m, sim, id)
		var x: Dictionary = m["lugares"][id].duplicate()
		x["pilha"] = pilhas[id]
		lugares.append(x)
	var de := func(id: int) -> PackedStringArray: return pilhas.get(id, PackedStringArray(["?"]))
	var erros := []
	for e in m["erros"]:
		erros.append({"tipo": e[0], "end": e[1], "bytes": e[2], "reservou": de.call(e[3]), "soltou": de.call(e[4])})
	var pontas := []
	for x in m["pontas"]:
		var onde: String = nome_global(g, String(x[1]).hex_to_int()) if x[0] == 1 else "bloco de %s, byte %d" % [curto(de.call(String(x[1]).hex_to_int())), x[2]]
		pontas.append({"onde": onde, "alvo": x[3], "reservou": de.call(x[4]), "soltou": de.call(x[5])})
	var blocos := []
	for b in m["lista"].slice(0, 500): blocos.append([b[0], b[1], b[2], curto(de.call(b[3])), b[5]])
	var fixas := []
	var total_fixo := 0
	for i in g["ini"].size():
		fixas.append([g["nomes"][i], g["tam"][i]])
		total_fixo += g["tam"][i]
	fixas.sort_custom(func(a, b): return a[1] > b[1])
	var totais := {"fixa": total_fixo}
	for k in TOTAIS: totais[k] = m[k]
	return {"totais": totais, "lugares": lugares, "erros": erros, "pontas": pontas, "blocos": blocos, "globais": fixas.slice(0, 60), "arvore": arvore(lugares)}

## A mesma forma da árvore de perfil.gd, com bytes: de main até quem chamou malloc.
static func arvore(lugares: Array) -> Dictionary:
	var raiz := {"n": "motor", "v": 0.0, "s": 0.0, "f": {}}
	for x in lugares:
		if x["vivos"] <= 0: continue
		var no := raiz
		var pilha: Array = Array(x["pilha"])
		pilha.reverse()
		for nome in pilha:
			if not no["f"].has(nome): no["f"][nome] = {"n": nome, "v": 0.0, "s": 0.0, "f": {}}
			no = no["f"][nome]
		no["s"] += x["vivos"]
	Perfil._somar(raiz, {}, {})
	return raiz

## Os N maiores lugares por um campo, sem os zerados.
static func maiores(r: Dictionary, campo: String, n: int) -> Array:
	var l: Array = r["lugares"].filter(func(x): return x[campo] > 0)
	l.sort_custom(func(a, b): return a[campo] > b[campo])
	return l.slice(0, n)

## Com pasta vazia, só resume (a página do painel); senão grava PASTA/NOME.txt e .html.
static func relatorio(texto: String, arquivo_simbolos: String, pasta: String, nome: String, titulo: String) -> Dictionary:
	var m := ler(texto)
	if m.is_empty(): return {}
	var s := FileAccess.get_file_as_string(arquivo_simbolos) if FileAccess.file_exists(arquivo_simbolos) else ""
	var r := resumir(m, Perfil.ler_simbolos(s), ler_globais(s))
	r["html"] = ""
	if pasta.is_empty() or DirAccess.make_dir_recursive_absolute(pasta) != OK: return r
	var dados := r.duplicate()
	dados["titulo"] = titulo
	dados["tipo"] = "memoria"
	var pagina := Perfil.preencher(dados)
	for x in [[".txt", texto], [".html", pagina]]:
		var f := FileAccess.open(pasta.path_join(nome + x[0]), FileAccess.WRITE)
		if f == null: return r
		f.store_string(x[1])
		f.close()
	r["html"] = pasta.path_join(nome + ".html")
	return r
