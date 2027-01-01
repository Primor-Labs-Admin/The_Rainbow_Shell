extends RefCounted
## 1.1.0 — arte nova dos personagens para as interfaces novas (retratos e figuras de corpo inteiro).
##
## As imagens NÃO fazem parte do jogo base nem do repositório: vêm de um módulo de pacote (.trsmod, capacidade
## "retratos": "retratos") instalado pelo jogador, na pasta <mod>/retratos/:
##   rosto/<nome>.png   retrato quadrado (256 a 1024 px de lado), um para cada nome de NOMES (o Epoch incluído);
##   corpo/<nome>.png   figura de corpo inteiro com fundo transparente (até 1024 px), para os sete personagens.
## Com o conjunto completo e a opção "Retratos novos" ligada, o Abalone pede ao motor (TRS_UI_RETRATOS=1) que não pinte
## o retrato e os bonecos do jogo nos menus e avise onde ficam (registro 6 do TUI1); o Abalone desenha estas imagens na
## moldura de cada interface. Faltando qualquer arquivo, ou com a opção desligada, vale a arte do jogo, como sempre.
const NOMES: Array[String] = ["crono", "marle", "lucca", "robo", "frog", "ayla", "magus", "epoch"]   # índice = personagem
const FIGURAS := 7                 # personagens com figura de corpo inteiro (o Epoch só tem retrato)
const RAIO_CANTO := 0.085          # raio dos cantos do retrato, em fração do lado
const ROSTO_MIN := 256
const LADO_MAX := 1024
const CORPO_MIN := 128
const BYTES_MAX := 4 * 1024 * 1024
const ROSTINHO := 128              # lado da cópia pequena do retrato (rostinhos 16×16 das telas de salvar)
# 1.1.0 — arte embutida do tema Rebirth (WebP no projeto, não um mod): rostos dos oito nomes e figuras dos sete.
const TEMA_ROSTO := "res://rebirth/rosto"
const TEMA_CORPO := "res://rebirth/corpo"


static func chave(rosto: bool, personagem: int) -> String:
	return ("rosto:" if rosto else "corpo:") + str(personagem)


## Os arquivos do conjunto, relativos à pasta do módulo (15: oito retratos e sete figuras).
static func arquivos() -> Array[String]:
	var out: Array[String] = []
	for n in NOMES:
		out.append("retratos/rosto/%s.png" % n)
	for i in FIGURAS:
		out.append("retratos/corpo/%s.png" % NOMES[i])
	return out


## Só o cabeçalho: assinatura PNG, IHDR, 8 bits por canal, tamanho dentro dos limites; o retrato é quadrado e a
## figura tem canal alfa (cor 6 = RGBA). Não decodifica a imagem.
static func png_valido(b: PackedByteArray, rosto: bool) -> bool:
	if b.size() < 57 or b.size() > BYTES_MAX:
		return false
	if b.slice(0, 8) != PackedByteArray([0x89, 0x50, 0x4E, 0x47, 0x0D, 0x0A, 0x1A, 0x0A]) or b.slice(12, 16).get_string_from_ascii() != "IHDR":
		return false
	var w := (b[16] << 24) | (b[17] << 16) | (b[18] << 8) | b[19]
	var h := (b[20] << 24) | (b[21] << 16) | (b[22] << 8) | b[23]
	if b[24] != 8 or b[26] != 0 or b[27] != 0 or b[28] != 0:
		return false
	if rosto:
		return w == h and w >= ROSTO_MIN and w <= LADO_MAX and (b[25] == 2 or b[25] == 6)
	return b[25] == 6 and w >= CORPO_MIN / 2 and h >= CORPO_MIN and w <= LADO_MAX and h <= LADO_MAX


## Carrega o conjunto de `pasta` (a pasta do módulo instalado). Devolve {} se faltar ou não servir qualquer arquivo;
## senão {"rosto:0": Image, …, "rostinho:0": Image, …, "corpo:0": Image, …}. As imagens saem prontas para o desenho:
## os retratos com os cantos arredondados e uma cópia pequena para os rostinhos.
static func carregar(pasta: String) -> Dictionary:
	var out := {}
	if pasta.is_empty() or not pasta.is_absolute_path() or pasta != pasta.simplify_path():
		return {}
	for i in NOMES.size():
		for rosto in [true, false]:
			if not rosto and i >= FIGURAS:
				continue
			var rel := "retratos/%s/%s.png" % ["rosto" if rosto else "corpo", NOMES[i]]
			var im := _ler(pasta, rel, rosto)
			if im == null:
				return {}
			if rosto:
				arredondar(im)
				out[chave(true, i)] = im
				var p: Image = im.duplicate()
				p.resize(ROSTINHO, ROSTINHO, Image.INTERPOLATE_LANCZOS)
				out["rostinho:%d" % i] = p
			else:
				out[chave(false, i)] = im
	return out


## 1.1.0 — o conjunto embutido do tema Rebirth, dos WebP em rebirth/rosto e rebirth/corpo (não de um mod). Mesmo
## resultado de carregar(): retratos com os cantos arredondados, cópia pequena para os rostinhos e as figuras. {} se
## faltar ou não servir qualquer arquivo — aí vale a arte do jogo, como sempre.
static func carregar_tema() -> Dictionary:
	var out := {}
	for i in NOMES.size():
		for rosto in [true, false]:
			if not rosto and i >= FIGURAS:
				continue
			var dir := TEMA_ROSTO if rosto else TEMA_CORPO
			var im := _ler_webp(dir.path_join(NOMES[i] + ".webp"), rosto)
			if im == null:
				return {}
			if rosto:
				arredondar(im)
				out[chave(true, i)] = im
				var p: Image = im.duplicate()
				p.resize(ROSTINHO, ROSTINHO, Image.INTERPOLATE_LANCZOS)
				out["rostinho:%d" % i] = p
			else:
				out[chave(false, i)] = im
	return out


# Bytes, e não `load`: o projeto roda solto, sem passar pela importação do editor. Mesmos limites de carregar(): o
# retrato é quadrado, até LADO_MAX; a figura tem canal alfa e os cantos suavizados nas bordas.
static func _ler_webp(caminho: String, rosto: bool) -> Image:
	if not FileAccess.file_exists(caminho):
		return null
	var b := FileAccess.get_file_as_bytes(caminho)
	if b.is_empty() or b.size() > BYTES_MAX:
		return null
	var im := Image.new()
	if im.load_webp_from_buffer(b) != OK or im.get_width() < 1:
		return null
	# O retrato é quadrado e limitado a LADO_MAX; a figura de corpo é alta (os corpos do tema passam de 1024 px de
	# altura) — aí vale só o teto de bytes de BYTES_MAX, como no carregador do próprio tema (rebirth/personagens.gd).
	if rosto and (im.get_width() != im.get_height() or im.get_width() < ROSTO_MIN or im.get_width() > LADO_MAX):
		return null
	im.convert(Image.FORMAT_RGBA8)
	if not rosto:
		im.fix_alpha_edges()
	return im


static func _ler(pasta: String, rel: String, rosto: bool) -> Image:
	# nada de atalhos: nem a pasta do módulo, nem as subpastas, nem o arquivo
	var partes := rel.split("/")
	var atual := pasta
	for k in partes.size():
		var d := DirAccess.open(atual)
		if d == null or d.is_link(partes[k]):
			return null
		if k < partes.size() - 1:
			if not d.dir_exists(partes[k]):
				return null
		elif not d.file_exists(partes[k]):
			return null
		atual = atual.path_join(partes[k])
	var b := FileAccess.get_file_as_bytes(atual)
	if not png_valido(b, rosto):
		return null
	var im := Image.new()
	if im.load_png_from_buffer(b) != OK or im.get_width() < 1:
		return null
	im.convert(Image.FORMAT_RGBA8)
	return im


## Cantos arredondados (raio RAIO_CANTO do lado), com a borda suavizada. Só mexe nos quatro cantos.
static func arredondar(im: Image) -> void:
	var n := im.get_width()
	var r := int(round(n * RAIO_CANTO))
	if r < 2 or im.get_height() != n:
		return
	for j in r:
		for i in r:
			var d := Vector2(r - i - 0.5, r - j - 0.5).length()
			var a := clampf(r - d + 0.5, 0.0, 1.0)
			if a >= 1.0:
				continue
			for q in [Vector2i(i, j), Vector2i(n - 1 - i, j), Vector2i(i, n - 1 - j), Vector2i(n - 1 - i, n - 1 - j)]:
				var c := im.get_pixelv(q)
				c.a *= a
				im.set_pixelv(q, c)
