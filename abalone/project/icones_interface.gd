extends RefCounted
## 1.1.0 — ícones próprios das interfaces novas dentro do jogo (docs/TUI1.md, "Arte própria das interfaces").
##
## O motor, com TRS_UI_ICONES=1, deixa de pintar no quadro os ícones-figura da interface original (os seis comandos do
## menu principal, os dez ajustes, as caixas de marcar e as pontas da régua de velocidade) e manda um registro de ícone
## com um código de 30 a 4D. Este arquivo desenha cada código com a cara de cada interface:
##   abalone      traço fino no arco turquesa → azul → magenta; o comando escolhido ganha uma pastilha com a borda no arco;
##   madreperola  medalhão: escuro com traço pérola; o comando escolhido vira pérola com aro de ouro e traço escuro;
##   retro        azulejo de pixels (grade de 16), para a terceira interface.
## Desenhos próprios (caminhos escritos para este projeto): nenhum pixel do jogo. Um código desconhecido = nada
## desenhado aqui (quem chama cai no losango de sempre).
const ESTILOS: Array[String] = ["abalone", "madreperola", "retro", "madreperola_claro", "timeegg"]
const FITA := 0x30          # +0 personagem, +1 itens, +2 técnicas, +3 ajustes, +4 troca, +5 salvar, +7 equipar
const FITA_SEL := 0x38      # os mesmos, escolhidos
const FITA_N := 8           # 1.1.5: +7 = Equipar (o escudo), usado na lista do menu do Y
const EQUIPAR := 0x37
const GRUPO := 0x4E         # 1.1.5: três cabeças, o comando Grupo da lista do menu do Y
const GRUPO_SEL := 0x4F
const AJUSTE := 0x40        # +0..9: som, modo de batalha, cursor do menu, cursor da batalha, cursor de técnica/item,
                            #        velocidade, cor da janela, barra de batalha, controle, ajuda das técnicas
const CAIXA := 0x4A
const CAIXA_ON := 0x4B
const VELOZ := 0x4C         # pontas da régua de velocidade (caixa 16×8)
const LENTO := 0x4D
const LANC := 0x60          # 1.1.5: ícones do lançador (jogar, mods, tela, controles, estado, sair, rom): 60–66
const LIMITE_CACHE := 256

## Cada desenho: "d" = traço principal, "d2" = traço de realce (opcional), numa prancheta de 24×24 (24×12 nas pontas).
const GLIFOS := {
	0x30: {"d": "M8 8 A4 4 0 1 0 16 8 A4 4 0 1 0 8 8 Z M4.5 20.5 C4.5 15.5 8 14 12 14 C16 14 19.5 15.5 19.5 20.5"},
	0x31: {"d": "M9 3.5 H15 L14 7.5 C18.5 9.5 20 13.5 19 17.5 C18.2 20.5 15 20.8 12 20.8 C9 20.8 5.8 20.5 5 17.5 C4 13.5 5.5 9.5 10 7.5 Z",
		"d2": "M9.6 7.6 H14.4 M12 11.5 V16.5 M9.5 14 H14.5"},
	0x32: {"d": "M11 2.5 L12.9 9.1 L19.5 11 L12.9 12.9 L11 19.5 L9.1 12.9 L2.5 11 L9.1 9.1 Z",
		"d2": "M18.5 15 L19.4 17.6 L22 18.5 L19.4 19.4 L18.5 22 L17.6 19.4 L15 18.5 L17.6 17.6 Z"},
	0x33: {"d": "@engrenagem", "d2": "M9.4 12 A2.6 2.6 0 1 0 14.6 12 A2.6 2.6 0 1 0 9.4 12 Z"},
	0x34: {"d": "M4 8.5 H19 M15.5 5 L19 8.5 L15.5 12", "d2": "M20 15.5 H5 M8.5 12 L5 15.5 L8.5 19"},
	0x35: {"d": "M20.5 3 C14 3.8 8.5 8 6.2 15.2 L5.2 18.8 L8.8 17.8 C16 15.5 20 10 20.5 3 Z M5.2 18.8 L3 21",
		"d2": "M9.5 12.2 L13.2 13.4 M11 21 H21"},
	0x37: {"d": "M12 2.6 L19.8 5.4 V11.4 C19.8 16.3 16.5 19.7 12 21.4 C7.5 19.7 4.2 16.3 4.2 11.4 V5.4 Z",
		"d2": "M12 16.2 V8.6 M8.7 11.8 L12 8.4 L15.3 11.8"},
	0x4E: {"d": "M9.2 8 A2.8 2.8 0 1 0 14.8 8 A2.8 2.8 0 1 0 9.2 8 Z M7.2 19.8 C7.2 15.6 9.2 14 12 14 C14.8 14 16.8 15.6 16.8 19.8",
		"d2": "M3.4 10.2 A2 2 0 1 0 7.4 10.2 A2 2 0 1 0 3.4 10.2 Z M2 18.8 C2 16 3.3 14.8 5.2 14.8 M16.6 10.2 A2 2 0 1 0 20.6 10.2 A2 2 0 1 0 16.6 10.2 Z M22 18.8 C22 16 20.7 14.8 18.8 14.8"},
	# 1.1.5 — ícones de tipo de item/equipamento (20–29, 2F), numa caixa de 8×8 do jogo
	0x20: {"d": "M19.5 4.5 L9 15 M7 13 L11 17 M8.2 15.8 L5 19", "d2": "M3.8 19.8 A1.1 1.1 0 1 0 5.9 21 A1.1 1.1 0 1 0 3.8 19.8 Z"},
	0x21: {"d": "M6.5 3.5 C16.5 6.5 16.5 17.5 6.5 20.5", "d2": "M6.5 3.5 V20.5 M6.5 12 H20 M17 9 L20 12 L17 15"},
	0x22: {"d": "M3.5 8 H19 V12 H11.5 L10.3 17.5 H6.8 L8 12 H3.5 Z", "d2": "M19 10 H21.5"},
	0x23: {"d": "M3.5 8.5 H14 V15.5 H3.5 Z M14 10 H20 V14 H14", "d2": "M7 8.5 V15.5 M10.4 8.5 V15.5"},
	0x24: {"d": "M19.5 4.5 C14 7 10 11 7.5 16.5", "d2": "M5 14.5 L9.5 19 M6.2 17.8 L3.5 20.5"},
	0x25: {"d": "M6 9 H17 C19 9 19.5 11 19.5 13 V17 H7.5 C6 17 5 15.5 5 14 Z", "d2": "M9 9 V12.5 M12 9 V12.5 M15 9 V12.5"},
	0x26: {"d": "M8 21 L14 4", "d2": "M14 4 C9 3 5 6 4.5 11 C7 8 10 7.5 13.5 8.5"},
	0x27: {"d": "M4.5 17.5 V12 C4.5 7.5 8 4.5 12 4.5 C16 4.5 19.5 7.5 19.5 12 V17.5 Z", "d2": "M12 4.5 V9 M8.5 12.5 H15.5"},
	0x28: {"d": "M7.5 4 L4 7 L6 10.5 L7.5 10 V20 H16.5 V10 L18 10.5 L20 7 L16.5 4 C15.5 6 8.5 6 7.5 4 Z", "d2": "M12 10.5 V16.5"},
	0x29: {"d": "M6.5 15 A5.5 5.5 0 1 0 17.5 15 A5.5 5.5 0 1 0 6.5 15 Z", "d2": "M12 9.5 L9.5 6.5 L10.5 3.8 H13.5 L14.5 6.5 Z"},
	0x2F: {"d": "M12 3 L14.2 9.8 L21 12 L14.2 14.2 L12 21 L9.8 14.2 L3 12 L9.8 9.8 Z"},
	# 1.1.5 — ícones do lançador (60–66): peças soltas, sem medalhão; ativo = escolhido
	0x60: {"d": "M8 4.5 L19 12 L8 19.5 Z"},
	0x61: {"d": "M12 3 L20 7.5 V16.5 L12 21 L4 16.5 V7.5 Z", "d2": "M4 7.5 L12 12 L20 7.5 M12 12 V21"},
	0x62: {"d": "M3.5 5 H20.5 V16 H3.5 Z", "d2": "M8.5 20 H15.5 M12 16 V20"},
	0x63: {"d": "M3 6.5 H21 A0 0 0 0 1 21 6.5 V17.5 H3 Z", "d2": "M7.5 9.5 V14.5 M5 12 H10 M15.5 11 A0.9 0.9 0 1 0 17.3 11 A0.9 0.9 0 1 0 15.5 11 Z M17.8 13.5 A0.9 0.9 0 1 0 19.6 13.5 A0.9 0.9 0 1 0 17.8 13.5 Z"},
	0x64: {"d": "M4.5 4 H17 L20 7 V20 H4.5 Z", "d2": "M8 4 V9 H15 V4 M8 20 V14 H16 V20"},
	0x65: {"d": "M10 4 H5 V20 H10", "d2": "M10 12 H20 M16.5 8.5 L20 12 L16.5 15.5"},
	0x66: {"d": "M6 3.5 H18 V20.5 H6 Z", "d2": "M9 6.5 H15 V11 H9 Z M9.5 16.5 V19 M12 16.5 V19 M14.5 16.5 V19"},
	0x40: {"d": "M3.5 9.5 H7.5 L12.5 5.5 V18.5 L7.5 14.5 H3.5 Z",
		"d2": "M15.5 9 C17 10.6 17 13.4 15.5 15 M18 6.2 C21.2 9.4 21.2 14.6 18 17.8"},
	0x41: {"d": "M6 3 H18 M6 21 H18 M7.5 3 C7.5 8 10 10 12 12 C14 14 16.5 16 16.5 21 M16.5 3 C16.5 8 14 10 12 12 C10 14 7.5 16 7.5 21",
		"d2": "M10 18.5 H14 M12 13.5 V16"},
	0x42: {"d": "M3 7.5 L9 12 L3 16.5 Z", "d2": "M12.5 7 H21 M12.5 12 H21 M12.5 17 H18"},
	0x43: {"d": "M3 7.5 L9 12 L3 16.5 Z", "d2": "M12 19.5 L20.5 6 M17.5 4.5 L21.5 4.5 L21.5 8.5 M11.5 14.5 L15.5 18.5"},
	0x44: {"d": "M3 7.5 L9 12 L3 16.5 Z", "d2": "M16.5 5 L18 10.2 L22.5 11.8 L18 13.4 L16.5 18.6 L15 13.4 L10.5 11.8 L15 10.2 Z"},
	0x45: {"d": "M4 6 L10 12 L4 18 M12 6 L18 12 L12 18", "d2": "M20.5 5 V19"},
	0x46: {"d": "M3 5 H21 V19 H3 Z M3 9 H21",
		"d2": "M6.2 14 A1.3 1.3 0 1 0 8.8 14 A1.3 1.3 0 1 0 6.2 14 Z M10.7 14 A1.3 1.3 0 1 0 13.3 14 A1.3 1.3 0 1 0 10.7 14 Z M15.2 14 A1.3 1.3 0 1 0 17.8 14 A1.3 1.3 0 1 0 15.2 14 Z"},
	0x47: {"d": "M6.5 8 H17.5 A4 4 0 0 1 17.5 16 H6.5 A4 4 0 0 1 6.5 8 Z", "d2": "M6.8 12 H13.5"},
	0x48: {"d": "M7 7.5 H17 C20 7.5 21.5 10.5 21.5 13.5 C21.5 16 20.5 17.5 19 17.5 C17.5 17.5 16.5 15.5 15 14.5 H9 C7.5 15.5 6.5 17.5 5 17.5 C3.5 17.5 2.5 16 2.5 13.5 C2.5 10.5 4 7.5 7 7.5 Z",
		"d2": "M7.2 9.8 V12.8 M5.7 11.3 H8.7 M15.3 10.6 A0.9 0.9 0 1 0 17.1 10.6 A0.9 0.9 0 1 0 15.3 10.6 Z M17.6 12.6 A0.9 0.9 0 1 0 19.4 12.6 A0.9 0.9 0 1 0 17.6 12.6 Z"},
	0x49: {"d": "M3 12 A9 9 0 1 0 21 12 A9 9 0 1 0 3 12 Z",
		"d2": "M9.3 9.6 C9.3 6.6 14.7 6.6 14.7 9.9 C14.7 12 12 12 12 14.4 M11.4 17.4 A0.6 0.6 0 1 0 12.6 17.4 A0.6 0.6 0 1 0 11.4 17.4 Z"},
	0x4A: {"d": "M8 5.5 H16 A2.5 2.5 0 0 1 18.5 8 V16 A2.5 2.5 0 0 1 16 18.5 H8 A2.5 2.5 0 0 1 5.5 16 V8 A2.5 2.5 0 0 1 8 5.5 Z"},
	0x4B: {"d": "M8 5.5 H16 A2.5 2.5 0 0 1 18.5 8 V16 A2.5 2.5 0 0 1 16 18.5 H8 A2.5 2.5 0 0 1 5.5 16 V8 A2.5 2.5 0 0 1 8 5.5 Z",
		"d2": "M8.3 12.3 L11 15.2 L16 8.8"},
	0x4C: {"d": "M5 2 L9.5 6 L5 10 M11 2 L15.5 6 L11 10", "d2": "M17 2 L21.5 6 L17 10", "alto": 12},
	0x4D: {"d": "M10.5 2 L15 6 L10.5 10", "d2": "M5.5 6 H7", "alto": 12},
}

static var _cache: Dictionary = {}
static var _engrenagem := ""


## Arte pronta que vem no pacote (res://molduras/<nome>.png) ou na pasta do jogador (user://molduras/<nome>.png, que
## troca a do pacote). Lida como bytes, sem importar no editor. null = sem arquivo: quem chama usa o desenho de sempre.
static var _arte_cache := {}
static func arte(nome: String) -> Texture2D:
	if _arte_cache.has(nome):
		return _arte_cache[nome]
	var tex: Texture2D = null
	for raiz in ["user://", "res://"]:
		var f: String = raiz + "molduras/" + nome + ".png"
		if tex == null and FileAccess.file_exists(f):
			var im := Image.new()
			if im.load_png_from_buffer(FileAccess.get_file_as_bytes(f)) == OK:
				im.generate_mipmaps()
				tex = ImageTexture.create_from_image(im)
	_arte_cache[nome] = tex
	return tex


## O código tem desenho próprio aqui?
static func conhece(codigo: int) -> bool:
	return GLIFOS.has(_base(codigo))


## A caixa do código, em pixels do jogo (16×16; as pontas da régua, 16×8).
static func caixa(codigo: int) -> Vector2:
	if codigo < FITA:
		return Vector2(8, 8)           # ícones de tipo de item (20–2F)
	return Vector2(16, 8) if codigo == VELOZ or codigo == LENTO else Vector2(16, 16)


static func escolhido(codigo: int) -> bool:
	return (codigo >= FITA_SEL and codigo < FITA_SEL + FITA_N) or codigo == GRUPO_SEL


static func _base(codigo: int) -> int:
	if codigo == GRUPO_SEL:
		return GRUPO
	return codigo - 8 if escolhido(codigo) else codigo


## Desenha o ícone `codigo` na caixa `r` (pixels da tela) com a cara de `estilo`. false = código desconhecido.
static func desenhar(ci: CanvasItem, codigo: int, r: Rect2, estilo: String, ativo: bool = false) -> bool:
	if estilo == "madreperola_claro" and _base(codigo) == FITA + 3:    # Ajustes: a engrenagem de latão (arte do Alysson)
		var eng := arte("engrenagem")
		if eng != null:
			var l := minf(r.size.x, r.size.y)
			ci.draw_texture_rect(eng, Rect2(r.position + (r.size - Vector2(l, l)) * 0.5, Vector2(l, l)), false)
			return true
	var tex := textura(codigo, estilo, int(round(r.size.y)), int(round(r.size.x)), ativo)
	if tex == null:
		return false
	ci.draw_texture_rect(tex, r, false)
	return true


## A textura do ícone na altura pedida (px), guardada por (código, estilo, tamanho).
static func textura(codigo: int, estilo: String, alto_px: int, largo_px: int = 0, ativo: bool = false) -> Texture2D:
	if not GLIFOS.has(_base(codigo)):
		return null
	if estilo not in ESTILOS:
		estilo = "abalone"
	var g: Dictionary = GLIFOS[_base(codigo)]
	var alto := clampi(alto_px, 8, 256)
	var largo := clampi(largo_px, 8, 512) if largo_px > 0 else int(round(alto * 24.0 / int(g.get("alto", 24))))
	var chave := "%d:%s:%d:%d:%d" % [codigo, estilo, largo, alto, int(ativo)]
	if _cache.has(chave):
		return _cache[chave]
	var im := imagem(codigo, estilo, alto, largo, ativo)
	if im == null:
		return null
	var tex := ImageTexture.create_from_image(im)
	if _cache.size() >= LIMITE_CACHE:
		_cache.clear()
	_cache[chave] = tex
	return tex


## A imagem do ícone (sem cache): `alto` px de altura; `largo` 0 = proporção do desenho. null = código desconhecido.
static func imagem(codigo: int, estilo: String, alto_px: int, largo_px: int = 0, ativo: bool = false) -> Image:
	var b := _base(codigo)
	if not GLIFOS.has(b):
		return null
	if estilo not in ESTILOS:
		estilo = "abalone"
	var g: Dictionary = GLIFOS[b]
	var alto := clampi(alto_px, 8, 256)
	var largo := clampi(largo_px, 8, 512) if largo_px > 0 else int(round(alto * 24.0 / int(g.get("alto", 24))))
	if codigo >= LANC:
		return _solto(g, estilo, largo, alto, ativo)
	return _retro(codigo, g, largo, alto) if estilo == "retro" else _vetor(codigo, g, estilo, largo, alto)


static func _caminho(d: String) -> String:
	if d != "@engrenagem":
		return d
	if _engrenagem.is_empty():
		# roda dentada de oito dentes, centro (12, 12): raio 9 nos dentes, 6,7 entre eles
		var pts: Array[String] = []
		for k in 8:
			var a := k * TAU / 8.0
			for par in [[-0.20, 6.7], [-0.11, 9.0], [0.11, 9.0], [0.20, 6.7]]:
				var ang: float = a + float(par[0])
				pts.append("%.2f %.2f" % [12.0 + cos(ang) * float(par[1]), 12.0 + sin(ang) * float(par[1])])
		_engrenagem = "M" + " L".join(pts) + " Z"
	return _engrenagem


static func _svg(largo: int, alto: int, vb_alto: int, corpo: String) -> Image:
	var svg := '<svg xmlns="http://www.w3.org/2000/svg" width="%d" height="%d" viewBox="0 0 24 %d">%s</svg>' % [largo, alto, vb_alto, corpo]
	var im := Image.new()
	if im.load_svg_from_string(svg) != OK:
		return null
	return im


static func _traco(d: String, cor: String, larg: float, opacidade: float = 1.0, preenche: String = "none", op_preenche: float = 0.0) -> String:
	if d.is_empty():
		return ""
	return '<path d="%s" fill="%s" fill-opacity="%.2f" stroke="%s" stroke-opacity="%.2f" stroke-width="%.2f" stroke-linecap="round" stroke-linejoin="round"/>' % [_caminho(d), preenche, op_preenche, cor, opacidade, larg]


static func _fita(codigo: int) -> bool:
	return (codigo >= FITA and codigo < FITA + FITA_N) or codigo == GRUPO


static func _pequeno_cod(codigo: int) -> bool:
	return codigo == CAIXA or codigo == CAIXA_ON


# Vetor liso no tamanho da tela, uma cara por interface:
#   abalone           traço no arco turquesa → azul → magenta com um véu de cor por dentro; escolhido = pastilha escura de borda em arco;
#   madreperola       medalhão escuro de traço pérola (painéis escuros); escolhido = pérola com aro de ouro;
#   madreperola_claro traço bronze com véu de pergaminho e realce jade, sobre o creme do menu do Y; escolhido = medalhão pérola com aro de ouro;
#   timeegg           traço âmbar com realce lilás sobre a noite índigo; escolhido = placa âmbar com traço índigo.
static func _vetor(codigo: int, g: Dictionary, estilo: String, largo: int, alto: int) -> Image:
	var vb_alto := int(g.get("alto", 24))
	var sel := escolhido(codigo)
	var d := String(g["d"])
	var d2 := String(g.get("d2", ""))
	var fita := _fita(codigo) or sel
	var item := codigo < FITA
	var pequeno := vb_alto != 24 or _pequeno_cod(codigo) or item
	var corpo := ""
	var cx := '<g transform="translate(12 12) scale(%s) translate(-12 -12)">'
	match estilo:
		"madreperola":
			if not pequeno:
				corpo += '<defs><radialGradient id="p" cx="9" cy="7.5" r="17" gradientUnits="userSpaceOnUse"><stop offset="0" stop-color="#FBF7EE"/><stop offset="0.55" stop-color="#E6DFD1"/><stop offset="1" stop-color="#A9B3C1"/></radialGradient></defs>'
				if sel:
					corpo += '<circle cx="12" cy="12" r="11.3" fill="none" stroke="#60B5AB" stroke-width="0.9"/>'
					corpo += '<circle cx="12" cy="12" r="9.9" fill="url(#p)" stroke="#D4B77C" stroke-width="1.3"/>'
				else:
					corpo += '<circle cx="12" cy="12" r="10.2" fill="#202F42" fill-opacity="0.92" stroke="#9C784B" stroke-width="1.1"/>'
				corpo += (cx % "0.64") + _traco(d, "#10151E" if sel else "#E6DFD1", 2.3) + _traco(d2, "#5E4F8A" if sel else "#D4B77C", 2.3) + '</g>'
			else:
				corpo += _traco(d, "#A9B3C1" if vb_alto != 24 else "#E6DFD1", 2.0 if item else 1.7) + _traco(d2, "#D4B77C", 2.1 if codigo == CAIXA_ON or item else 1.7)
		"madreperola_claro":
			if not pequeno:
				corpo += '<defs><radialGradient id="p" cx="9" cy="7" r="17" gradientUnits="userSpaceOnUse"><stop offset="0" stop-color="#FFFDF7"/><stop offset="0.6" stop-color="#EFE4CC"/><stop offset="1" stop-color="#C9B88F"/></radialGradient></defs>'
				if sel:
					corpo += '<circle cx="12" cy="12" r="11.3" fill="none" stroke="#4F9C92" stroke-width="0.9"/>'
					corpo += '<circle cx="12" cy="12" r="9.9" fill="url(#p)" stroke="#B88A33" stroke-width="1.4"/>'
					corpo += (cx % "0.62") + _traco(d, "#5A3A12", 2.3, 1.0, "#B88A33", 0.18) + _traco(d2, "#2F7F76", 2.3) + '</g>'
				else:
					corpo += (cx % "0.84") + _traco(d, "#8A5A1C", 1.9, 1.0, "#D9BE7E", 0.4) + _traco(d2, "#2F7F76", 1.9) + '</g>'
			else:
				var gr := 2.1 if item else 1.6
				corpo += _traco(d, "#8A5A1C", gr, 1.0, "#D9BE7E" if item else "none", 0.4 if item else 0.0) + _traco(d2, "#2F7F76", 2.1 if codigo == CAIXA_ON else gr)
		"timeegg":
			if not pequeno:
				if sel:
					corpo += '<rect x="1" y="1" width="22" height="22" rx="6" fill="#F0B84A" stroke="#FFD98A" stroke-width="1.1"/>'
					corpo += (cx % "0.78") + _traco(d, "#0A0D24", 2.2) + _traco(d2, "#261B4E", 2.2) + '</g>'
				else:
					corpo += (cx % "0.84") + _traco(d, "#F0B84A", 1.9, 1.0, "#F0B84A", 0.16) + _traco(d2, "#C6C2E2", 1.9) + '</g>'
			else:
				if item:
					corpo += _traco(d, "#F0B84A", 2.0, 1.0, "#F0B84A", 0.16) + _traco(d2, "#C6C2E2", 2.0)
				else:
					corpo += _traco(d, "#C6C2E2", 1.6) + _traco(d2, "#F0B84A", 2.1 if codigo == CAIXA_ON else 1.6)
		_:
			corpo += '<defs><linearGradient id="g" x1="2" y1="3" x2="22" y2="%d" gradientUnits="userSpaceOnUse"><stop offset="0" stop-color="#53d5b6"/><stop offset="0.5" stop-color="#79bfe8"/><stop offset="1" stop-color="#e595c5"/></linearGradient></defs>' % (vb_alto - 3)
			if sel:
				corpo += '<rect x="1" y="1" width="22" height="22" rx="6" fill="#10352f" fill-opacity="0.9" stroke="url(#g)" stroke-width="1.3"/>'
				corpo += (cx % "0.8") + _traco(d, "url(#g)", 2.2) + _traco(d2, "#e4c58b", 2.2) + '</g>'
			elif fita:
				corpo += (cx % "0.84") + _traco(d, "#b9d8d6", 1.9, 0.95, "#79bfe8", 0.12) + _traco(d2, "#b9d8d6", 1.9, 0.95) + '</g>'
			elif _pequeno_cod(codigo):
				corpo += _traco(d, "#b9d8d6", 1.5, 0.85) + _traco(d2, "url(#g)", 2.4)
			elif item:
				corpo += _traco(d, "url(#g)", 2.1, 1.0, "#79bfe8", 0.14) + _traco(d2, "#e4c58b", 2.1)
			else:
				corpo += _traco(d, "url(#g)", 1.8) + _traco(d2, "#e4c58b", 1.8)
	return _svg(largo, alto, vb_alto, corpo)


# Ícones do lançador: peças soltas (sem medalhão). `ativo` = a aba/comando escolhido.
static func _solto(g: Dictionary, estilo: String, largo: int, alto: int, ativo: bool) -> Image:
	var d := String(g["d"])
	var d2 := String(g.get("d2", ""))
	var corpo := ""
	match estilo:
		"madreperola_claro", "madreperola":
			corpo = _traco(d, "#7A5320" if ativo else "#8A5A1C", 1.9, 1.0 if ativo else 0.8, "#D9BE7E", 0.45 if ativo else 0.2) + _traco(d2, "#2F7F76", 1.9, 1.0 if ativo else 0.8)
		"timeegg":
			corpo = _traco(d, "#F0B84A" if ativo else "#C6C2E2", 1.9, 1.0, "#F0B84A" if ativo else "none", 0.18 if ativo else 0.0) + _traco(d2, "#C6C2E2" if ativo else "#8FA6EA", 1.9)
		_:
			corpo = '<defs><linearGradient id="g" x1="2" y1="3" x2="22" y2="21" gradientUnits="userSpaceOnUse"><stop offset="0" stop-color="#53d5b6"/><stop offset="0.5" stop-color="#79bfe8"/><stop offset="1" stop-color="#e595c5"/></linearGradient></defs>'
			if ativo:
				corpo += _traco(d, "url(#g)", 1.9, 1.0, "#53d5b6", 0.14) + _traco(d2, "#e4c58b", 1.9)
			else:
				corpo += _traco(d, "#9fb8d8", 1.8, 0.9) + _traco(d2, "#9fb8d8", 1.8, 0.9)
	return _svg(largo, alto, 24, corpo)


# Retro: o mesmo desenho numa grade de 16 (ou 16×8), sem meio-tom, num azulejo azul de borda clara.
static func _retro(codigo: int, g: Dictionary, largo: int, alto: int) -> Image:
	var vb_alto := int(g.get("alto", 24))
	var gw := 16
	var gh := 16 if vb_alto == 24 else 8
	var sel := escolhido(codigo)
	var azulejo := vb_alto == 24 and codigo != CAIXA and codigo != CAIXA_ON
	var m1 := _svg(gw * 4, gh * 4, vb_alto, _traco(String(g["d"]), "#ffffff", 1.7))
	var m2 := _svg(gw * 4, gh * 4, vb_alto, _traco(String(g.get("d2", "")), "#ffffff", 1.7)) if g.has("d2") else null
	if m1 == null:
		return null
	var im := Image.create(gw, gh, false, Image.FORMAT_RGBA8)
	var fundo := Color("2848a8") if sel else Color("182848")
	var borda := Color("f8c030") if sel else Color("f8f8f8")
	var tinta := Color("ffffff") if sel else Color("f8e8b0")
	var realce := Color("f8c030") if not sel else Color("f8e8b0")
	for y in gh:
		for x in gw:
			var c := Color(0, 0, 0, 0)
			if azulejo:
				var canto := (x == 0 or x == gw - 1) and (y == 0 or y == gh - 1)
				var na_borda := x == 0 or y == 0 or x == gw - 1 or y == gh - 1
				c = Color(0, 0, 0, 0) if canto else (borda if na_borda else fundo)
			if not azulejo or (x > 0 and y > 0 and x < gw - 1 and y < gh - 1):
				if _coberto(m2, x, y): c = realce
				elif _coberto(m1, x, y): c = tinta
			im.set_pixel(x, y, c)
	im.resize(maxi(largo, gw), maxi(alto, gh), Image.INTERPOLATE_NEAREST)
	return im


# A célula (x, y) da grade tem tinta? (média da cobertura das 4×4 amostras da máscara)
static func _coberto(mascara: Image, x: int, y: int) -> bool:
	if mascara == null:
		return false
	var soma := 0.0
	for j in 4:
		for i in 4:
			soma += mascara.get_pixel(x * 4 + i, y * 4 + j).a
	return soma >= 4.5
