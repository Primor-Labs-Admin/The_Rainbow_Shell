extends SceneTree
# Run with Godot --headless --path abalone/project -s test_game_mode.gd.
func _initialize() -> void:
	call_deferred("run")

func run() -> void:
	var host = load("res://launcher_nativo.gd").new()
	var failures: Array[String] = []
	if host.game_mode != "rainbow_shell": failures.append("migration default")
	host.choices = {"test_mod":"on"}
	host.native_voxel = true
	host.converter.mmpx = true
	host.converter.cursor_segue = true
	host._menu_mudar("game_mode",1)
	if host.game_mode != "original" or not host._effective_original(): failures.append("original selection")
	if host.choices.get("test_mod") != "on": failures.append("profile lost")
	# 21/12: the selector lives only in Geral (first real row, after its group title); every other settings tab explains
	# that the features are off and where to turn them back on.
	for tab in ["geral","opcoes","visual","interface","audio","combate","acessibilidade"]:
		var rows: Array = host._menu_linhas(tab).filter(func(row): return row.tipo != "secao")
		if tab == "geral":
			if rows.is_empty() or rows[0].id != "game_mode": failures.append("missing selector " + tab)
		elif rows.is_empty() or rows[0].id != "mode_disabled" or rows[0].tipo != "info" or rows.any(func(row): return row.id=="game_mode"): failures.append("missing disabled status " + tab)
		if rows.any(func(row): return row.id.begins_with("mod:") or row.id in ["native_voxel","vozes","idioma","native_depth","widescreen","cursor_segue"]): failures.append("mod editable " + tab)
	host._menu_mudar("native_voxel",1)
	if not host.native_voxel: failures.append("profile mutated")
	var env: Dictionary = host.converter.native_visual_env(true,false,{})
	if env["CT_TE_MMPX"]!="0" or env["CT_TE_NATIVE_VOXEL"]!="0" or env["CT_TE_NATIVE_WIDE"]!="": failures.append("classic native effects")
	host._menu_mudar("game_mode",1)
	if host._effective_original() or not host._effective_original(true) or host.choices.get("test_mod")!="on" or not host.native_voxel: failures.append("rainbow restore")
	# Test the real preference writer and a fresh host reader, not the user's profile.
	var scratch := ProjectSettings.globalize_path("user://game-mode-test-"+str(Time.get_ticks_usec())).simplify_path()
	if DirAccess.make_dir_recursive_absolute(scratch) != OK:
		failures.append("scratch directory")
	else:
		host.root = scratch
		host.native_voxel = false
		host.converter.mmpx = false
		host._menu_mudar("game_mode",1)
		var fresh = load("res://launcher_nativo.gd").new()
		fresh.root = scratch
		fresh._load_choices()
		if fresh.game_mode!="original": failures.append("original persistence")
		fresh._menu_mudar("game_mode",1)
		host._load_choices()
		if host.game_mode!="rainbow_shell": failures.append("rainbow persistence")
		fresh.free()
		DirAccess.remove_absolute(scratch.path_join(".choices.json"))
		DirAccess.remove_absolute(scratch)
	host.free()
	print("GAME_MODE: ", failures)
	quit(0 if failures.is_empty() else 1)
