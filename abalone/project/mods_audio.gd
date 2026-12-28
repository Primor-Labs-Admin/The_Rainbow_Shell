extends RefCounted
# Generic external battle audio event table. No game-specific mappings here.

# Nomes aceitos para o mapa de eventos de uma opção (mod.json "mapa_voz"). O segundo é o das técnicas duplas e triplas em
# uníssono (2026-12-12): o mesmo módulo oferece o modo diálogo (eventos_voz.txt, sem mudança) e o uníssono, e o
# jogador escolhe um dos dois; os dois nunca tocam juntos porque um módulo tem uma opção escolhida só.
# 1.1.0: o terceiro é o uníssono em inglês, com os nomes originais das técnicas (Vozes R14.9); o lançador o escolhe
# sozinho quando o jogo está em inglês, e o uníssono em português quando está em português.
# 1.1.1: o quarto é o das falas das técnicas solo em inglês (Vozes R14.10): com o jogo em inglês, cada personagem diz o nome
# original da técnica em inglês (Flare, não "Explosão"); em português continua o mapa de sempre.
# 1.1.5: o sexto e o sétimo são os sons dos inimigos (personagem "inimigo", ação "<grupo>_<a|g|d>"): só golpes fortes e dor
# (eventos_inimigos.txt) ou também o ataque comum (eventos_inimigos_todos.txt).
# 28/12: o oitavo e o nono são o modo Misto das duplas e triplas (português e inglês): as linhas de uníssono levam a 6ª coluna
# "uni" e as de diálogo "dia", e o motor sorteia um dos dois a cada golpe (diálogo em 25%, nunca dois seguidos).
# 1.1.2: o quinto é o diálogo em inglês das duplas e triplas (Vozes R14.12): um chama e o outro responde, com os nomes
# originais das técnicas; o jogo em inglês oferece as mesmas duas opções do português (uníssono ou diálogo).
const MAPAS_VOZ := ["eventos_voz.txt", "eventos_voz_unissono.txt", "eventos_voz_unissono_en.txt", "eventos_voz_en.txt", "eventos_voz_dialogo_en.txt", "eventos_inimigos.txt", "eventos_inimigos_todos.txt", "eventos_voz_misto.txt", "eventos_voz_misto_en.txt"]
const MAPA_DIALOGO_EN := "eventos_voz_dialogo_en.txt"
const MAPA_SOLO_EN := "eventos_voz_en.txt"
const MAPA_UNISSONO := "eventos_voz_unissono.txt"
const MAPA_UNISSONO_EN := "eventos_voz_unissono_en.txt"
const MAPA_MISTO := "eventos_voz_misto.txt"
const MAPA_MISTO_EN := "eventos_voz_misto_en.txt"

# Boss files without any words (grunts, laughs, silences): they serve both languages. Every other vozes/ file of the
# Inimigos package is speech in Portuguese; its English recording has the same name in vozes_en/.
const MAX_EVENTOS := 1024   # o mesmo teto do motor (voz.c VOZ_MAX_ENTRADAS)

static func fala_em_portugues(personagem: String, arquivo: String) -> bool:
	if personagem != "inimigo" or not arquivo.begins_with("vozes/"):
		return false
	var sem_palavras := RegEx.new()
	sem_palavras.compile("^(Silencio[0-9]*|[A-Za-z_]+_Gemido[0-9]+|Flea_Fufufu|Dalton_Hohoho|Ozzie_Dor[23]|Flea_Dor2|(Slash|Magus|Yakra)_Dor[124]|(Azala|Zeal|Mae_Cerebro)_Dor[13]|Dalton_Dor[24]|(Gato|Johnny)_Dor3|Spekkio_Dor2)_voz\\.mp3$")
	return sem_palavras.search(arquivo.get_file()) == null

static func mapa_voz_ok(nome) -> bool:
	return nome is String and MAPAS_VOZ.has(nome)
static func parsear(txt: String) -> Dictionary:
	var linhas: Array[String] = []
	var vistos := {}
	var ev := RegEx.new()
	ev.compile("^(ataque|critico|t[1-9][0-9]{0,2})$")
	var ev_inimigo := RegEx.new()
	ev_inimigo.compile("^[a-z]{3,12}_[agdm]$")
	var person := RegEx.new()
	person.compile("^(\\*|[a-z]{1,15})$")
	var path_re := RegEx.new()
	path_re.compile("^[a-zA-Z0-9_./-]+\\.(wav|mp3)$")
	var delay := RegEx.new()
	delay.compile("^[0-9]{1,4}$")
	if txt.to_utf8_buffer().size() > 262144:
		return {"ok":false,"linhas":[]}
	for raw in txt.split("\n"):
		var l := raw.trim_suffix("\r")
		if l.is_empty() or l.begins_with("#"):
			continue
		var p := l.split("\t")
		if (p.size() < 4 or p.size() > 6) or person.search(p[0]) == null or (ev_inimigo if p[0] == "inimigo" else ev).search(p[1]) == null or delay.search(p[2]) == null or path_re.search(p[3]) == null:
			return {"ok":false,"linhas":[]}
		var phase := "abertura" if p.size() == 4 else p[4]
		if p.size() == 6 and (p[5] not in ["uni","dia"] or phase != "abertura" or not p[1].begins_with("t")):
			return {"ok":false,"linhas":[]}
		if phase not in ["abertura","animacao","efeito","dano0","dano1","dano2","dano3"] or (phase != "abertura" and not p[1].begins_with("t")):
			return {"ok":false,"linhas":[]}
		var identity := "\t".join(p.slice(0,4)) + "\t" + phase
		var path := p[3].split("/")
		if path.has("") or path.has(".") or path.has("..") or p[3].length() > 150 or vistos.has(identity):
			return {"ok":false,"linhas":[]}
		vistos[identity] = true
		linhas.append(l)
		if linhas.size() > MAX_EVENTOS:
			return {"ok":false,"linhas":[]}
	return {"ok":not linhas.is_empty(),"linhas":linhas}

static func arquivo_seguro(raiz: String, rel: String) -> bool:
	if not raiz.is_absolute_path() or rel.is_absolute_path() or rel.contains("\\") or rel.contains(":"):
		return false
	var cur := raiz
	var partes := rel.split("/")
	if partes.has("") or partes.has(".") or partes.has(".."):
		return false
	for i in partes.size():
		var d := DirAccess.open(cur)
		if d == null or d.is_link(partes[i]):
			return false
		cur = cur.path_join(partes[i])
	return FileAccess.file_exists(cur)
