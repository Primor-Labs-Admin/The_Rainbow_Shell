extends RefCounted
# The Rainbow Shell MOD.1: carregador de mods.
#
# Um mod e uma pasta mods/<nome>/ com um mod.json. O jogo le a ROM do usuario, aplica as trocas dos mods
# ligados NA MEMORIA e entrega o resultado ao nucleo. O arquivo da ROM nunca e alterado.
#
# mod.json:
#   { "id": "cor_do_menu", "name": "Cor do menu", "description": "...", "rom_sha1": "<sha1 da ROM USA>",
#     "options": [ { "id": "original", "name": "Original", "patches": [] },
#                  { "id": "vermelho", "name": "Vermelho",
#                    "patches": [ { "addr": "C2:8772", "stride": 2, "orig_sha256": "<hash dos bytes trocados>",
#                                   "bytes": "28 27 26 ..." } ] } ] }
#   - addr: endereco SNES (banco:endereco, bancos C0 a FF da ROM HiROM de 4 MB).
#   - stride: de quantos em quantos bytes a troca anda (padrao 1; 2 = um byte sim, um byte nao).
#   - bytes: os bytes NOVOS, em hexadecimal. Um mod guarda so o que e novo, nunca copia de trecho da ROM.
#   - orig_sha256: SHA-256 dos bytes que serao trocados, como estao na ROM. Serve para recusar o mod numa ROM
#     diferente (um hash nao e copia do trecho).
#   - rom_sha1: SHA-1 da ROM inteira para a qual o mod vale.
#   - core (opcional, na opcao): ajustes do desenho do nucleo que nao mexem na ROM, ex.: "core": {"caixa_vidro": 5}.
#     Uma opcao so com "core" pode ter "patches": [].
# Uma opcao e aplicada inteira ou nao e aplicada (nunca pela metade). Dois mods que mexem no mesmo byte: o segundo e recusado.

const ROM_SIZE := 4194304
const AudioMapa = preload("res://mods_audio.gd")
const Retratos = preload("res://retratos.gd")


# Procura mods em cada pasta de `dirs` (cada subpasta com um mod.json). Devolve {"mods": [...], "errors": [...]}.
static func scan(dirs: Array) -> Dictionary:
	var mods: Array = []
	var errors: Array = []
	var seen := {}
	for d in dirs:
		var dir := DirAccess.open(d)
		if dir == null:
			continue
		var subs := Array(dir.get_directories())
		subs.sort()
		for sub in subs:
			# Legacy cache only: permanently retired module is never loaded or validated.
			# Keep its files untouched; package import still rejects retired manifests.
			if sub == "margens_widescreen" and String(d).get_file() == ".installed":
				continue
			var path: String = d.path_join(sub).path_join("mod.json")
			if not FileAccess.file_exists(path):
				continue
			var parsed = JSON.parse_string(FileAccess.get_file_as_string(path))
			var why := _validate(parsed)
			if why != "":
				errors.append("%s: %s" % [path, why])
				continue
			if seen.has(parsed["id"]):
				errors.append("%s: id repetido (%s); ignorado" % [path, parsed["id"]])
				continue
			seen[parsed["id"]] = true
			parsed["_dir"] = d.path_join(sub)
			mods.append(parsed)
	return {"mods": mods, "errors": errors}


static func mapa_edicoes_valido(b: PackedByteArray) -> bool:
	if b.size() < 12 or b.size() > 1048576 or b.slice(0, 4).get_string_from_ascii() != "CTME":
		return false
	var ver := b.decode_u32(4)
	var count := b.decode_u32(8)
	var at := 20 if ver == 2 else 12
	if ver not in [1, 2] or count > 98304 or b.size() != at + count * 6:
		return false
	var active := count > 0
	if ver == 2:
		for i in range(12, 20):
			if b[i] >= 8 and b[i] != 255:
				return false
			active = active or b[i] != 255
	var seen := {}
	for i in range(at, b.size(), 6):
		if b[i] >= 8 or b[i+1] >= 2 or b[i+2] >= 96 or b[i+3] >= 64 or b[i+5] != 0:
			return false
		var k := Vector4i(b[i], b[i+1], b[i+2], b[i+3])
		if seen.has(k):
			return false
		seen[k] = true
	return active

# CTWD v3: recursos locais, nunca integrantes de um .trsmod.
static func margens_locais_validas(dados: String, nome: String = "ct_wide.dat") -> bool:
	if dados.is_empty() or nome not in ["ct_wide.dat", "ct_wide.pending"] or not AudioMapa.arquivo_seguro(dados, nome):
		return false
	var f := FileAccess.open(dados.path_join(nome), FileAccess.READ)
	if f == null or f.get_length() < 20 or f.get_length() > 128 * 1024 * 1024:
		return false
	var b := f.get_buffer(f.get_length())
	f.close()
	return ctwd_valido(b)

static func ctwd_valido(b: PackedByteArray) -> bool:
	var size := b.size()
	if size < 20 or size > 128 * 1024 * 1024 or b.slice(0, 4).get_string_from_ascii() != "CTWD" or b.decode_u32(4) != 3:
		return false
	var nl := b.decode_u32(8)
	var ns := b.decode_u32(12)
	var sheets := b.decode_u32(16)
	if nl > 512 or ns > 255 or sheets > 65536:
		return false
	var at := 20
	var sets := {}
	for i in ns:
		if at + 8193 > size or b[at] == 255 or sets.has(b[at]):
			return false
		sets[b[at]] = true
		for k in range(at + 1, at + 8193):
			if b[k] > 15:
				return false
		at += 8193
	at += sheets * 65536
	if at > size:
		return false
	var locations := {}
	for i in nl:
		if at + 4 > size:
			return false
		var loc := b.decode_u16(at)
		var w := int(b[at+2])
		var h := int(b[at+3])
		at += 4
		if loc >= 512 or locations.has(loc) or w == 0 or h == 0:
			return false
		locations[loc] = true
		var end := at + 10 * w * h
		if end + 8 > size:
			return false
		for k in range(at, end, 2):
			if b.decode_u16(k) > 2048:
				return false
		at = end
		for k in range(at, at+6):
			if b[k] != 255 and not sets.has(b[k]):
				return false
		var nm := b.decode_u16(at+6)
		at += 8
		if nm > 512 or at + nm * 18 + 1 > size:
			return false
		var metas := {}
		for m in nm:
			var mid := b.decode_u16(at)
			if mid >= 512 or metas.has(mid):
				return false
			metas[mid] = true
			for k in range(at+2, at+18, 4):
				if b.decode_u16(k) > 1023 or b[k+2] > 15 or b[k+3] > 7:
					return false
			at += 18
		var np := int(b[at])
		at += 1
		if np > 7 or at + np * 3 > size:
			return false
		var pages := {}
		for k in np:
			var page := int(b[at])
			if page < 1 or page > 7 or pages.has(page) or b.decode_u16(at+1) >= sheets:
				return false
			pages[page] = true
			at += 3
	var images := {}
	if at + 4 <= size and b.slice(at, at+4).get_string_from_ascii() == "SPCL":
		if at + 8 > size:
			return false
		var ni := b.decode_u32(at+4)
		at += 8
		if ni > 8:
			return false
		for i in ni:
			if at >= size:
				return false
			var length := int(b[at])
			at += 1
			if length == 0 or length >= 64 or at + length + 4 > size:
				return false
			for k in range(at, at+length):
				if b[k] < 32 or b[k] > 126 or b[k] == 47 or b[k] == 92:
					return false
			var image_name := b.slice(at, at+length).get_string_from_ascii()
			if images.has(image_name):
				return false
			images[image_name] = true
			at += length
			var w := b.decode_u16(at)
			var h := b.decode_u16(at+2)
			at += 4
			if w == 0 or h == 0 or w > 4096 or h > 4096:
				return false
			at += w * h * 4
			if at > size:
				return false
	if at + 4 <= size and b.slice(at, at+4).get_string_from_ascii() == "PALS":
		if at + 8 > size:
			return false
		var n := b.decode_u32(at+4)
		at += 8
		if n > nl or at + n * 258 > size:
			return false
		var palettes := {}
		for i in n:
			var loc := b.decode_u16(at)
			if not locations.has(loc) or palettes.has(loc):
				return false
			palettes[loc] = true
			at += 258
	return at == size and (nl > 0 or not images.is_empty())

# Session presentation descriptor; no resources or game-specific rules in the manifest parser.
static func apresentacao_valida(p) -> bool:
	if not p is Dictionary or p.size() != 3:
		return false
	if p.get("proporcao") not in ["off", "16:9", "16:10", "21:9"] or not p.get("cenas") is bool or not p.get("linhas") is bool:
		return false
	return p["proporcao"] != "off" or (not p["cenas"] and p["linhas"])

static func apresentacao_token(p: Dictionary) -> String:
	return "%s,%d,%d" % [p["proporcao"], int(p["cenas"]), int(p["linhas"])]

static func efeitos_video_validos(p) -> bool:
	if not p is Dictionary or p.size() != (5 if p.has("scanlines") or p.has("display_mask") else 4):
		return false
	if p.has("scanlines") and (not p["scanlines"] is bool or not p["scanlines"]):
		return false
	if p.has("display_mask") and (p.has("scanlines") or p["display_mask"] not in ["crt","lcd"]):
		return false
	if not p.get("linear") is bool or not p.get("interpolar") is bool or not p.get("overscan") is bool:
		return false
	var e = p.get("escala")
	if not (e is int or e is float) or e < 1 or e > 4 or e != int(e):
		return false
	return p["linear"] or e != 1 or p["interpolar"] or p["overscan"] or p.get("scanlines",false) or p.has("display_mask")

static func efeitos_video_token(p: Dictionary) -> String:
	return ("%d,%d,%d,%d" % [int(p["linear"]), int(p["escala"]), int(p["interpolar"]), int(p["overscan"])]) + (",1" if p.get("scanlines",false) else (",2" if p.get("display_mask","")=="crt" else (",3" if p.get("display_mask","")=="lcd" else "")))

# Native sprite profile: historical indexed 1x sheets only, not HD.
static func sprite_png_valido(b: PackedByteArray, folha: bool) -> bool:
	if b.size() < 33 or b.size() > 8388608 or b.slice(0, 8).hex_encode() != "89504e470d0a1a0a" or b.slice(12, 16).get_string_from_ascii() != "IHDR":
		return false
	var w: int = (int(b[16]) << 24) | (int(b[17]) << 16) | (int(b[18]) << 8) | int(b[19])
	var h: int = (int(b[20]) << 24) | (int(b[21]) << 16) | (int(b[22]) << 8) | int(b[23])
	if b[25] != 3 or b[24] not in [1,2,4,8] or b[26] != 0 or b[27] != 0 or b[28] != 0:
		return false
	if w <= 0 or h <= 0 or (folha and (w != 128 or h > 16384 or h % 8 != 0)) or (not folha and (w > 32 or h > 32)):
		return false
	var img := Image.new()
	return img.load_png_from_buffer(b) == OK and img.get_width() == w and img.get_height() == h

static func sprite_dir_validado(root: String, id: String, opt: String, dados: String) -> String:
	if not _id_ok(id) or opt.is_empty() or root.contains(";") or not root.is_absolute_path():
		return ""
	var rel := id + "/mod.json"
	if not AudioMapa.arquivo_seguro(root, rel):
		return ""
	var m = JSON.parse_string(FileAccess.get_file_as_string(root.path_join(rel)))
	if _validate(m) != "" or m["id"] != id:
		return ""
	var chosen := false
	for o in m["options"]:
		if o["id"] == opt and o.get("sprites") == "sprites":
			chosen = true
	if not chosen or not AudioMapa.arquivo_seguro(dados, "sprites/indice.txt") or not AudioMapa.arquivo_seguro(dados, "ct_assets.dat"):
		return ""
	var index := FileAccess.open(dados.path_join("sprites/indice.txt"), FileAccess.READ)
	if index == null or index.get_length() > 8388608:
		return ""
	var header := index.get_line().split(" ", false)
	if header.size() != 5 or header[0] != "CTSPR" or header[1] != "1" or header[2] != FileAccess.get_sha256(dados.path_join("ct_assets.dat")):
		return ""
	var folhas := {}
	while not index.eof_reached():
		var p := index.get_line().split(" ", false)
		if p.size() >= 9 and p[0] == "folha" and p[5].is_valid_int():
			var tiles := int(p[5])
			if tiles > 0 and tiles <= 32768:
				folhas[p[1]] = ((tiles + 15) >> 4) * 8
	index.close()
	var base := root.path_join(id).path_join("sprites")
	var parent := DirAccess.open(root.path_join(id))
	if parent == null or parent.is_link("sprites"):
		return ""
	var d := DirAccess.open(base)
	if d == null or d.is_link("folhas") or d.is_link("novos") or d.is_link("novos.txt"):
		return ""
	var count := 0
	var names := RegEx.new()
	names.compile("^[a-zA-Z0-9_-]{1,47}$")
	var fd := DirAccess.open(base.path_join("folhas"))
	if fd != null:
		if not fd.get_directories().is_empty():
			return ""
		for f in fd.get_files():
			var stem := f.get_basename()
			if f.get_extension() != "png" or names.search(stem) == null or not folhas.has(stem) or not AudioMapa.arquivo_seguro(root,id+"/sprites/folhas/"+f):
				return ""
			var path := base.path_join("folhas").path_join(f)
			var file := FileAccess.open(path, FileAccess.READ)
			if file == null or file.get_length() > 8388608:
				return ""
			var b := file.get_buffer(file.get_length())
			file.close()
			if not sprite_png_valido(b,true):
				return ""
			var h: int = (int(b[20]) << 24) | (int(b[21]) << 16) | (int(b[22]) << 8) | int(b[23])
			if h != folhas[stem]:
				return ""
			count += 1
	var nd := DirAccess.open(base.path_join("novos"))
	if nd != null or d.file_exists("novos.txt"):
		if nd == null or not nd.get_directories().is_empty() or not AudioMapa.arquivo_seguro(root,id+"/sprites/novos.txt"):
			return ""
		var manifest := FileAccess.open(base.path_join("novos.txt"),FileAccess.READ)
		if manifest == null or manifest.get_length() > 4096:
			return ""
		var expected: Array[String] = []
		while not manifest.eof_reached():
			var name := manifest.get_line().strip_edges()
			if name.is_empty() or name.begins_with("#"):
				continue
			if names.search(name) == null or expected.has(name+".png") or expected.size() >= 64:
				return ""
			expected.append(name+".png")
		manifest.close()
		if expected.is_empty() or nd.get_files().size() != expected.size():
			return ""
		for f in expected:
			if not AudioMapa.arquivo_seguro(root,id+"/sprites/novos/"+f):
				return ""
			var file := FileAccess.open(base.path_join("novos").path_join(f),FileAccess.READ)
			if file == null or file.get_length() > 8388608:
				return ""
			var b := file.get_buffer(file.get_length())
			file.close()
			if not sprite_png_valido(b,false):
				return ""
			count += 1
	if count == 0 or count > 512 or base.to_utf8_buffer().size() > 900:
		return ""
	return base

static func regras_cenario_validas(rows) -> bool:
	if not rows is Array or rows.is_empty() or rows.size() > 128:
		return false
	var seen := {}
	for row in rows:
		if not row is Array or row.size() != 3:
			return false
		for x in row:
			if not (x is int or x is float) or x < -128 or x > 4096 or x != int(x):
				return false
		var loc := int(row[0])
		var kind := int(row[1])
		var value := int(row[2])
		var key := Vector2i(loc,kind)
		if loc < 0 or loc > 1023 or kind < 0 or kind > 3 or seen.has(key):
			return false
		if not ((kind == 0 and value == 0) or (kind in [1,2] and value >= 0 and value <= 4096) or (kind == 3 and value >= -128 and value <= 128 and value != 0)):
			return false
		seen[key] = true
	return true

static func regras_cenario_token(rows: Array) -> String:
	var tokens: Array[String] = []
	for row in rows:
		tokens.append("%d,%d,%d" % row)
	return ";".join(tokens)

static func regras_cenario_instaladas(root: String, selected: String, token: String) -> bool:
	var parts := selected.split("=")
	if parts.size() != 2 or not _id_ok(parts[0]) or token.is_empty():
		return false
	var rx := RegEx.new()
	rx.compile("^[a-zA-Z0-9_-]{1,64}$")
	if rx.search(parts[1]) == null or not AudioMapa.arquivo_seguro(root,parts[0]+"/mod.json"):
		return false
	var m = JSON.parse_string(FileAccess.get_file_as_string(root.path_join(parts[0]+"/mod.json")))
	if _validate(m) != "" or m["id"] != parts[0]:
		return false
	for o in m["options"]:
		if o["id"] == parts[1] and o.has("regras_cenario") and regras_cenario_token(o["regras_cenario"]) == token:
			return true
	return false

static func audio_arquivos(raw: PackedByteArray) -> Array[String]:
	var out: Array[String] = []
	if raw.is_empty() or raw.size() > 16384 or raw.has(0):
		return out
	var txt := raw.get_string_from_utf8()
	if not txt.begins_with("TRSAUDIO/1\n") or not txt.ends_with("\n"):
		return out
	var rows := txt.split("\n")
	if rows.size() < 3 or rows.size() > 769:   # até 767 linhas: toda música (255) e todo efeito de campo e de batalha (256 + 256)
		return out
	var hx := RegEx.new()
	hx.compile("^[0-9A-F]{2}$")
	var dec := RegEx.new()
	dec.compile("^[0-9]{1,9}$")
	out.append("audio/mapa.txt")
	for i in range(1,rows.size()-1):
		var p := rows[i].split(" ",false)
		if p.size() < 3 or p.size() > 4 or hx.search(p[1]) == null or dec.search(p[2]) == null or p[2].to_int() > 200:
			return []
		var file := ""
		if p[0] == "M" and p.size() == 4 and p[1] != "FF" and dec.search(p[3]) != null and p[3].to_int() <= 9612000:
			file = "audio/"+p[1]+".wav"
		elif p[0] in ["F","B"] and (p.size() == 3 or (dec.search(p[3]) != null and p[3].to_int() <= 9612000)):   # 4ª coluna: efeito que repete (laço)
			file = "audio/"+("campo_" if p[0]=="F" else "batalha_")+p[1]+".wav"
		else:
			return []
		if out.has(file):
			return []
		out.append(file)
	return out

static func audio_wav_cabecalho(raw: PackedByteArray) -> bool:
	return raw.size() >= 44 and raw.size() <= 33554432 and raw.slice(0,4).get_string_from_ascii() == "RIFF" and raw.slice(8,12).get_string_from_ascii() == "WAVE" and raw.decode_u32(4) == raw.size()-8

# Pacotes menores (docs/PACOTE_COMPACTO.md): os textos do mod citam X.png / X.wav; sem esse arquivo vale X.webp / X.mp3,
# como no motor (sprite_png.c, external_playback.c). Devolve o nome que existe, ou o pedido.
static func arquivo_irmao(f: String, existe: Callable) -> String:
	if existe.call(f):
		return f
	var outro := ""
	if f.ends_with(".png"):
		outro = f.trim_suffix(".png")+".webp"
	elif f.ends_with(".wav"):
		outro = f.trim_suffix(".wav")+".mp3"
	return outro if outro != "" and existe.call(outro) else f

static func audio_mp3_cabecalho(b: PackedByteArray) -> bool:
	return b.size() > 128 and b.size() <= 33554432 and (b.slice(0,3) == "ID3".to_ascii_buffer() or (b[0] == 0xFF and (b[1] & 0xE0) == 0xE0))

static func audio_instalado(root: String, selected: String) -> bool:
	var parts := selected.split("=")
	if parts.size() != 2 or not _id_ok(parts[0]):
		return false
	var rx := RegEx.new()
	rx.compile("^[a-zA-Z0-9_-]{1,64}$")
	if rx.search(parts[1]) == null or not AudioMapa.arquivo_seguro(root,parts[0]+"/mod.json"):
		return false
	var m = JSON.parse_string(FileAccess.get_file_as_string(root.path_join(parts[0]+"/mod.json")))
	if _validate(m) != "" or m["id"] != parts[0]:
		return false
	for o in m["options"]:
		if o["id"] == parts[1] and o.get("audio_externo") == "audio":
			var rel := parts[0]+"/audio/mapa.txt"
			if not AudioMapa.arquivo_seguro(root,rel):
				return false
			var map_file := FileAccess.open(root.path_join(rel),FileAccess.READ)
			if map_file == null or map_file.get_length() > 16384:
				return false
			var files := audio_arquivos(map_file.get_buffer(map_file.get_length()))
			if files.is_empty():
				return false
			for citado in files:
				var f := arquivo_irmao(citado, func(n): return FileAccess.file_exists(root.path_join(parts[0]+"/"+n)))
				if not AudioMapa.arquivo_seguro(root,parts[0]+"/"+f):
					return false
				if f.ends_with(".wav"):
					var wav := FileAccess.open(root.path_join(parts[0]+"/"+f),FileAccess.READ)
					if wav == null or wav.get_length() > 33554432 or wav.get_length() < 44:
						return false
					var h := wav.get_buffer(12)
					if h.size() != 12 or h.slice(0,4).get_string_from_ascii() != "RIFF" or h.slice(8,12).get_string_from_ascii() != "WAVE" or h.decode_u32(4) != wav.get_length()-8:
						return false
				elif f.ends_with(".mp3") and not audio_mp3_cabecalho(FileAccess.get_file_as_bytes(root.path_join(parts[0]+"/"+f))):
					return false
			return true
	return false

# Orquestra (TRSORQ/1, motor/src/sound/orquestra.h): os instrumentos do chip trocados por gravações livres.
# Devolve orquestra/orquestra.txt e cada WAV citado (sem repetir), ou [] se o mapa não serve. Mesmas regras do motor,
# um pouco mais estritas: toda linha S precisa da linha I do mesmo instrumento, e todo I precisa de ao menos um S.
static func orquestra_arquivos(raw: PackedByteArray) -> Array[String]:
	var out: Array[String] = []
	if raw.is_empty() or raw.size() > 65536 or raw.has(0):
		return out
	var txt := raw.get_string_from_utf8()
	if txt.begins_with("TRSTRILHA/1\n"):
		return trilha_arquivos(txt)
	if not txt.begins_with("TRSORQ/1\n") or not txt.ends_with("\n"):
		return out
	var hx := RegEx.new()
	hx.compile("^[0-7][0-9A-F]$")
	var dec := RegEx.new()
	dec.compile("^[0-9]{1,9}$")
	var nome := RegEx.new()
	nome.compile("^[A-Za-z0-9_-][A-Za-z0-9_.-]{0,75}\\.wav$")
	var instr := {}
	var grav := {}
	out.append("orquestra/orquestra.txt")
	var rows := txt.split("\n")
	for i in range(1,rows.size()-1):
		var l := rows[i]
		if l.is_empty() or l.begins_with("#"):
			continue
		var p := l.split(" ",false)
		if p.size() < 2 or hx.search(p[1]) == null or p[1] == "00":
			return []
		if p[0] == "I" and p.size() == 4 and dec.search(p[2]) != null and dec.search(p[3]) != null:
			if instr.has(p[1]) or p[2].to_int() < 1000 or p[2].to_int() > 20000000 or p[3].to_int() < 1 or p[3].to_int() > 400:
				return []
			instr[p[1]] = true
		elif p[0] == "S" and p.size() == 7 and nome.search(p[2]) != null and dec.search(p[3]) != null and dec.search(p[4]) != null and dec.search(p[5]) != null and dec.search(p[6]) != null:
			if not instr.has(p[1]) or p[3].to_int() < 1000 or p[4].to_int() > p[5].to_int() or (p[5].to_int() > 0 and p[5].to_int()-p[4].to_int() < 16) or p[6].to_int() < 1 or p[6].to_int() > 800:
				return []
			grav[p[1]] = int(grav.get(p[1],0))+1
			if grav[p[1]] > 32:
				return []
			if not out.has("orquestra/"+p[2]):
				out.append("orquestra/"+p[2])
		else:
			return []
	if instr.is_empty() or instr.size() > 127:
		return []
	for k in instr:
		if not grav.has(k):
			return []
	return out

# Músicas inteiras em MP3 (TRSTRILHA/1, motor/src/sound/trilha.h), na mesma pasta e opção da orquestra. Mesmas regras do motor.
static func trilha_arquivos(txt: String) -> Array[String]:
	var out: Array[String] = ["orquestra/orquestra.txt"]
	if not txt.ends_with("\n"):
		return []
	var rx := RegEx.new()
	rx.compile("^(M ([0-9A-F]{2})|D ([0-9A-F]{2}) ([0-9A-F]{2})) ([0-9]{1,3}) ([0-9]{1,8}) ([0-9]{1,8})( [0-9]{1,8})?$")
	for l in txt.split("\n").slice(1):
		if l.is_empty() or l.begins_with("#"):
			continue
		var m := rx.search(l)
		if m == null or m.get_string(5).to_int() > 400 or m.get_string(7).to_int() < m.get_string(6).to_int()+640:
			return []
		var nome := m.get_string(2) if m.get_string(2) != "" else m.get_string(3)+"_"+m.get_string(4)
		if nome.begins_with("00") or nome.begins_with("FF") or out.has("orquestra/"+nome+".mp3"):
			return []
		if m.get_string(8) != "" and (m.get_string(8).to_int() < m.get_string(6).to_int() or m.get_string(8).to_int() > m.get_string(7).to_int()-640):
			return []
		out.append("orquestra/"+nome+".mp3")
	return out if out.size() > 1 else ([] as Array[String])

static func orquestra_instalada(root: String, selected: String) -> bool:
	var parts := selected.split("=")
	if parts.size() != 2 or not _id_ok(parts[0]):
		return false
	var rx := RegEx.new()
	rx.compile("^[a-zA-Z0-9_-]{1,64}$")
	if rx.search(parts[1]) == null or not AudioMapa.arquivo_seguro(root,parts[0]+"/mod.json"):
		return false
	var m = JSON.parse_string(FileAccess.get_file_as_string(root.path_join(parts[0]+"/mod.json")))
	if _validate(m) != "" or m["id"] != parts[0]:
		return false
	for o in m["options"]:
		if o["id"] == parts[1] and o.get("instrumentos") == "orquestra":
			var rel := parts[0]+"/orquestra/orquestra.txt"
			if not AudioMapa.arquivo_seguro(root,rel):
				return false
			var map_file := FileAccess.open(root.path_join(rel),FileAccess.READ)
			if map_file == null or map_file.get_length() > 65536:
				return false
			var files := orquestra_arquivos(map_file.get_buffer(map_file.get_length()))
			if files.is_empty():
				return false
			for f in files:
				if not AudioMapa.arquivo_seguro(root,parts[0]+"/"+f):
					return false
				if f.ends_with(".wav"):
					var wav := FileAccess.open(root.path_join(parts[0]+"/"+f),FileAccess.READ)
					if wav == null or wav.get_length() > 33554432 or wav.get_length() < 44:
						return false
					var h := wav.get_buffer(12)
					if h.size() != 12 or h.slice(0,4).get_string_from_ascii() != "RIFF" or h.slice(8,12).get_string_from_ascii() != "WAVE" or h.decode_u32(4) != wav.get_length()-8:
						return false
			return true
	return false

static func menus_arquivos() -> Array[String]:
	return ["menus/menus.txt","menus/fonte.png","menus/icones/opcao0.png","menus/icones/opcao1.png","menus/icones/opcao2.png","menus/icones/opcao3.png","menus/icones/opcao4.png","menus/icones/opcao5.png"]

static func menus_instalados(root: String, selected: String) -> bool:
	var parts := selected.split("=")
	if parts.size() != 2 or not _id_ok(parts[0]):
		return false
	var rx := RegEx.new()
	rx.compile("^[a-zA-Z0-9_-]{1,64}$")
	if rx.search(parts[1]) == null or not AudioMapa.arquivo_seguro(root,parts[0]+"/mod.json"):
		return false
	var m = JSON.parse_string(FileAccess.get_file_as_string(root.path_join(parts[0]+"/mod.json")))
	if _validate(m) != "" or m["id"] != parts[0]:
		return false
	for o in m["options"]:
		if o["id"] == parts[1] and o.get("layout_menu") == "menus":
			for f in menus_arquivos():
				if not AudioMapa.arquivo_seguro(root,parts[0]+"/"+f):
					return false
			return true
	return false

# 1.1.0: retratos e figuras novos dos personagens (retratos.gd). Devolve a pasta do módulo instalado, pronta para
# Retratos.carregar, ou "" se a seleção, o manifesto ou qualquer um dos 15 PNG não servir (só o cabeçalho é lido aqui).
static func retratos_instalados(root: String, selected: String) -> String:
	var parts := selected.split("=")
	if parts.size() != 2 or not _id_ok(parts[0]):
		return ""
	var rx := RegEx.new()
	rx.compile("^[a-zA-Z0-9_-]{1,64}$")
	if rx.search(parts[1]) == null or not AudioMapa.arquivo_seguro(root,parts[0]+"/mod.json"):
		return ""
	var m = JSON.parse_string(FileAccess.get_file_as_string(root.path_join(parts[0]+"/mod.json")))
	if _validate(m) != "" or m["id"] != parts[0]:
		return ""
	for o in m["options"]:
		if o["id"] == parts[1] and o.get("retratos") == "retratos":
			for f in Retratos.arquivos():
				if not AudioMapa.arquivo_seguro(root,parts[0]+"/"+f):
					return ""
				var cab := FileAccess.open(root.path_join(parts[0]+"/"+f),FileAccess.READ)
				if cab == null or cab.get_length() > Retratos.BYTES_MAX:
					return ""
				var b := cab.get_buffer(cab.get_length())
				if not Retratos.png_valido(b, f.contains("/rosto/")):
					return ""
			return root.path_join(parts[0]).simplify_path()
	return ""

# Personagens em HD: desenhos novos de quadro inteiro (motor: CT_SPRITES_HD, src/sprite_hd.h). A pasta do módulo traz
# personagens_hd/hd.txt e as folhas PNG que ele cita. Só arte do mod: nenhum dado do jogo.
static func personagens_hd_folhas(txt: PackedByteArray) -> PackedStringArray:
	var out := PackedStringArray()
	if txt.size() < 20 or txt.size() > 262144:
		return out
	var folha := RegEx.new()
	folha.compile("^folha ([a-z0-9_]{1,40}\\.png)$")
	var outra := RegEx.new()
	outra.compile("^(#.*|escala 4|celula [0-9]{1,3} [0-9]{1,3} [0-9]{1,3} [0-9]{1,3}|quadro (?:[0-4]?[0-9]{1,2}|50[0-9]|51[01]) [0-9]{1,3} [0-9]{1,3}|anima (?:[0-4]?[0-9]{1,2}|50[0-9]|51[01]) [0-9]{1,3} [0-9]{1,3} [0-9]{1,2} [0-9]{1,3} [01])?$")
	for l in txt.get_string_from_utf8().split("\n"):
		var r := folha.search(l)
		if r != null:
			if not out.has(r.get_string(1)):   # (a mesma folha pode voltar com outra célula, como no motor)
				out.append(r.get_string(1))
		elif outra.search(l) == null:
			return PackedStringArray()
	return out if out.size() <= 256 else PackedStringArray()

static func personagens_hd_png(b: PackedByteArray) -> bool:
	return b.size() > 64 and b.size() <= 33554432 and (b.slice(0,8) == PackedByteArray([137,80,78,71,13,10,26,10]) or (b.slice(0,4) == "RIFF".to_ascii_buffer() and b.slice(8,12) == "WEBP".to_ascii_buffer()))

static func personagens_hd_opcoes(root: String, id: String) -> PackedStringArray:
	var out := PackedStringArray()
	if not _id_ok(id) or not AudioMapa.arquivo_seguro(root,id+"/mod.json"):
		return out
	var m = JSON.parse_string(FileAccess.get_file_as_string(root.path_join(id+"/mod.json")))
	if _validate(m) == "":
		for o in m["options"]:
			if o.has("personagens_hd"):
				out.append(String(o["id"]))
	return out

static func personagens_hd_instalados(root: String, selected: String) -> String:
	var parts := selected.split("=")
	if parts.size() != 2 or not _id_ok(parts[0]) or not AudioMapa.arquivo_seguro(root,parts[0]+"/mod.json"):
		return ""
	var m = JSON.parse_string(FileAccess.get_file_as_string(root.path_join(parts[0]+"/mod.json")))
	if _validate(m) != "" or m["id"] != parts[0]:
		return ""
	for o in m["options"]:
		if o["id"] == parts[1] and o.get("personagens_hd") == "personagens_hd":
			var base: String = String(parts[0])+"/personagens_hd/"
			if not AudioMapa.arquivo_seguro(root,base+"hd.txt"):
				return ""
			var folhas := personagens_hd_folhas(FileAccess.get_file_as_bytes(root.path_join(base+"hd.txt")))
			for citado in folhas:
				var f := arquivo_irmao(citado, func(n): return FileAccess.file_exists(root.path_join(base+n)))
				if not AudioMapa.arquivo_seguro(root,base+f) or not personagens_hd_png(FileAccess.get_file_as_bytes(root.path_join(base+f))):
					return ""
			return "" if folhas.is_empty() else root.path_join(base).simplify_path()
	return ""

# HD-World: cenários redesenhados (motor: CT_CENARIO_HD, src/cenario_hd.h). A pasta do módulo traz cenario_hd/cenario.txt,
# os desenhos PNG e as marcas (.txt, só números) que ele cita, e as paredes a mais. Nenhum dado do jogo.
static func cenario_hd_arquivos(txt: PackedByteArray) -> PackedStringArray:
	var out := PackedStringArray()
	if txt.size() < 20 or txt.size() > 262144:
		return out
	var area := RegEx.new()
	area.compile("^area [0-9]{1,3} [0-9]{1,4} [0-9]{1,4} ([a-z0-9_]{1,40}\\.txt) ([a-z0-9_]{1,40}\\.png)$")
	var outra := RegEx.new()
	outra.compile("^(#.*|(solido|livre) [0-9]{1,3}( [0-9]{1,4},[0-9]{1,4}){3,24})?$")
	var relevo := RegEx.new()
	relevo.compile("^relevo [a-z0-9_]{1,40}\\.png ([a-z0-9_]{1,40})\\.txt$")   # (as peças com profundidade e o atlas delas, de mesmo nome)
	var luz := RegEx.new()
	luz.compile("^luz ([0-9]{1,3}) ([0-9]{3}) ([0-9]{3}) ([0-9]{3}) ([0-9]{3})$")   # (a luz da sala nos personagens)
	var igual := RegEx.new()
	igual.compile("^igual [0-9]{1,3}( [0-9]{1,3}){1,24}$")   # (cenas com o mesmo mapa de outra)
	var iguais := {}
	var donas := {}
	var luzes := {}
	var areas := 0
	var paredes := 0
	for l in txt.get_string_from_utf8().split("\n"):
		var r := area.search(l)
		if r != null:
			areas += 1
			for i in [1,2]:
				if r.get_string(i) == "cenario.txt":
					return PackedStringArray()
				if not out.has(r.get_string(i)):
					out.append(r.get_string(i))
		elif relevo.search(l) != null:
			for fim in [".txt",".png"]:
				var nome: String = relevo.search(l).get_string(1)+String(fim)
				if nome == "cenario.txt":
					return PackedStringArray()
				if not out.has(nome):
					out.append(nome)
		elif igual.search(l) != null:
			var c := l.split(" ")
			if iguais.has(int(c[1])):
				return PackedStringArray()
			donas[int(c[1])] = true
			for i in range(2, c.size()):
				if c[i] == c[1] or iguais.has(int(c[i])) or donas.has(int(c[i])):
					return PackedStringArray()
				iguais[int(c[i])] = true
			if iguais.size() > 192:
				return PackedStringArray()
		elif luz.search(l) != null:
			var z := luz.search(l)
			if luzes.has(z.get_string(1)):
				return PackedStringArray()
			luzes[z.get_string(1)] = true
			for i in [2,3,4,5]:
				if int(z.get_string(i)) < 128 or int(z.get_string(i)) > 256:
					return PackedStringArray()
		elif outra.search(l) == null:
			return PackedStringArray()
		elif l.begins_with("solido") or l.begins_with("livre"):
			paredes += 1
	return out if areas <= 192 and paredes <= 256 else PackedStringArray()   # (os limites do motor)

static func cenario_hd_arquivo_valido(nome: String, b: PackedByteArray) -> bool:
	if nome.ends_with(".png") or nome.ends_with(".webp"):   # (o atlas de uma sala 3D passa dos 32 MB das figuras)
		return b.size() <= 134217728 and personagens_hd_png(b.slice(0, 128))
	if b.size() < 20 or b.size() > (33554432 if b.slice(0,7) == "# pecas".to_ascii_buffer() else 1048576):
		return false
	var marcas := RegEx.new()
	marcas.compile("^(marcas [0-9]{1,4} [0-9]{1,4}\\n[0-9a-f \\n]+|# pecas [^\\n]*\\n(?s:[a-z0-9_ .\\n-]+))$")
	return marcas.search(b.get_string_from_ascii()) != null

static func cenario_hd_opcoes(root: String, id: String) -> PackedStringArray:
	var out := PackedStringArray()
	if not _id_ok(id) or not AudioMapa.arquivo_seguro(root,id+"/mod.json"):
		return out
	var m = JSON.parse_string(FileAccess.get_file_as_string(root.path_join(id+"/mod.json")))
	if _validate(m) == "":
		for o in m["options"]:
			if o.has("cenario_hd"):
				out.append(String(o["id"]))
	return out

static func cenario_hd_instalado(root: String, selected: String) -> String:
	var parts := selected.split("=")
	if parts.size() != 2 or not cenario_hd_opcoes(root,parts[0]).has(parts[1]):
		return ""
	var base: String = String(parts[0])+"/cenario_hd/"
	if not AudioMapa.arquivo_seguro(root,base+"cenario.txt"):
		return ""
	var arquivos := cenario_hd_arquivos(FileAccess.get_file_as_bytes(root.path_join(base+"cenario.txt")))
	for citado in arquivos:
		var f := arquivo_irmao(citado, func(n): return FileAccess.file_exists(root.path_join(base+n)))
		if not AudioMapa.arquivo_seguro(root,base+f) or not cenario_hd_arquivo_valido(f,FileAccess.get_file_as_bytes(root.path_join(base+f))):
			return ""
	return "" if arquivos.is_empty() else root.path_join(base).simplify_path()

# Dobra Viva: o jogo em blocos, num conjunto só (motor: CT_CENARIO_25D, CT_MAPA_25D e as folhas de personagem). A pasta
# mundo_25d/ do módulo traz salas/ (como cenario_hd), personagens/ (como personagens_hd), mapa/ (mapa.txt, src/mapa_25d.h) e
# personagens_mapa/ (mundo.txt, src/sprite_mundo.h). ler(nome) devolve os bytes do arquivo, ou nada. Devolve o problema, ou "".
static func mundo_25d_problema(ler: Callable) -> String:
	var salas := cenario_hd_arquivos(ler.call("salas/cenario.txt"))
	if salas.is_empty() or not Array(salas).any(func(f): return String(f).begins_with("relevo")):
		return "salas/cenario.txt"
	for f in salas:
		if not cenario_hd_arquivo_valido(f,ler.call("salas/"+f)):
			return "salas/"+f
	for par in [["mapa/","mapa.txt","^(?:regiao [0-9A-F]{2} [0-9]{1,4} [0-9]{1,4} ([a-z0-9_]{1,40}\\.png) ([a-z0-9_]{1,40}\\.png) ([a-z0-9_]{1,40}\\.txt)(?: ([a-z0-9_]{1,40}\\.png))?|mini ([a-z0-9_]{1,40}\\.png)|nuvens ([a-z0-9_]{1,40}\\.png) [0-9a-f]{8})$","^(#.*|cor [0-9]{1,3} [0-9]{1,3} [0-9]{1,3} [0-9]{1,3})?$"],
			["personagens_mapa/","mundo.txt","^folha ([a-z0-9_]{1,40}\\.png)$","^(#.*|escala 4|celula( [0-9]{1,3}){4}|quadro [0-9a-f]{1,4} [0-9]{1,3}( [0-9]{1,2} [0-9]{1,3})?|(ocioso|parado|anda)( [0-9]{1,3}){2,5})?$"]]:
		var txt: PackedByteArray = ler.call(par[0]+par[1])
		var cita := RegEx.new()
		cita.compile(par[2])
		var outra := RegEx.new()
		outra.compile(par[3])
		var citados := 0
		if txt.size() < 20 or txt.size() > 65536:
			return par[0]+par[1]
		for l in txt.get_string_from_utf8().split("\n"):
			var r := cita.search(l)
			if r == null:
				if outra.search(l) == null:
					return par[0]+par[1]
				continue
			citados += 1
			for i in range(1,r.get_group_count()+1):
				var f := r.get_string(i)
				if f != "" and (f == par[1] or not cenario_hd_arquivo_valido(f,ler.call(par[0]+f))):
					return par[0]+f
		if citados < 1 or citados > 80:   # (o motor: 64 regiões, 4 minimapas e as nuvens)
			return par[0]+par[1]
	return ""

static func mundo_25d_instalado(root: String, selected: String) -> String:
	var parts := selected.split("=")
	if parts.size() != 2 or not _id_ok(parts[0]) or not AudioMapa.arquivo_seguro(root,parts[0]+"/mod.json"):
		return ""
	var m = JSON.parse_string(FileAccess.get_file_as_string(root.path_join(parts[0]+"/mod.json")))
	if _validate(m) != "" or m["id"] != parts[0]:
		return ""
	for o in m["options"]:
		if o["id"] == parts[1] and o.get("mundo_25d") == "mundo_25d":
			var base: String = String(parts[0])+"/mundo_25d/"
			var ler := func(citado: String) -> PackedByteArray:
				var n := arquivo_irmao(citado, func(x): return FileAccess.file_exists(root.path_join(base+x)))
				return FileAccess.get_file_as_bytes(root.path_join(base+n)) if AudioMapa.arquivo_seguro(root,base+n) else PackedByteArray()
			return root.path_join(base).simplify_path() if mundo_25d_problema(ler) == "" else ""
	return ""

# O que o motor recebe dessa pasta (sprites em HD são controlados pelo mod sprites_hd).
static func mundo_25d_ambiente(pasta: String) -> Dictionary:
	return {"CT_CENARIO_HD": pasta.path_join("salas"), "CT_CENARIO_25D": "520,0",
		"CT_MAPA_25D": pasta.path_join("mapa"), "CT_SPRITES_MUNDO": pasta.path_join("personagens_mapa")}

static func laterais_instaladas(root: String, selected: String, token: String) -> bool:
	var parts := selected.split("=")
	if parts.size() != 2 or not _id_ok(parts[0]) or token != "visual":
		return false
	var rx := RegEx.new()
	rx.compile("^[a-zA-Z0-9_-]{1,64}$")
	if rx.search(parts[1]) == null or not AudioMapa.arquivo_seguro(root,parts[0]+"/mod.json"):
		return false
	var m = JSON.parse_string(FileAccess.get_file_as_string(root.path_join(parts[0]+"/mod.json")))
	if _validate(m) != "" or m["id"] != parts[0]:
		return false
	for o in m["options"]:
		if o["id"] == parts[1] and o.get("laterais_objetos") == token:
			return true
	return false

static func profundidade_valida(v) -> bool:
	var limits := [40,40,400,100,50,100,100,255,255,255,100,100,100,100,100]
	if not v is Array or v.size() not in [11,12,13,14,15]:
		return false
	for i in v.size():
		var x = v[i]
		if not (x is int or x is float) or x < 0 or x > limits[i] or x != int(x):
			return false
	return v[0]!=0 or v[1]!=0 or v[2]!=0 or v[5]!=0 or v[6]!=0 or v[10]!=0 or (v.size()>=12 and v[11]!=0) or (v.size()>=13 and v[12]!=0) or (v.size()>=14 and v[13]!=0) or (v.size()==15 and v[14]!=0)

static func profundidade_token(v: Array) -> String:
	var values: Array[String] = []
	for x in v:
		values.append(str(int(x)))
	return ",".join(values)

static func profundidade_instalada(root: String, selected: String, token: String) -> bool:
	var parts := selected.split("=")
	if parts.size() != 2 or not _id_ok(parts[0]) or token.is_empty():
		return false
	var rx := RegEx.new()
	rx.compile("^[a-zA-Z0-9_-]{1,64}$")
	if rx.search(parts[1]) == null or not AudioMapa.arquivo_seguro(root,parts[0]+"/mod.json"):
		return false
	var m = JSON.parse_string(FileAccess.get_file_as_string(root.path_join(parts[0]+"/mod.json")))
	if _validate(m) != "" or m["id"] != parts[0]:
		return false
	for o in m["options"]:
		if o["id"] == parts[1] and o.has("profundidade") and profundidade_token(o["profundidade"]) == token:
			return true
	return false

static func sequencias_validas(rows) -> bool:
	if not rows is Array or rows.is_empty() or rows.size() > 64:
		return false
	var seen := {}
	var limits := [255,31,255,2]
	var img_limits := [3,256,4096,4096,1024,1024,255]
	var hz_limits := [511,4,4,252,255,127,128,256,31,255,255,7]
	var rx := RegEx.new()
	rx.compile("^[a-zA-Z0-9_.-]{1,63}$")
	for row in rows:
		if not row is Array or row.size() not in [4,12,16]:
			return false
		for i in 4:
			var v = row[i]
			if not (v is int or v is float) or v < 0 or v > limits[i] or v != int(v):
				return false
		var stage := int(row[0])
		if stage == 0 or seen.has(stage) or (row[1] == 0 and row[3] == 0) or (row[2] != 0 and row[1] == 0):
			return false
		if row[3] == 2:
			if row.size() != 12:
				return false
			for i in 7:
				var v = row[i+4]
				if not (v is int or v is float) or v < 0 or v > img_limits[i] or v != int(v):
					return false
			if row[5] < 1 or row[8] < 1 or row[10] < 1 or row[6]+row[5] > 4096 or row[7]+row[8] > 4096 or row[9]+row[8] > 1024:
				return false
			if not row[11] is String or row[11] in [".",".."] or rx.search(row[11]) == null:
				return false
		elif row[3] == 1:
			if row.size() != 16:
				return false
			for i in 12:
				var v = row[i+4]
				if not (v is int or v is float) or v < 0 or v > hz_limits[i] or v != int(v):
					return false
			if int(row[7]) % 4 != 0 or row[9] >= row[10] or row[13] < 1 or row[14] < 1:
				return false
		elif row.size() != 4:
			return false
		seen[stage] = true
	return true

static func sequencias_token(rows: Array) -> String:
	var tokens: Array[String] = []
	for row in rows:
		var fields: Array[String] = []
		for i in row.size():
			fields.append(String(row[i]) if row[3] == 2 and i == 11 else str(int(row[i])))
		tokens.append(",".join(fields))
	return ";".join(tokens)

static func sequencias_instaladas(root: String, selected: String, token: String) -> bool:
	var parts := selected.split("=")
	if parts.size() != 2 or not _id_ok(parts[0]) or token.is_empty():
		return false
	var rx := RegEx.new()
	rx.compile("^[a-zA-Z0-9_-]{1,64}$")
	if rx.search(parts[1]) == null or not AudioMapa.arquivo_seguro(root,parts[0]+"/mod.json"):
		return false
	var m = JSON.parse_string(FileAccess.get_file_as_string(root.path_join(parts[0]+"/mod.json")))
	if _validate(m) != "" or m["id"] != parts[0]:
		return false
	for o in m["options"]:
		if o["id"] == parts[1] and o.has("regras_sequencia") and sequencias_token(o["regras_sequencia"]) == token:
			return true
	return false

static func ui_instalada(root: String, selected: String, token: String) -> bool:
	var parts := selected.split("=")
	if parts.size() != 2 or not _id_ok(parts[0]) or token not in ["75","50","25","abalone"]:
		return false
	var rx := RegEx.new()
	rx.compile("^[a-zA-Z0-9_-]{1,64}$")
	if rx.search(parts[1]) == null or not AudioMapa.arquivo_seguro(root,parts[0]+"/mod.json"):
		return false
	var m = JSON.parse_string(FileAccess.get_file_as_string(root.path_join(parts[0]+"/mod.json")))
	if _validate(m) != "" or m["id"] != parts[0]:
		return false
	for o in m["options"]:
		if o["id"] == parts[1] and o.get("ui_opacity") == token:
			return true
	return false

static func tech_instalada(root: String, selected: String, token: String) -> bool:
	var parts := selected.split("=")
	if parts.size() != 2 or not _id_ok(parts[0]) or token not in ["150","200"]:
		return false
	var rx := RegEx.new()
	rx.compile("^[a-zA-Z0-9_-]{1,64}$")
	if rx.search(parts[1]) == null or not AudioMapa.arquivo_seguro(root,parts[0]+"/mod.json"):
		return false
	var m = JSON.parse_string(FileAccess.get_file_as_string(root.path_join(parts[0]+"/mod.json")))
	if _validate(m) != "" or m["id"] != parts[0]:
		return false
	for o in m["options"]:
		if o["id"] == parts[1] and o.get("tech_rate") == token:
			return true
	return false

static func temporizacao_instalada(root: String, selected: String, token: String) -> bool:
	var parts := selected.split("=")
	if parts.size() != 2 or not _id_ok(parts[0]) or token not in ["free","instant"]:
		return false
	var rx := RegEx.new()
	rx.compile("^[a-zA-Z0-9_-]{1,64}$")
	if rx.search(parts[1]) == null or not AudioMapa.arquivo_seguro(root,parts[0]+"/mod.json"):
		return false
	var m = JSON.parse_string(FileAccess.get_file_as_string(root.path_join(parts[0]+"/mod.json")))
	if _validate(m) != "" or m["id"] != parts[0]:
		return false
	for o in m["options"]:
		if o["id"] == parts[1] and o.get("temporizacao") == token:
			return true
	return false

# CTIX/1 external resources: validation only, never permission to render.
static func hd_keys(obj, keys: Array) -> bool:
	if not obj is Dictionary or obj.size() != keys.size():
		return false
	for key in keys:
		if not obj.has(key):
			return false
	return true

static func hd_int(v, lo: int, hi: int) -> bool:
	return (v is int or v is float) and v >= lo and v <= hi and v == floor(v)

static func hd_name(s) -> bool:
	if not s is String:
		return false
	var rx := RegEx.new()
	rx.compile("^[A-Za-z0-9_-]{1,64}\\.rgba\\z")
	return rx.search(s) != null

static func hd_payload_valid(files: Dictionary, prefix: String) -> bool:
	var pre := prefix + "/hd/"
	var raw: PackedByteArray = files.get(pre+"manifest.json", PackedByteArray())
	if raw.is_empty() or raw.size() > 512*1024:
		print_verbose("HD/ZIP validation control 1 rejected")
		return false
	var manifest = JSON.parse_string(raw.get_string_from_utf8())
	if not hd_keys(manifest, ["format","authorization","factor","index","atlases"]):
		print_verbose("HD/ZIP validation control 2 rejected")
		return false
	if manifest["format"] != "trs-hd/1" or manifest["authorization"] != "none" or not hd_int(manifest["factor"],2,4) or int(manifest["factor"]) not in [2,4]:
		print_verbose("HD/ZIP validation control 3 rejected")
		return false
	var k := int(manifest["factor"])
	if not hd_keys(manifest["index"],["file","sha256"]) or manifest["index"]["file"] != "index.ctix":
		print_verbose("HD/ZIP validation control 4 rejected")
		return false
	var atlases = manifest["atlases"]
	if not atlases is Array or atlases.is_empty() or atlases.size() > 1024:
		print_verbose("HD/ZIP validation control 5 rejected")
		return false
	var allowed := {pre+"manifest.json":true,pre+"index.ctix":true,prefix+"/mod.json":true}
	var dimensions: Array[Vector2i] = []
	var total := 0
	for atlas in atlases:
		if not hd_keys(atlas,["file","width","height","sha256"]) or not hd_name(atlas["file"]) or not hd_int(atlas["width"],1,8192) or not hd_int(atlas["height"],1,8192):
			print_verbose("HD/ZIP validation control 6 rejected")
			return false
		var w := int(atlas["width"])
		var h := int(atlas["height"])
		var size := w*h*4
		total += size
		var path := pre + String(atlas["file"])
		if w % k != 0 or h % k != 0 or total > 128*1024*1024 or allowed.has(path):
			print_verbose("HD/ZIP validation control 7 rejected")
			return false
		allowed[path] = true
		var art: PackedByteArray = files.get(path,PackedByteArray())
		if art.size() != size or sha(art,HashingContext.HASH_SHA256) != atlas["sha256"]:
			print_verbose("HD/ZIP validation control 8 rejected")
			return false
		dimensions.append(Vector2i(w/k,h/k))
	for path in files:
		if String(path).begins_with(prefix+"/") and not allowed.has(path):
			print_verbose("HD/ZIP validation control 9 rejected")
			return false
	var index: PackedByteArray = files.get(pre+"index.ctix",PackedByteArray())
	if index.size() < 20 or index.size() > 20+262144*32 or index.slice(0,4).get_string_from_ascii() != "CTIX" or sha(index,HashingContext.HASH_SHA256) != manifest["index"]["sha256"]:
		print_verbose("HD/ZIP validation control 10 rejected")
		return false
	var count := index.decode_u32(12)
	if index.decode_u32(4) != 1 or index.decode_u32(8) != k or count < 1 or count > 262144 or index.size() != 20+count*32 or index.decode_u32(16) != dimensions.size():
		print_verbose("HD/ZIP validation control 11 rejected")
		return false
	var previous := ""
	for i in range(count):
		var pos := 20+i*32
		var kind := int(index[pos])
		var palette := int(index[pos+1])
		var ix := int(index[pos+2])
		var source := index.decode_u32(pos+4)
		var off := index.decode_u32(pos+8)
		var ai := index.decode_u32(pos+12)
		var x := index.decode_u32(pos+16)
		var y := index.decode_u32(pos+20)
		if kind not in [1,2] or palette > 7 or ix < 1 or ix > 15 or index[pos+3] != 0 or ai >= dimensions.size():
			print_verbose("HD/ZIP validation control 12 rejected")
			return false
		for j in range(27,32):
			if index[pos+j] != 0:
				print_verbose("HD/ZIP validation control 13 rejected")
				return false
		if kind == 1 and (source < 0xc00000 or source > 0xffffe0 or (source & 65535) > 65504 or off != 0):
			print_verbose("HD/ZIP validation control 14 rejected")
			return false
		if kind == 2 and (source >= 0x400000 or off > 65504 or off % 32 != 0):
			print_verbose("HD/ZIP validation control 15 rejected")
			return false
		var dims := dimensions[ai]
		if x+8 > dims.x or y+8 > dims.y:
			print_verbose("HD/ZIP validation control 16 rejected")
			return false
		var key := "%02x%08x%08x%02x%02x" % [kind,source,off,palette,ix]
		if key <= previous:
			print_verbose("HD/ZIP validation control 17 rejected")
			return false
		previous = key
	return true

# ZIP central directory bounds before ZIPReader allocates decompressed entries.
# HD data must be STORED and its local and central sizes must agree.
static func pacote_preflight(path: String) -> bool:
	var f := FileAccess.open(path,FileAccess.READ)
	if f == null:
		print_verbose("HD/ZIP validation control 18 rejected")
		return false
	var size := f.get_length()
	if size < 22 or size > PACOTE_MAX_BYTES+8*1024*1024:
		print_verbose("HD/ZIP validation control 19 rejected")
		return false
	var tail_size := mini(size,65557)
	f.seek(size-tail_size)
	var tail := f.get_buffer(tail_size)
	var e := -1
	for i in range(tail.size()-22,-1,-1):
		if tail.decode_u32(i) == 0x06054b50 and i+22+tail.decode_u16(i+20) == tail.size():
			e = i
			break
	if e < 0 or tail.decode_u16(e+4) != 0 or tail.decode_u16(e+6) != 0:
		print_verbose("HD/ZIP validation control 20 rejected")
		return false
	var count := tail.decode_u16(e+10)
	var cd_size := tail.decode_u32(e+12)
	var cd_off := tail.decode_u32(e+16)
	if count != tail.decode_u16(e+8) or count < 1 or count > PACOTE_MAX_ARQS or cd_size > 4*1024*1024 or cd_off+cd_size != size-tail_size+e:
		print_verbose("HD/ZIP validation control 21 rejected")
		return false
	f.seek(cd_off)
	var cd := f.get_buffer(cd_size)
	var pos := 0
	var total := 0
	var seen := {}
	for i in range(count):
		if pos+46 > cd.size() or cd.decode_u32(pos) != 0x02014b50:
			print_verbose("HD/ZIP validation control 22 rejected")
			return false
		var flags := cd.decode_u16(pos+8)
		var method := cd.decode_u16(pos+10)
		var compressed := cd.decode_u32(pos+20)
		var expanded := cd.decode_u32(pos+24)
		var n := cd.decode_u16(pos+28)
		var extra := cd.decode_u16(pos+30)
		var comment := cd.decode_u16(pos+32)
		var local := cd.decode_u32(pos+42)
		if n < 1 or n > 512 or pos+46+n+extra+comment > cd.size() or (flags & 1) != 0 or method not in [0,8] or local+30 > cd_off:
			print_verbose("HD/ZIP validation control 23 rejected")
			return false
		var name_bytes := cd.slice(pos+46,pos+46+n)
		var name := name_bytes.get_string_from_utf8()
		if name_bytes != name.to_utf8_buffer() or seen.has(name):
			print_verbose("HD/ZIP validation control 24 rejected")
			return false
		seen[name] = true
		total += expanded
		if total > PACOTE_MAX_BYTES or compressed > size:
			print_verbose("HD/ZIP validation control 25 rejected")
			return false
		var parts := name.split("/")
		if parts.size() >= 2 and parts[1] == "hd":
			var mode := (cd.decode_u32(pos+38) >> 16) & 0xf000
			if mode not in [0,0x8000] or name.ends_with("/"):
				return false
			if method != 0 or compressed != expanded or (flags & 8) != 0:
				print_verbose("HD/ZIP validation control 26 rejected")
				return false
			f.seek(local)
			var lh := f.get_buffer(30)
			if lh.size() != 30 or lh.decode_u32(0) != 0x04034b50 or lh.decode_u16(6) != flags or lh.decode_u16(8) != 0 or lh.decode_u32(18) != compressed or lh.decode_u32(22) != expanded or lh.decode_u16(26) != n:
				print_verbose("HD/ZIP validation control 27 rejected")
				return false
			if local+30+n+lh.decode_u16(28)+compressed > cd_off or f.get_buffer(n) != name_bytes:
				print_verbose("HD/ZIP validation control 28 rejected")
				return false
		pos += 46+n+extra+comment
	return pos == cd.size()

static func _validate(m) -> String:
	if not (m is Dictionary):
		return "mod.json invalido (nao e um objeto)"
	for k in ["id", "name"]:
		if not (m.get(k) is String) or String(m[k]) == "":
			return "falta o campo '%s'" % k
	if not (m.get("options") is Array) or m["options"].is_empty():
		return "falta a lista 'options'"
	for opt in m["options"]:
		if opt is Dictionary and opt.has("sprites_hd"):
			var ops: Array = m["options"]
			if ops.size() != 2 or not hd_keys(ops[0],["id","name","patches"]) or not hd_keys(ops[1],["id","name","patches","sprites_hd"]):
				return "Perfil HD exige opção neutra e opção CTIX/1 exclusiva"
			if ops[0]["patches"] != [] or ops[1]["patches"] != [] or ops[1]["sprites_hd"] != "CTIX/1":
				return "Perfil HD inválido"
	if m.get("id") == "margens_widescreen":
		return "Extensão de margens descontinuada permanentemente"
	var rel := relacoes_validas(m)
	if rel != "":
		return rel
	var ids := {}
	for o in m["options"]:
		if not (o is Dictionary) or not (o.get("id") is String) or not (o.get("name") is String) or not (o.get("patches") is Array):
			return "opcao invalida (precisa de id, name e patches)"
		if ids.has(o["id"]):
			return "opcao repetida: " + o["id"]
		ids[o["id"]] = true
		if o.has("texto_nativo"):
			var profile = o["texto_nativo"]
			if o == m["options"][0] or m["options"].size() != 2 or o.size() != 4 or not o["patches"].is_empty() or not profile is Dictionary or profile.get("formato") != "trs-text/1" or not profile.get("dialogos") is Dictionary or not profile.get("fonte") is Array or not profile.get("locais") is Dictionary:
				return "Perfil de tradução nativa inválido"
		if o.has("regras_sequencia"):
			if o == m["options"][0] or o.size() != 4 or not o["patches"].is_empty() or not sequencias_validas(o["regras_sequencia"]):
				return "Regras de sequência inválidas ou ativas por padrão"
		if o.has("ui_opacity"):
			if o == m["options"][0] or o.size() != 4 or not o["patches"].is_empty() or o["ui_opacity"] not in ["75","50","25","abalone"]:
				return "Opacidade de janelas inválida ou ativa por padrão"
		if o.has("tech_rate"):
			if o == m["options"][0] or o.size() != 4 or not o["patches"].is_empty() or o["tech_rate"] not in ["150","200"]:
				return "Tech experimental inválida ou ativa por padrão"
		if o.has("audio_externo"):
			if o == m["options"][0] or o.size() != 4 or not o["patches"].is_empty() or o["audio_externo"] != "audio":
				return "áudio externo inválido ou ativo por padrão"
		if o.has("instrumentos"):
			if o == m["options"][0] or o.size() != 4 or not o["patches"].is_empty() or o["instrumentos"] != "orquestra":
				return "instrumentos inválidos ou ativos por padrão"
		if o.has("layout_menu"):
			if o == m["options"][0] or o.size() != 4 or not o["patches"].is_empty() or o["layout_menu"] != "menus":
				return "layout de menu inválido ou ativo por padrão"
		if o.has("retratos"):
			if o == m["options"][0] or o.size() != 4 or not o["patches"].is_empty() or o["retratos"] != "retratos":
				return "retratos inválidos ou ativos por padrão"
		if o.has("personagens_hd"):
			if o == m["options"][0] or o.size() != 4 or not o["patches"].is_empty() or o["personagens_hd"] != "personagens_hd":
				return "personagens em HD inválidos ou ativos por padrão"
		if o.has("cenario_hd"):
			if o == m["options"][0] or o.size() != 4 or not o["patches"].is_empty() or o["cenario_hd"] != "cenario_hd":
				return "cenários em HD inválidos ou ativos por padrão"
		if o.has("mundo_25d"):
			if o == m["options"][0] or o.size() != 4 or not o["patches"].is_empty() or o["mundo_25d"] != "mundo_25d":
				return "mundo em 2.5D inválido ou ativo por padrão"
		if o.has("laterais_objetos"):
			if o == m["options"][0] or o.size() != 4 or not o["patches"].is_empty() or o["laterais_objetos"] != "visual":
				return "objetos laterais inválidos ou ativos por padrão"
		if o.has("profundidade"):
			if o == m["options"][0] or o.size() != 4 or not o["patches"].is_empty() or not profundidade_valida(o["profundidade"]):
				return "profundidade inválida ou ativa por padrão"
		if o.has("temporizacao"):
			if o == m["options"][0] or o.size() != 4 or not o["patches"].is_empty() or o["temporizacao"] not in ["free","instant"]:
				return "temporização inválida ou ativa por padrão"
		if o.has("regras_cenario"):
			if o == m["options"][0] or o.size() != 4 or not o["patches"].is_empty() or not regras_cenario_validas(o["regras_cenario"]):
				return "regras de cenário inválidas ou ativas por padrão"
		if o.has("sprites"):
			if o == m["options"][0] or o["sprites"] != "sprites" or not o["patches"].is_empty():
				return "perfil de sprites inválido ou ativo por padrão"
			for k in ["core","voz","catalogo_interface","mapa_voz","mapa_edicoes","margens_locais","apresentacao","efeitos_video","rom_tamanho"]:
				if o.has(k):
					return "perfil de sprites incompatível"
		if o.has("efeitos_video"):
			if o == m["options"][0] or not efeitos_video_validos(o["efeitos_video"]) or not o["patches"].is_empty():
				return "efeitos de vídeo inválidos ou ativos por padrão"
			for k in ["core", "voz", "sprites", "catalogo_interface", "mapa_voz", "mapa_edicoes", "margens_locais", "apresentacao", "rom_tamanho"]:
				if o.has(k):
					return "efeitos de vídeo incompatíveis"
		if o.has("apresentacao"):
			if o == m["options"][0] or not apresentacao_valida(o["apresentacao"]) or not o["patches"].is_empty():
				return "perfil de apresentação inválido ou ativo por padrão"
			for k in ["core", "voz", "sprites", "catalogo_interface", "mapa_voz", "mapa_edicoes", "margens_locais", "rom_tamanho"]:
				if o.has(k):
					return "perfil de apresentação incompatível"
		if o.has("margens_locais"):
			return "Extensão de margens externas descontinuada permanentemente"
		if o.has("mapa_edicoes"):
			if o == m["options"][0] or o["mapa_edicoes"] != "mapa.ctme" or not o["patches"].is_empty():
				return "edições de mapa inválidas ou ativas por padrão"
			for k in ["core", "voz", "sprites", "catalogo_interface", "mapa_voz", "rom_tamanho"]:
				if o.has(k):
					return "edições de mapa incompatíveis"
		if o.has("mapa_voz"):
			if o == m["options"][0] or not AudioMapa.mapa_voz_ok(o["mapa_voz"]) or not o["patches"].is_empty() or o.has("core") or o.has("sprites") or o.has("catalogo_interface") or o.has("rom_tamanho"):
				return "mapa de áudio inválido ou ativo por padrão"
		if o.has("catalogo_interface"):
			if o == m["options"][0] or o["catalogo_interface"] != "catalogo.txt" or not o["patches"].is_empty() or o.has("core") or o.has("voz") or o.has("sprites") or o.has("rom_tamanho"):
				return "catálogo de interface inválido ou ativo por padrão"
		if o.has("textos_jogo"):
			if o == m["options"][0] or o["textos_jogo"] != "textos_jogo.txt" or not o["patches"].is_empty() or o.has("core") or o.has("voz") or o.has("sprites") or o.has("rom_tamanho"):
				return "tabela de textos do jogo inválida ou ativa por padrão"
		for p in o["patches"]:
			if not (p is Dictionary) or not (p.get("addr") is String) or not ((p.get("bytes") is String) or ((p.get("copiar") is String) and (p.get("tamanho") is float or p.get("tamanho") is int))):
				return "troca invalida na opcao '%s' (precisa de addr e bytes, ou copiar e tamanho)" % o["id"]
	return ""


# "C2:8772" -> deslocamento no arquivo da ROM (HiROM, bancos C0 a FF). -1 se o endereco nao serve.
static func offset_of(addr: String) -> int:
	var p := addr.strip_edges().split(":")
	if p.size() != 2 or not p[0].is_valid_hex_number() or not p[1].is_valid_hex_number():
		return -1
	var bank := p[0].hex_to_int()
	var a := p[1].hex_to_int()
	if a < 0 or a > 0xFFFF:
		return -1
	if bank >= 0x40 and bank <= 0x7D:        # ROM ampliada (so vale em opcao com "rom_tamanho")
		return 0x400000 + (((bank - 0x40) << 16) | a)
	if bank < 0xC0 or bank > 0xFF:
		return -1
	return ((bank & 0x3F) << 16) | a


static func hex_bytes(s: String) -> PackedByteArray:
	var out := PackedByteArray()
	for t in s.replace(",", " ").split(" ", false):
		if not t.is_valid_hex_number() or t.length() > 2:
			return PackedByteArray()
		out.append(t.hex_to_int())
	return out


# Bytes que uma troca escreve: os do campo "bytes", ou um trecho da ROM ORIGINAL ("copiar": "BB:AAAA", "tamanho": N).
# "copiar" deixa um mod reaproveitar um trecho do jogo (ex.: texto movido de lugar) sem carregar a copia dele.
static func novos(p: Dictionary, rom: PackedByteArray) -> PackedByteArray:
	if p.has("copiar"):
		var src := offset_of(String(p["copiar"]))
		var n := int(p.get("tamanho", 0))
		if src < 0 or src >= 0x400000 or n < 1 or src + n > rom.size():
			return PackedByteArray()
		return rom.slice(src, src + n)
	return hex_bytes(String(p.get("bytes", "")))


static func sha(bytes: PackedByteArray, kind: int) -> String:
	var ctx := HashingContext.new()
	ctx.start(kind)
	ctx.update(bytes)
	return ctx.finish().hex_encode()


# Opcao escolhida de um mod (a primeira, se nao ha escolha valida).
# ---- Relacoes entre mods (22/12): campos opcionais do mod.json, compativeis com pacotes antigos (sem os campos = sem regra).
#   "requer":   ["id_do_mod", ...]  ligar este mod liga os outros junto; desligar um deles desliga este
#   "conflita": ["id_do_mod", ...]  ligar este mod desliga os outros (e o contrario)
static func relacoes_validas(m: Dictionary) -> String:
	for k in ["requer", "conflita"]:
		if not m.has(k):
			continue
		if not (m[k] is Array) or m[k].size() > 16:
			return "'%s' precisa ser uma lista de ate 16 ids" % k
		for r in m[k]:
			if not (r is String) or not _id_ok(r) or r == m["id"]:
				return "'%s' tem um id invalido ou o proprio mod" % k
	for r in m.get("requer", []):
		if r in m.get("conflita", []):
			return "o mesmo mod esta em 'requer' e 'conflita'"
	return ""


# Regras dos mods oficiais (os pacotes .trsmod publicados nao trazem os campos; mods de terceiros declaram no mod.json).
#  - cenario, sequencias, menus amplos e objetos laterais: o jogo recusa iniciar sem a apresentacao widescreen
#    ("Regras de cenario ... sem widescreen", importar_rom.gd);
#  - magias rapidas: "incompativel com temporizacao livre ou instantanea" (descricao do proprio mod).
# Para desfazer: esvazie esta tabela.
const REGRAS_OFICIAIS := {
	"menus_amplos": {"requer": ["apresentacao_widescreen"]},
	"objetos_laterais": {"requer": ["apresentacao_widescreen"]},
	"regras_cenario": {"requer": ["apresentacao_widescreen"]},
	"regras_sequencias": {"requer": ["apresentacao_widescreen"]},
	"magias_rapidas": {"conflita": ["temporizacao"]},
}

static func _req(m: Dictionary) -> Array:
	return m.get("requer", []) + REGRAS_OFICIAIS.get(m.get("id", ""), {}).get("requer", [])


static func _conf(m: Dictionary) -> Array:
	return m.get("conflita", []) + REGRAS_OFICIAIS.get(m.get("id", ""), {}).get("conflita", [])


static func ativo(m: Dictionary, choices: Dictionary) -> bool:
	return chosen(m, choices) != m["options"][0]


static func _achar(mods: Array, id: String) -> Dictionary:
	for m in mods:
		if m["id"] == id:
			return m
	return {}


static func _nome(mods: Array, id: String) -> String:
	var m := _achar(mods, id)
	return String(m.get("name", id)) if not m.is_empty() else id


# Troca a opcao de um mod e aplica as relacoes. Devolve {"choices": novas, "avisos": [{"modelo", "a", "b"}], "bloqueado": ""}.
# "bloqueado" nao vazio = nada muda (ex.: precisa de um mod que nao esta instalado, ou regras que se contradizem).
static func resolver(mods: Array, choices: Dictionary, mid: String, novo: String) -> Dictionary:
	var c: Dictionary = choices.duplicate()
	var avisos: Array = []
	var alvo := _achar(mods, mid)
	if alvo.is_empty():
		return {"choices": c, "avisos": avisos, "bloqueado": ""}
	c[mid] = novo
	var liga: bool = chosen(alvo, c) != alvo["options"][0]
	var fila: Array = [mid]
	var guarda := 0
	while not fila.is_empty() and guarda < 64:
		guarda += 1
		var atual: String = fila.pop_front()
		var m := _achar(mods, atual)
		if ativo(m, c):
			for r in _req(m):
				var rm := _achar(mods, r)
				if rm.is_empty():
					return {"choices": choices, "avisos": [], "bloqueado": "REQUER_AUSENTE|%s|%s" % [m["name"], r]}
				if not ativo(rm, c):
					c[r] = rm["options"][1]["id"] if rm["options"].size() > 1 else rm["options"][0]["id"]
					avisos.append({"modelo": "%s ligado junto: %s precisa dele.", "a": rm["name"], "b": m["name"]})
					fila.append(r)
			for o in mods:                                   # conflitos nos dois sentidos
				if o["id"] == atual or not ativo(o, c):
					continue
				if o["id"] in _conf(m) or atual in _conf(o):
					if o["id"] in _req(m):
						return {"choices": choices, "avisos": [], "bloqueado": "CONTRADIZ|%s|%s" % [m["name"], o["name"]]}
					c[o["id"]] = o["options"][0]["id"]
					avisos.append({"modelo": "%s desligado: conflita com %s.", "a": o["name"], "b": m["name"]})
					fila.append(o["id"])
		else:
			for o in mods:                                   # desligou: quem depende dele desliga junto
				if o["id"] != atual and ativo(o, c) and atual in _req(o):
					c[o["id"]] = o["options"][0]["id"]
					avisos.append({"modelo": "%s desligado: precisa de %s.", "a": o["name"], "b": m["name"]})
					fila.append(o["id"])
	if liga and not ativo(alvo, c):
		return {"choices": choices, "avisos": [], "bloqueado": "CONTRADIZ|%s|%s" % [alvo["name"], alvo["name"]]}
	return {"choices": c, "avisos": avisos, "bloqueado": ""}


# Texto curto para a descricao da linha: "Precisa de: A. Conflita com: B."
static func relacoes_texto(mods: Array, m: Dictionary, requer_rot: String, conflita_rot: String) -> String:
	var t := ""
	var rq: Array = _req(m)
	var cf: Array = _conf(m)
	for o in mods:                                           # conflito declarado so do outro lado tambem conta
		if o["id"] != m["id"] and m["id"] in _conf(o) and not (o["id"] in cf):
			cf = cf + [o["id"]]
	if not rq.is_empty():
		t += " %s %s." % [requer_rot, ", ".join(rq.map(func(i): return String(TranslationServer.translate(_nome(mods, i)))))]
	if not cf.is_empty():
		t += " %s %s." % [conflita_rot, ", ".join(cf.map(func(i): return String(TranslationServer.translate(_nome(mods, i)))))]
	return t


static func chosen(m: Dictionary, choices: Dictionary) -> Dictionary:
	var want = choices.get(m["id"], "")
	for o in m["options"]:
		if o["id"] == want:
			return o
	return m["options"][0]


# Aplica as opcoes escolhidas sobre a ROM original. Devolve {"rom": bytes, "applied": [...], "errors": [...]}.
# A ROM original (`rom`) nao e alterada.
static func apply(rom: PackedByteArray, mods: Array, choices: Dictionary) -> Dictionary:
	var out := rom.duplicate()
	var applied: Array = []
	var errors: Array = []
	var touched := {}                 # deslocamento -> id do mod que mexeu
	var rom_sha1 := ""
	for m in mods:
		var opt := chosen(m, choices)
		if opt["patches"].is_empty():
			continue
		var label := "%s: %s" % [m["name"], opt["name"]]
		var ext := int(opt.get("rom_tamanho", 0))      # ROM ampliada: zeros ate este tamanho (so 8388608, sobre a ROM de 4 MB)
		if ext != 0 and (ext != 0x800000 or rom.size() > 0x400000):
			errors.append("%s: rom_tamanho invalido; nao aplicado" % label)
			continue
		var limit: int = ext if ext != 0 else rom.size()
		if m.has("rom_sha1"):
			if rom_sha1 == "":
				rom_sha1 = sha(rom, HashingContext.HASH_SHA1)
			if String(m["rom_sha1"]).to_lower() != rom_sha1:
				errors.append("%s: este mod e para outra ROM; nao aplicado" % label)
				continue
		var plan: Array = []          # [deslocamento, passo, bytes]
		var bad := ""
		for p in opt["patches"]:
			var off := offset_of(p["addr"])
			var nb := novos(p, rom)
			var stride := int(p.get("stride", 1))
			if off < 0:
				bad = "endereco invalido (%s)" % p["addr"]
			elif nb.is_empty():
				bad = "bytes invalidos em %s" % p["addr"]
			elif stride < 1 or off + (nb.size() - 1) * stride >= limit:
				bad = "troca fora da ROM em %s" % p["addr"]
			else:
				var old := PackedByteArray()
				for i in nb.size():
					var q: int = off + i * stride
					old.append(rom[q] if q < rom.size() else 0)
				if p.has("orig_sha256") and String(p["orig_sha256"]).to_lower() != sha(old, HashingContext.HASH_SHA256):
					bad = "os bytes da ROM em %s nao sao os esperados" % p["addr"]
				else:
					for i in nb.size():
						var at: int = off + i * stride
						if touched.has(at) and touched[at] != m["id"]:
							bad = "conflito com o mod '%s' em %s" % [touched[at], p["addr"]]
							break
			if bad != "":
				break
			plan.append([off, stride, nb])
		if bad != "":
			errors.append("%s: %s; nao aplicado" % [label, bad])
			continue
		if ext != 0 and out.size() < ext:
			out.resize(ext)           # PackedByteArray.resize preenche com zeros
		for pl in plan:
			for i in pl[2].size():
				out[pl[0] + i * pl[1]] = pl[2][i]
				touched[pl[0] + i * pl[1]] = m["id"]
		applied.append(label)
	return {"rom": out, "applied": applied, "errors": errors}


# "a=b,c=d" -> {"a": "b", "c": "d"} (para a linha de comando de teste: --mod cor_do_menu=vermelho)
static func parse_choices(s: String) -> Dictionary:
	var d := {}
	for part in s.split(",", false):
		var kv := part.split("=", false)
		if kv.size() == 2:
			d[kv[0].strip_edges()] = kv[1].strip_edges()
	return d


# ---- pacotes .trsmod (docs/MODS_SEPARADOS.md): instalar, conferir, remover ---------------------------------
# Um .trsmod e um ZIP com uma pasta por mod (pasta = id do mod) e um pacote.json opcional. As regras sao as mesmas de
# tools/trsmod.py conferir. A ROM (se vier) so e lida: confere orig_sha256 e recusa troca igual aos bytes da ROM.
const PACOTE_EXT_OK := ["json", "png", "webp", "mp3", "ogg", "wav", "txt", "md", "ctme", "ctix", "rgba"]
const PACOTE_EXT_PROIBIDA := ["sfc", "smc", "srm", "state", "ctmd", "dat"]
const PACOTE_MAX_ARQS := 2000
const PACOTE_MAX_BYTES := 256 * 1024 * 1024
# Pastas de sprites dos mods ligados (campo "sprites" da opcao escolhida, ex.: "sprites"), separadas por ";", na ordem
# dos mods. O motor nativo le isso em CT_SPRITES_MODS (motor/src/sprite_png.c; docs/SPRITES_MOD.md).
static func sprites_mods(mods: Array, choices: Dictionary) -> String:
	var l: PackedStringArray = []
	for m in mods:
		var o: Dictionary = chosen(m, choices)
		if o.get("sprites") is String and String(o["sprites"]) != "" and m.has("_dir"):
			var d := String(m["_dir"]).path_join(String(o["sprites"]))
			if DirAccess.dir_exists_absolute(d):
				l.append(ProjectSettings.globalize_path(d))
	return ";".join(l)


const HD_RECEIPT := "_hd_receipt.json"
const PACOTE_MARCA := "_pacote.txt"     # dentro de cada pasta instalada: nome do pacote (para remover junto)


static func _id_ok(s: String) -> bool:
	if s.is_empty() or s.length() > 40:
		return false
	for c in s:
		if not ((c >= "a" and c <= "z") or (c >= "0" and c <= "9") or c == "_"):
			return false
	return true


# Le e confere o pacote. Devolve {"ok", "erros": [...], "nome", "mods": {id: mod.json}, "arquivos": {caminho: bytes}}.
static func pacote_conferir(caminho: String, rom: PackedByteArray = PackedByteArray()) -> Dictionary:
	var r := {"ok": false, "erros": [], "nome": caminho.get_file().get_basename(), "mods": {}, "arquivos": {}, "hd_digests": {}}
	if caminho.get_extension().to_lower() != "trsmod" or not pacote_preflight(caminho):
		r["erros"].append("Limites ou estrutura ZIP inválidos")
		return r
	var z := ZIPReader.new()
	if z.open(caminho) != OK:
		r["erros"].append("não é um pacote legível (ZIP)")
		return r
	var nomes: Array = []
	for n in z.get_files():
		if not n.ends_with("/"):
			nomes.append(n)
	if nomes.is_empty():
		r["erros"].append("pacote vazio (0 arquivos)")
	if nomes.size() > PACOTE_MAX_ARQS:
		r["erros"].append("arquivos demais (%d)" % nomes.size())
		z.close()
		return r
	var total := 0
	var pastas := {}
	for n in nomes:
		if nomes.count(n) != 1:
			r["erros"].append("entrada ZIP repetida: " + n)
			continue
		var partes: PackedStringArray = n.split("/")
		if n.begins_with("/") or n.contains("\\") or n.contains(":") or partes.has("..") or partes.has(".") or partes.has(""):
			r["erros"].append("caminho perigoso: " + n)
			continue
		var ext: String = n.get_file().get_extension().to_lower() if n.get_file().contains(".") else ""
		if PACOTE_EXT_PROIBIDA.has(ext):
			r["erros"].append("arquivo proibido (%s): %s" % [ext, n])
			continue
		if ext == "ctme" and (n.split("/").size() != 2 or n.get_file() != "mapa.ctme"):
			r["erros"].append("arquivo CTME fora do perfil: " + n)
			continue
		if ext in ["ctix","rgba"] and (partes.size() != 3 or partes[1] != "hd" or (n.get_file() != "index.ctix" and not hd_name(n.get_file()))):
			r["erros"].append("Recurso HD fora do perfil: "+n)
			continue
		if not PACOTE_EXT_OK.has(ext):
			r["erros"].append("extensão não aceita: " + n)
			continue
		var b := z.read_file(n)
		total += b.size()
		if total > PACOTE_MAX_BYTES:
			r["erros"].append("grande demais (mais de 256 MiB)")
			z.close()
			return r
		if n == "pacote.json":
			var pj = JSON.parse_string(b.get_string_from_utf8())
			if pj is Dictionary and pj.get("nome") is String and String(pj["nome"]) != "":
				r["nome"] = String(pj["nome"])
			continue
		if partes.size() < 2:
			r["erros"].append("arquivo fora de uma pasta de mod: " + n)
			continue
		r["arquivos"][n] = b
		pastas[partes[0]] = true
	z.close()
	for p in pastas:
		var mj: String = p + "/mod.json"
		if not r["arquivos"].has(mj):
			r["erros"].append("pasta sem mod.json: " + p)
			continue
		var m = JSON.parse_string(PackedByteArray(r["arquivos"][mj]).get_string_from_utf8())
		var why := _validate(m)
		if why != "":
			r["erros"].append("%s: %s" % [p, why])
			continue
		if not _id_ok(String(m["id"])) or m["id"] != p:
			r["erros"].append("%s: o id do mod tem que ser igual ao nome da pasta (a-z 0-9 _)" % p)
			continue
		var hd_declared := false
		for opt in m["options"]:
			if opt.has("sprites_hd"):
				hd_declared = true
		var hd_present := false
		for name in r["arquivos"]:
			if String(name).begins_with(String(p)+"/hd/"):
				hd_present = true
		if hd_declared or hd_present:
			if not hd_declared or not hd_payload_valid(r["arquivos"],String(p)):
				r["erros"].append("%s: recursos HD inválidos ou não declarados" % p)
			else:
				r["hd_digests"][p] = sha(r["arquivos"][String(p)+"/hd/manifest.json"],HashingContext.HASH_SHA256)
		var map_declared := false
		for o in m["options"]:
			if o.has("mapa_edicoes"):
				map_declared = true
				var file: String = String(p) + "/mapa.ctme"
				if not mapa_edicoes_valido(r["arquivos"].get(file, PackedByteArray())):
					r["erros"].append("%s: CTME ausente ou inválido" % p)
			if o.has("audio_externo"):
				var files := audio_arquivos(r["arquivos"].get(String(p)+"/audio/mapa.txt",PackedByteArray()))
				if files.is_empty():
					r["erros"].append("%s: mapa de áudio inválido" % p)
				else:
					for citado in files:
						var f := arquivo_irmao(citado, func(n): return r["arquivos"].has(String(p)+"/"+n))
						var key := String(p)+"/"+f
						if not r["arquivos"].has(key) or (f.ends_with(".wav") and not audio_wav_cabecalho(r["arquivos"][key])) or (f.ends_with(".mp3") and not audio_mp3_cabecalho(r["arquivos"][key])):
							r["erros"].append("%s: WAV ausente ou inválido: %s" % [p,f])
			if o.has("instrumentos"):
				var orq := orquestra_arquivos(r["arquivos"].get(String(p)+"/orquestra/orquestra.txt",PackedByteArray()))
				if orq.is_empty():
					r["erros"].append("%s: mapa da orquestra inválido" % p)
				else:
					for f in orq:
						var key := String(p)+"/"+f
						if not r["arquivos"].has(key) or (f.ends_with(".wav") and not audio_wav_cabecalho(r["arquivos"][key])):
							r["erros"].append("%s: gravação ausente ou inválida: %s" % [p,f])
			if o.has("retratos"):
				for f in Retratos.arquivos():
					var key := String(p)+"/"+f
					if not r["arquivos"].has(key) or not Retratos.png_valido(r["arquivos"][key], f.contains("/rosto/")):
						r["erros"].append("%s: retrato ausente ou inválido: %s" % [p,f])
			if o.has("personagens_hd"):
				var folhas := personagens_hd_folhas(r["arquivos"].get(String(p)+"/personagens_hd/hd.txt",PackedByteArray()))
				if folhas.is_empty():
					r["erros"].append("%s: lista dos personagens em HD inválida" % p)
				for f in folhas:
					if not personagens_hd_png(r["arquivos"].get(String(p)+"/personagens_hd/"+arquivo_irmao(f,func(n): return r["arquivos"].has(String(p)+"/personagens_hd/"+n)),PackedByteArray())):
						r["erros"].append("%s: folha ausente ou inválida: %s" % [p,f])
			if o.has("cenario_hd"):
				var cenas := cenario_hd_arquivos(r["arquivos"].get(String(p)+"/cenario_hd/cenario.txt",PackedByteArray()))
				if cenas.is_empty():
					r["erros"].append("%s: lista dos cenários em HD inválida" % p)
				for f in cenas:
					if not cenario_hd_arquivo_valido(f,r["arquivos"].get(String(p)+"/cenario_hd/"+arquivo_irmao(f,func(n): return r["arquivos"].has(String(p)+"/cenario_hd/"+n)),PackedByteArray())):
						r["erros"].append("%s: cenário ausente ou inválido: %s" % [p,f])
			if o.has("mundo_25d"):
				var arqs_25d: Dictionary = r["arquivos"]
				var falha_25d := mundo_25d_problema(func(n: String) -> PackedByteArray: return arqs_25d.get(String(p)+"/mundo_25d/"+arquivo_irmao(n,func(x): return arqs_25d.has(String(p)+"/mundo_25d/"+x)),PackedByteArray()))
				if falha_25d != "":
					r["erros"].append("%s: mundo em 2.5D, arquivo ausente ou inválido: %s" % [p,falha_25d])
			if o.has("layout_menu"):
				for f in menus_arquivos():
					if not r["arquivos"].has(String(p)+"/"+f):
						r["erros"].append("%s: recurso de menu ausente: %s" % [p,f])
			if o.has("catalogo_interface"):
				var cat: String = String(p) + "/catalogo.txt"
				if not r["arquivos"].has(cat) or not PackedByteArray(r["arquivos"][cat]).get_string_from_utf8().begins_with("TRSCAT/1\n"):
					r["erros"].append("%s: catálogo ausente ou inválido" % p)
			if o.has("textos_jogo"):
				var tj: String = String(p) + "/textos_jogo.txt"
				if not r["arquivos"].has(tj) or not PackedByteArray(r["arquivos"][tj]).get_string_from_utf8().begins_with("TRSTXT/1\n"):
					r["erros"].append("%s: tabela de textos do jogo ausente ou inválida" % p)
			if o.has("mapa_voz"):
				var arquivo: String = String(p) + "/" + (String(o["mapa_voz"]) if AudioMapa.mapa_voz_ok(o["mapa_voz"]) else "eventos_voz.txt")
				var mapa := AudioMapa.parsear(PackedByteArray(r["arquivos"].get(arquivo, PackedByteArray())).get_string_from_utf8())
				if not mapa["ok"]:
					r["erros"].append("%s: mapa de áudio ausente ou inválido" % p)
				else:
					for linha in mapa["linhas"]:
						var parts: PackedStringArray = linha.split("\t")
						if not r["arquivos"].has(String(p) + "/" + parts[3]):
							r["erros"].append("%s: recurso de áudio ausente: %s" % [p, parts[3]])
			var v = o.get("voz")
			if v is Dictionary:
				for k in v:
					var lista: Array = v[k] if v[k] is Array else ([v[k]] if v[k] is String else [])
					for f in lista:
						if not r["arquivos"].has(p + "/" + String(f)):
							r["erros"].append("%s: falta o áudio %s (citado na opção '%s')" % [p, f, o["id"]])
			if o.get("sprites") is String:
				var pre: String = p + "/" + String(o["sprites"]) + "/"
				var tem := false
				for n2 in r["arquivos"]:
					if String(n2).begins_with(pre) and String(n2).ends_with(".png"):
						tem = true
						break
				if not tem:
					r["erros"].append("%s: a opção '%s' cita a pasta de sprites %s, sem PNG no pacote" % [p, o["id"], o["sprites"]])
			if rom.is_empty():
				continue
			for pt in o["patches"]:
				var off := offset_of(pt["addr"])
				var nb := novos(pt, rom)
				var st := int(pt.get("stride", 1))
				var limite := maxi(rom.size(), int(o.get("rom_tamanho", 0)))
				if off < 0 or nb.is_empty() or st < 1 or off + (nb.size() - 1) * st >= limite:
					r["erros"].append("%s: troca inválida ou fora da ROM em %s" % [p, pt["addr"]])
					continue
				var velho := PackedByteArray()
				for i in nb.size():
					velho.append(rom[off + i * st] if off + i * st < rom.size() else 0)
				if pt.has("orig_sha256") and String(pt["orig_sha256"]).to_lower() != sha(velho, HashingContext.HASH_SHA256):
					r["erros"].append("%s: os bytes da ROM em %s não são os esperados (ROM diferente?)" % [p, pt["addr"]])
				elif nb == velho and not pt.has("copiar"):
					r["erros"].append("%s: a troca em %s repete os bytes da ROM (cópia de trecho do jogo)" % [p, pt["addr"]])
		if r["arquivos"].has(String(p) + "/mapa.ctme") and not map_declared:
			r["erros"].append("%s: mapa não declarado" % p)
		r["mods"][p] = m
	if r["mods"].is_empty() and r["erros"].is_empty():
		r["erros"].append("nenhum mod no pacote")
	r["ok"] = r["erros"].is_empty()
	return r


# Confere e copia para `destino` (a pasta do jogador). Nao sobrescreve mod de `protegidas` (pastas que vieram com o
# jogo). Devolve {"ok", "erros", "nome", "ids", "atualizados"}. Pacote ruim: nada e copiado.
static func pacote_instalar(caminho: String, destino: String, rom: PackedByteArray, protegidas: Array) -> Dictionary:
	var c := pacote_conferir(caminho, rom)
	return pacote_instalar_validado(c,destino,protegidas)

# Internal host-only handoff: do not reopen a package after preflight.
static func pacote_instalar_validado(c: Dictionary, destino: String, protegidas: Array) -> Dictionary:
	var out := {"ok": false, "erros": c["erros"], "nome": c["nome"], "ids": [], "atualizados": []}
	if not c["ok"]:
		return out
	for id in c["mods"]:
		for d in protegidas:
			if FileAccess.file_exists(String(d).path_join(id).path_join("mod.json")):
				out["erros"] = ["o mod '%s' já vem com o jogo; não foi substituído" % id]
				return out
	for id in c["mods"]:
		var alvo := destino.path_join(id)
		if DirAccess.dir_exists_absolute(alvo):
			out["atualizados"].append(id)
			_apagar(alvo)
	for n in c["arquivos"]:
		var alvo_f := destino.path_join(n)
		if DirAccess.make_dir_recursive_absolute(alvo_f.get_base_dir()) != OK:
			out["erros"] = ["não consegui criar pasta de "+alvo_f]
			return out
		var f := FileAccess.open(alvo_f, FileAccess.WRITE)
		if f == null:
			out["erros"] = ["não consegui gravar " + alvo_f]
			return out
		f.store_buffer(c["arquivos"][n])
		f.flush()
		var ok := f.get_error() == OK
		f.close()
		if not ok or FileAccess.get_sha256(alvo_f) != sha(c["arquivos"][n],HashingContext.HASH_SHA256):
			out["erros"] = ["gravação não conferida: "+alvo_f]
			return out
	for id in c["mods"]:
		var f := FileAccess.open(destino.path_join(id).path_join(PACOTE_MARCA), FileAccess.WRITE)
		if f == null:
			out["erros"] = ["não consegui gravar marca do pacote"]
			return out
		f.store_string(String(c["nome"]) + "\n")
		f.flush()
		var ok := f.get_error() == OK
		f.close()
		if not ok:
			out["erros"] = ["marca do pacote não gravada"]
			return out
		if c["hd_digests"].has(id):
			var receipt_path := destino.path_join(id).path_join(HD_RECEIPT)
			var receipt := JSON.stringify({"format":"trs-hd-receipt/1","id":id,"manifest_sha256":c["hd_digests"][id]})
			var rf := FileAccess.open(receipt_path,FileAccess.WRITE)
			if rf == null:
				out["erros"] = ["recibo HD não gravado"]
				return out
			rf.store_string(receipt)
			rf.flush()
			var receipt_ok := rf.get_error() == OK
			rf.close()
			if not receipt_ok or FileAccess.get_file_as_string(receipt_path) != receipt:
				out["erros"] = ["recibo HD não conferido"]
				return out
		out["ids"].append(id)
	out["ids"].sort()
	out["ok"] = true
	return out


# Pacotes instalados pelo jogador em `destino`: {nome_do_pacote: [ids]}.
static func pacotes_instalados(destino: String) -> Dictionary:
	var r := {}
	var d := DirAccess.open(destino)
	if d == null:
		return r
	var subs := Array(d.get_directories())
	subs.sort()
	for s in subs:
		var marca := destino.path_join(s).path_join(PACOTE_MARCA)
		if not FileAccess.file_exists(marca) or not FileAccess.file_exists(destino.path_join(s).path_join("mod.json")):
			continue
		var nome := FileAccess.get_file_as_string(marca).strip_edges()
		if nome == "":
			nome = s
		if not r.has(nome):
			r[nome] = []
		r[nome].append(s)
	return r


# Apaga as pastas do pacote `nome` em `destino`. Devolve os ids apagados.
static func pacote_remover(destino: String, nome: String) -> Array:
	var ids: Array = pacotes_instalados(destino).get(nome, [])
	for id in ids:
		_apagar(destino.path_join(id))
	return ids


static func _apagar(pasta: String) -> void:
	var parent := DirAccess.open(pasta.get_base_dir())
	if parent == null:
		return
	if parent.is_link(pasta.get_file()):
		parent.remove(pasta.get_file())
		return
	var d := DirAccess.open(pasta)
	if d == null:
		return
	d.include_hidden = true
	for s in d.get_directories():
		if d.is_link(s):
			d.remove(s)
		else:
			_apagar(pasta.path_join(s))
	for f in d.get_files():
		DirAccess.remove_absolute(pasta.path_join(f))
	DirAccess.remove_absolute(pasta)


# Diagnostic selection snapshot only. Local receipt is not a signature or
# authority. C loader independently checks manifest and all payload hashes.
static func hd_receipt(root: String, id: String) -> String:
	if not _id_ok(id) or not native_root_safe(root):
		return ""
	var parent := DirAccess.open(root)
	if parent == null or parent.is_link(id):
		return ""
	var mod_dir := root.path_join(id)
	var md := DirAccess.open(mod_dir)
	if md == null or md.is_link("hd") or md.is_link(HD_RECEIPT) or md.is_link("mod.json"):
		return ""
	var receipt := FileAccess.open(mod_dir.path_join(HD_RECEIPT),FileAccess.READ)
	if receipt == null or receipt.get_length() > 4096:
		return ""
	var obj = JSON.parse_string(receipt.get_as_text())
	receipt.close()
	if not hd_keys(obj,["format","id","manifest_sha256"]) or obj["format"] != "trs-hd-receipt/1" or obj["id"] != id or not obj["manifest_sha256"] is String:
		return ""
	var hd := DirAccess.open(mod_dir.path_join("hd"))
	if hd == null or hd.is_link("manifest.json"):
		return ""
	var mf := FileAccess.open(mod_dir.path_join("hd/manifest.json"),FileAccess.READ)
	if mf == null or mf.get_length() < 1 or mf.get_length() > 512*1024:
		return ""
	var digest := sha(mf.get_buffer(mf.get_length()),HashingContext.HASH_SHA256)
	mf.close()
	return digest if digest == obj["manifest_sha256"] else ""

# Linux native host: reject symbolic links in any component of an absolute
# path. This is a preflight, not an atomic openat or a defence against a
# concurrent local writer; C independently resolves the actual resources.
# Windows: the same walk from the drive root ("C:/"); junctions are links there.
static func native_root_safe(path: String) -> bool:
	var current := "/"
	if OS.get_name() == "Windows":
		var rx := RegEx.create_from_string("^[A-Za-z]:/")
		if rx.search(path) == null or path != path.simplify_path():
			return false
		current = path.substr(0, 3)
		path = path.substr(2)
	elif not path.begins_with("/") or path != path.simplify_path():
		return false
	for part in path.split("/",false):
		var d := DirAccess.open(current)
		if d == null or d.is_link(part) or not d.dir_exists(part):
			return false
		current = current.path_join(part)
	return DirAccess.open(current) != null
