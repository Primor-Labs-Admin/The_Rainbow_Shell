extends RefCounted
# Abertura externa e opcional. Não altera os dados nem a sessão do motor.
const Mods = preload("res://mods.gd")
const STALL_MS := 5000
const MAX_PLAY_MS := 15 * 60 * 1000
var active := false
var skipped := false

static func selecionada(mods: Array, choices: Dictionary) -> Dictionary:
	var found := {}
	for m in mods:
		var o: Dictionary = Mods.chosen(m, choices)
		if o["id"] == m["options"][0]["id"] or o["id"] == "desligado" or not o.has("cinematicas"):
			continue
		if not found.is_empty():
			return {"erro":"mais de uma abertura selecionada"}
		var cin = o["cinematicas"]
		var name = cin.get("abertura") if cin is Dictionary and cin.size() == 1 else null
		var dir := ProjectSettings.globalize_path(String(m.get("_dir","")))
		if not Mods.cinematic_name(name) or not Mods.native_root_safe(dir):
			return {"erro":"caminho da abertura inválido"}
		var d := DirAccess.open(dir)
		if d == null or d.is_link(name) or not d.file_exists(name):
			return {"erro":"abertura ausente ou link simbólico"}
		found = {"path":dir.path_join(name)}
	return found

# Confere estrutura Ogg, cabeçalho Theora, dimensões e fim de cada fluxo.
# O decodificador ainda precisa abrir o vídeo; isto não autentica conteúdo.
static func inspecionar(path: String) -> Dictionary:
	var f := FileAccess.open(path, FileAccess.READ)
	if f == null or f.get_length() < 27 or f.get_length() > Mods.PACOTE_MAX_BYTES:
		return {}
	var streams := {}
	var ratio := 0.0
	while f.get_position() < f.get_length():
		var h := f.get_buffer(27)
		if h.size() != 27 or h.slice(0,4).get_string_from_ascii() != "OggS" or h[4] != 0:
			return {}
		var n := int(h[26])
		var laces := f.get_buffer(n)
		if laces.size() != n:
			return {}
		var size := 0
		for l in laces:
			size += l
		if f.get_position() + size > f.get_length():
			return {}
		var serial := h.decode_u32(14)
		var flags := int(h[5])
		if not streams.has(serial):
			if (flags & 2) == 0:
				return {}
			streams[serial] = false
		elif streams[serial]:
			return {}
		var start := f.get_position()
		if (flags & 2) != 0 and size >= 42:
			var b := f.get_buffer(42)
			if b[0] == 0x80 and b.slice(1,7).get_string_from_ascii() == "theora":
				var w := int(b[14])*65536 + int(b[15])*256 + int(b[16])
				var ht := int(b[17])*65536 + int(b[18])*256 + int(b[19])
				if w < 1 or ht < 1 or w > 1920 or ht > 1080 or ratio > 0:
					return {}
				ratio = float(w) / float(ht)
		f.seek(start + size)
		if (flags & 4) != 0:
			streams[serial] = true
	for serial in streams:
		if not streams[serial]:
			return {}
	return {"ratio":ratio} if ratio > 0 else {}

func entrada(event: InputEvent) -> void:
	if not active:
		return
	if event is InputEventKey and event.pressed and not event.echo:
		if event.physical_keycode in [KEY_Z,KEY_X,KEY_ENTER,KEY_KP_ENTER,KEY_ESCAPE] or event.keycode in [KEY_Z,KEY_X,KEY_ENTER,KEY_KP_ENTER,KEY_ESCAPE]:
			skipped = true
	if event is InputEventJoypadButton and event.pressed and event.button_index == JOY_BUTTON_START:
		skipped = true

# Retorna mensagem só quando houve falha; a partida continua pelo chamador.
func tocar(host: Control, mods: Array, choices: Dictionary, music: int) -> String:
	var selected := selecionada(mods, choices)
	if selected.is_empty():
		return ""
	if selected.has("erro"):
		return "Cinemática ignorada: " + String(selected["erro"])
	var info := inspecionar(selected["path"])
	if info.is_empty():
		return "Cinemática ignorada: Ogg Theora inválido, incompleto ou fora dos limites."
	var layer := CanvasLayer.new()
	layer.layer = 100
	host.add_child(layer)
	var black := ColorRect.new()
	black.color = Color.BLACK
	layer.add_child(black)
	black.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	var aspect := AspectRatioContainer.new()
	aspect.ratio = info["ratio"]
	black.add_child(aspect)
	aspect.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	var player := VideoStreamPlayer.new()
	player.expand = true
	player.volume = clampf(float(music) / 100.0, 0.0, 1.0)
	aspect.add_child(player)
	var stream := VideoStreamTheora.new()
	stream.file = selected["path"]
	player.stream = stream
	active = true
	skipped = false
	player.play()
	var start := Time.get_ticks_msec()
	var last := start
	var pos := 0.0
	var error := ""
	while not skipped and player.is_playing():
		await host.get_tree().process_frame
		var now := Time.get_ticks_msec()
		if player.stream_position > pos:
			pos = player.stream_position
			last = now
		if now - last > STALL_MS or now - start > MAX_PLAY_MS:
			error = "Cinemática interrompida: limite de reprodução ou sem progresso."
			break
	if not skipped and pos <= 0.0 and error.is_empty():
		error = "Cinemática ignorada: não foi possível reproduzir o vídeo."
	player.stop()
	layer.queue_free()
	active = false
	return error
