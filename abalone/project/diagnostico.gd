extends RefCounted
## O diagnóstico do painel de recursos: das medidas para frases. Regras fixas, sem tela e sem arquivos: cada uma diz o que está
## errado, onde começar e com que certeza. Na dúvida, diz que não sabe.
const Idioma = preload("res://interface_language.gd")
const QUADRO_MS := 1000.0 / 60.0
const MAX := 3
const CONFIA_MS := 5000.0      # menos perfil do que isto: a certeza é média
const MINIMO_MS := 2500.0      # menos do que isto: ainda não fala de funções

## As funções que só existem para conversar com o launcher, e onde estão.
const ARQUIVOS := {
	"CtPresentEmbedFlush": "motor/src/present.c", "CtUiWrite": "motor/src/ct_ui.c", "CtEmbedWrite": "motor/src/ct_abalone_embed.h",
	"CtEmbedTake": "motor/src/ct_abalone_embed.h", "CtEmbedReadInput": "motor/src/ct_abalone_embed.h", "CtEmbedAlive": "motor/src/ct_abalone_embed.h",
}

## Tempo de um grupo de funções na árvore (perfil.gd), contando só a mais alta de cada galho. {"ms", "maior", "maior_ms"}
static func grupo(raiz: Dictionary, nomes: Dictionary) -> Dictionary:
	var por := {}
	_grupo(raiz, nomes, por)
	var r := {"ms": 0.0, "maior": "", "maior_ms": 0.0}
	for n in por:
		r["ms"] += por[n]
		if por[n] > r["maior_ms"]:
			r["maior"] = n
			r["maior_ms"] = por[n]
	return r

static func _grupo(no: Dictionary, nomes: Dictionary, por: Dictionary) -> void:
	if nomes.has(no["n"]):
		por[no["n"]] = por.get(no["n"], 0.0) + no["v"]
		return
	for f in no["f"]: _grupo(f, nomes, por)

static func _frase(nivel: int, frase: String, onde := "", certeza := "") -> Dictionary:
	return {"nivel": nivel, "frase": frase, "onde": onde, "certeza": certeza}

## m: o arquivo "recursos" (vazio sem partida); perfil: perfil.gd vivo() (ou vazio); g: as medidas do Godot; c_eu: processador do
## launcher; partes: [[nome, média, no pior quadro], ...], já traduzidas pelo painel.
## Devolve até MAX frases: {"nivel": 0 bom, 1 atenção, 2 ruim, 3 informação; "frase"; "onde"; "certeza"}.
static func avaliar(m: Dictionary, perfil: Dictionary, g: Dictionary, c_eu: Dictionary, partes: Array) -> Array:
	var r := []
	var aperto := false
	if not m.is_empty():
		var arq: Dictionary = m.get("arq", {})
		if arq.get("falhas", 0.0) > 0.0:
			r.append(_frase(2, Idioma.compose("O motor não conseguiu gravar %d arquivos para o launcher: a imagem pode congelar.") % int(arq["falhas"]), "CtEmbedWrite · motor/src/ct_abalone_embed.h", Idioma.compose("certeza alta")))
		if m["trabalho"] > QUADRO_MS:
			aperto = true
			r.append(_frase(2, Idioma.compose("Lento o tempo todo: faltam %.1f ms em cada quadro.") % (m["trabalho"] - QUADRO_MS), "", Idioma.compose("certeza alta")))
		elif m["pior"] > QUADRO_MS:
			aperto = true
			var culpada := ["", 0.0, 0.0]
			for p in partes:
				if p[2] - p[1] > culpada[2] - culpada[1]: culpada = p
			if culpada[2] - culpada[1] >= 2.0:
				r.append(_frase(1, Idioma.compose("Engasgo, não lentidão: no pior quadro, \"%s\" levou %.1f ms (a média é %.1f).") % [culpada[0], culpada[2], culpada[1]], "", Idioma.compose("certeza alta")))
			else: r.append(_frase(1, Idioma.compose("Engasgo de %.1f ms, espalhado: nenhuma parte sozinha explica.") % m["pior"], "", Idioma.compose("certeza média")))
		elif m["trabalho"] > QUADRO_MS * 0.75: r.append(_frase(1, Idioma.compose("No limite: sobram %.1f ms por quadro. Um PC mais fraco vai engasgar.") % (QUADRO_MS - m["trabalho"]), "", Idioma.compose("certeza média")))
		else: r.append(_frase(0, Idioma.compose("Motor com folga: usa %.1f dos 16,7 ms.") % m["trabalho"], "", Idioma.compose("certeza alta")))
		if arq.get("espera", 0.0) >= 5.0:
			r.append(_frase(1, Idioma.compose("O motor ficou %.0f ms parado neste segundo, esperando o launcher largar um arquivo.") % arq["espera"], "trocaNome · motor/src/ct_win_posix.c", Idioma.compose("certeza alta")))
		r.append_array(_causa(m, perfil, partes, aperto))
	var cpu: float = c_eu.get("usuario", 0.0) + c_eu.get("sistema", 0.0)
	if cpu > 70.0 and c_eu["sistema"] > cpu * 0.5:
		r.append(_frase(1, Idioma.compose("O launcher gasta %d%% de um núcleo, mais da metade dentro do sistema ou do driver de vídeo.") % roundi(cpu), Idioma.compose("Experimente Configurações › Tela › Janela sem bordas"), Idioma.compose("certeza média")))
	if g.get("placa", 0.0) > 12.0: r.append(_frase(2, Idioma.compose("A placa de vídeo é o limite: %.1f ms por tela.") % g["placa"], "", Idioma.compose("certeza alta")))
	# ("script" já vem sem o envio da imagem à placa, que inclui a espera pela tela: espera não é lentidão)
	if g.get("script", 0.0) > 4.0: r.append(_frase(1, Idioma.compose("Os scripts do launcher levam %.1f ms por tela.") % g["script"], "_embed_tick · abalone/project/launcher_nativo.gd", Idioma.compose("certeza média")))
	if r.is_empty(): r.append(_frase(0, Idioma.compose("Launcher tranquilo. O motor aparece aqui durante a partida.")))
	return r.slice(0, MAX)

## De quem é o tempo do quadro. Uma frase: o grupo dos arquivos, uma função, uma parte, ou "nada se destaca".
static func _causa(m: Dictionary, perfil: Dictionary, partes: Array, aperto: bool) -> Array:
	if perfil.is_empty(): return _pelas_partes(m, partes, 1 if aperto else 3)
	if perfil.get("ms", 0.0) < MINIMO_MS or perfil.get("trabalho", 0.0) <= 0.0: return [_frase(3, Idioma.compose("Ainda medindo as funções…"))]
	var t: float = perfil["trabalho"]
	var q: float = QUADRO_MS / perfil["ms"]
	var certeza := Idioma.compose("certeza alta") if perfil["ms"] >= CONFIA_MS else Idioma.compose("certeza média")
	var nivel := 1 if aperto else 3
	var a := grupo(perfil["arvore"], ARQUIVOS)
	if a["ms"] > 0.25 * t:
		var arq: Dictionary = m.get("arq", {})
		var conta := Idioma.compose(" · %d consultas, %d gravações, %d KB por quadro") % [roundi(arq["consultas"]), roundi(arq["gravacoes"]), roundi(arq["kb"])] if arq.has("gravacoes") else ""
		return [_frase(nivel, Idioma.compose("%d%% do trabalho é troca de arquivos com o launcher (%.1f ms por quadro).") % [roundi(100.0 * a["ms"] / t), a["ms"] * q], "%s · %s%s" % [a["maior"], ARQUIVOS[a["maior"]], conta], certeza)]
	for f in perfil["funcoes"]:
		if String(f[0]).begins_with("[") or f[0] == "main": continue
		if f[1] > 0.2 * t: return [_frase(nivel, Idioma.compose("A função %s sozinha gasta %d%% do trabalho (%.1f ms por quadro).") % [f[0], roundi(100.0 * f[1] / t), f[1] * q], f[0], certeza)]
		break
	return _pelas_partes(m, partes, nivel)

## Sem o perfil das funções (ele só roda na página delas), o que dá para dizer é a parte.
static func _pelas_partes(m: Dictionary, partes: Array, nivel: int) -> Array:
	var maior := ["", 0.0, 0.0]
	for p in partes:
		if p[1] > maior[1]: maior = p
	if maior[1] > 0.4 * m["trabalho"]: return [_frase(nivel, Idioma.compose("\"%s\" domina o quadro: %.1f ms. Veja a página Funções.") % [maior[0], maior[1]], "", Idioma.compose("certeza média"))]
	return [_frase(3, Idioma.compose("Nada se destaca: a maior parte é \"%s\", com %.1f ms. A página Funções detalha.") % [maior[0], maior[1]])]
