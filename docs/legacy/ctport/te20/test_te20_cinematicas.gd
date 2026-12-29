extends SceneTree
const Cinematicas = preload("res://cinematicas.gd")
const Mods = preload("res://mods.gd")
var checks := 0
var failures := 0

func ck(ok: bool, label: String) -> void:
	checks += 1
	if not ok:
		failures += 1
		printerr("FAIL: " + label)

func _initialize() -> void:
	call_deferred("run")

func mod_for(dir: String, file: String) -> Array:
	return [{"id":"intro","_dir":dir,"options":[{"id":"desligado","patches":[]},{"id":"ligado","patches":[],"cinematicas":{"abertura":file}}]}]

func run() -> void:
	var fixtures := OS.get_environment("TRS_TE20_FIXTURES")
	var dir := fixtures.path_join("mod")
	var on := {"intro":"ligado"}
	ck(not fixtures.is_empty(), "fixtures")
	ck(Mods.pacote_conferir(fixtures.path_join("valid.trsmod"))["ok"], "pacote válido")
	for name in ["loose","missing","empty","escape","nested","link","mp4","exe"]:
		ck(not Mods.pacote_conferir(fixtures.path_join(name+".trsmod"))["ok"], "recusar "+name)
	for name in ["256x224.ogv","1920x1080.ogv"]:
		ck(not Cinematicas.inspecionar(dir.path_join(name)).is_empty(), "Theora "+name)
	for name in ["empty.ogv","truncated.ogv","fake.ogv","absent.ogv"]:
		ck(Cinematicas.inspecionar(dir.path_join(name)).is_empty(), "recusar "+name)
	ck(Cinematicas.selecionada([],on).is_empty(), "sem módulo")
	ck(Cinematicas.selecionada(mod_for(dir,"256x224.ogv"),{}).is_empty(), "desligado")
	ck(Cinematicas.selecionada(mod_for(dir,"256x224.ogv"),on).has("path"), "ligado")
	for name in ["../bad.ogv","link.ogv","absent.ogv","/abs.ogv"]:
		ck(Cinematicas.selecionada(mod_for(dir,name),on).has("erro"), "caminho "+name)
	var host := Control.new()
	root.add_child(host)
	host.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	var player := Cinematicas.new()
	ck((await player.tocar(host,mod_for(dir,"fake.ogv"),on,100)).begins_with("Cinemática ignorada"), "fallback formato")
	ck((await player.tocar(host,mod_for(dir,"256x224.ogv"),{},100)).is_empty() and not player.active, "fallback desligado")
	# Reprodução/skip requer saída gráfica; headless prova estrutura e seleção.
	if DisplayServer.get_name() != "headless":
		for name in ["256x224.ogv","1920x1080.ogv"]:
			var start := Time.get_ticks_msec()
			var warning := await player.tocar(host,mod_for(dir,name),on,50)
			ck(warning.is_empty() and Time.get_ticks_msec()-start >= 1500, "reprodução "+name)
		for code in [KEY_Z,KEY_X,KEY_ENTER,KEY_ESCAPE,JOY_BUTTON_START]:
			var evt: InputEvent
			if code == JOY_BUTTON_START:
				var p := InputEventJoypadButton.new()
				p.button_index = code
				p.pressed = true
				evt = p
			else:
				var k := InputEventKey.new()
				k.physical_keycode = code
				k.pressed = true
				evt = k
			var elapsed := [0]
			create_timer(0.25).timeout.connect(func():
				elapsed[0] = Time.get_ticks_msec()
				player.entrada(evt))
			var warning := await player.tocar(host,mod_for(dir,"256x224.ogv"),on,50)
			ck(warning.is_empty() and player.skipped and elapsed[0] > 0 and Time.get_ticks_msec()-elapsed[0] < 1000, "pular "+str(code))
	print("%d checks, %d failures" % [checks,failures])
	quit(0 if checks > 0 and failures == 0 else 1)
