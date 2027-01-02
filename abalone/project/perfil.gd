extends RefCounted
## Perfil por funções do motor (motor/src/ct_perfil.c): lê, dá nome aos endereços, soma por função e escreve o relatório
## com o gráfico de chamas. Sem nós da tela: pode rodar em outro fio.
const MODELO := "res://relatorio_modelo.html"   # um modelo só: perfil, memória e sessão
const MARCA := "/*DADOS*/null"

## {"ms", "espera", "amostras", "modulos": {id: nome}, "nos": [[pai, módulo, endereço, ms], ...]}, ou vazio.
static func ler(texto: String) -> Dictionary:
	var l := texto.split("\n", false)
	if l.is_empty() or l[0] != "TRSPERF1": return {}
	var r := {"ms": 0.0, "espera": 0.0, "amostras": 0, "perdidas": 0, "cortadas": 0, "modulos": {}, "nos": []}
	for i in range(1, l.size()):
		var c := l[i].split(" ")
		if c.size() < 2: return {}
		match c[0]:
			"ms", "espera": r[c[0]] = c[1].to_float()
			"amostras", "perdidas", "cortadas": r[c[0]] = c[1].to_int()
			"m": r["modulos"][c[1].to_int()] = " ".join(c.slice(2))
			"n":
				if c.size() != 5 or c[1].to_int() >= r["nos"].size(): return {}
				r["nos"].append([c[1].to_int(), c[2].to_int(), c[3].hex_to_int(), c[4].to_float()])
	return r

## O arquivo de tools/motor_simbolos.py: {"ini": endereços, "nomes": nomes}, em ordem.
static func ler_simbolos(texto: String) -> Dictionary:
	var e := PackedInt64Array()
	var n := PackedStringArray()
	for l in texto.split("\n", false):
		var i := l.find(" ")
		if i <= 0 or l.begins_with("="): continue   # ("=": variável global, para memoria.gd)
		e.append(l.left(i).hex_to_int())
		n.append(limpo(l.substr(i + 1).strip_edges()))
	return {"ini": e, "nomes": n}

## O compilador parte e copia funções (campo.part.0, campo.cold): para quem lê, é a mesma.
static func limpo(nome: String) -> String:
	for s in [".cold", ".part.", ".constprop.", ".isra."]:
		var i := nome.find(s)
		if i > 0: nome = nome.left(i)
	return nome

static func nome_de(p: Dictionary, sim: Dictionary, modulo: int, endereco: int) -> String:
	if modulo != 0: return "[%s]" % p["modulos"].get(modulo, "?")
	var e: PackedInt64Array = sim.get("ini", PackedInt64Array())
	var i := e.bsearch(endereco, false) - 1
	return sim["nomes"][i] if i >= 0 else "motor+0x%x" % endereco

## Junta os nós de mesmo nome sob o mesmo pai. Devolve {"trabalho", "funcoes": [[nome, próprio, total], ...], "arvore"}, com
## a árvore em {"n": nome, "v": total, "s": próprio, "f": filhos}. Recursão não conta duas vezes no total de uma função.
static func resumir(p: Dictionary, sim: Dictionary) -> Dictionary:
	var raiz := {"n": "motor", "v": 0.0, "s": 0.0, "f": {}}
	var de := []
	var nomes := {}
	for no in p["nos"]:
		var chave: int = no[2] * 64 + no[1]
		if not nomes.has(chave): nomes[chave] = nome_de(p, sim, no[1], no[2])
		var nome: String = nomes[chave]
		var pai: Dictionary = raiz if no[0] < 0 else de[no[0]]
		var eu: Dictionary
		if pai["n"] == nome and nome.begins_with("["): eu = pai   # (dentro de uma biblioteca: um degrau só)
		elif pai["f"].has(nome): eu = pai["f"][nome]
		else:
			eu = {"n": nome, "v": 0.0, "s": 0.0, "f": {}}
			pai["f"][nome] = eu
		eu["s"] += no[3]
		de.append(eu)
	var soma := {}
	_somar(raiz, soma, {})
	soma.erase("motor")
	var funcoes := []
	for n in soma: funcoes.append([n, soma[n][0], soma[n][1]])
	funcoes.sort_custom(func(a, b): return a[1] > b[1])
	return {"trabalho": raiz["v"], "funcoes": funcoes, "arvore": raiz}

static func _somar(no: Dictionary, soma: Dictionary, acima: Dictionary) -> float:
	var nome: String = no["n"]
	var novo := not acima.has(nome)
	if novo: acima[nome] = true
	var v: float = no["s"]
	var filhos: Array = no["f"].values()
	for f in filhos: v += _somar(f, soma, acima)
	filhos.sort_custom(func(a, b): return a["v"] > b["v"])
	no["f"] = filhos
	no["v"] = v
	if novo: acima.erase(nome)
	if not soma.has(nome): soma[nome] = [0.0, 0.0]
	soma[nome][0] += no["s"]
	if novo: soma[nome][1] += v
	return v

static func html(p: Dictionary, r: Dictionary, titulo: String) -> String:
	return preencher({"tipo": "perfil", "titulo": titulo, "ms": p["ms"], "espera": p["espera"], "amostras": p["amostras"], "perdidas": p["perdidas"], "cortadas": p["cortadas"],
		"funcoes": r["funcoes"], "arvore": r["arvore"], "diag": r.get("diag", [])})

static func preencher(dados: Dictionary) -> String:
	return FileAccess.get_file_as_string(MODELO).replace(MARCA, JSON.stringify(dados, "", false).replace("<", "\\u003c"))

## Várias janelas seguidas num perfil só, como se fossem uma gravação. Cada uma tem a sua lista de bibliotecas.
static func juntar(janelas: Array) -> Dictionary:
	var r := {"ms": 0.0, "espera": 0.0, "amostras": 0, "perdidas": 0, "cortadas": 0, "modulos": {0: "motor"}, "nos": []}
	var ids := {"motor": 0}
	for p in janelas:
		for k in ["ms", "espera", "amostras", "perdidas", "cortadas"]: r[k] += p[k]
		var de := {0: 0}
		for m in p["modulos"]:
			var nome: String = p["modulos"][m]
			if not ids.has(nome):
				ids[nome] = ids.size()
				r["modulos"][ids[nome]] = nome
			if m != 0: de[m] = ids[nome]
		var base: int = r["nos"].size()
		for n in p["nos"]: r["nos"].append([n[0] + base if n[0] >= 0 else -1, de.get(n[1], 0), n[2], n[3]])
	return r

## O caminho de volta de ler(): para tools/perfil_linhas.py.
static func escrever(p: Dictionary) -> String:
	var l := PackedStringArray(["TRSPERF1", "ms %.1f" % p["ms"], "espera %.1f" % p["espera"], "amostras %d" % p["amostras"], "perdidas %d" % p["perdidas"], "cortadas %d" % p["cortadas"]])
	for m in p["modulos"]: l.append("m %d %s" % [m, p["modulos"][m]])
	for n in p["nos"]: l.append("n %d %d %x %.2f" % n)
	return "\n".join(l) + "\n"

## Mais um segundo do perfil ao vivo: guarda as últimas `cabem` janelas e soma tudo de novo. Roda em outro fio. Devolve {"janelas",
## "sim", "tudo" (o perfil somado), "funcoes", "arvore", "trabalho", "ms", "simbolos"}, ou vazio se a janela não presta.
static func vivo(texto: String, janelas: Array, cabem: int, arquivo_simbolos: String, sim: Dictionary) -> Dictionary:
	var p := ler(texto)
	if p.is_empty(): return {}
	if sim.is_empty() and FileAccess.file_exists(arquivo_simbolos): sim = ler_simbolos(FileAccess.get_file_as_string(arquivo_simbolos))
	var todas := janelas.duplicate()
	todas.append(p)
	if todas.size() > cabem: todas = todas.slice(todas.size() - cabem)
	var tudo := juntar(todas)
	var r := resumir(tudo, sim)
	return {"janelas": todas, "sim": sim, "tudo": tudo, "funcoes": r["funcoes"], "arvore": r["arvore"], "trabalho": r["trabalho"], "ms": tudo["ms"], "simbolos": not sim.is_empty()}

## Grava PASTA/NOME.txt e .html do que vivo() devolveu. Devolve o caminho do .html, ou "".
static func salvar(v: Dictionary, pasta: String, nome: String, titulo: String) -> String:
	if v.is_empty() or DirAccess.make_dir_recursive_absolute(pasta) != OK: return ""
	for x in [[".txt", escrever(v["tudo"])], [".html", html(v["tudo"], v, titulo)]]:
		var f := FileAccess.open(pasta.path_join(nome + x[0]), FileAccess.WRITE)
		if f == null: return ""
		f.store_string(x[1])
		f.close()
	return pasta.path_join(nome + ".html")
