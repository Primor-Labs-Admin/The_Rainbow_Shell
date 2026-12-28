extends RefCounted
## Mapa-múndi do tema Rebirth: o motor manda o mapa sem as nuvens e, junto, um plano (TAF2 com a marca 1) que diz onde há
## nuvem, água e quanta luz há no chão. O filtro da imagem (filtros_video.gd) desenha com ele nuvens macias, a sombra delas,
## o brilho da água e uma luz suave no terreno, na resolução da tela. Os pixels do mapa continuam os do jogo.
const PARAMETROS := 32
const COM_AGUA := [0, 1, 3, 4, 6]      # mundos cujo fundo é mar (não o céu de Zeal nem o futuro)

static var _textura: ImageTexture
static var _deriva := Vector2.ZERO     # o vento, sem os degraus de um pixel do jogo
static var _ultima := Vector2.ZERO
static var _tem := false
static var _guardado := []            # o último plano, para um material novo (troca de filtro com o jogo em pausa)

static var _sorteio: ImageTexture
## 256 x 256 números sorteados entre 0 e 1, sempre os mesmos: a matéria das nuvens e do brilho da água.
static func tabela_ruido() -> ImageTexture:
	if _sorteio == null:
		var v := PackedFloat32Array()
		v.resize(65536)
		for i in range(65536):
			var a := fposmod((i & 255) * 0.1031, 1.0)
			var b := fposmod((i >> 8) * 0.1031, 1.0)
			var d := a * (b + 33.33) + b * (a + 33.33) + a * (a + 33.33)
			v[i] = fposmod((a + b + 2.0 * d) * (a + d), 1.0)
		var img := Image.create_from_data(256, 256, false, Image.FORMAT_RF, v.to_byte_array())
		img.convert(Image.FORMAT_RH)
		_sorteio = ImageTexture.create_from_image(img)
	return _sorteio

static func bytes(w: int, h: int) -> int: return w * h * 4 + PARAMETROS

## Entrega o plano ao material do quadro; um plano vazio ou de versão desconhecida desliga o efeito.
static func aplicar(m: Material, w: int, h: int, plano: PackedByteArray) -> void:
	if not m is ShaderMaterial: return
	var mat := m as ShaderMaterial
	if plano.size() != bytes(w, h) or plano[w * h * 4] != 1:
		mat.set_shader_parameter("mundo", false)
		_tem = false
		_guardado = []
		return
	_guardado = [w, h, plano]
	var p := plano.slice(w * h * 4)
	var img := Image.create_from_data(w, h, false, Image.FORMAT_RGBA8, plano.slice(0, w * h * 4))
	if _textura == null or _textura.get_size() != Vector2(w, h): _textura = ImageTexture.create_from_image(img)
	else: _textura.update(img)
	var mapa := Vector2(p.decode_u16(8), p.decode_u16(10))
	var nuvem := Vector2(p.decode_u16(12), p.decode_u16(14))
	mat.set_shader_parameter("mundo", true)
	mat.set_shader_parameter("sorteio", tabela_ruido())
	mat.set_shader_parameter("camada", _textura)
	mat.set_shader_parameter("meia", p[1] == 1)
	mat.set_shader_parameter("claridade", float(mini(p[2], 15)) / 15.0)
	mat.set_shader_parameter("agua", 1.0 if int(p[3]) in COM_AGUA else 0.0)
	mat.set_shader_parameter("cor_nuvem", Vector3(p[4], p[5], p[6]) / 255.0)
	mat.set_shader_parameter("lugar_mapa", mapa)
	mat.set_shader_parameter("lugar_nuvem", nuvem)
	mat.set_shader_parameter("folga", suavizar(nuvem - mapa))

## Repõe o último plano num material recém-criado.
static func repor(m: Material) -> void:
	if not _guardado.is_empty(): aplicar(m, _guardado[0], _guardado[1], _guardado[2])

## As nuvens andam um pixel do jogo de cada vez; a diferença até a posição média é devolvida para o filtro compensar.
static func suavizar(deriva: Vector2) -> Vector2:
	var salto := deriva - _ultima
	_ultima = deriva
	if not _tem or salto.length() > 4.0:       # outro lugar, ou o contador deu a volta
		_tem = true
		_deriva = deriva
		return Vector2.ZERO
	_deriva = _deriva.lerp(deriva, 0.08)
	return (_deriva - deriva).clamp(Vector2(-3, -3), Vector2(3, 3))
