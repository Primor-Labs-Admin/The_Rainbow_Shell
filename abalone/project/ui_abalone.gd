extends Control
## DEV09 — interface Abalone dentro do jogo (protocolo TUI1, docs/TUI1.md). Código e desenhos próprios.
##
## O motor descreve as janelas, letras, cursores, barras e ícones de cada quadro no arquivo "ui" da pasta da sessão
## (publicado ANTES do "frame", com o mesmo número de sequência). Este nó desenha tudo com a identidade do Abalone —
## painéis e cantos do menu.gd, fonte lisa do tema (a mesma do launcher), paleta turquesa → azul → magenta — na
## resolução da janela (as letras nunca são ampliadas da imagem do jogo), sobre a mesma área e escala do quadro.
##
## Duas camadas, filhas do TextureRect do quadro (que, com o TAF2, ocupa exatamente a área do jogo — _view_fit):
##  - `fundo` (show_behind_parent: por baixo do quadro): na tela de menu cheio, o fundo e os painéis do Abalone; o
##    quadro tem ali a cor-chave 255,0,254, que os filtros deixam transparente (filtros_video.gd);
##  - esta camada (por cima do quadro): letras, cursores, barras e ícones; no campo, mapa e combate, também os painéis.
## Arquivo ausente ou inválido = nada é desenhado. Casamento com o quadro: usa o "ui" mais recente com sequência ≤ à
## do quadro mostrado; um "ui" adiantado (do próximo quadro) espera o quadro dele.
const Menu = preload("res://menu.gd")
const Madre = preload("res://madreperola/design.gd")
const Icones = preload("res://icones_interface.gd")
const Retratos = preload("res://retratos.gd")
const Temas = preload("res://temas.gd")
const Combate = preload("res://rebirth/combate.gd")
const MenuRebirth = preload("res://rebirth/menu.gd")
const LuzesRebirth = preload("res://rebirth/luzes.gd")
const Personagens = preload("res://rebirth/personagens.gd")
var personagens := Personagens.new()
var orbitas: Control = preload("res://rebirth/orbitas.gd").new()
var luzes: Control = LuzesRebirth.new()   # o que se move atrás das letras do menu
var campo: Control = preload("res://rebirth/campo.gd").new()     # a equipe e o botão do menu, com o jogador parado
const MADRE_CORES := {0:Madre.PEARL, 1:Madre.SILVER, 2:Madre.GOLD, 3:Madre.JADE, 4:Madre.GOLD, 5:Madre.WARNING, 6:Color("D5A5D9")}

# 23/12: o menu do Y (tela 1) usa a paleta da interface escolhida, a mesma do launcher: Madrepérola = creme perolado com letra
# escura e bronze (menu.gd CL_*); Time Egg = noite índigo com âmbar (EGG_*); Abalone = o turquesa de sempre.
const Y_CLARO := {0: Color("2f241b"), 1: Color("6f5d4d"), 2: Color("8a5a1c"), 3: Color("3d6d86"), 4: Color("7a5320"), 5: Color("a3321f"), 6: Color("8a3f84")}
const Y_EGG := {0: Color("f4ead4"), 1: Color("aeb0bf"), 2: Color("f2cd86"), 3: Color("9fd0b4"), 4: Color("e6bd78"), 5: Color("ff9a86"), 6: Color("ef9a90")}
const MapaRebirth = preload("res://rebirth/mapa.gd")
const JanelaRebirth = preload("res://rebirth/janela.gd")
const Egg = preload("res://timeegg/janela.gd")
const Laca = preload("res://abalone_ui/janela.gd")
const TELA_CAMPO := 0
const TELA_MENU := 1
const TELA_COMBATE := 2
const TELA_TITULO := 3
const LIMITE_ARQUIVO := 1048576
const LIMITE_REGISTROS := 4096

# Paleta Abalone (menu.gd) e o mapa das cores do jogo (CT_UI_C_*) para ela.
const FUNDO_ESCURO := Color("081419")
const MAR := Color("10352f")
const VIOLETA := Color("29213d")
const TURQ := Color("53d5b6")
const AZUL_VIVO := Color("79bfe8")
const MAGENTA := Color("e595c5")
const OURO := Color("e4c58b")
const TEXTO := Color("e9f7f4")
const AZUL := Color("b9d8d6")
const CORES := {
	0: Color("e9f7f4"),   # normal: texto do Abalone
	1: Color("7d97a3"),   # apagado / indisponível
	2: Color("f4d58d"),   # destaque (o amarelo do jogo: item usável, atual)
	3: Color("7fe3ee"),   # ciano: atributo que sobe
	4: Color("53d5b6"),   # título: arco-íris do Abalone (esta é só a cor de reserva)
	5: Color("ff8f8f"),   # aviso
	6: Color("e595c5"),   # atributo que desce: magenta do Abalone
}

var atual: Dictionary = {}     # registros do quadro mostrado (sequência ≤ quadro)
var prox: Dictionary = {}      # registros adiantados (sequência > quadro)
var espera: Array = []          # os adiantados antes de `prox`, do mais velho ao mais novo
var ligado := true
var fundo: Control
var _lido_seq := -1
var _fixo = _novo_fixo()                  # os mesmos dados num arquivo só, aberto a partida inteira (Windows, docs/IMAGEM_FIXA.md)
var _lido_tam := -1
# O motor publica o "ui" a cada quadro com o número novo, quase sempre com o mesmo conteúdo (um menu parado, um diálogo
# já escrito). Conteúdo igual ao último lido: o mesmo resultado de ler() com o número novo, sem ler de novo nem redesenhar
# (ler() e o desenho das letras custavam até ~8 ms por quadro na tela do Abalone).
var _corpo_lido := PackedByteArray()
var _lido_ui: Dictionary = {}
var _conteudo := 0             # muda a cada conteúdo novo lido; registros com o mesmo número desenham igual
var tema_arte := "abalone"       # id do tema para a arte de fundo (o Rebirth desenha o dele)
var _arte_fundo_id := ""
var _arte_fundo_tex: Texture2D
const FUNDO_FADE := 0.28         # segundos do crossfade do cenário ao trocar de tela (menu -> equipamentos)
var _cena_fundo_atual := ""      # cenário de fundo mostrado agora
var _cena_fundo_ant := ""        # o anterior, que esmaece durante a troca
var _fundo_fade := 1.0           # 1 = sem transição; 0..1 enquanto o novo cenário entra
var _grad: GradientTexture2D
var _grad_madre: Texture2D
var _fonte_madre: Font
var tema_visual := "abalone"
var D: GDScript = Madre        # design do tema atual (temas.gd)
var _cores_design: Dictionary = MADRE_CORES
var escala_texto := 1.0
var efeitos_reduzidos := false:  # acessibilidade: a linha escolhida do Rebirth fica parada
	set(v):
		efeitos_reduzidos = v
		_redesenhar()
var _anima := false             # há algo que se move sozinho, sem registro novo do motor
var escala_ampliacoes := 0 # diagnostic count of actual font growth
var desenhos := 0              # quadros desenhados (testes)
var registrar_medidas := false   # testes: guarda onde cada linha foi desenhada
var medidas: Array = []
var _simulando := false
var retratos: Dictionary = {}  # 1.1.0: arte dos personagens ("rosto:0" … "corpo:6" -> Image; retratos.gd)
var _arte_cache: Dictionary = {}   # "chave:altura" -> ImageTexture já no tamanho da tela
var artes_desenhadas := 0      # registros de arte desenhados no último quadro (testes)
var icones_novos := 0          # ícones-figura próprios (30–4D) desenhados no último quadro (testes)


class Camada extends Control:
	var dono
	func _draw() -> void:
		dono._desenhar(self, true)


func _init() -> void:
	name = "InterfaceAbalone"
	mouse_filter = Control.MOUSE_FILTER_IGNORE
	texture_filter = CanvasItem.TEXTURE_FILTER_LINEAR    # o quadro usa vizinho mais próximo; as letras não
	add_child(orbitas)
	add_child(campo)
	fundo = Camada.new()
	fundo.add_child(luzes)
	fundo.name = "InterfaceAbaloneFundo"
	fundo.dono = self
	fundo.show_behind_parent = true
	fundo.mouse_filter = Control.MOUSE_FILTER_IGNORE
	fundo.texture_filter = CanvasItem.TEXTURE_FILTER_LINEAR


# A janela pode crescer sem o canvas mudar de medida: as figuras e os rostos são refeitos para os pixels novos.
func _enter_tree() -> void:
	if not get_viewport().size_changed.is_connected(_redesenhar): get_viewport().size_changed.connect(_redesenhar)

func _exit_tree() -> void:
	if get_viewport().size_changed.is_connected(_redesenhar): get_viewport().size_changed.disconnect(_redesenhar)


## Põe as duas camadas sobre o TextureRect do quadro.
func instalar(quadro: Control) -> void:
	quadro.add_child(fundo)
	quadro.add_child(self)
	for c in [fundo, self]:
		c.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	resized.connect(_redesenhar)


## R06: all documented TUI1 screens; unknown screens keep the original renderer.
func aplicar_tema(id: String) -> void:
	var target := Temas.no_jogo(id)
	var arte := id if id in ["abalone", "madreperola", "timeegg"] else "abalone"
	if target != tema_visual or arte != tema_arte:
		if target != tema_visual:
			D = Temas.design(target)
			_cores_design = {0:D.PEARL, 1:D.SILVER, 2:D.GOLD, 3:D.JADE, 4:D.GOLD, 5:D.WARNING, 6:MADRE_CORES[6]}
			_grad_madre = null
			_fonte_madre = null
		tema_visual = target
		tema_arte = arte
		if _entrada_tw != null: _entrada_tw.kill()
		_entrada = 1.0
		_redesenhar()


# 22/12: a arte de fundo do menu do Y é a segunda imagem de cada interface (fundos/menu_<tema>.jpg, a mesma dos
# ajustes; a primeira, menu_<tema>_inicio, é a do menu principal). user://fundos/ vence a do pacote. Sem arquivo: o degradê.
func _arte_fundo() -> Texture2D:
	if _arte_fundo_id == tema_arte:
		return _arte_fundo_tex
	_arte_fundo_id = tema_arte
	_arte_fundo_tex = null
	for raiz in ["user://", "res://"]:
		for ext in ["png", "jpg"]:
			var rel := "fundos/menu_%s.%s" % [tema_arte, ext]
			if _arte_fundo_tex == null and FileAccess.file_exists(raiz + rel):
				var im := Image.new()
				var bytes := FileAccess.get_file_as_bytes(raiz + rel)    # sem importar no editor (o kit Linux usa projeto solto)
				if (im.load_jpg_from_buffer(bytes) if ext == "jpg" else im.load_png_from_buffer(bytes)) == OK:
					_arte_fundo_tex = ImageTexture.create_from_image(im)
	return _arte_fundo_tex


## Cobre a janela inteira com a arte (sem distorcer: corta o excesso) e põe um véu para as letras ficarem legíveis.
func _fundo_arte(ci: CanvasItem, janela: Rect2) -> bool:
	var tex := _arte_fundo()
	if tex == null:
		return false
	var ts := tex.get_size()
	var k := maxf(janela.size.x / ts.x, janela.size.y / ts.y)
	var src_sz := janela.size / k
	var src := Rect2((ts - src_sz) * 0.5, src_sz)
	ci.draw_texture_rect_region(tex, janela, src)
	var veu := 0.18 if tema_arte == "madreperola" else 0.38
	ci.draw_rect(janela, Color(0.02, 0.03, 0.06, veu))
	return true

# R11: presentation only; dense cells retain the original vertical spacing.
func aplicar_escala_texto(escala: float) -> void:
	var target := 1.15 if is_equal_approx(escala, 1.15) else (1.25 if is_equal_approx(escala, 1.25) else 1.0)
	if target != escala_texto:
		escala_texto = target
		if letra_propria() and not atual.get("recs", []).is_empty(): atual["recs"][0].erase("_res_s")   # refaz a conta das colunas
		_redesenhar()

## Madrepérola: painéis claros e letra escura em todas as janelas do jogo (menu do Y, diálogos, combate, títulos).
func y_claro() -> bool:
	return tema_visual == "madreperola"

## Time Egg: placas de latão, astrolábio e ovo de âmbar em todas as janelas do jogo (timeegg/janela.gd).
func y_egg() -> bool:
	return tema_visual == "timeegg"

## Abalone: laca azul com filete de concha (abalone_ui/janela.gd).
func y_laca() -> bool:
	return tema_visual == "abalone"

## O tema atual desenha com um design (temas.gd), e não com o traço próprio do Abalone ou do Time Egg.
func _com_design() -> bool:
	return Temas.com_design(tema_visual)

func madre_menu() -> bool:
	return _com_design() and tela() == TELA_MENU

func madre_combate() -> bool:
	return _com_design() and tela() == TELA_COMBATE

func madre_exploracao() -> bool:
	return _com_design() and tela() in [TELA_CAMPO, TELA_TITULO]

func madre_ativa() -> bool:
	return madre_menu() or madre_combate() or madre_exploracao()

func cor_texto(id: int) -> Color:
	if y_laca(): return Laca.CORES.get(id, Laca.PEROLA)
	if y_claro(): return Y_CLARO.get(id, Y_CLARO[0])
	if y_egg(): return Y_EGG.get(id, Y_EGG[0])
	return _cores_design.get(id, D.PEARL) if madre_ativa() else CORES.get(id, TEXTO)

func _novo_fixo():
	var q = preload("res://quadro_fixo.gd").new()
	q.nome = "textos"
	return q

func limpar() -> void:
	_fixo.fechar()
	var havia := not atual.is_empty() or not prox.is_empty()
	atual = {}
	prox = {}
	espera.clear()
	_lido_seq = -1
	_lido_tam = -1
	_corpo_lido = PackedByteArray()
	_lido_ui = {}
	if havia: _redesenhar()


func valido() -> bool:
	return ligado and not atual.is_empty()


func tela() -> int:
	return int(atual.get("tela", -1))


func _process(dt: float) -> void:
	_passo_fundo(dt)
	if _anima: queue_redraw()


## Avança o crossfade do cenário de fundo. Ao mudar de tela (ex.: menu -> equipamentos) o novo cenário entra em FUNDO_FADE segundos.
func _passo_fundo(dt: float) -> void:
	if not (ligado and menu_rebirth() and _quadro_ok() and int(atual.get("tela", -1)) == TELA_MENU):
		return                                   # fora do menu Rebirth: guarda o estado, sem animar
	var c := _cena_fundo()
	if c != _cena_fundo_atual:
		_cena_fundo_ant = _cena_fundo_atual
		_cena_fundo_atual = c
		_fundo_fade = 0.0
	if _fundo_fade < 1.0:
		_fundo_fade = minf(1.0, _fundo_fade + dt / FUNDO_FADE)
		if fundo != null: fundo.queue_redraw()


## Segundos, para o que se move sozinho; zero = parado.
func _tempo() -> float:
	return fmod(Time.get_ticks_msec() / 1000.0, 3600.0) if _anima else 0.0


func _redesenhar() -> void:
	# Brilho da tela do jogo (0-15, como o INIDISP do SNES): as esmaecidas do jogo (fuga, derrota, fim de combate)
	# escurecem também os painéis e as letras, como a imagem.
	var k := float(atual.get("brilho", 15)) / 15.0
	modulate = Color(k, k, k, _entrada)
	_anima = not efeitos_reduzidos and combate_rebirth() and atual["recs"].any(func(r): return (int(r["t"]) == 1 and int(r["a"]) in [2, 4]) or (int(r["t"]) == 4 and int(r["a"]) == 2))
	if fundo != null: fundo.modulate = Color(k, k, k, 1.0)
	queue_redraw()
	if fundo != null: fundo.queue_redraw()


## Lê o "ui" da sessão e casa com o quadro mostrado (sequência seq_quadro).
func atualizar(sessao: String, seq_quadro: int) -> void:
	var mudou := false
	MapaRebirth.sessao = sessao
	personagens.usar_sessao(sessao)
	var caminho := sessao.path_join("ui") if not sessao.is_empty() else ""
	var fixo: Dictionary = _fixo.ler(sessao, _lido_seq) if not sessao.is_empty() else {}
	var f: FileAccess = null
	var n := 0
	var cab := PackedByteArray()
	if fixo.has("corpo"):
		n = fixo["corpo"].size()
		cab = fixo["corpo"].slice(0, 24)
	elif caminho.is_empty() or not FileAccess.file_exists(caminho):
		if fixo.is_empty():
			limpar()
			return
		n = -1                                # nada novo no arquivo fixo: segue com o que já foi lido
	else:                                     # (ou o motor desistiu do fixo no meio da partida e voltou a este)
		f = FileAccess.open(caminho, FileAccess.READ)
		if f == null:
			return
		n = f.get_length()
		cab = f.get_buffer(24) if n >= 24 else PackedByteArray()
	if n >= 0 and (n < 24 or n > LIMITE_ARQUIVO or cab.size() != 24 or cab.slice(0, 4).get_string_from_ascii() != "TUI1"):
		if not atual.is_empty() or not prox.is_empty() or _lido_tam != -2:
			limpar()
			_lido_tam = -2
		return
	var seq := int(cab.decode_u32(4)) if n >= 0 else _lido_seq
	if n >= 0 and (seq != _lido_seq or n != _lido_tam):
		_lido_seq = seq
		_lido_tam = n
		var b: PackedByteArray = fixo["corpo"] if f == null else cab + f.get_buffer(n - 24)
		var corpo := b.slice(8)               # tudo menos a marca e o número do quadro
		var u: Dictionary
		if not _lido_ui.is_empty() and corpo == _corpo_lido:
			u = _lido_ui.duplicate()          # (os registros são os mesmos: compartilhados, só leitura no desenho)
			u["seq"] = seq
		else:
			u = ler(b)
			_conteudo += 1
			if not u.is_empty(): u["conteudo"] = _conteudo
			_corpo_lido = corpo
			_lido_ui = u
		if u.is_empty():
			atual = {}
			prox = {}
			espera.clear()
			mudou = true
		elif seq_quadro < 0 or int(u["seq"]) > seq_quadro:
			# O motor publica o "ui" um quadro (às vezes dois) antes da imagem. Numa tela parada (o menu do Y, um diálogo)
			# cada leitura já traz um número mais novo que o do quadro mostrado, e o registro adiantado era trocado por outro
			# ainda mais adiantado antes de o quadro alcançá-lo: o menu nunca aparecia. Mesmo conteúdo em duas leituras
			# seguidas: o quadro de agora tem esse desenho (a imagem alcança em 1 ou 2 quadros); adota com o número do quadro.
			if seq_quadro >= 0 and not prox.is_empty() and prox.get("conteudo") == u.get("conteudo") \
					and (atual.is_empty() or atual.get("conteudo") != u.get("conteudo")):
				var adotado: Dictionary = u.duplicate()
				adotado["seq"] = seq_quadro
				mudou = _trocar(adotado) or mudou
				prox = {}
				espera.clear()
			else:
				# Com algo que muda a cada quadro (a barra de um inimigo saltando), o registro do quadro que vem não pode
				# dar lugar ao seguinte: fica na fila até a imagem dele chegar.
				if not prox.is_empty() and int(prox["seq"]) < int(u["seq"]):
					espera.append(prox)
					if espera.size() > 4: espera.pop_front()
				else:
					espera.clear()
				prox = u
		elif atual.is_empty() or int(u["seq"]) >= int(atual["seq"]):
			mudou = _trocar(u) or mudou
	while not espera.is_empty() and seq_quadro >= 0 and int(espera[0]["seq"]) <= seq_quadro:
		var e: Dictionary = espera.pop_front()
		if (espera.is_empty() or int(espera[0]["seq"]) > seq_quadro) and int(prox.get("seq", seq_quadro + 1)) > seq_quadro \
				and (atual.is_empty() or int(e["seq"]) >= int(atual["seq"])):
			mudou = _trocar(e) or mudou
	if not prox.is_empty() and seq_quadro >= 0 and int(prox["seq"]) <= seq_quadro:
		if atual.is_empty() or int(prox["seq"]) >= int(atual["seq"]):
			mudou = _trocar(prox) or mudou
		prox = {}
	# O quadro voltou atrás (outra sessão/reinício): registros "do futuro" não servem para ele.
	if not atual.is_empty() and seq_quadro >= 0 and int(atual["seq"]) > seq_quadro:
		atual = {}
		mudou = true
	if mudou:
		_ver_entrada()
		_redesenhar()


## Passagem curta quando a página ou a janela de fala muda: 160 ms na Abalone, 110 ms no Time Egg. Só as letras, os
## cartões e as marcas aparecem aos poucos; o fundo do menu já está inteiro, e nada espera a passagem para responder.
var reduzir_efeitos := false
var _entrada := 1.0
var _entrada_chave := ""
var _entrada_tw: Tween
func _chave_entrada() -> String:
	if atual.is_empty(): return ""
	var t := tela()
	if t == TELA_MENU:
		var nome := ""
		var maior := 0
		for r in atual["recs"]:
			if int(r["t"]) == 2 and int(r["b"]) == 4 and int(r["a"]) > maior and int(r["y"]) < 48:
				maior = int(r["a"])
				nome = r["txt"]
		return "menu " + nome
	if t == TELA_CAMPO and atual["recs"].any(func(r): return int(r["t"]) == 1 and int(r["a"]) == 1): return "fala"
	return str(t)

func _ver_entrada() -> void:
	if not letra_propria():
		_entrada = 1.0
		_entrada_chave = ""
		return
	var c := _chave_entrada()
	if c == _entrada_chave: return
	_entrada_chave = c
	if _entrada_tw != null: _entrada_tw.kill()
	_entrada = 1.0
	if reduzir_efeitos or not is_inside_tree() or not (c == "fala" or c.begins_with("menu")): return
	_por_entrada(0.0)
	_entrada_tw = create_tween()
	_entrada_tw.tween_method(_por_entrada, 0.0, 1.0, 0.11 if y_egg() else 0.16)

func _por_entrada(k: float) -> void:
	_entrada = k
	modulate.a = k


## Passa a mostrar `u`. Devolve se o desenho muda (outro conteúdo); mesmo conteúdo com outro número não redesenha.
func _trocar(u: Dictionary) -> bool:
	var igual: bool = not atual.is_empty() and atual.has("conteudo") and atual.get("conteudo") == u.get("conteudo")
	atual = u
	return not igual


## Lê um arquivo TUI1 inteiro. Devolve {} se a estrutura for inválida (cabeçalho, tamanhos, versão, bytes sobrando).
static func ler(b: PackedByteArray) -> Dictionary:
	if b.size() < 24 or b.slice(0, 4).get_string_from_ascii() != "TUI1":
		return {}
	var sw := b.decode_u16(8)
	var sh := b.decode_u16(10)
	var tela_ := int(b[12])
	var n := b.decode_u16(14)
	if b[13] != 1 or sw < 1 or sh < 1 or sw > 4096 or sh > 4096 or tela_ > 3 or n > LIMITE_REGISTROS:
		return {}
	var recs: Array = []
	var p := 24
	for i in n:
		if p + 20 > b.size():
			return {}
		var ln := b.decode_u16(p + 16)
		if p + 20 + ln > b.size():
			return {}
		var t := int(b[p])
		if t >= 1 and t <= 8:
			recs.append({"t": t, "a": int(b[p + 1]), "b": int(b[p + 2]), "c": int(b[p + 3]),
				"x": b.decode_s16(p + 4), "y": b.decode_s16(p + 6), "w": b.decode_s16(p + 8), "h": b.decode_s16(p + 10),
				"v1": b.decode_u16(p + 12), "v2": b.decode_u16(p + 14),
				"txt": b.slice(p + 20, p + 20 + ln).get_string_from_utf8() if ln > 0 else ""})
		p += 20 + ln
	if p != b.size():
		return {}
	_marcar_folga(recs)
	_marcar_apertados(recs)
	_marcar_janela(recs)
	if tela_ != TELA_COMBATE: _marcar_vizinhas(recs)      # (na luta as janelas se sobrepõem de passagem: vale só a própria)
	# byte 16: brilho + 1 (1-16); 0 = arquivo sem o campo = tela cheia
	var brilho := clampi(int(b[16]) - 1, 0, 15) if b[16] > 0 else 15
	return {"seq": int(b.decode_u32(4)), "w": sw, "h": sh, "tela": tela_, "recs": recs, "brilho": brilho,
		"paineis": recs.filter(func(r): return r["t"] == 1), "barras": recs.filter(func(r): return r["t"] == 4)}


## Texto de menu com outro texto de menu colado em cima ou embaixo (as telas clássicas empilham linhas a cada 8 px:
## "HP", "MP", "MP Usado"): a letra lisa, mais alta que a do jogo, encostaria na linha vizinha. Esses ficam "apertados"
## e saem um pouco menores; telas com folga mantêm o tamanho normal.
static func _marcar_apertados(recs: Array) -> void:
	var menu: Array = []
	for r in recs:
		if int(r["t"]) == 2 and (int(r["a"]) == 0 or int(r["a"]) <= 8) and not String(r["txt"]).contains("\n"):
			menu.append(r)
	# Os números de cada linha, uma vez só: comparar os registros inteiros par a par custava milissegundos por página.
	# (O próprio registro sai na conta dos centros: a diferença é zero.)
	var n := menu.size()
	var ys := PackedFloat64Array(); var cls := PackedFloat64Array(); var x0s := PackedFloat64Array(); var x1s := PackedFloat64Array()
	for r in menu:
		var x := float(r["x"])
		ys.append(float(r["y"])); cls.append(_classe(r)); x0s.append(x); x1s.append(x + _extensao(r))
	for i in n:
		var x0 := x0s[i]
		var x1 := x1s[i]
		var ry := ys[i]
		var cr := ry + cls[i] * 0.5
		for j in n:
			# Mesma linha: os centros na mesma altura (letras de tamanhos diferentes lado a lado, como "HP 623" do menu
			# de combate compacto). Encostam: o de baixo começa antes de a letra do de cima acabar (1,25 × a classe do
			# de cima; na classe 8 do jogo, os 10 de sempre).
			var oy := ys[j]
			if absf(cr - (oy + cls[j] * 0.5)) < 1.0: continue
			if absf(oy - ry) > 1.25 * (cls[i] if ry < oy else cls[j]): continue
			if x0s[j] < x1 and x0 < x1s[j]:
				menu[i]["apertado"] = true
				break


## Quanto a letra lisa ocupa de fato: ~6,2 unidades por letra (a fonte é proporcional; 8 por letra, a do jogo, achava
## vizinhos que a palavra não alcança: "# Equipado" com o "1" embaixo, à direita), nunca além da célula ou da folga.
static func _extensao(r: Dictionary) -> float:
	var txt := String(r["txt"])
	var cabe := maxf(float(r["w"]), float(r.get("folga", 0.0)))
	var est := 6.2 * txt.length() * _classe(r) / 8.0
	if int(r["c"]) == 1: return float(r["w"])                 # alinhado à direita: termina no fim da célula
	return minf(cabe, est) if cabe > 0.0 else est


## A classe (tamanho) de um texto: 8 quando o registro não diz.
## 23/12: cada texto de uma linha guarda a menor janela (painel que não seja a barra de seleção) que contém o seu centro:
## é o limite em que a letra lisa tem de caber, em largura e altura (_texto).
static func _marcar_janela(recs: Array) -> void:
	var paineis: Array = []
	for o in recs:
		if int(o["t"]) == 1 and int(o["a"]) != 4 and int(o["w"]) >= 12 and int(o["h"]) >= 10: paineis.append(o)
	if paineis.is_empty(): return
	for r in recs:
		if int(r["t"]) != 2: continue
		var cx := float(r["x"]) + 2.0
		var cy := float(r["y"]) + _classe(r) * 0.5
		var area := INF
		for o in paineis:
			var px := float(o["x"]); var py := float(o["y"]); var pw := float(o["w"]); var ph := float(o["h"])
			if cx >= px and cx < px + pw and cy >= py and cy < py + ph and pw * ph < area:
				area = pw * ph
				r["pn"] = Rect2(px, py, pw, ph)


static func _classe(r: Dictionary) -> float:
	return float(int(r["a"])) if int(r["a"]) > 0 else 8.0


## 23/12: janelas que cortam o texto. As telas do jogo empilham janelas (a lista de armas sobre a de status, a faixa de
## descrição sobre as duas): a letra lisa, maior que a do jogo, cruza a borda de uma janela vizinha. Cada texto de uma
## linha guarda as janelas que a sua faixa (até onde a letra pode chegar) cruza só em parte; _texto empurra a letra para
## o lado certo da borda (ou a encolhe) para ela nunca ficar sobre a linha.
static func _marcar_vizinhas(recs: Array) -> void:
	var paineis: Array = []
	var tipos: Array = []
	for o in recs:
		if int(o["t"]) == 1 and int(o["a"]) != 4 and int(o["w"]) >= 12 and int(o["h"]) >= 10:
			paineis.append(Rect2(float(o["x"]), float(o["y"]), float(o["w"]), float(o["h"])))
			tipos.append(int(o["a"]))
	if paineis.is_empty(): return
	for r in recs:
		if int(r["t"]) != 2 or String(r["txt"]).contains("\n"): continue
		var cl := _classe(r)
		var largura := maxf(float(r["w"]), float(r.get("folga", 0.0)))
		if largura <= 0.0: largura = 6.2 * String(r["txt"]).length() * cl / 8.0
		var x0 := float(r["x"])
		if int(r["c"]) == 1: x0 = float(r["x"]) + float(r["w"]) - largura
		elif int(r["c"]) == 2: x0 = float(r["x"]) + float(r["w"]) * 0.5 - largura * 0.5
		var faixa := Rect2(x0, float(r["y"]) - 1.0, largura, cl + 3.0)
		var viz: Array = []
		for i in paineis.size():
			var pr: Rect2 = paineis[i]
			if not pr.intersects(faixa) or pr.encloses(faixa): continue
			# a mensagem/ajuda/diálogo por cima (uma caixa que contém a linha inteira) esconde a borda da janela de baixo
			# (25/12: a faixa conta só até a borda da janela do próprio texto, que é até onde a letra vai; a janela da descrição do
			# Equipar, de tipo comum, também cobre as duas de baixo: sem isto a linha era espremida ou empurrada para fora)
			var coberta := false
			var propria: Rect2 = r.get("pn", Rect2())
			var visivel := faixa.intersection(propria) if propria.size.x > 0.0 else faixa
			for j in range(i + 1, paineis.size()):
				var cobre: Rect2 = paineis[j]
				if (tipos[j] in [1, 2, 3, 5] and cobre.encloses(faixa)) or (cobre == propria and visivel.has_area() and cobre.encloses(visivel)):
					coberta = true
					break
			if not coberta: viz.append(pr)
		if not viz.is_empty(): r["viz"] = viz


## Folga à direita (DEV09): a célula de um texto é a largura da palavra original ("Buy" = 3 letras); a palavra em
## português costuma ser maior ("Comprar") e encolhia até 55%. Um texto de menu alinhado à esquerda, de uma linha, pode
## seguir pelo espaço vazio à sua direita: até o próximo registro na mesma linha (texto, cursor, barra ou ícone) ou até
## a borda do menor painel que o contém. Fora de painel, nada muda (a célula continua sendo o limite).
static func _marcar_folga(recs: Array) -> void:
	var paineis: Array[Rect2] = []
	var xs := PackedFloat64Array()
	var ys := PackedFloat64Array()
	for o in recs:
		if int(o["t"]) == 1: paineis.append(Rect2(float(o["x"]), float(o["y"]), float(o["w"]), float(o["h"])))
		else:
			xs.append(float(o["x"]))
			ys.append(float(o["y"]))
	if paineis.is_empty(): return
	for r in recs:
		if int(r["t"]) != 2 or int(r["c"]) != 0 or int(r["a"]) > 8 or String(r["txt"]).contains("\n"):
			continue
		var x0 := float(r["x"])
		var y0 := float(r["y"])
		var lim := INF
		var area := INF
		for q in paineis:
			var px := q.position.x; var py := q.position.y; var pw := q.size.x; var ph := q.size.y
			if x0 >= px and x0 < px + pw and y0 + 4.0 >= py and y0 + 4.0 < py + ph and pw * ph < area:
				area = pw * ph
				lim = px + pw - 4.0
		if lim == INF: continue
		for i in xs.size():
			if xs[i] > x0 and absf(ys[i] - y0) < 8.0: lim = minf(lim, xs[i] - 3.0)
		var folga := lim - x0
		if folga > float(r["w"]): r["folga"] = folga


func _draw() -> void:
	_desenhar(self, false)
	orbitas.mostrar(_selos())
	var no_menu := ligado and menu_rebirth() and _quadro_ok()
	luzes.mostrar(LuzesRebirth.do_quadro(atual["recs"], Vector2(size.x / float(atual["w"]), size.y / float(atual["h"])), -get_global_position().x) if no_menu else [], efeitos_reduzidos)
	if ligado and dialogo_rebirth() and _quadro_ok(): campo.mostrar(atual, size, _fonte(), escala_texto)
	else: campo.esconder()                                    # outra tela ou outro tema: some na hora


## Os medalhões do quadro atual (só o menu do Rebirth tem).
func _selos() -> Array:
	if not ligado or not menu_rebirth() or not _quadro_ok(): return []
	var s := Vector2(size.x / float(atual["w"]), size.y / float(atual["h"]))
	var out: Array = []
	for r in atual["recs"]:
		if int(r["t"]) != 4 or int(r["a"]) != 2: continue
		var q := Rect2(Vector2(r["x"], r["y"]) * s, Vector2(r["w"], r["h"]) * s)
		out.append([q.get_center(), minf(q.size.x, q.size.y) * 0.5, maxf(s.y * 0.22, 1.0)])
	return out


# ---- desenho ----------------------------------------------------------------------------------------------------------
func _quadro_ok() -> bool:
	var q := get_parent() as TextureRect
	return q != null and q.stretch_mode == TextureRect.STRETCH_SCALE and size.x > 1.0 and size.y > 1.0


func _desenhar(ci: CanvasItem, embaixo: bool) -> void:
	if not ligado or atual.is_empty() or not _quadro_ok():
		return
	var s := Vector2(size.x / float(atual["w"]), size.y / float(atual["h"]))
	var menu_cheio := int(atual["tela"]) == TELA_MENU
	if embaixo:
		if not menu_cheio: return
		_fundo_menu(ci)
		for r in atual["recs"]:
			if r["t"] == 1: _painel(ci, r, s, true)
		return
	desenhos += 1
	medidas.clear()
	artes_desenhadas = 0
	icones_novos = 0
	_resolver_colisoes(s)
	for r in atual["recs"]:          # a arte dos personagens primeiro: as letras e os cursores ficam por cima
		if int(r["t"]) == 6 and int(r["a"]) != 2: _arte(ci, r, s)   # a==2 (FUNDO) é só dica de cena, não desenha
	# A figura do Rebirth é um ícone (t==5, 0x100<=v1<0xD000). Nas telas de detalhe (uma figura só: equipamentos,
	# técnicas, status) ela é desenhada logo após os painéis de fundo: fica SOBRE o painel de status, mas SOB as
	# letras, barras e a lista de equipamentos (que precisam ficar legíveis). Com várias figuras (visão da equipe)
	# continua na ordem normal do motor.
	var figuras: Array = atual["recs"].filter(func(r): return int(r["t"]) == 5 and int(r["v1"]) >= 0x100 and int(r["v1"]) < 0xD000)
	var figura_cedo := menu_cheio and figuras.size() == 1
	if figura_cedo:
		for r in figuras: _icone(ci, r, s)
	var inclinados: Array = Combate.grupos(atual["recs"], float(atual["w"])) if combate_rebirth() else []
	for r in atual["recs"]:
		if not inclinados.is_empty(): ci.draw_set_transform_matrix(Combate.transformacao(inclinados, r, s))
		match int(r["t"]):
			1:
				if not menu_cheio: _painel(ci, r, s, false)
			2: _texto(ci, r, s)
			3: _cursor(ci, r, s)
			4: _barra(ci, r, s)
			5:
				if not (figura_cedo and int(r["v1"]) >= 0x100 and int(r["v1"]) < 0xD000): _icone(ci, r, s)
			7: if tema_visual == "rebirth": MapaRebirth.desenhar(ci, r, float(atual["w"]), s, _fonte())
	if not inclinados.is_empty(): ci.draw_set_transform_matrix(Transform2D.IDENTITY)


# Fundo da tela de menu cheio: o degradê do Abalone em toda a janela (sem tarjas pretas), um véu nas bordas.
## A cena de onde o menu foi aberto, guardada do campo: o fundo dos menus do Time Egg (desfocada) e da Abalone (nítida).
## Só guarda a referência da imagem que o launcher já criou, duas por segundo; nada é copiado até o menu abrir.
var _cenas: Array[Image] = []
var _cena_ms := -1000
var _cena_tex: Texture2D
var _cena_de: Image
var _cena_logico := Vector2.ZERO
func guardar_cena(im: Image, logico: Vector2) -> void:
	if not letra_propria() or tela() != TELA_CAMPO or atual.is_empty() or int(atual.get("brilho", 15)) < 15: return
	var agora := Time.get_ticks_msec()
	if agora - _cena_ms < 450: return
	_cena_ms = agora
	_cenas.append(im)
	if _cenas.size() > 2: _cenas.pop_front()
	_cena_logico = logico

func _fundo_cena(ci: CanvasItem, janela: Rect2) -> bool:
	if not letra_propria() or _cenas.is_empty(): return false
	if _cena_de != _cenas[0]:
		_cena_de = _cenas[0]
		var im: Image = _cena_de.duplicate()
		if y_egg():       # desfoque barato: encolhe com média e cresce liso
			im.resize(maxi(im.get_width() / 6, 8), maxi(im.get_height() / 6, 8), Image.INTERPOLATE_LANCZOS)
			im.resize(im.get_width() * 6, im.get_height() * 6, Image.INTERPOLATE_CUBIC)
		_cena_tex = ImageTexture.create_from_image(im)
	var ts := _cena_tex.get_size()
	var prop := janela.size.x / janela.size.y
	var src := Rect2(Vector2.ZERO, ts)
	if ts.x / ts.y > prop: src = Rect2((ts.x - ts.y * prop) * 0.5, 0, ts.y * prop, ts.y)
	else: src = Rect2(0, (ts.y - ts.x / prop) * 0.5, ts.x, ts.x / prop)
	RenderingServer.canvas_item_set_default_texture_filter(ci.get_canvas_item(), RenderingServer.CANVAS_ITEM_TEXTURE_FILTER_LINEAR)
	ci.draw_texture_rect_region(_cena_tex, janela, src)
	if y_egg():
		ci.draw_rect(janela, Color(0.03, 0.04, 0.10, 0.52))
		return true
	# Abalone: a cena continua à vista; escurece só do lado das letras e no alto
	ci.draw_rect(janela, Color(Laca.ABISSO, 0.34))
	var m := janela.position.x + janela.size.x * 0.62
	ci.draw_polygon(PackedVector2Array([janela.position, Vector2(m, janela.position.y), Vector2(m, janela.end.y), Vector2(janela.position.x, janela.end.y)]),
		PackedColorArray([Color(Laca.ABISSO, 0.62), Color(Laca.ABISSO, 0.0), Color(Laca.ABISSO, 0.0), Color(Laca.ABISSO, 0.62)]))
	# ... e onde há letras à direita (hora e dinheiro no alto; atributos, técnicas e jogos salvos no meio)
	var alto := janela.position.y + janela.size.y * 0.20
	ci.draw_polygon(PackedVector2Array([janela.position, Vector2(janela.end.x, janela.position.y), Vector2(janela.end.x, alto), Vector2(janela.position.x, alto)]),
		PackedColorArray([Color(Laca.ABISSO, 0.80), Color(Laca.ABISSO, 0.80), Color(Laca.ABISSO, 0.0), Color(Laca.ABISSO, 0.0)]))
	if _letras_a_direita(): ci.draw_rect(janela, Color(Laca.ABISSO, 0.52))
	return true

func _letras_a_direita() -> bool:
	var w := float(atual.get("w", 398))
	var h := float(atual.get("h", 224))
	return atual.get("recs", []).any(func(r): return int(r["t"]) == 2 and float(r["x"]) > w * 0.58 and float(r["y"]) > h * 0.16 and float(r["y"]) < h * 0.76)

## Qual cenário de fundo usar, pela tela que o motor avisa (arte t==6, a==CT_UI_ARTE_FUNDO=2, v1=screen).
## 1 = Equipar, 3 = Técnicas, 4 = Ajustes. As outras telas ficam no cenário padrão (""). Sem o aviso (motor antigo), também padrão.
func _cena_fundo() -> String:
	for r in atual["recs"]:
		if int(r["t"]) == 6 and int(r["a"]) == 2:
			match int(r["v1"]):
				1: return "equip"
				3: return "tecnicas"
				4: return "ajustes"
	return ""

## Para onde o zoom da transição puxa: Técnicas vai à direita; Equipar e o padrão, à esquerda.
func _pivo_cena(cena: String) -> Vector2:
	return Vector2(1.0, 0.5) if cena == "tecnicas" else Vector2(0.0, 0.5)

func _suave(t: float) -> float:                  # smoothstep: entra e sai macio
	t = clampf(t, 0.0, 1.0)
	return t * t * (3.0 - 2.0 * t)

func _fundo_menu(ci: CanvasItem) -> void:
	if _fundo_cena(ci, Rect2(-get_global_position(), get_viewport_rect().size)): return
	if menu_rebirth():
		var rect := Rect2(-get_global_position(), get_viewport_rect().size)
		if _fundo_fade < 1.0 and _cena_fundo_ant != _cena_fundo_atual:      # crossfade + zoom em direção ao canto esquerdo
			var t := _suave(_fundo_fade)
			var pivo := _pivo_cena(_cena_fundo_atual)                 # para onde o zoom puxa (esquerda/direita, pela cena)
			MenuRebirth.fundo(ci, rect, true, _cena_fundo_ant, 1.0, lerpf(1.0, 1.06, t), pivo)
			MenuRebirth.fundo(ci, rect, true, _cena_fundo_atual, t, lerpf(1.10, 1.0, t), pivo)
		else:
			MenuRebirth.fundo(ci, rect, true, _cena_fundo_atual)
		return
	if _fundo_arte(ci, Rect2(-get_global_position(), get_viewport_rect().size)):
		return
	if madre_menu():
		if _grad_madre == null:
			_grad_madre = D.nacre_texture()
		ci.draw_texture_rect(_grad_madre, Rect2(-get_global_position(), get_viewport_rect().size), false)
		return
	if _grad == null:
		var g := Gradient.new()
		g.offsets = PackedFloat32Array([0.0, 0.5, 1.0])
		g.colors = PackedColorArray([MAR, FUNDO_ESCURO, VIOLETA])
		_grad = GradientTexture2D.new()
		_grad.gradient = g
		_grad.fill = GradientTexture2D.FILL_LINEAR
		_grad.fill_from = Vector2(0, 0)
		_grad.fill_to = Vector2(1, 1)
		_grad.width = 256
		_grad.height = 256
	var vp := get_viewport_rect().size
	var janela := Rect2(-get_global_position(), vp)
	ci.draw_texture_rect(_grad, janela, false)


static func _caixa(bg: Color, borda: Color, largura: float, raio: float) -> StyleBoxFlat:
	var st := StyleBoxFlat.new()
	st.bg_color = bg
	st.border_color = borda
	st.set_border_width_all(int(ceilf(largura)))
	st.set_corner_radius_all(int(roundf(raio)))
	st.anti_aliasing = true
	return st


func _filete(ci: CanvasItem, r: Rect2, largura: float) -> void:
	var x := r.position.x + largura * 0.5 + 1.0
	ci.draw_polyline_colors(PackedVector2Array([Vector2(x, r.position.y + r.size.y * 0.18), Vector2(x, r.end.y - r.size.y * 0.18)]),
		PackedColorArray([TURQ, MAGENTA]), largura, true)


func _painel(ci: CanvasItem, r: Dictionary, s: Vector2, sob_quadro: bool) -> void:
	var rect := Rect2(Vector2(r["x"], r["y"]) * s, Vector2(maxi(int(r["w"]), 1), maxi(int(r["h"]), 1)) * s)
	if int(r["a"]) == 6 and not menu_rebirth() and not y_egg() and not y_laca():    # 1.1.5: a moldura do menu do Y (cantos, fio interno e o botão X)
		_moldura(ci, rect, s.y)
		return
	if int(r["a"]) == 7:    # 1.1.5: o divisor do menu do Y (um fio na cor da interface)
		_divisor(ci, rect, s.y)
		return
	if rect.size.x < 2.0 or rect.size.y < 2.0: return
	var u := s.y                                   # unidades da tela por pixel do jogo
	var op := clampf(float(r["b"]) / 255.0, 0.35, 1.0)
	var base := 0.78 if sob_quadro else 0.90 * op  # no menu cheio, translúcido sobre o degradê, como o launcher
	var raio := clampf(u * 2.4, 3.0, minf(rect.size.x, rect.size.y) * 0.5)
	if y_egg():
		Egg.painel(ci, rect, int(r["a"]), 1.0 if sob_quadro else op, u)
		return
	if y_laca():
		if sob_quadro and int(r["a"]) == 3 and int(r["w"]) >= int(atual["w"]) - 1:    # a legenda vai de borda a borda da janela
			rect.position.x = -get_global_position().x
			rect.size = Vector2(get_viewport_rect().size.x, get_viewport_rect().size.y - get_global_position().y - rect.position.y)
		Laca.painel(ci, rect, int(r["a"]), op, u, sob_quadro)
		return
	if y_claro():
		_painel_y(ci, rect, int(r["a"]), op, u, raio)
		return
	if dialogo_rebirth() and int(r["a"]) == 1:
		_sombra_fala(ci, r, s)                     # Rebirth: sem caixa, só um sopro de sombra atrás das linhas
		return
	if menu_rebirth():
		if MenuRebirth.cobre(atual.get("recs", []), r):
			ci.draw_rect(rect, MenuRebirth.BASE)       # janela sobre janela: o vidro de cima não deixa ver o de baixo
		MenuRebirth.painel(ci, rect, int(r["a"]), u, -get_global_position().x if int(r["x"]) == 0 else INF)
		return
	if combate_rebirth():
		Combate.painel(ci, rect, int(r["a"]), op, u, _tempo())
		return
	if tema_visual == "rebirth" and int(r["a"]) == 5:      # nome do lugar e época
		JanelaRebirth.placa(ci, rect, u, absf(rect.get_center().x - size.x * 0.5) < 12.0 * s.x, op)
		return
	if madre_ativa():
		_painel_madre(ci, rect, int(r["a"]), op, u)
		return
	match int(r["a"]):
		1:  # diálogo: painel escuro com o contorno arco-íris do Abalone
			var st := _caixa(Color(FUNDO_ESCURO, base), Color(0, 0, 0, 0), 0, raio)
			st.shadow_color = Color(0, 0, 0, 0.30 * op)
			st.shadow_size = int(u * 2.0)
			st.draw(ci.get_canvas_item(), rect)
			Menu.Desenho.borda_arco(ci, rect, raio, maxf(u * 0.55, 1.5), 0.0, 0.95)
		2:  # comandos do combate: painel com o filete turquesa → magenta
			var st := _caixa(Color(FUNDO_ESCURO, base), Color(AZUL_VIVO, 0.34), maxf(u * 0.35, 1.0), raio)
			st.shadow_color = Color(0, 0, 0, 0.28 * op)
			st.shadow_size = int(u * 2.0)
			st.draw(ci.get_canvas_item(), rect)
			_filete(ci, rect, maxf(u * 0.9, 2.0))
		3:  # mensagem / ajuda: faixa mais escura com contorno turquesa
			var st := _caixa(Color(Color("0b1c25"), clampf(base + 0.04, 0.0, 1.0)), Color(TURQ, 0.45), maxf(u * 0.3, 1.0), raio * 0.75)
			st.draw(ci.get_canvas_item(), rect)
		4:  # barra de seleção: o realce das linhas escolhidas do Abalone
			var st := _caixa(Color(TURQ, 0.16), Color(TURQ, 0.30), maxf(u * 0.25, 1.0), raio * 0.6)
			st.draw(ci.get_canvas_item(), rect)
			_filete(ci, rect, maxf(u * 0.8, 2.0))
		5:  # faixa de título (lugar, capítulo, era): fio arco-íris em cima e embaixo
			var st := _caixa(Color(FUNDO_ESCURO, clampf(base, 0.0, 0.92)), Color(0, 0, 0, 0), 0, raio * 0.5)
			st.draw(ci.get_canvas_item(), rect)
			var lw := maxf(u * 0.45, 1.5)
			for y in [rect.position.y + lw * 0.5, rect.end.y - lw * 0.5]:
				var pts := PackedVector2Array()
				var cores := PackedColorArray()
				for k in 9:
					var f := float(k) / 8.0
					pts.append(Vector2(lerpf(rect.position.x + raio, rect.end.x - raio, f), y))
					cores.append(Menu.Desenho.arco(f, 0.95 * (1.0 - absf(f - 0.5) * 0.9)))
				ci.draw_polyline_colors(pts, cores, lw, true)
		_:  # 0 menu: o painel contínuo do launcher (menu.gd _painel)
			var st := _caixa(Color(FUNDO_ESCURO, base), Color(AZUL_VIVO, 0.32), maxf(u * 0.35, 1.0), raio)
			st.shadow_color = Color(0, 0, 0, 0.28)
			st.shadow_size = int(u * 2.5)
			st.draw(ci.get_canvas_item(), rect)


# Painéis da Madrepérola clara (creme perolado): mesmo retângulo do registro.
func _painel_y(ci: CanvasItem, rect: Rect2, kind: int, op: float, u: float, raio: float) -> void:
	var selecionado := kind == 4
	var bg := Color("ead9b0", 0.96) if selecionado else Color(Menu.CL_FUNDO, 0.94 * op)
	var borda := Color(Menu.CL_BRONZE, 0.95 if selecionado else 0.75)
	var larg := maxf(u * 0.7, 1.5) if selecionado else maxf(u * 0.45, 1.0)
	var st := _caixa(bg, borda, larg, raio)
	if not selecionado:
		st.shadow_color = Color(0, 0, 0, 0.22)
		st.shadow_size = int(u * 2.0)
	st.draw(ci.get_canvas_item(), rect)
	if not selecionado:
		_pergaminho(ci, rect.grow(-2.0), 0.55)
	if not selecionado and rect.size.x >= 24.0 and rect.size.y >= 24.0:    # fio interno: o acabamento das janelas do launcher
		ci.draw_rect(rect.grow(-maxf(u * 1.6, 3.0)), Color(Menu.CL_BRONZE, 0.28), false, 1.0)

# 1.1.5 (menu do Y da referência): as cores de cada interface, o mesmo desenho. Moldura = fundo, borda dupla, uma pérola
# em cada canto e o botão X no canto de cima à direita (enfeite: o B fecha o menu).
func _cores_moldura() -> Dictionary:
	if y_claro():
		return {"fundo": Color(Menu.CL_FUNDO, 0.97), "borda": Color(Menu.CL_BRONZE, 0.95), "ench": Menu.CL_BRONZE, "perola": Color("fbf6ea")}
	if y_egg():
		return {"fundo": Color(Menu.EGG_NOITE, 0.80), "borda": Color(Egg.LATAO, 1.0), "ench": Menu.EGG_AMBAR, "perola": Menu.EGG_CEU}
	if madre_ativa():
		return {"fundo": Color(Madre.OBSIDIAN, 0.94), "borda": Color(Madre.GOLD, 0.95), "ench": Madre.GOLD, "perola": Madre.PEARL}
	return {"fundo": Color(FUNDO_ESCURO, 0.92), "borda": Color(TURQ, 0.85), "ench": TURQ, "perola": Color("dff7f1")}

# O canto de cada interface (arte do Alysson): Madrepérola = latão com pérola; Time Egg = bronze com âmbar; Abalone = prata com pérola.
func _canto_dourado() -> Texture2D:
	if y_claro() or madre_ativa():
		return Icones.arte("canto_dourado")
	return Icones.arte("canto_timeegg" if y_egg() else "canto_abalone")

func _moldura(ci: CanvasItem, rect: Rect2, u: float) -> void:
	var c := _cores_moldura()
	var larg := maxf(u * 0.7, 1.5)
	var st := _caixa(c["fundo"], c["borda"], larg, clampf(u * 3.0, 4.0, 24.0))
	st.shadow_color = Color(0, 0, 0, 0.30)
	st.shadow_size = int(u * 2.5)
	st.draw(ci.get_canvas_item(), rect)
	var ench: Color = c["ench"]
	_pergaminho(ci, rect.grow(-3.0), 0.85)
	ci.draw_rect(rect.grow(-maxf(u * 2.0, 3.0)), Color(ench, 0.40), false, maxf(u * 0.3, 1.0))
	var canto := _canto_dourado()
	if canto != null:    # arte do Alysson: canto de latão com pérola, espelhado nos quatro cantos (Madrepérola)
		var l := clampf(minf(rect.size.x, rect.size.y) * 0.20, 44.0, 260.0)
		for q in [[rect.position, 1.0, 1.0], [Vector2(rect.end.x, rect.position.y), -1.0, 1.0],
				[rect.end, -1.0, -1.0], [Vector2(rect.position.x, rect.end.y), 1.0, -1.0]]:
			ci.draw_set_transform(q[0] - Vector2(q[1], q[2]) * l * 0.02, 0.0, Vector2(q[1], q[2]))
			ci.draw_texture_rect(canto, Rect2(Vector2.ZERO, Vector2(l, l)), false)
		ci.draw_set_transform(Vector2.ZERO, 0.0, Vector2.ONE)
	else:
		var rp := clampf(u * 2.2, 3.0, 14.0)
		for p in [rect.position, Vector2(rect.end.x, rect.position.y), rect.end, Vector2(rect.position.x, rect.end.y)]:
			ci.draw_circle(p, rp, c["perola"])
			ci.draw_arc(p, rp, 0.0, TAU, 24, ench, maxf(u * 0.45, 1.2), true)
	var xc := Vector2(rect.end.x - u * 11.0, rect.position.y + u * 11.0)
	var botao := Icones.arte("botao_x") if (canto != null and (y_claro() or madre_ativa())) else null
	if canto != null:    # o canto de arte ocupa o ponto de sempre: o X desce para dentro do arco
		var lc := clampf(minf(rect.size.x, rect.size.y) * 0.20, 44.0, 260.0)
		xc = Vector2(rect.end.x - lc * 0.62, rect.position.y + lc * 0.30)
		if botao != null:    # arte do Alysson: botão X redondo de latão com pérolas
			var lb := clampf(lc * 0.40, 28.0, 96.0)
			ci.draw_texture_rect(botao, Rect2(xc - Vector2(lb, lb) * 0.5, Vector2(lb, lb)), false)
			return
	var xr := clampf(u * 5.0, 6.0, 30.0)
	ci.draw_circle(xc, xr, Color(c["fundo"], 1.0).lerp(ench, 0.18))
	ci.draw_arc(xc, xr, 0.0, TAU, 28, ench, maxf(u * 0.5, 1.2), true)
	var k := xr * 0.42
	ci.draw_line(xc + Vector2(-k, -k), xc + Vector2(k, k), ench, maxf(u * 0.6, 1.5), true)
	ci.draw_line(xc + Vector2(-k, k), xc + Vector2(k, -k), ench, maxf(u * 0.6, 1.5), true)

# Pergaminho (arte do Alysson, ladrilho sem emenda) sob a moldura e os cartões da Madrepérola clara; sem arquivo, nada.
func _pergaminho(ci: CanvasItem, rect: Rect2, alfa: float) -> void:
	var t := Icones.arte("pergaminho") if y_claro() else null
	if t != null and rect.size.x > 8.0 and rect.size.y > 8.0:
		ci.draw_texture_rect(t, rect, true, Color(1, 1, 1, alfa))

func _divisor(ci: CanvasItem, rect: Rect2, u: float) -> void:
	if y_egg():
		Egg.divisor(ci, rect, u)
		return
	if y_laca():
		Laca.divisor(ci, rect, u)
		return
	var c := _cores_moldura()
	var y := rect.position.y + rect.size.y * 0.5
	var arte := Icones.arte("divisor") if (y_claro() or madre_ativa()) else null
	if arte != null:    # arte do Alysson: fio de latão ornamentado com pérola no meio
		var h := minf(rect.size.x * 85.0 / 900.0, maxf(u * 10.0, 12.0))
		var w := h * 900.0 / 85.0
		ci.draw_texture_rect(arte, Rect2(Vector2(rect.position.x + (rect.size.x - w) * 0.5, y - h * 0.5), Vector2(w, h)), false)
		return
	var ench: Color = c["ench"]
	ci.draw_line(Vector2(rect.position.x, y), Vector2(rect.end.x, y), Color(ench, 0.55), maxf(u * 0.4, 1.0), true)
	var d := clampf(u * 0.9, 2.0, 6.0)   # um losango no meio, como os filetes da referência
	var m := Vector2(rect.position.x + rect.size.x * 0.5, y)
	ci.draw_colored_polygon(PackedVector2Array([m + Vector2(-d, 0), m + Vector2(0, -d), m + Vector2(d, 0), m + Vector2(0, d)]), Color(ench, 0.85))

# Keep the same record rectangle and layering. No shadows/ornaments outside it.
func _painel_madre(ci: CanvasItem, rect: Rect2, kind: int, op: float, u: float) -> void:
	var selected := kind == 4
	var alpha := 0.78 * op if not selected else 0.40 * op
	if madre_combate():
		alpha = 0.90 * op if not selected else 0.30 * op
	if madre_exploracao():
		alpha = (0.90 if kind == 1 else 0.82) * op if not selected else 0.40 * op
	var bg := Color(D.ABYSS if selected else D.OBSIDIAN, alpha)
	var edge := Color(D.GOLD if selected or (madre_combate() and kind == 2) else D.BRONZE, op)
	if madre_exploracao() and kind == 5:
		edge = Color(D.GOLD, op)
	var st: StyleBoxFlat = D.box_style(bg, edge, maxi(1, roundi(u * 0.35)), true)
	st.draw(ci.get_canvas_item(), rect)
	# Location/era banners receive a thin interior temporal line; no scene-wide overlay.
	if madre_exploracao() and kind == 5 and rect.size.x >= 24.0 and rect.size.y >= 16.0:
		var y := rect.end.y - 4.0
		ci.draw_polyline_colors(PackedVector2Array([Vector2(rect.position.x+5.0,y),Vector2(rect.get_center().x,y),Vector2(rect.end.x-5.0,y)]),PackedColorArray([Color(D.JADE,op),Color(D.GOLD,op),Color(D.VIOLET,op)]),1.0,true)
	if selected:
		var x := rect.position.x + 2.0
		ci.draw_line(Vector2(x, rect.position.y + 2.0), Vector2(x, maxf(rect.position.y + 2.0, rect.end.y - 2.0)), Color(D.GOLD, op), minf(2.0, rect.size.x * 0.25), true)
	elif op >= 0.95 and rect.size.x >= 24.0 and rect.size.y >= 24.0:
		D.draw_frame(ci, rect, madre_combate() or kind != 0 or rect.size.y < 80.0)

## As letras do Time Egg e da Abalone (OFL), com algarismos alinhados e de largura igual. `titulo` = a dos títulos.
var _letras := {}
func _letra(titulo: bool) -> Font:
	var c: String = (Egg.FONTE_TITULO if titulo else Egg.FONTE_TEXTO) if y_egg() else (Laca.FONTE_TITULO if titulo else Laca.FONTE_TEXTO)
	if not _letras.has(c):
		var f := FontFile.new()
		f.data = FileAccess.get_file_as_bytes(c)
		f.antialiasing = TextServer.FONT_ANTIALIASING_GRAY
		f.fallbacks = [get_theme_default_font()]
		var v := FontVariation.new()
		v.base_font = f
		var ts := TextServerManager.get_primary_interface()
		v.opentype_features = {ts.name_to_tag("lnum"): 1, ts.name_to_tag("tnum"): 1}
		if c == Laca.FONTE_TEXTO: v.variation_opentype = {ts.name_to_tag("wght"): 500}
		_letras[c] = v if not f.data.is_empty() else null
	return _letras[c]

func letra_propria() -> bool:
	return y_egg() or y_laca()

## Teste: fonte do Rebirth tipo Optima (Marcellus, OFL, já no repo). Algarismos alinhados e de largura igual.
const FONTE_REBIRTH := "res://abalone_ui/Marcellus-Regular.ttf"
var _fonte_rebirth: Font
func _letra_rebirth() -> Font:
	if _fonte_rebirth == null:
		var f := FontFile.new()
		f.data = FileAccess.get_file_as_bytes(FONTE_REBIRTH)
		if f.data.is_empty(): return null
		f.antialiasing = TextServer.FONT_ANTIALIASING_GRAY
		f.fallbacks = [get_theme_default_font()]
		var v := FontVariation.new()
		v.base_font = f
		var ts := TextServerManager.get_primary_interface()
		v.opentype_features = {ts.name_to_tag("lnum"): 1, ts.name_to_tag("tnum"): 1}
		_fonte_rebirth = v
	return _fonte_rebirth

func _fonte() -> Font:
	if letra_propria() and _letra(false) != null: return _letra(false)
	if tema_visual == "rebirth":
		var fr := _letra_rebirth()
		if fr != null: return fr
	var f := get_theme_default_font()
	return f if f != null else ThemeDB.fallback_font


# Tamanho da letra na tela para a classe do jogo (8 menu, 12 diálogo, 16 título), em unidades da tela.
static func tamanho_fonte(classe: int, u: float) -> float:
	var fator := 1.12 if classe <= 8 else (1.0 if classe <= 12 else 0.95)
	return float(classe) * u * fator


# TUI1 h is the logical glyph class, not the actual font bounding box.
# Find free vertical space around the existing text center; preserve dense rows.
func _limite_vertical_texto(r: Dictionary, s: Vector2, linhas: int, classe: int) -> float:
	var centro := float(r["y"]) + float(classe) * 0.5
	var cima := 0.0
	var baixo := float(atual.get("h", 224))
	var area := INF
	var x0 := float(r["x"])
	var x1 := x0 + maxf(float(r["w"]), float(r.get("folga", 0.0)))
	for o in _paineis():
		if int(o["t"]) != 1 or int(o["a"]) == 4: continue
		var px := float(o["x"])
		var py := float(o["y"])
		var pw := float(o["w"])
		var ph := float(o["h"])
		if x0 >= px and x0 < px+pw and centro >= py and centro < py+ph and pw*ph < area:
			area = pw*ph
			cima = py
			baixo = py+ph
	for o in atual.get("recs", []):
		if int(o["t"]) == 1: continue
		var ox := float(o["x"])
		var ow := maxf(float(o["w"]), float(o.get("folga", 0.0)))
		if ow <= 0.0: ow = 8.0
		if ox >= x1 or ox+ow <= x0 or o == r: continue
		var oy := float(o["y"])
		var oh := maxf(float(o["h"]), 1.0)
		if int(o["t"]) == 2:
			oh = maxf(oh, _classe(o)*4.0/3.0*float(String(o["txt"]).split("\n").size()))
		if oy+oh <= centro: cima = maxf(cima, oy+oh)
		elif oy >= centro: baixo = minf(baixo, oy)
		elif absf(oy + oh*0.5-centro) > 1.0: return 0.0
	var margem := maxf(s.y*0.30, 1.0)
	var folga := maxf(0.0, 2.0*minf(centro-cima, baixo-centro)*s.y-margem*2.0)
	if linhas > 1: folga = minf(folga, float(classe)*s.y*4.0/3.0)
	return folga

# ---- Rebirth: a fala sem fundo -------------------------------------------------------------------------------------------
# Nome de quem fala, um fio embaixo dele que esmaece para a direita, e a fala recuada, sobre uma sombra suave sem bordas (a mesma ideia da placa de lugar).
const RECUO_FALA := 16.0       # px do jogo, da margem do nome até a fala
const LINHA_FALA := 16         # altura de linha da caixa de diálogo do jogo
const FIO_FALA := 104.0        # comprimento do fio
const LETRA_FALA := 0.84       # tamanho da letra da fala, sobre o da caixa de diálogo
const FALANTE := 2             # registro 2, v1 bit 1: a linha começa com "Nome:" (v2 = letras até os dois-pontos)

func menu_rebirth() -> bool:
	return tema_visual == "rebirth" and tela() == TELA_MENU

func combate_rebirth() -> bool:
	return tema_visual == "rebirth" and tela() == TELA_COMBATE

# Letras do combate que não seguem o caminho comum: os números sobre os combatentes. Devolve se já desenhou.
func _numero_rebirth(ci: CanvasItem, r: Dictionary, s: Vector2) -> bool:
	if int(r["a"]) != 12 or int(r["c"]) != 2: return false
	var centro := Vector2(float(r["x"]) + float(r["w"]) * 0.5, float(r["y"]) + 6.0) * s
	var txt := String(r["txt"])
	var base := tamanho_fonte(12, s.y) * escala_texto
	if int(r["b"]) == 5:                           # rótulo de crítico (cor WARN): só o Rebirth estiliza
		Combate.critico(ci, _fonte(), centro, txt, maxi(roundi(base * 0.46), 7))
		return true
	# o número do dano crítico é igual ao normal (branco com sombra); o efeito fica só na palavra "Crítico" (rótulo b==5)
	var tam := roundi(base) if txt.is_valid_int() else maxi(roundi(base * 0.6), 8)   # "Errou" menor que os números
	Combate.numero(ci, _fonte(), centro, txt, tam, int(r["b"]) == 3)
	return true

# 24/12: número sobre um combatente (dano, cura, erro) em qualquer interface: letra clara com borda escura grossa, nunca
# a tinta escura das interfaces claras (Madrepérola), que sumia sobre o cenário. Devolve se já desenhou.
const NUM_DANO := Color("fff4e6")
const NUM_CURA := Color("a8ffc4")
const NUM_ERRO := Color("d6e6f5")
func _numero_claro(ci: CanvasItem, r: Dictionary, s: Vector2) -> bool:
	if tela() != TELA_COMBATE or int(r["a"]) != 12 or int(r["c"]) != 2: return false
	if int(r["b"]) == 5: return true               # rótulo "Crítico" é exclusivo do Rebirth: os temas claros o descartam
	if _simulando: return false
	var txt := String(r["txt"])
	var cura := int(r["b"]) == 3
	var cor := NUM_CURA if cura else (NUM_DANO if txt.is_valid_int() else NUM_ERRO)
	var borda := Color("0a2a14") if cura else Color("1a0a0a")
	var fonte := _fonte()
	var tam := roundi(tamanho_fonte(12, s.y) * escala_texto)
	var larg := fonte.get_string_size(txt, HORIZONTAL_ALIGNMENT_LEFT, -1, tam).x
	var p := Vector2((float(r["x"]) + float(r["w"]) * 0.5) * s.x - larg * 0.5, (float(r["y"]) + 6.0) * s.y + tam * 0.36)
	ci.draw_string_outline(fonte, p, txt, HORIZONTAL_ALIGNMENT_LEFT, -1, tam, maxi(roundi(tam * 0.34), 3), Color(0, 0, 0, 0.9))
	ci.draw_string_outline(fonte, p, txt, HORIZONTAL_ALIGNMENT_LEFT, -1, tam, maxi(roundi(tam * 0.18), 2), borda)
	ci.draw_string(fonte, p, txt, HORIZONTAL_ALIGNMENT_LEFT, -1, tam, cor)
	return true

## Só os painéis (separados na leitura): cada letra os procura, e percorrer todos os registros por letra custava caro.
func _paineis() -> Array:
	return atual.get("paineis", atual.get("recs", []))

func _em_painel(r: Dictionary) -> bool:
	for o in _paineis():
		if int(o["t"]) == 1 and Rect2(o["x"], o["y"], o["w"], o["h"]).has_point(Vector2(r["x"], r["y"])): return true
	return false

# O nome sobre a faixa clara do alto da lista é escuro.
func _sobre_faixa(r: Dictionary) -> bool:
	for o in _paineis():
		if int(o["t"]) == 1 and int(o["a"]) in [5, 9] and int(o["h"]) > 4 and Rect2(o["x"], o["y"], o["w"], minf(o["h"], 9.0)).has_point(Vector2(r["x"], r["y"])): return true   # só o título; as linhas do submenu são escuras
	return false

func dialogo_rebirth() -> bool:
	return tema_visual == "rebirth" and tela() == TELA_CAMPO

func _caixa_da_fala(r: Dictionary) -> Dictionary:
	for o in _paineis():
		if int(o["t"]) == 1 and int(o["a"]) == 1 and int(r["x"]) >= int(o["x"]) and int(r["x"]) < int(o["x"]) + int(o["w"]) \
				and int(r["y"]) + 6 >= int(o["y"]) and int(r["y"]) + 6 < int(o["y"]) + int(o["h"]):
			return o
	return {}

## [nome, fala] da linha; nome vazio = a linha não abre com o nome (ou há outra linha logo acima, onde ele ficaria).
func partes_da_fala(r: Dictionary) -> Array:
	var txt := String(r["txt"])
	var n := int(r.get("v2", 0))
	if (int(r.get("v1", 0)) & FALANTE) == 0 or n < 2 or (txt.length() >= n and txt[n - 1] != ":"):
		return ["", txt]
	for o in atual.get("recs", []):
		if int(o["t"]) == 2 and int(o["a"]) == 12 and int(o["y"]) == int(r["y"]) - LINHA_FALA:
			return ["", txt]
	return [txt.left(n).trim_suffix(":"), txt.substr(n).strip_edges(true, false)]   # letra a letra: o nome já nasce no lugar

## Sombra atrás da fala, da primeira à última linha escrita (o nome conta), que some nas quatro bordas. A largura é a da
## caixa, não a do texto: enquanto as letras saem ela não anda.
func _sombra_fala(ci: CanvasItem, caixa: Dictionary, s: Vector2) -> void:
	var alto := INF
	var baixo := -INF
	for o in atual.get("recs", []):
		if int(o["t"]) != 2 or int(o["a"]) != 12 or String(o["txt"]).strip_edges().is_empty() or _caixa_da_fala(o) != caixa: continue
		alto = minf(alto, float(o["y"]) - (LINHA_FALA if partes_da_fala(o)[0] != "" else 0))
		baixo = maxf(baixo, float(o["y"]) + 12.0)
	if baixo < alto: return
	var x := float(caixa["x"])
	var w := float(caixa["w"])
	var xs := [x - 6.0, x + 3.0, x + 12.0]
	var fx := [0.0, 0.5, 1.0]
	for k in 7:                                    # a borda direita some aos poucos, em curva
		xs.append(x + w * lerpf(0.66, 1.0, k / 6.0))
		fx.append(1.0 - smoothstep(0.0, 1.0, k / 6.0))
	var ys := [alto - 6.0, alto - 2.5, alto + 1.0, baixo - 1.0, baixo + 2.5, baixo + 6.0]
	var fy := [0.0, 0.5, 1.0, 1.0, 0.5, 0.0]
	for j in ys.size() - 1: for i in xs.size() - 1:
		var pts := PackedVector2Array()
		var cores := PackedColorArray()
		for c in [[i, j], [i + 1, j], [i + 1, j + 1], [i, j + 1]]:
			pts.append(Vector2(xs[c[0]], ys[c[1]]) * s)
			cores.append(Color(0.01, 0.02, 0.06, 0.62 * fx[c[0]] * fy[c[1]]))
		ci.draw_polygon(pts, cores)

func _fala_rebirth(ci: CanvasItem, r: Dictionary, caixa: Dictionary, s: Vector2) -> void:
	var partes := partes_da_fala(r)
	var cor: Color = cor_texto(int(r["b"]))
	var margem := float(caixa["x"]) + 8.0
	var direita := float(caixa["x"]) + float(caixa["w"]) - 6.0
	if partes[0] != "":
		_letras_fala(ci, partes[0], margem, float(r["y"]) - LINHA_FALA, direita, cor, s)
		var o := Vector2(margem - 1.0, float(r["y"]) - 1.5) * s
		var grossura := maxf(s.y * 0.45, 1.5)
		D.draw_fade_line(ci, o + Vector2.ONE * grossura * 0.8, FIO_FALA * s.x, grossura, Color(0, 0, 0, 0.6))
		D.draw_fade_line(ci, o, FIO_FALA * s.x, grossura, Color(D.PEARL, 0.95))
	_letras_fala(ci, partes[1], maxf(float(r["x"]), margem + RECUO_FALA), float(r["y"]), direita, cor, s)

func _letras_fala(ci: CanvasItem, txt: String, x: float, y: float, direita: float, cor: Color, s: Vector2) -> void:
	if txt.strip_edges().is_empty(): return
	var fonte := _fonte()
	var fs := minf(tamanho_fonte(12, s.y) * LETRA_FALA * escala_texto, 14.0 * s.y)
	var cabe := (direita - x) * s.x
	var largura := fonte.get_string_size(txt, HORIZONTAL_ALIGNMENT_LEFT, -1, roundi(fs)).x
	if largura > cabe: fs = maxf(fs * cabe / largura, fs * 0.55)
	var tam := maxi(int(floorf(fs)), 6)
	var pos := Vector2(x * s.x, (y + 6.0) * s.y + float(tam) * 0.36)
	var sombra := pos + Vector2.ONE * maxf(tam * 0.06, 1.0)
	ci.draw_string(fonte, sombra, txt, HORIZONTAL_ALIGNMENT_LEFT, -1, tam, Color(0, 0, 0, 0.9))
	ci.draw_string(fonte, pos, txt, HORIZONTAL_ALIGNMENT_LEFT, -1, tam, cor)

## Texto sobre a placa de lugar ou época do Rebirth.
func _na_placa(r: Dictionary) -> bool:
	if tema_visual != "rebirth" or menu_rebirth() or combate_rebirth(): return false
	return _paineis().any(func(p): return int(p["t"]) == 1 and int(p["a"]) == 5 and Rect2(p["x"], p["y"], p["w"], p["h"]).grow(2.0).has_point(Vector2(r["x"], r["y"])))

func _texto(ci: CanvasItem, r: Dictionary, s: Vector2) -> void:
	var txt: String = r["txt"]
	if txt.strip_edges().is_empty(): return
	if combate_rebirth() and _numero_rebirth(ci, r, s): return
	if _numero_claro(ci, r, s): return
	if menu_rebirth():
		var selo := MenuRebirth.selo_do_texto(atual.get("barras", atual.get("recs", [])), r)
		if not selo.is_empty():
			MenuRebirth.nivel(ci, _fonte(), Rect2(Vector2(selo["x"], selo["y"]) * s, Vector2(selo["w"], selo["h"]) * s), txt)
			return
	if dialogo_rebirth() and int(r["a"]) == 12 and int(r["c"]) == 0:
		var caixa_fala := _caixa_da_fala(r)
		if not caixa_fala.is_empty():
			_fala_rebirth(ci, r, caixa_fala, s)
			return
	var fonte := _fonte()
	var classe := int(r["a"]) if int(r["a"]) > 0 else 8
	var linhas := txt.split("\n")
	var cor: Color = cor_texto(int(r["b"]))
	var ciano := menu_rebirth() and int(r["b"]) == 3
	if ciano: cor = MenuRebirth.ROTULO
	if _na_placa(r): cor = D.PEARL                 # época no mapa: branca, como o nome do lugar
	var na_faixa := combate_rebirth() and _sobre_faixa(r)
	if menu_rebirth() and MenuRebirth.sobre_prata(_paineis(), r):
		na_faixa = true                            # letra escura e sem sombra nas linhas prateadas
		cor = MenuRebirth.QUANTIA if ciano else Color(MenuRebirth.TINTA, 0.62 if int(r["b"]) == 1 else 1.0)
	elif na_faixa: cor = Color("#0B1420")
	var arco := false
	if letra_propria() and int(r["b"]) == 4 and _letra(true) != null: fonte = _letra(true)
	var fator_letra := 1.10 if y_egg() else (1.05 if y_laca() else 1.0)    # o olho destas letras é menor que o da letra do app
	# v1 bit 0: título pequeno dos menus do Abalone ("MENU PRINCIPAL"): maiúsculas, letras espaçadas
	var caps := (int(r.get("v1", 0)) & 1) != 0
	# Serif only on explicit, large, non-spaced headings; dense cells retain the existing font.
	if madre_ativa() and int(r["b"]) == 4 and classe >= 16 and not caps:
		if _fonte_madre == null:
			_fonte_madre = D.heading_font()
		if _fonte_madre != null:
			fonte = _fonte_madre
	var entre := float(classe) * 4.0 / 3.0
	for i in linhas.size():
		var linha: String = linhas[i]
		if linha.strip_edges().is_empty(): continue
		if caps: linha = linha.to_upper()
		var fs := tamanho_fonte(classe, s.y) * fator_letra * (0.84 if r.get("apertado", false) else 1.0) * float(r.get("esc", 1.0))
		var tam := maxi(int(roundf(fs)), 6)
		var largura := _largura_linha(fonte, linha, tam, caps)
		var caixa := float(r["w"]) * s.x
		var cabe := maxf(caixa, float(r.get("folga", 0.0)) * s.x)   # (alinhado à esquerda: o espaço vazio ao lado)
		if caixa > 0.0 and largura > cabe:          # nunca invade a célula vizinha: encolhe até 55%
			tam = maxi(int(floorf(maxf(fs * cabe / largura, fs * 0.55))), 6)
			largura = _largura_linha(fonte, linha, tam, caps)
		# Preserve exact 100% rendering. Only grow where the existing cell permits it.
		if escala_texto > 1.0 and not r.get("apertado", false) and caixa > 0.0:
			var base_tam := tam
			var limite_vertical := _limite_vertical_texto(r, s, linhas.size(), classe)
			var candidato := roundi(float(base_tam) * minf(escala_texto, float(r.get("teto", escala_texto))))
			while candidato > base_tam:
				var largura_nova := _largura_linha(fonte, linha, candidato, caps)
				if largura_nova + maxf(s.y * 0.30, 1.0) <= cabe and fonte.get_height(candidato) <= limite_vertical:
					tam = candidato
					escala_ampliacoes += 1
					largura = largura_nova
					break
				candidato -= 1
			if _simulando: r["cresce"] = float(tam) / float(base_tam)
		var x := float(r["x"]) * s.x
		if caixa > 0.0:
			if int(r["c"]) == 1: x = (float(r["x"]) + float(r["w"])) * s.x - largura
			elif int(r["c"]) == 2: x = (float(r["x"]) + float(r["w"]) * 0.5) * s.x - largura * 0.5
		# 23/12: a letra lisa é maior que a do jogo; dentro da janela que a contém ela não passa das bordas (largura nem altura):
		# encolhe até caber e, se ainda sobrar, desliza para dentro.
		var pn: Rect2 = r.get("pn", Rect2())
		var janela := pn.size.x > 0.0 and not menu_rebirth()
		var margem := maxf(s.y * 1.0, 2.0)
		if janela:
			var jx0 := pn.position.x * s.x + margem
			var jx1 := pn.end.x * s.x - margem
			if largura > jx1 - jx0 and jx1 > jx0:
				tam = maxi(int(floorf(float(tam) * (jx1 - jx0) / largura)), 6)
				largura = _largura_linha(fonte, linha, tam, caps)
				if caixa > 0.0 and int(r["c"]) == 1: x = (float(r["x"]) + float(r["w"])) * s.x - largura
			if x + largura > jx1: x = jx1 - largura
			if x < jx0: x = jx0
			if linhas.size() == 1:
				var cima := pn.position.y * s.y + margem
				var baixo := pn.end.y * s.y - margem
				var alto := (fonte.get_ascent(tam) * 0.85 + fonte.get_descent(tam) * 0.7)
				if alto > baixo - cima and baixo > cima:
					tam = maxi(int(floorf(float(tam) * (baixo - cima) / alto)), 6)
		# linha de base: as maiúsculas centradas na célula do jogo
		var y := (float(r["y"]) + entre * i + float(classe) * 0.5) * s.y + float(tam) * 0.36
		if janela and linhas.size() == 1:
			var topo_l := y - fonte.get_ascent(tam) * 0.85
			var base_l := y + fonte.get_descent(tam) * 0.7
			var cima2 := pn.position.y * s.y + margem
			var baixo2 := pn.end.y * s.y - margem
			if topo_l < cima2: y += cima2 - topo_l
			elif base_l > baixo2: y -= base_l - baixo2
		if linhas.size() == 1 and r.has("viz") and tema_visual != "rebirth":
			var aj := _afastar_de_bordas(fonte, linha, tam, caps, x, y, r, s)
			tam = aj["tam"]; x = aj["x"]; y = aj["y"]; largura = aj["largura"]
		if registrar_medidas or _simulando: medidas.append({"txt": linha, "x": x, "y": y, "tam": tam, "largura": largura, "r": r})
		if _simulando: continue
		var sombra := Vector2(maxf(s.y * 0.30, 1.0), maxf(s.y * 0.30, 1.0))
		if caps:
			_texto_espacado(ci, fonte, Vector2(x, y), linha, tam, largura, cor, arco, sombra)
			continue
		if not y_claro() and not na_faixa:
			ci.draw_string(fonte, Vector2(x, y) + sombra, linha, HORIZONTAL_ALIGNMENT_LEFT, -1, tam, Color(0, 0, 0, 0.62))
		if arco:
			_texto_arco(ci, fonte, Vector2(x, y), linha, tam, largura)
		else:
			ci.draw_string(fonte, Vector2(x, y), linha, HORIZONTAL_ALIGNMENT_LEFT, -1, tam, cor)


## 23/12: duas linhas de letra que se encostam (o título de um jogo salvo sobre a data, dentro de uma janela baixa) saem
## cada uma um pouco menores (até 70%) até se separarem. Roda uma vez por conteúdo e escala de tela.
func _resolver_colisoes(s: Vector2) -> void:
	var recs: Array = atual["recs"]
	if recs.is_empty() or recs[0].get("_res_s", Vector2.ZERO) == s: return
	for r in recs:
		for campo in ["esc", "teto", "cresce"]: r.erase(campo)
	recs[0]["_res_s"] = s
	var combate := tela() == TELA_COMBATE
	var guarda := medidas
	for volta in 6:
		_simulando = true
		medidas = []
		for r in recs:
			if int(r["t"]) == 2: _texto(self, r, s)
		_simulando = false
		var caixas: Array = []
		for m in medidas: caixas.append(faixa_da_letra(m["x"], m["y"], m["largura"], m["tam"]))
		var mudou := false
		for i in caixas.size():
			for j in range(i + 1, caixas.size()):
				if se_encostam(caixas[i], caixas[j]):            # (a conta barata primeiro: quase nenhum par se encosta)
					if medidas[i]["r"] == medidas[j]["r"]: continue
					if combate and not _mesma_janela(medidas[i]["r"], medidas[j]["r"]): continue
					for k in [i, j]:
						var rr: Dictionary = medidas[k]["r"]
						var e := maxf(float(rr.get("esc", 1.0)) * 0.9, 0.62 if letra_propria() else 0.7)   # (as letras do Time Egg e da Abalone são mais altas)
						if e != float(rr.get("esc", 1.0)):
							rr["esc"] = e
							mudou = true
		if not mudou: break
	# a mesma coluna (mesma classe, célula e posição horizontal: as linhas de uma lista) fica com o mesmo tamanho
	var menor := {}
	for r in recs:
		if int(r["t"]) != 2 or not r.has("esc"): continue
		var k := "%d/%d/%d/%d" % [int(r["a"]), int(r["w"]), int(r["c"]), int(r["x"])]
		menor[k] = minf(float(menor.get(k, 1.0)), float(r["esc"]))
	for r in recs:
		if int(r["t"]) != 2: continue
		var k := "%d/%d/%d/%d" % [int(r["a"]), int(r["w"]), int(r["c"]), int(r["x"])]
		if menor.has(k): r["esc"] = menor[k]
	# Texto ampliado nos temas de letra própria: a coluna cresce junta, até onde cabe a linha mais apertada dela (antes só a
	# primeira ou a última linha da lista achava espaço e ficava maior que as outras).
	if escala_texto > 1.0 and letra_propria():
		var teto := {}
		for r in recs:
			if int(r["t"]) != 2: continue
			var k := "%d/%d/%d" % [int(r["a"]), int(r["c"]), int(r["x"]) + (int(r["w"]) if int(r["c"]) == 1 else 0)]
			teto[k] = minf(float(teto.get(k, escala_texto)), float(r.get("cresce", 1.0)))
		for r in recs:
			if int(r["t"]) == 2: r["teto"] = teto["%d/%d/%d" % [int(r["a"]), int(r["c"]), int(r["x"]) + (int(r["w"]) if int(r["c"]) == 1 else 0)]]
	medidas = guarda


## Na luta, o que passa por trás ou por cima de uma janela (a descrição da técnica sob a lista, um número de dano, a
## janela de outro personagem) vai e vem: se encolhesse a letra da lista, ela mudaria de tamanho sozinha (relato de 26/12).
## Só linhas da mesma janela se ajustam entre si.
static func _mesma_janela(a: Dictionary, b: Dictionary) -> bool:
	if _numero_solto(a) or _numero_solto(b): return false
	return a.get("pn", Rect2()) == b.get("pn", Rect2())


## Número (ou "Errou") sobre um combatente: classe 12, centrado, sem janela própria.
static func _numero_solto(r: Dictionary) -> bool:
	return int(r["a"]) == 12 and int(r["c"]) == 2


## Caixa da letra de uma linha: das maiúsculas à linha de base (e um pouco abaixo, para a cauda de "g", "p", "q").
static func caixa_da_letra(x: float, y: float, largura: float, tam: int) -> Rect2:
	return Rect2(x, y - float(tam) * 0.74, largura, float(tam) * 0.97)


## Faixa que a letra ocupa de fato (maiúsculas até um pouco abaixo da linha): duas linhas se encostam quando as faixas se cruzam.
static func faixa_da_letra(x: float, y: float, largura: float, tam: int) -> Rect2:
	return Rect2(x, y - float(tam) * 0.74, largura, float(tam) * 0.84)


static func se_encostam(a: Rect2, b: Rect2) -> bool:
	var inter := a.intersection(b)
	return inter.size.x > 2.0 and inter.size.y > 1.0


## Tira a letra de cima das bordas das janelas que cruzam a sua faixa (r["viz"]). Devolve {tam, x, y, largura}.
func _afastar_de_bordas(fonte: Font, linha: String, tam: int, caps: bool, x: float, y: float, r: Dictionary, s: Vector2) -> Dictionary:
	var largura := _largura_linha(fonte, linha, tam, caps)
	var folga := maxf(s.y * 0.25, 1.0)
	for volta in 3:
		var mudou := false
		for pu in r["viz"]:
			var pr := Rect2(pu.position * s, pu.size * s)
			var gl := caixa_da_letra(x, y, largura, tam)
			if not pr.intersects(gl) or pr.encloses(gl): continue
			var centro := gl.get_center()
			if pr.has_point(centro):
				# a letra mora nesta janela e passa da borda: entra
				if gl.end.x > pr.end.x - folga:
					var d := gl.end.x - (pr.end.x - folga)
					if x - d >= pr.position.x + folga: x -= d
					else:
						tam = maxi(int(floorf(float(tam) * (pr.size.x - 2.0 * folga) / maxf(largura, 1.0))), 6)
						largura = _largura_linha(fonte, linha, tam, caps)
						x = maxf(x, pr.position.x + folga)
					mudou = true
				elif gl.position.x < pr.position.x + folga:
					x = pr.position.x + folga
					mudou = true
				gl = caixa_da_letra(x, y, largura, tam)
				if gl.end.y > pr.end.y - folga * 0.5:
					y -= gl.end.y - (pr.end.y - folga * 0.5)
					mudou = true
				elif gl.position.y < pr.position.y + folga * 0.5:
					y += pr.position.y + folga * 0.5 - gl.position.y
					mudou = true
			else:
				# a letra mora fora desta janela e entra nela: sai pelo lado em que está o centro
				var sobre_x := gl.position.x < pr.end.x and gl.end.x > pr.position.x
				if sobre_x and centro.y <= pr.position.y:
					y -= gl.end.y - (pr.position.y - folga * 0.5)
					mudou = true
				elif sobre_x and centro.y >= pr.end.y:
					y += (pr.end.y + folga * 0.5) - gl.position.y
					mudou = true
				elif centro.x <= pr.position.x and gl.end.x > pr.position.x - folga:
					var disp := pr.position.x - folga - x
					if disp > 4.0:
						tam = maxi(int(floorf(float(tam) * disp / maxf(largura, 1.0))), 6)
						largura = _largura_linha(fonte, linha, tam, caps)
						mudou = true
		if not mudou: break
	return {"tam": tam, "x": x, "y": y, "largura": largura}


# Espaço extra entre as letras dos títulos pequenos (o "MENU PRINCIPAL" do launcher).
static func espaco_caps(tam: int) -> float:
	return float(tam) * 0.24


func _largura_linha(fonte: Font, linha: String, tam: int, caps: bool) -> float:
	var l := fonte.get_string_size(linha, HORIZONTAL_ALIGNMENT_LEFT, -1, tam).x
	return l + (espaco_caps(tam) * float(maxi(linha.length() - 1, 0)) if caps else 0.0)


# Título pequeno: letra a letra com o espaço extra, sombra embaixo; no degradê do Abalone quando a cor é a de título.
func _texto_espacado(ci: CanvasItem, fonte: Font, pos: Vector2, linha: String, tam: int, largura: float, cor: Color, arco: bool, sombra: Vector2) -> void:
	var esp := espaco_caps(tam)
	for passo in 2:
		var x := pos.x
		for i in linha.length():
			var ch := linha.unicode_at(i)
			var c := Color(0, 0, 0, 0.62) if passo == 0 else (Menu.Desenho.arco(clampf((x - pos.x) / maxf(largura, 1.0), 0.0, 1.0)) if arco else cor)
			x += fonte.draw_char(ci.get_canvas_item(), Vector2(x, pos.y) + (sombra if passo == 0 else Vector2.ZERO), ch, tam, c) + esp


# Título: o degradê turquesa → azul → magenta dos títulos do Abalone, letra a letra.
func _texto_arco(ci: CanvasItem, fonte: Font, pos: Vector2, linha: String, tam: int, largura: float) -> void:
	var x := pos.x
	for i in linha.length():
		var ch := linha.unicode_at(i)
		var k := clampf((x - pos.x) / maxf(largura, 1.0), 0.0, 1.0)
		x += fonte.draw_char(ci.get_canvas_item(), Vector2(x, pos.y), ch, tam, Menu.Desenho.arco(k))


func _cursor(ci: CanvasItem, r: Dictionary, s: Vector2) -> void:
	var o := Vector2(r["x"], r["y"]) * s
	var tipo := int(r["a"])
	if tipo == 5:
		# A mão espelhada (coluna da direita na troca de grupo): o mesmo cursor, apontando para a esquerda.
		var virado := r.duplicate()
		virado["a"] = 0
		virado["x"] = 0
		virado["y"] = 0
		ci.draw_set_transform(o + Vector2(8.0 * s.x, 0.0), 0.0, Vector2(-1.0, 1.0))
		_cursor(ci, virado, s)
		ci.draw_set_transform(Vector2.ZERO)
		return
	if combate_rebirth() and tipo == 2:
		Combate.mira(ci, (o / s + Combate.PONTA) * s, s.y * Combate.MIRA)
		return
	if menu_rebirth() and tipo <= 1:
		MenuRebirth.ponteiro(ci, o + Vector2(3.4, 4.0) * s, s.y)
		return
	if combate_rebirth() and tipo == 0:
		Combate.marca(ci, o, s)
		return
	if combate_rebirth() and tipo == 1 and not _em_painel(r):
		Combate.vez(ci, o + Vector2(3.4, 4.0) * s, s.y)     # quem age: a lista não fica ao lado dele
		return
	if tipo == 2:
		# Alvo da luta: seta grande (cerca de 3x a mão do menu) com contorno escuro grosso e pulso, para ler sobre
		# qualquer fundo, em todas as interfaces (Abalone, Madrepérola, menu compacto ou clássico).
		_seta_alvo(ci, o, s)
		return
	if tipo == 3 or tipo == 4:
		_seta_rolagem(ci, o, s, tipo == 3)
		return
	var esc := 0.8 if tipo == 1 else 1.0
	if y_egg():
		Egg.ponteiro(ci, o + Vector2(8.0, 4.0) * s, s.y * esc)
		return
	if y_laca():
		Laca.marca(ci, o, s, esc)
		return
	# Mesmo encaixe do desenho de referência (tools/tui1_ver.py): ponta em (x+6, y+4), base de y a y+8.
	var pts := PackedVector2Array([
		o + Vector2(0.4, 4.0 - 3.7 * esc) * s,
		o + Vector2(6.4, 4.0) * s,
		o + Vector2(0.4, 4.0 + 3.7 * esc) * s,
		o + Vector2(1.9, 4.0) * s])
	var sombra := Vector2(1, 1) * maxf(s.y * 0.35, 1.0)
	var sp := PackedVector2Array()
	for p in pts: sp.append(p + sombra)
	ci.draw_colored_polygon(sp, Color(0, 0, 0, 0.55))
	var cores := PackedColorArray([TURQ, AZUL_VIVO, MAGENTA, AZUL_VIVO]) if tipo != 2 else PackedColorArray([OURO, Color("fff1c9"), OURO, OURO])
	if y_claro():
		cores = PackedColorArray([Menu.CL_BRONZE, Color("c99a4a"), Menu.CL_BRONZE, Menu.CL_TITULO])
	elif madre_ativa():
		cores = PackedColorArray([D.JADE, D.GOLD, D.VIOLET, D.GOLD])
	ci.draw_polygon(pts, cores)
	var contorno := pts.duplicate()
	contorno.append(pts[0])
	ci.draw_polyline(contorno, Color(Menu.CL_FUNDO if y_claro() else (D.PEARL if madre_ativa() else TEXTO), 0.85), maxf(s.y * 0.18, 1.0), true)
	if tipo == 2:   # alvo: anel em volta da ponta
		ci.draw_arc(o + Vector2(3.4, 4.0) * s, 5.2 * s.y, 0.0, TAU, 32, Color(OURO, 0.75), maxf(s.y * 0.25, 1.0), true)



## Seta do alvo da luta (cursor 2): a ponta fica onde estava a da mão do motor, (x+6,y+4); o corpo cresce para a esquerda.
func _seta_alvo(ci: CanvasItem, o: Vector2, s: Vector2) -> void:
	var pulso := 0.5 if efeitos_reduzidos else 0.5 + 0.5 * sin(float(Time.get_ticks_msec()) / 140.0)   # "reduzir efeitos": parada
	var tip := o + Vector2(6.4 + 3.0 * pulso, 4.0) * s
	if y_egg():
		Egg.ponteiro(ci, tip, s.y * 2.0, pulso)
		return
	if y_laca():
		Laca.alvo(ci, tip, s.y, pulso)
		return
	var k := 2.6
	var pts := PackedVector2Array([
		tip + Vector2(0.0, 0.0) * s,
		tip + Vector2(-5.0, -4.6) * k * s * 0.8,
		tip + Vector2(-5.0, -1.7) * k * s * 0.8,
		tip + Vector2(-11.0, -1.7) * k * s * 0.8,
		tip + Vector2(-11.0, 1.7) * k * s * 0.8,
		tip + Vector2(-5.0, 1.7) * k * s * 0.8,
		tip + Vector2(-5.0, 4.6) * k * s * 0.8])
	var madre := madre_ativa()
	var cor: Color = Madre.GOLD if madre else Color("fff1c9")
	var miolo: Color = Madre.PEARL if madre else Color.WHITE
	var borda: Color = Color(0.03, 0.02, 0.08, 0.95)
	var luz := maxf(s.y * 0.9, 2.0)
	var sombra := PackedVector2Array()
	for p in pts: sombra.append(p + Vector2(1.5, 1.5) * maxf(s.y * 0.6, 1.0))
	ci.draw_colored_polygon(sombra, Color(0, 0, 0, 0.6))
	ci.draw_colored_polygon(pts, cor.lerp(miolo, pulso * 0.7))
	var contorno := pts.duplicate()
	contorno.append(pts[0])
	ci.draw_polyline(contorno, borda, luz * 2.0, true)
	ci.draw_polyline(contorno, cor, luz * 0.8, true)


## Setas de rolagem das listas (cursor 3 = sobe, 4 = desce): triângulo pequeno no arco do Abalone, caixa 8x8 a partir de o.
func _seta_rolagem(ci: CanvasItem, o: Vector2, s: Vector2, sobe: bool) -> void:
	var c := o + Vector2(4.0, 4.0) * s
	if y_egg():
		Egg.rolagem(ci, c, s.y, sobe)
		return
	if y_laca():
		Laca.rolagem(ci, c, s.y, sobe)
		return
	var dy := -1.0 if sobe else 1.0
	var pts := PackedVector2Array([
		c + Vector2(0.0, 3.2 * dy) * s,
		c + Vector2(3.6, -2.4 * dy) * s,
		c + Vector2(-3.6, -2.4 * dy) * s])
	var sombra := Vector2(1, 1) * maxf(s.y * 0.35, 1.0)
	var sp := PackedVector2Array()
	for p in pts: sp.append(p + sombra)
	ci.draw_colored_polygon(sp, Color(0, 0, 0, 0.55))
	ci.draw_polygon(pts, PackedColorArray([D.VIOLET, D.GOLD, D.JADE]) if madre_ativa() else PackedColorArray([MAGENTA, TURQ, AZUL_VIVO]))
	var contorno := pts.duplicate()
	contorno.append(pts[0])
	ci.draw_polyline(contorno, Color(TEXTO, 0.85), maxf(s.y * 0.18, 1.0), true)

## O inimigo, sob os pés: HP claro, o que acabou de perder em vermelho-escuro (b), a vez dele na linha fina (c) e, quando
## é o alvo, o nome em cima. Igual em todos os temas.
func _barra_inimigo(ci: CanvasItem, r: Dictionary, s: Vector2) -> void:
	var vida := Rect2(Vector2(r["x"], r["y"]) * s, Vector2(r["w"], r["h"]) * s)
	var vez := Rect2(vida.position + Vector2(0, vida.size.y + 1.6 * s.y), Vector2(vida.size.x, 1.4 * s.y))
	var k := clampf(float(r["v1"]) / maxf(float(r["v2"]), 1.0), 0.0, 1.0)
	var fio := maxf(s.x * 0.3, 1.0)
	for f in [[vida, k, Color("f1fabd"), float(r["b"]) / 255.0], [vez, float(r["c"]) / 255.0, Color("f2b279"), 0.0]]:
		var t: Rect2 = f[0]
		ci.draw_rect(t.grow(maxf(s.y * 0.25, 1.0)), Color(0, 0, 0, 0.35))
		ci.draw_rect(t, Color(0.40, 0.40, 0.38, 0.92))
		if f[3] > f[1]: ci.draw_rect(Rect2(t.position, Vector2(t.size.x * f[3], t.size.y)), Color("861a08"))
		if f[1] > 0.0: ci.draw_rect(Rect2(t.position, Vector2(maxf(t.size.x * f[1], 1.0), t.size.y)), f[2])
		for x in [t.position.x - fio * 2.0, t.end.x + fio]:
			ci.draw_rect(Rect2(x, t.position.y - fio, fio, t.size.y + fio * 2.0), Color(0.93, 0.93, 0.88, 0.95))
	var fonte := _fonte()
	if int(r["v2"]) == 0:                          # nunca derrotado: a vida é um "?"
		var ti := maxi(roundi(4.4 * s.y * escala_texto), 7)
		var oi := Vector2(vida.get_center().x - fonte.get_string_size("?", HORIZONTAL_ALIGNMENT_LEFT, -1, ti).x * 0.5, vida.get_center().y + (fonte.get_ascent(ti) - fonte.get_descent(ti)) * 0.5)
		ci.draw_string_outline(fonte, oi, "?", HORIZONTAL_ALIGNMENT_LEFT, -1, ti, maxi(roundi(s.y * 0.7), 1), Color(0.10, 0.09, 0.08, 0.9))
		ci.draw_string(fonte, oi, "?", HORIZONTAL_ALIGNMENT_LEFT, -1, ti, Color("f1fabd"))
	var nome := String(r["txt"])
	if nome.is_empty(): return
	var tam := maxi(roundi(6.6 * s.y * escala_texto), 9)
	var larg := fonte.get_string_size(nome, HORIZONTAL_ALIGNMENT_LEFT, -1, tam).x
	var o := Vector2(clampf(vida.get_center().x - larg * 0.5, 2.0 * s.x, maxf(float(atual["w"]) * s.x - larg - 2.0 * s.x, 2.0 * s.x)), vida.position.y - 2.0 * s.y)
	ci.draw_string_outline(fonte, o, nome, HORIZONTAL_ALIGNMENT_LEFT, -1, tam, maxi(roundi(s.y * 0.7), 2), Color(0.10, 0.09, 0.08, 0.75))
	ci.draw_string(fonte, o + Vector2(0.35, 0.45) * s.y, nome, HORIZONTAL_ALIGNMENT_LEFT, -1, tam, Color(0.05, 0.05, 0.04, 0.9))
	ci.draw_string(fonte, o, nome, HORIZONTAL_ALIGNMENT_LEFT, -1, tam, Color("f7f6f0"))

## Rastro do dano no HP da batalha Rebirth, animado no host (antes era no motor): guarda a fração de pouco atrás por assento
## (chave = y do card), segura um tempo e depois drena até o HP atual. Devolve a fração "fantasma" (>= k) p/ a barra desenhar.
const RASTRO_SEGURA := 0.35       # s que o rastro fica parado antes de drenar
const RASTRO_DRENA := 1.6         # fração por segundo que o rastro desce
var _rastro_hp := {}              # y do assento -> {g (fantasma), k (último), t (ms), segura}
func _rastro_dano(r: Dictionary, k: float) -> float:
	var chave := int(r["y"])
	var agora := Time.get_ticks_msec()
	var e: Dictionary = _rastro_hp.get(chave, {"g": k, "k": k, "t": agora, "segura": 0.0})
	var dt := clampf((agora - float(e["t"])) / 1000.0, 0.0, 0.1)
	e["t"] = agora
	if k >= float(e["g"]):
		e["g"] = k
		e["segura"] = 0.0
	elif k < float(e["k"]):                       # levou dano neste quadro: segura antes de drenar
		e["segura"] = RASTRO_SEGURA
	elif float(e["segura"]) > 0.0:
		e["segura"] = maxf(float(e["segura"]) - dt, 0.0)
	else:
		e["g"] = maxf(k, float(e["g"]) - RASTRO_DRENA * dt)
	e["k"] = k
	_rastro_hp[chave] = e
	return float(e["g"])

func _barra(ci: CanvasItem, r: Dictionary, s: Vector2) -> void:
	if int(r["a"]) == 3:
		_barra_inimigo(ci, r, s)
		return
	if int(r["a"]) == 6:                           # uma linha do que a luta rendeu (só o Rebirth pede)
		Combate.ganho(ci, _fonte(), Rect2(Vector2(r["x"], r["y"]) * s, Vector2(r["w"], r["h"]) * s), String(r["txt"]), int(r["v2"]), roundi(6.4 * s.y * escala_texto), float(r["v1"]) / 255.0, s.y)
		return
	if int(r["a"]) >= 4:                           # o nome da técnica sobre quem a usa (só a luta do Rebirth pede)
		Combate.tecnica(ci, _fonte(), Vector2(r["x"], r["y"]) * s, String(r["txt"]), maxi(roundi(5.3 * s.y * escala_texto), 9), int(r["a"]) == 5, float(r["v1"]) / 255.0, float(atual["w"]) * s.x, s.y)
		return
	var h := float(r["h"]) if int(r["h"]) > 0 and int(r["h"]) <= 8 else 2.0
	var rect := Rect2(Vector2(r["x"], r["y"]) * s, Vector2(maxf(float(r["w"]), 1.0) * s.x, maxf(h * s.y, 3.0)))
	var raio := rect.size.y * 0.5
	if menu_rebirth() and int(r["a"]) == 2:
		MenuRebirth.selo(ci, Rect2(Vector2(r["x"], r["y"]) * s, Vector2(r["w"], r["h"]) * s), s.y, clampf(float(r["v1"]) / maxf(float(r["v2"]), 1.0), 0.0, 1.0))
		return
	if menu_rebirth() or combate_rebirth():
		var kk := clampf(float(r["v1"]) / maxf(float(r["v2"]), 1.0), 0.0, 1.0)
		var fant := _rastro_dano(r, kk) if combate_rebirth() and int(r["a"]) == 0 else -1.0   # rastro só no HP da batalha Rebirth
		Combate.barra(ci, rect, int(r["a"]), kk, s.y, _tempo(), fant, combate_rebirth())
		return
	if y_egg():
		Egg.barra(ci, rect, int(r["a"]), clampf(float(r["v1"]) / maxf(float(r["v2"]), 1.0), 0.0, 1.0))
		return
	if y_laca():
		Laca.barra(ci, rect, int(r["a"]), clampf(float(r["v1"]) / maxf(float(r["v2"]), 1.0), 0.0, 1.0))
		return
	if y_claro():
		_caixa(Color(Menu.CL_BRONZE, 0.20), Color(Menu.CL_BRONZE, 0.45), 1.0, raio).draw(ci.get_canvas_item(), rect.grow(1.0))
	else:
		_caixa(Color(D.SILVER if madre_ativa() else AZUL, 0.16), Color(0, 0, 0, 0.35), 1.0, raio).draw(ci.get_canvas_item(), rect.grow(1.0))
	var maximo := int(r["v2"])
	var k := clampf(float(r["v1"]) / float(maximo), 0.0, 1.0) if maximo > 0 else 0.0
	if k <= 0.0: return
	var cor: Color
	if y_claro():
		match int(r["a"]):
			1: cor = Color("3f78b0")
			2: cor = Color("b5842c")
			_: cor = Color("a3321f") if k < 0.25 else Color("3f8f5f")
		var cheio_c := Rect2(rect.position, Vector2(maxf(rect.size.x * k, rect.size.y), rect.size.y))
		_caixa(cor, Color(0, 0, 0, 0), 0, raio).draw(ci.get_canvas_item(), cheio_c)
		return
	match int(r["a"]):
		1: cor = AZUL_VIVO
		2: cor = OURO if k >= 1.0 else MAGENTA
		_: cor = CORES[5] if k < 0.25 else TURQ
	if madre_ativa():
		match int(r["a"]):
			1: cor = D.VIOLET
			2: cor = D.GOLD if k >= 1.0 else (D.SILVER if madre_combate() else D.JADE)
			_: cor = D.WARNING if k < 0.25 else D.JADE
	if madre_combate():
		ci.draw_rect(Rect2(rect.position, Vector2(rect.size.x * k, rect.size.y)), cor)
		return
	var cheio := Rect2(rect.position, Vector2(maxf(rect.size.x * k, rect.size.y), rect.size.y))
	_caixa(cor, Color(0, 0, 0, 0), 0, raio).draw(ci.get_canvas_item(), cheio)
	ci.draw_line(cheio.position + Vector2(raio, rect.size.y * 0.3), Vector2(cheio.end.x - raio, cheio.position.y + rect.size.y * 0.3), Color(1, 1, 1, 0.35), maxf(rect.size.y * 0.22, 1.0), true)


## 1.1.0 — o estilo dos ícones-figura segue a interface escolhida ("retro" fica pronto para a terceira interface).
func estilo_icones() -> String:
	return tema_visual if tema_visual in ["abalone", "madreperola", "retro"] else "abalone"


## 1.1.5 — a cara dos ícones dos menus: Madrepérola no menu do Y (painéis creme) e Time Egg têm a própria.
func estilo_icones_menu() -> String:
	if y_claro():
		return "madreperola_claro"
	if y_egg():
		return "timeegg"
	return estilo_icones()


## 1.1.0 — troca a arte dos personagens (Retratos.carregar: {"rosto:0": Image, …}); {} = sem arte nova.
func definir_retratos(imagens: Dictionary) -> void:
	retratos = imagens
	_arte_cache.clear()
	_redesenhar()


# A imagem `chave` reduzida para `alto_px` pixels da tela (Lanczos, uma vez por tamanho): nítida em qualquer janela.
func _arte_tex(chave: String, alto_px: float) -> Texture2D:
	var im: Image = retratos.get(chave)
	if im == null:
		return null
	var alto := clampi(int(round(alto_px)), 8, im.get_height())
	var id := "%s:%d" % [chave, alto]
	if _arte_cache.has(id):
		return _arte_cache[id]
	var c: Image = im
	if alto < im.get_height():
		c = im.duplicate()
		c.resize(maxi(1, int(round(float(im.get_width()) * alto / im.get_height()))), alto, Image.INTERPOLATE_LANCZOS)
	var tex := ImageTexture.create_from_image(c)
	if _arte_cache.size() >= 96:
		_arte_cache.clear()
	_arte_cache[id] = tex
	return tex


# 1.1.0 — arte de personagem (registro 6): a = 0 rosto (retrato 48×48, rostinho 16×16) ou 1 figura de corpo inteiro;
# v1 = personagem (0 Crono … 6 Magus, 7 Epoch); b bit 0 = apagado. O motor só manda o registro quando o Abalone pediu
# (TRS_UI_RETRATOS=1), e o Abalone só pede com todas as imagens carregadas; sem a imagem, nada é desenhado.
func _arte(ci: CanvasItem, r: Dictionary, s: Vector2) -> void:
	var rosto := int(r["a"]) == 0
	var id := int(r["v1"])
	var caixa := Rect2(Vector2(r["x"], r["y"]) * s, Vector2(r["w"], r["h"]) * s)
	var apagado := (int(r["b"]) & 1) != 0
	var nitidez := Personagens.nitidez(ci)
	if rosto:
		var pequeno := minf(caixa.size.x, caixa.size.y) * nitidez <= float(Retratos.ROSTINHO)
		var tr := _arte_tex(("rostinho:%d" % id) if pequeno else Retratos.chave(true, id), caixa.size.y * nitidez)
		if tr == null:
			return
		artes_desenhadas += 1
		_arte_rosto(ci, tr, caixa)
		return
	# figura: inteira dentro da caixa, de pé na base, no meio; uma sombra discreta no chão
	var im: Image = retratos.get(Retratos.chave(false, id))
	if im == null:
		return
	var t := Vector2(im.get_size())
	var k := minf(caixa.size.x / t.x, caixa.size.y / t.y)
	var tam := t * k
	var tex := _arte_tex(Retratos.chave(false, id), tam.y * nitidez)
	if tex == null:
		return
	artes_desenhadas += 1
	var onde := Rect2(Vector2(caixa.position.x + (caixa.size.x - tam.x) * 0.5, caixa.end.y - tam.y), tam)
	var chao := Vector2(caixa.get_center().x, caixa.end.y - tam.y * 0.012)
	ci.draw_set_transform(chao, 0.0, Vector2(1.0, 0.22))
	ci.draw_circle(Vector2.ZERO, tam.x * 0.42, Color(0, 0, 0, 0.32))
	ci.draw_set_transform(Vector2.ZERO, 0.0, Vector2.ONE)
	ci.draw_texture_rect(tex, onde, false, Color(0.42, 0.45, 0.52, 0.92) if apagado else Color.WHITE)


# O retrato na moldura da interface: Abalone = borda no arco turquesa → magenta; Madrepérola = aro de bronze e ouro
# com cantoneiras; retro = moldura dupla clara. A imagem já vem com os cantos arredondados (retratos.gd).
func _arte_rosto(ci: CanvasItem, tex: Texture2D, caixa: Rect2) -> void:
	var lado := minf(caixa.size.x, caixa.size.y)
	var fino := lado < 120.0                       # o rostinho 16×16 das telas de salvar
	var larg := maxf(lado * (0.05 if fino else 0.028), 1.5)
	if y_egg():
		ci.draw_texture_rect(tex, caixa, false)
		Egg.aro(ci, caixa, lado * Retratos.RAIO_CANTO, larg)
		return
	match estilo_icones():
		"madreperola":
			ci.draw_rect(caixa.grow(larg * 0.5), Color(Madre.OBSIDIAN, 0.9), true)
			ci.draw_texture_rect(tex, caixa, false)
			ci.draw_rect(caixa.grow(larg * 0.5), Madre.BRONZE, false, larg, true)
			ci.draw_rect(caixa.grow(larg * 1.6), Color(Madre.GOLD, 0.85), false, maxf(larg * 0.4, 1.0), true)
			if not fino:
				var l := lado * 0.16
				for sg in [Vector2(1, 1), Vector2(-1, 1), Vector2(-1, -1), Vector2(1, -1)]:
					var p: Vector2 = caixa.get_center() - Vector2(sg.x, sg.y) * (caixa.size * 0.5 + Vector2(larg, larg) * 1.6)
					ci.draw_polyline_colors(PackedVector2Array([p + Vector2(sg.x * l, 0), p, p + Vector2(0, sg.y * l)]),
						PackedColorArray([Madre.JADE, Madre.PEARL, Madre.GOLD]), maxf(larg * 0.9, 1.5), true)
		"retro":
			ci.draw_texture_rect(tex, caixa, false)
			ci.draw_rect(caixa.grow(larg * 0.5), Color("f8f8f8"), false, larg)
			ci.draw_rect(caixa.grow(larg * 1.5), Color("182848"), false, larg)
		_:
			var raio := lado * Retratos.RAIO_CANTO
			_caixa(Color(0, 0, 0, 0.45), Color(0, 0, 0, 0), 0, raio).draw(ci.get_canvas_item(), Rect2(caixa.position + Vector2(larg, larg * 1.4), caixa.size))
			ci.draw_texture_rect(tex, caixa, false)
			Menu.Desenho.borda_arco(ci, caixa.grow(larg * 0.5), raio + larg * 0.5, larg, 0.0)


## O retrato quadrado `im` em disco (`redondo`) ou com o pé desfeito (`pe`). Direto nos bytes, e só onde a transparência
## muda: numa janela grande ele passa de meio milhão de pixels.
static func _recorte(im: Image, redondo: bool, pe: bool) -> Image:
	im.convert(Image.FORMAT_RGBA8)
	var n := im.get_width()
	var b := im.get_data()
	if redondo:
		var m := n * 0.5
		for y in n:
			var dy := y + 0.5 - m
			var dentro := maxf(m - 0.5, 0.0)
			var meia := sqrt(maxf(dentro * dentro - dy * dy, 0.0))      # até aqui, a partir do meio, nada muda
			var livre := maxi(ceili(m - meia), 0)
			for x in mini(livre + 1, ceili(m)):
				var a := clampf(m - Vector2(x + 0.5 - m, dy).length() + 0.5, 0.0, 1.0)
				for c in ([x, n - 1 - x] if x != n - 1 - x else [x]):
					var i: int = (y * n + c) * 4 + 3
					b[i] = roundi(b[i] * a)
	elif pe:
		for y in range(floori(n * 0.78), n):
			var a := clampf((1.0 - float(y) / n) / 0.22, 0.0, 1.0)
			for i in range(y * n * 4 + 3, (y + 1) * n * 4, 4): b[i] = roundi(b[i] * a)
	return Image.create_from_data(n, n, false, Image.FORMAT_RGBA8, b)


## O retrato pedido pelas páginas do Time Egg (redondo, num mostrador) e da Abalone (inteiro, com o pé desfeito na cena).
var _rostos_tema := {}
func _rosto_tema(ci: CanvasItem, id: int, r: Rect2) -> void:
	var base: Image = personagens._rosto(id)
	var nitidez := Personagens.nitidez(ci)
	var alto := r.size.y * (0.79 if y_egg() else 1.0)
	var lado := roundi(alto * nitidez)
	if base == null or lado < 4: return
	var chave := [tema_visual, id, lado, base.get_instance_id()]
	if not _rostos_tema.has(chave):
		if _rostos_tema.size() > 40: _rostos_tema.clear()
		var im: Image = base.duplicate()
		personagens._ajustar(im, lado, lado)
		_rostos_tema[chave] = ImageTexture.create_from_image(_recorte(im, y_egg(), alto > 120.0))
	if y_egg():
		Egg.mostrador_rosto(ci, _rostos_tema[chave], r)
		return
	ci.draw_texture_rect(_rostos_tema[chave], r, false)


# Ícones do jogo (20–2F), desenho vetorial próprio numa célula 8×8.
func _icone(ci: CanvasItem, r: Dictionary, s: Vector2) -> void:
	var o := Vector2(r["x"], r["y"]) * s
	var c: int = int(r["v1"])
	if menu_rebirth() and c >= 0x60 and c <= 0x76:
		MenuRebirth.opcao(ci, c & 0x0F, o, 9.0 * s.y, c >= 0x70)
		return
	if menu_rebirth() and c >= 0x20 and c <= 0x2F and Icones.conhece(c):   # tipo do item
		Icones.desenhar(ci, c, Rect2(o, Vector2(8, 8) * s), "rebirth_tinta" if MenuRebirth.sobre_prata(_paineis(), r) else "rebirth")
		return
	if menu_rebirth() and c >= 0x5B and c <= 0x5F: # frasco, chave, usar, ordenar, equipar
		MenuRebirth.item(ci, c - 0x5B, o - Vector2.ONE * 0.8 * s.y, 9.6 * s.y, MenuRebirth.sobre_prata(_paineis(), r))
		return
	if menu_rebirth() and c >= 0x7C and c <= 0x7F: # técnica, ajustes, grupo, salvar
		MenuRebirth.item(ci, 5 + c - 0x7C, o - Vector2.ONE * 0.8 * s.y, 9.6 * s.y, false)
		return
	if menu_rebirth() and c >= 0x50 and c <= 0x5A: # atributos, tempo e ouro
		MenuRebirth.atributo(ci, c - 0x50, o, 8.0 * s.y)
		return
	if menu_rebirth() and c >= 0x78 and c <= 0x7B: # elemento do personagem
		MenuRebirth.elemento(ci, c - 0x78, o, 10.0 * s.y)
		return
	if c >= 0xF000:                                # rostos ao lado de uma técnica conjunta (só a luta do Rebirth pede)
		personagens.rostos(ci, c, o, s)
		return
	if c >= 0xE000:                                # um rosto na ponta direita de uma faixa ou linha (só o Rebirth pede)
		var alto := float(c >> 4 & 0xFF)
		if menu_rebirth() and alto >= 128.0:       # rosto redondo: o bit 11 marca, os de baixo dão o lado
			personagens.redondo(ci, c & 7, Rect2(o, Vector2.ONE * (alto - 128.0) * s.y), c & 8 != 0)
			return
		if letra_propria():
			_rosto_tema(ci, c & 7, Rect2(o, Vector2(alto, alto) * s))
			return
		personagens.na_faixa(ci, c & 7, Rect2(o, Vector2(maxf(personagens.FAIXA_LARGURA, alto), alto) * s), c & 8 != 0)
		return
	if c >= 0xD000:                                # a troca de personagem sobre a lista (só a luta do Rebirth pede)
		Combate.troca(ci, personagens, c, o, float(r["w"]), s)
		return
	if c >= 0x100:                                 # personagem em imagem (só o menu do Rebirth pede)
		personagens.desenhar(ci, c & 0x7F, o, float(c >> 8) * s.y)
		return
	# 1.1.0: os ícones-figura dos menus (30–4D) têm desenho próprio em cada interface (icones_interface.gd)
	if c >= Icones.FITA or Icones.conhece(c):
		if Icones.conhece(c):
			Icones.desenhar(ci, c, Rect2(o, Icones.caixa(c) * s), estilo_icones_menu())
			if c >= Icones.FITA:
				icones_novos += 1
		return                       # código desconhecido: nada, nunca um desenho trocado
	# outros ícones do jogo (sem desenho próprio): losango discreto
	if y_egg():
		Egg.losango(ci, o + Vector2(4.0, 4.0) * s, 2.4 * s.y, Egg.AMBAR)
		return
	var P := func(x: float, y: float) -> Vector2: return o + Vector2(x, y) * s
	ci.draw_colored_polygon(PackedVector2Array([P.call(4.0, 1.6), P.call(6.4, 4.0), P.call(4.0, 6.4), P.call(1.6, 4.0)]), Color(AZUL, 0.9))
