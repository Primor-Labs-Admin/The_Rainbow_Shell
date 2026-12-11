extends SceneTree
func _initialize():
	call_deferred("run")
func run():
	if not OS.get_environment("TRS_DADOS").begins_with("/tmp/") or FileAccess.file_exists("res://branding/capivara-eletrica-dark.png"):
		quit(2)
		return
	var h=load("res://launcher.tscn").instantiate()
	root.add_child(h)
	await process_frame
	if not h.menu.na_casa or h.menu.estudio_logo.texture!=null:
		quit(1)
		return
	print("DEV05.12 branding missing PNG: text credit fallback, 1 check passed")
	quit(0)
