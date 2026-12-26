extends SceneTree
const Music = preload("res://menu_music.gd")
const Language = preload("res://interface_language.gd")

func _initialize() -> void:
	call_deferred("_run")

func _run() -> void:
	var failures := 0
	var song := Music.make_stream()
	if song == null:
		printerr("FAIL: WAV could not be loaded")
		quit(1)
		return
	if song.loop_mode != AudioStreamWAV.LOOP_FORWARD or song.loop_begin != 0 or song.loop_end != Music.FRAMES or not is_equal_approx(song.get_length(),16.0):
		failures += 1
	var player := Music.new()
	root.add_child(player)
	player.sync(false)
	if player.playing or player.attempted: failures += 1
	player.sync(true)
	if player.stream == null or not player.playing: failures += 1
	var first_stream := player.stream
	player.sync(true)
	if not player.playing or player.stream != first_stream: failures += 1
	player.sync(false)
	if player.playing: failures += 1
	player.sync(true)
	if not player.playing or player.stream != first_stream: failures += 1
	player.sync(false)
	var egg := Music.make_egg_stream()
	if egg == null or not egg.loop or absf(egg.get_length()-80.0) > 0.05: failures += 1
	player.aplicar_tema("timeegg")
	player.sync(true)
	if not player.playing or not (player.stream is AudioStreamOggVorbis): failures += 1
	player.aplicar_tema("madreperola")
	player.sync(true)
	if not player.playing or not (player.stream is AudioStreamWAV): failures += 1
	player.aplicar_tema("retro")
	player.sync(true)
	if player.tema_visual != "abalone" or not player.playing or player.stream != first_stream: failures += 1
	player.sync(false)
	Language.apply("en")
	if String(TranslationServer.translate("Música do menu Time Egg")) != "Time Egg menu music": failures += 1
	if String(TranslationServer.translate("Música do menu Abalone")) != "Abalone menu music": failures += 1
	Language.apply("pt")
	if String(TranslationServer.translate("Música do menu Abalone")) != "Música do menu Abalone": failures += 1
	await create_timer(0.35).timeout
	player.queue_free()
	await create_timer(0.25).timeout
	print("Abalone menu music: ", failures, " failures")
	quit(0 if failures == 0 else 1)
