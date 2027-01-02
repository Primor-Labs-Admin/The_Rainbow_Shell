extends SceneTree
## A imagem num arquivo só, com o escritor de verdade (motor/tests/ct_quadro_fixo_test.c) em outro processo:
##   QUADRO_TESTE=<programa compilado> QUADRO_PASTA=<pasta vazia, 0700> godot --headless --path ... --script res://test_quadro_fixo.gd
## O leitor lento é o que interessa: é ele que pega o motor escrevendo por cima. Nenhuma imagem misturada pode passar.
const Quadro = preload("res://quadro_fixo.gd")
var falhas := 0
var feitos := 0

func ok(certo: bool, nome: String) -> void:
	feitos += 1
	if not certo:
		falhas += 1
		print("FALHOU: ", nome)

## Um leitor que dorme no meio da leitura dos pixels, onde a mistura acontece.
class Lento extends Quadro:
	var dorme := 0
	var recusadas := 0
	func _imagem(seq: int, lugar: int) -> Dictionary:
		var onde := INICIO + (seq % LUGARES) * lugar
		_de_novo(onde)
		var h := _f.get_buffer(32)
		if h.size() != 32 or h.decode_u32(4) != seq: return {}
		var n := h.decode_u32(8) * h.decode_u32(12) * 3
		var corpo := _f.get_buffer(n / 2)
		OS.delay_msec(dorme)
		_f.seek(onde + 32 + n / 2)
		corpo.append_array(_f.get_buffer(n - n / 2))
		_de_novo(onde)
		if corpo.size() != n or _f.get_buffer(32) != h:
			recusadas += 1
			return {}
		return {"seq": seq, "cabecalho": h, "corpo": corpo}

## Os dados da interface: o arquivo fixo vale como o "ui"; se o motor desistir dele e voltar ao "ui", o Abalone acompanha.
func _textos(pasta: String) -> void:
	for n in ["ui", "textos0"]: DirAccess.remove_absolute(pasta.path_join(n))
	var ui = load("res://ui_abalone.gd").new()
	ui.atualizar(pasta, 1)
	ok(ui.atual.is_empty(), "sem nada: nenhuma interface")
	_poe_textos(pasta, 1)
	ui.atualizar(pasta, 1)
	ok(int(ui.atual.get("seq", -1)) == 1, "lê a interface do arquivo fixo")
	ui.atualizar(pasta, 1)
	ok(int(ui.atual.get("seq", -1)) == 1, "sem nada novo, ela continua")
	_poe_textos(pasta, 6)
	ui.atualizar(pasta, 6)
	ok(int(ui.atual.get("seq", -1)) == 6, "a seguinte entra")
	var f := FileAccess.open(pasta.path_join("ui"), FileAccess.WRITE)
	f.store_buffer(_tui(9))
	f.close()
	ui.atualizar(pasta, 9)
	ok(int(ui.atual.get("seq", -1)) == 9, "o motor voltou ao caminho antigo")
	ui.limpar()
	ui.free()
	for n in ["ui", "textos0"]: DirAccess.remove_absolute(pasta.path_join(n))
	ok(not FileAccess.file_exists(pasta.path_join("textos0")), "depois de limpar, o arquivo não está mais preso")

func _tui(seq: int) -> PackedByteArray:
	var b := "TUI1".to_ascii_buffer()
	b.resize(24)
	b.encode_u32(4, seq)
	b.encode_u16(8, 398)
	b.encode_u16(10, 224)
	b[13] = 1          # versão
	b[16] = 16         # brilho inteiro
	return b

func _poe_textos(pasta: String, seq: int) -> void:
	var novo := not FileAccess.file_exists(pasta.path_join("textos0"))
	var f := FileAccess.open(pasta.path_join("textos0"), FileAccess.WRITE if novo else FileAccess.READ_WRITE)
	var h := "TUF1".to_ascii_buffer()
	h.resize(32)
	h.encode_u32(4, seq)
	h.encode_u32(8, 24)
	f.seek(4096 + (seq % 4) * 65536)
	f.store_buffer(h + _tui(seq))
	var t := "TAF3".to_ascii_buffer()
	t.resize(16)
	t.encode_u32(4, seq)
	t.encode_u32(12, 65536)
	f.seek(0)
	f.store_buffer(t)
	f.close()

func _initialize() -> void:
	var exe := OS.get_environment("QUADRO_TESTE")
	var pasta := OS.get_environment("QUADRO_PASTA")
	if exe.is_empty() or pasta.is_empty():
		quit(2)
		return
	var vazio := Quadro.new()
	ok(vazio.ler(pasta, -1).is_empty(), "sem arquivo: este caminho não está em uso")
	for dorme in [0, 8, 30, 70]:
		for g in Quadro.GERACOES: DirAccess.remove_absolute(pasta.path_join("quadros%d" % g))
		var q := Lento.new()
		q.dorme = dorme
		var pid := OS.create_process(exe, [pasta, "160", "8", "398", "224"])
		var ultima := -1
		var boas := 0
		var misturadas := 0
		var fora := 0
		var tamanhos := {}
		while OS.is_process_running(pid):
			var r: Dictionary = q.ler(pasta, ultima)
			if not r.has("corpo"):
				OS.delay_msec(1)
				continue
			var c: PackedByteArray = r["corpo"]
			if r["seq"] <= ultima: fora += 1
			ultima = r["seq"]
			tamanhos[r["cabecalho"].decode_u32(8)] = true
			boas += 1
			if c.count(ultima % 251) != c.size(): misturadas += 1
		print("leitor com %d ms: %d boas, %d recusadas, %d misturadas" % [dorme, boas, q.recusadas, misturadas])
		ok(boas > 0 and misturadas == 0 and fora == 0, "%d ms: nenhuma misturada, em ordem" % dorme)
		if dorme == 0: ok(boas >= 120 and ultima == 160 and tamanhos.size() == 2, "sem atraso: quase todas chegam, e a troca de tamanho também")
		if dorme == 70: ok(q.recusadas > 0, "o leitor lento chegou a ser atropelado (senão o teste não prova nada)")
		q.fechar()
	# lixo no lugar do arquivo
	for g in Quadro.GERACOES: DirAccess.remove_absolute(pasta.path_join("quadros%d" % g))
	var f := FileAccess.open(pasta.path_join("quadros0"), FileAccess.WRITE)
	f.store_buffer("nada disso".to_ascii_buffer())
	f.close()
	ok(Quadro.new().ler(pasta, -1).is_empty(), "arquivo estranho: usa o caminho antigo")
	DirAccess.remove_absolute(pasta.path_join("quadros0"))
	_textos(pasta)
	print("imagem fixa: %d conferências, %d falhas" % [feitos, falhas])
	quit(1 if falhas else 0)
