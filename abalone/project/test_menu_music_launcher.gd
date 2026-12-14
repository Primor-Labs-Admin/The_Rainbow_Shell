extends SceneTree
# Real launcher + synthetic busy/session state. No ROM, motor, or user saves.
# Run with a display (Xvfb also works), --audio-driver Dummy for CI.
var checks := 0
var failures := 0
func ck(ok: bool, label: String) -> void:
	checks += 1
	if not ok:
		failures += 1
		printerr("FAIL: " + label)

func _initialize() -> void:
	call_deferred("_run")

func _run() -> void:
	var project_dir := ProjectSettings.globalize_path("res://").simplify_path()
	var inbox := project_dir.path_join("../../mods").simplify_path()
	var data_dir := OS.get_environment("TRS_DADOS").simplify_path()
	if DisplayServer.get_name() == "headless" or OS.get_name() != "Linux" or not project_dir.begins_with("/tmp/trs-menu-") or not data_dir.begins_with("/tmp/trs-menu-") or DirAccess.dir_exists_absolute(inbox) or FileAccess.file_exists(inbox):
		printerr("Require Linux display, fresh /tmp/trs-menu-*/abalone/project copy and isolated TRS_DADOS")
		quit(2)
		return
	var host = load("res://launcher_nativo.gd").new()
	root.add_child(host)
	await process_frame
	await process_frame
	ck(host.menu_music_enabled, "default enabled")
	ck(host.menu_music.playing, "visible menu plays")
	await create_timer(0.3).timeout
	ck(host.menu_music.get_playback_position() > 0.0, "audio mixer advances")
	host.menu_music.seek(15.7)
	await create_timer(0.75).timeout
	ck(host.menu_music.playing and host.menu_music.get_playback_position() < 2.0, "audio mixer wraps at loop end")
	for mode in ["rainbow_shell", "original"]:
		host.game_mode = mode
		var rows: Array = host._menu_linhas("audio")
		ck(rows.filter(func(r): return r.id == "menu_music").size() == 1, "one option in " + mode)
		host._menu_mudar("menu_music", 1)
		ck(not host.menu_music_enabled and not host.menu_music.playing, "toggle off " + mode)
		var fresh = load("res://launcher_nativo.gd").new()
		fresh.root = host.root
		fresh._load_choices()
		ck(not fresh.menu_music_enabled, "persist off " + mode)
		host._menu_mudar("menu_music", 1)
		fresh._load_choices()
		ck(fresh.menu_music_enabled and host.menu_music.playing, "persist on " + mode)
		fresh.free()
	host.menu.hide()
	host._sync_menu_music()
	ck(not host.menu_music.playing, "hidden menu silent")
	host.menu.show()
	host._sync_menu_music()
	ck(host.menu_music.playing, "menu returns")
	host.preparing = true
	host._sync_menu_music()
	ck(not host.menu_music.playing, "preparation silent")
	host.preparing = false
	host.converting = true
	host._sync_menu_music()
	ck(not host.menu_music.playing, "conversion silent")
	host.converting = false
	var pid := OS.create_process("/bin/sleep", ["30"])
	ck(pid > 0 and OS.is_process_running(pid), "synthetic child alive")
	host.converter.pid_jogo = pid
	host._sync_menu_music()
	ck(not host.menu_music.playing, "running game silent even with menu visible")
	host._menu_mudar("menu_music", 1)
	ck(host.menu_music_enabled, "no preference mutation in active game")
	host.converter.pid_jogo = -1
	if pid > 0: OS.kill(pid)
	host._sync_menu_music()
	ck(host.menu_music.playing, "game ended music returns")
	host._menu_mudar("menu_music", 1)
	host._sync_menu_music()
	ck(not host.menu_music.playing, "disabled remains silent")
	await create_timer(0.35).timeout
	host.queue_free()
	await create_timer(0.25).timeout
	print("MENU_MUSIC_LAUNCHER: ", checks, " checks, ", failures, " failures")
	quit(0 if failures == 0 else 1)
