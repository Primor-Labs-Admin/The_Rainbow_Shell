extends RefCounted
## As figuras de corpo inteiro são do próprio tema (rebirth/corpo/), com ou sem o mod "Retratos e figuras novos": WebP
## com fundo transparente, recortado rente ao desenho (os pés na borda de baixo).
## Os rostos vêm do mod; sem ele, do próprio tema (rebirth/rosto/, WebP); sem os dois, são os retratos do próprio
## jogo, que o motor deixa na pasta da sessão.
const CORPOS := "res://rebirth/corpo"
const ROSTOS := "res://rebirth/rosto"
const MOD := "retratos_novos"
const NOMES := ["crono", "marle", "lucca", "robo", "frog", "ayla", "magus"]   # a ordem dos personagens no jogo
const ESTATURA := [0.89, 0.84, 0.84, 0.80, 0.70, 0.86, 0.93]   # cada arquivo tem a altura do desenho: a estatura vem daqui
# O meio dos pés, em fração da largura: capa, cabelo e lenço passam para os lados sem tirar a figura do lugar.
const PES := [0.40, 0.30, 0.44, 0.48, 0.36, 0.50, 0.57]
# Onde fica o recorte do rosto: canto e largura, em fração do retrato (a altura vem da proporção de TIRA).
const ROSTO := [Vector3(0.06, 0.26, 0.86), Vector3(0.10, 0.36, 0.80), Vector3(0.14, 0.34, 0.80), Vector3(0.0, 0.26, 0.90), Vector3(0.04, 0.02, 0.94), Vector3(0.10, 0.32, 0.80), Vector3(0.04, 0.26, 0.86)]
const TIRA := Vector2(16.0, 11.0)                 # um rosto na lista de técnicas da luta, em pixels do jogo
const FAIXA_LARGURA := 28.0                       # o rosto na faixa do nome, em pixels do jogo (RB_FACE_W do motor)
const OLHOS := [0.56, 0.62, 0.56, 0.52, 0.34, 0.58, 0.58]   # altura do meio do recorte da faixa, em fração do retrato
const LADO_MAX := 1024
const BYTES_MAX := 4 * 1024 * 1024

var corpos := CORPOS
var _imagens := {}       # personagem -> figura, lida no primeiro uso
var _rostos := {}        # personagem -> retrato quadrado inteiro, do mod
var _tema := {}          # personagem -> retrato embutido do tema (rebirth/rosto/), lido no primeiro uso
var _do_jogo := {}       # o mesmo, do jogo aberto agora: quando existe, o motor pediu estes
var _sessao := ""
var _lido := true        # os do jogo já foram procurados nesta sessão
var _tiras := {}         # [personagem, largura em pixels] -> recorte já reduzido
var _faixas := {}        # [personagem, tamanho em pixels, etiqueta] -> recorte que esmaece
var _discos := {}            # [personagem, lado] -> rosto redondo
var _texturas := {}      # personagem -> [altura em pixels, textura já reduzida]

## `mods` = a pasta dos mods instalados, de onde vêm os rostos. Devolve quem tem figura no tema, um algarismo cada
## ("0" = Crono); quem não tem fica com o sprite do jogo.
func carregar(mods: String) -> String:
	_imagens.clear()
	_texturas.clear()
	_tiras.clear()
	_faixas.clear()
	_rostos = _ler_rostos(mods)
	var achados := ""
	for i in NOMES.size():
		if tem(i): achados += str(i)
	return achados

func tem(id: int) -> bool:
	return _imagens.has(id) or id >= 0 and id < NOMES.size() and FileAccess.file_exists(_arquivo(id))

func _arquivo(id: int) -> String:
	return corpos.path_join(NOMES[id] + ".webp")

# Bytes, e não `load`: o projeto roda solto, sem passar pela importação do editor.
func _figura(id: int) -> Image:
	if not _imagens.has(id):
		var img := Image.new()
		if not tem(id) or img.load_webp_from_buffer(FileAccess.get_file_as_bytes(_arquivo(id))) != OK: img = null
		else:
			img.convert(Image.FORMAT_RGBA8)
			img.fix_alpha_edges()
		_imagens[id] = img
	return _imagens[id]

const LADO_JOGO := 48

## O jogo aberto agora. Os retratos do jogo (arquivo "rostos" do motor) só vêm quando ele roda sem os do mod.
func usar_sessao(sessao: String) -> void:
	if sessao == _sessao: return
	_sessao = sessao
	_do_jogo = {}
	_lido = sessao.is_empty()
	_tiras.clear()
	_faixas.clear()

static func retratos_do_jogo(b: PackedByteArray) -> Dictionary:
	var um := LADO_JOGO * LADO_JOGO * 3
	if b.size() != 4 + NOMES.size() * um or b.slice(0, 4).get_string_from_ascii() != "TRF1": return {}
	var out := {}
	for i in NOMES.size():
		out[i] = Image.create_from_data(LADO_JOGO, LADO_JOGO, false, Image.FORMAT_RGB8, b.slice(4 + i * um, 4 + (i + 1) * um))
		out[i].convert(Image.FORMAT_RGBA8)
	return out

# Procurados no primeiro rosto que o motor pede: antes disso ele ainda pode não ter gravado o arquivo.
func _rosto(id: int) -> Image:
	if not _lido:
		_lido = true
		var arq := _sessao.path_join("rostos")
		if FileAccess.file_exists(arq): _do_jogo = retratos_do_jogo(FileAccess.get_file_as_bytes(arq))
	# Prioridade: o mod do jogador, depois o retrato embutido do tema, por fim o retrato do jogo.
	if _rostos.has(id): return _rostos[id]
	var t := _tema_rosto(id)
	return t if t != null else _do_jogo.get(id)

# O retrato embutido do tema (rebirth/rosto/<nome>.webp). Bytes, e não `load`: o projeto roda solto. Lido uma vez.
func _tema_rosto(id: int) -> Image:
	if id < 0 or id >= NOMES.size(): return null
	if not _tema.has(id):
		var img := Image.new()
		var arq := ROSTOS.path_join(NOMES[id] + ".webp")
		if not FileAccess.file_exists(arq) or img.load_webp_from_buffer(FileAccess.get_file_as_bytes(arq)) != OK:
			img = null
		else:
			img.convert(Image.FORMAT_RGBA8)
		_tema[id] = img
	return _tema[id]

## No tamanho exato. O retrato do jogo, pequeno, cresce em pixels inteiros antes: continua nítido, sem borrar.
static func _ajustar(img: Image, largura: int, altura: int) -> void:
	var vezes := ceili(maxf(float(largura) / img.get_width(), float(altura) / img.get_height()))
	if vezes > 1: img.resize(img.get_width() * vezes, img.get_height() * vezes, Image.INTERPOLATE_NEAREST)
	img.resize(largura, altura, Image.INTERPOLATE_LANCZOS)

static func _ler_rostos(mods: String) -> Dictionary:
	var out := {}
	if mods.is_empty(): return out            # mod de retratos desligado: só o tema (ou o jogo) valem
	var pasta := mods
	for parte in [MOD, "retratos", "rosto"]:
		var d := DirAccess.open(pasta)
		if d == null or d.is_link(parte) or not d.dir_exists(parte): return out
		pasta = pasta.path_join(parte)
	var dir := DirAccess.open(pasta)
	if dir == null: return out
	for i in NOMES.size():
		var nome: String = NOMES[i] + ".png"
		if not dir.file_exists(nome) or dir.is_link(nome): continue
		var b := FileAccess.get_file_as_bytes(pasta.path_join(nome))
		if b.is_empty() or b.size() > BYTES_MAX: continue
		var img := Image.new()
		if img.load_png_from_buffer(b) != OK: continue
		if img.get_width() > LADO_MAX or img.get_height() > LADO_MAX: continue
		if img.get_width() != img.get_height(): continue
		img.convert(Image.FORMAT_RGBA8)
		out[i] = img
	return out

## Os rostos de quem participa de uma técnica dupla ou tripla, lado a lado. `codigo` = o do motor (ct_ui_b.c): três
## personagens de 3 bits (7 = ninguém), bit 9 = a linha escolhida, bit 10 = não dá para usar agora.
func rostos(ci: CanvasItem, codigo: int, o: Vector2, s: Vector2) -> void:
	var lado := TIRA * s
	var fio := maxf(s.y * 0.3, 1.0)
	var cor := Color(0.42, 0.44, 0.50) if codigo & 0x400 else Color.WHITE
	var x := o.x
	for k in 3:
		var id := codigo >> (3 * k) & 7
		var tex := tira(id, roundi(lado.x * nitidez(ci)))
		if tex == null: continue
		var r := Rect2(Vector2(x, o.y), lado)
		ci.draw_texture_rect(tex, r, false, cor)
		ci.draw_rect(r, Color("#BFF4FF") if codigo & 0x200 else Color(0.85, 0.90, 0.96, 0.75), false, fio, true)
		x += lado.x + fio

func tira(id: int, largura: int) -> Texture2D:
	if _rosto(id) == null or largura < 1: return null
	var chave := [id, largura]
	if _tiras.has(chave): return _tiras[chave]
	if _tiras.size() >= 48: _tiras.clear()             # tamanhos de janela que já não servem
	var img := _rosto(id)
	var n := img.get_width()
	var q: Vector3 = ROSTO[id] * n
	img = img.get_region(Rect2i(roundi(q.x), roundi(q.y), roundi(q.z), roundi(q.z * TIRA.y / TIRA.x)))
	_ajustar(img, largura, maxi(1, roundi(largura * TIRA.y / TIRA.x)))
	_tiras[chave] = ImageTexture.create_from_image(img)
	return _tiras[chave]

## O rosto encostado à direita de uma faixa ou linha: nasce transparente à esquerda e fica inteiro na ponta. Numa
## etiqueta de pontas agudas (`etiqueta`) some também à direita.
func na_faixa(ci: CanvasItem, id: int, r: Rect2, etiqueta := false) -> void:
	r.size.y -= maxf(r.size.y * 0.04, 1.0)             # o fio escuro de baixo continua à vista
	var tex := faixa(id, Vector2i((r.size * nitidez(ci)).round()), etiqueta)
	if tex != null: ci.draw_texture_rect(tex, r, false)

## O rosto num disco com aro. `aceso` = o escolhido; os outros ficam apagados.
func redondo(ci: CanvasItem, id: int, r: Rect2, aceso: bool) -> void:
	var tex := disco(id, roundi(r.size.y * nitidez(ci)))
	if tex == null: return
	var c := r.get_center()
	var raio := r.size.y * 0.5
	ci.draw_circle(c, raio, Color(0.02, 0.05, 0.14), true, -1.0, true)
	ci.draw_texture_rect(tex, r, false, Color.WHITE if aceso else Color(0.50, 0.53, 0.62))
	ci.draw_arc(c, raio, 0, TAU, 64, Color.WHITE if aceso else Color(0.62, 0.70, 0.84, 0.80), maxf(raio * (0.13 if aceso else 0.08), 1.0), true)

func disco(id: int, lado: int) -> Texture2D:
	if _rosto(id) == null or lado < 4: return null
	var chave := [id, lado]
	if _discos.has(chave): return _discos[chave]
	if _discos.size() >= 32: _discos.clear()           # tamanhos de janela que já não servem
	var img := _rosto(id).duplicate() as Image
	_ajustar(img, lado, lado)
	var m := lado * 0.5
	for y in lado:
		for x in lado:
			var c := img.get_pixel(x, y)
			c.a *= clampf(m - Vector2(x + 0.5 - m, y + 0.5 - m).length(), 0.0, 1.0)
			img.set_pixel(x, y, c)
	_discos[chave] = ImageTexture.create_from_image(img)
	return _discos[chave]

func faixa(id: int, lado: Vector2i, etiqueta := false) -> Texture2D:
	if _rosto(id) == null or lado.x < 2 or lado.y < 2: return null
	var chave := [id, lado, etiqueta]
	if _faixas.has(chave): return _faixas[chave]
	if _faixas.size() >= 48: _faixas.clear()           # tamanhos de janela que já não servem
	var img := _rosto(id)
	var n := img.get_width()
	var alto := mini(roundi(float(n) * lado.y / lado.x), n)
	img = img.get_region(Rect2i(0, clampi(roundi(OLHOS[id] * n - alto * 0.5), 0, n - alto), n, alto))
	_ajustar(img, lado.x, lado.y)
	img.convert(Image.FORMAT_RGBA8)
	var dados := img.get_data()                        # direto nos bytes: numa janela grande são muitos pixels
	for x in lado.x:
		var f := float(x) / lado.x
		var a := 0.94 * smoothstep(0.0, 0.42, f) * (1.0 - smoothstep(0.72, 1.0, f) if etiqueta else 1.0)
		for i in range(x * 4 + 3, dados.size(), lado.x * 4): dados[i] = roundi(a * 255.0)
	img = Image.create_from_data(lado.x, lado.y, false, Image.FORMAT_RGBA8, dados)
	_faixas[chave] = ImageTexture.create_from_image(img)
	return _faixas[chave]

## Quantos pixels da tela valem um do desenho: a janela estica o canvas, que tem uns 720 de altura. As imagens são
## reduzidas para os pixels da tela; na medida do canvas, chegariam pequenas e a janela as borraria ao esticar.
static func nitidez(ci: CanvasItem) -> float:
	return maxf(ci.get_viewport_transform().get_scale().y * ci.get_global_transform().get_scale().y, 0.01)

## `pe` = o ponto do chão; `altura` = a altura reservada, na medida do desenho: cada um ocupa a sua estatura.
func desenhar(ci: CanvasItem, id: int, pe: Vector2, altura: float) -> void:
	if not tem(id): return
	var k := nitidez(ci)
	var alto := roundi(altura * ESTATURA[id] * k)
	var tex := textura(id, alto)
	if tex == null: return
	var tam := Vector2(float(tex.get_width()) / tex.get_height(), 1.0) * alto / k
	preload("res://rebirth/menu.gd").brilho(ci, Rect2(pe - Vector2(altura * 0.26, altura * 0.035), Vector2(altura * 0.52, altura * 0.07)), Color(0, 0.01, 0.04, 0.75))
	ci.draw_texture_rect(tex, Rect2(((pe + Vector2(-tam.x * PES[id], altura * 0.015 - tam.y)) * k).round() / k, tam), false)

## Reduzida uma vez para o tamanho exato, no máximo o do arquivo: nítida e sem serrilhado, sem depender do filtro da tela.
func textura(id: int, altura: int) -> Texture2D:
	if altura < 1 or _figura(id) == null: return null
	altura = mini(altura, _imagens[id].get_height())
	var pronta: Array = _texturas.get(id, [])
	if pronta.size() == 2 and pronta[0] == altura: return pronta[1]
	var img: Image = _imagens[id].duplicate()
	if img.get_height() != altura:
		img.resize(maxi(1, roundi(float(img.get_width()) * altura / img.get_height())), altura, Image.INTERPOLATE_LANCZOS)
	_texturas[id] = [altura, ImageTexture.create_from_image(img)]
	return _texturas[id][1]
