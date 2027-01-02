extends RefCounted
## O lado do Abalone da imagem num arquivo só (motor/src/ct_quadro_fixo.h, docs/IMAGEM_FIXA.md): o arquivo fica aberto a partida
## inteira, e uma imagem só vale se o cabeçalho dela é o mesmo antes e depois de ler os pixels.
const INICIO := 4096
const LUGARES := 4
const GERACOES := 16

var nome := "quadros"          # ou "textos": os dados da interface (TUI1)
var _f: FileAccess
var _geracao := 0
var _sessao := ""

func fechar() -> void:
	_f = null
	_geracao = 0
	_sessao = ""

func _abrir(sessao: String) -> bool:
	if sessao != _sessao:
		fechar()
		_sessao = sessao
	if _f == null: _f = FileAccess.open(sessao.path_join("%s%d" % [nome, _geracao]), FileAccess.READ)
	return _f != null

## Vai a um cabeçalho e garante que ele será lido do arquivo: o FileAccess guarda o último pedaço lido e, sem passar por outro ponto,
## devolveria o que já tinha (no Linux acontece), e a conferência não valeria nada.
func _de_novo(onde: int) -> void:
	_f.seek(INICIO if onde < INICIO else 0)
	_f.get_8()
	_f.seek(onde)

func _topo() -> PackedByteArray:
	_de_novo(0)
	var t := _f.get_buffer(16)
	return t if t.size() == 16 and t.slice(0, 4).get_string_from_ascii() == "TAF3" else PackedByteArray()

## A imagem a mostrar depois de `ultima` (-1 = nenhuma ainda). Com 2 de atraso, a seguinte à última; senão, a mais nova.
## {} = este caminho não está em uso; {"seq"} só = nada novo; ou {"seq", "cabecalho" (32 bytes), "corpo", "fila", "pulados"}.
func ler(sessao: String, ultima: int) -> Dictionary:
	if not _abrir(sessao): return {}
	var t := _topo()
	while not t.is_empty() and t.decode_u32(8) > 0:      # a imagem cresceu: o motor está no arquivo seguinte
		if t.decode_u32(8) - 1 <= _geracao or t.decode_u32(8) > GERACOES: return {}
		_geracao = t.decode_u32(8) - 1
		_f = null
		if not _abrir(sessao): return {"seq": ultima}
		t = _topo()
	if t.is_empty(): return {}
	var nova := t.decode_u32(4)
	if nova == 0 or nova == ultima: return {"seq": ultima}
	var lugar := t.decode_u32(12)
	var quero := [nova]
	if nome == "quadros" and ultima >= 0 and nova - ultima == 2: quero = [ultima + 1, nova]
	for seq in quero:
		var r := _imagem(seq, lugar)
		if r.is_empty(): continue
		r["fila"] = seq != nova
		r["pulados"] = seq - ultima - 1 if ultima >= 0 and seq > ultima else 0
		return r
	return {"seq": ultima}                               # o motor passou por cima: o próximo refresco pega outra

## Quantos bytes vêm depois do cabeçalho; -1 = não é um cabeçalho daqui.
func _tamanho(h: PackedByteArray) -> int:
	var marca := h.slice(0, 4).get_string_from_ascii()
	if nome == "textos": return h.decode_u32(8) if marca == "TUF1" else -1
	var w := h.decode_u32(8)
	var a := h.decode_u32(12)
	if marca != "TAF2" or w < 1 or w > 4096 or a < 1 or a > 4096: return -1
	return w * a * 3 + (w * a * 4 + 32 if h.decode_u32(28) == 1 else 0)

func _imagem(seq: int, lugar: int) -> Dictionary:
	var onde := INICIO + (seq % LUGARES) * lugar
	_de_novo(onde)
	var h := _f.get_buffer(32)
	if h.size() != 32 or h.decode_u32(4) != seq: return {}
	var n := _tamanho(h)
	if n < 0 or n + 32 > lugar: return {}
	var corpo := _f.get_buffer(n)
	_de_novo(onde)
	if corpo.size() != n or _f.get_buffer(32) != h: return {}
	return {"seq": seq, "cabecalho": h, "corpo": corpo}
