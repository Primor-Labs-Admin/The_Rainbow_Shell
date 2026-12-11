extends SceneTree
# DEV08: the confirmation dialogs answer the player's keyboard A/B (Z/X by default) through
# Godot's real input routing (root viewport -> focused embedded dialog), not by calling _input.
# Negative control: a dialog without the routing ignores Z, which is the reported
# "Sair da partida falhou" behaviour.
var checks:=0
var failures:=0
func ck(ok:bool, label:String):
	checks+=1
	if not ok: failures+=1;printerr("FAIL: "+label)
func _initialize(): call_deferred("run")
func key(code:int, pressed:=true)->InputEventKey:
	var e:=InputEventKey.new();e.pressed=pressed;e.physical_keycode=code;e.keycode=code;return e
func send(code:int) -> void:
	root.push_input(key(code,true));await process_frame
	root.push_input(key(code,false));await process_frame
func dialog(h, routed: bool) -> Dictionary:
	var d:=ConfirmationDialog.new()
	var got:={"ok":0,"cancel":0,"d":d}
	h.add_child(d)
	if routed: h._dialogo_controles(d)
	d.confirmed.connect(func(): got["ok"]+=1)
	d.canceled.connect(func(): got["cancel"]+=1)
	d.popup_centered()
	await process_frame;await process_frame
	return got
func run():
	var d:=OS.get_environment("TRS_DADOS")
	if not d.begins_with("/tmp/trs08-"): quit(2);return
	var h=load("res://launcher.tscn").instantiate();root.add_child(h);await process_frame
	ck(h.embed_keys.is_empty() or h.embed_keys.has("a"),"bindings table shape")
	# negative control: Godot's own dialog does not know the game's A key
	var neg:Dictionary=await dialog(h,false)
	await send(KEY_Z)
	ck(neg["ok"]==0,"control: unrouted dialog ignores Z (the reported bug)")
	neg["d"].queue_free();await process_frame
	# A = Z confirms once
	var a:Dictionary=await dialog(h,true)
	ck(h.embed_keys.has("a") and KEY_Z in h.embed_keys["a"],"default A is Z")
	await send(KEY_Z)
	ck(a["ok"]==1 and a["cancel"]==0,"Z confirms exactly once")
	ck(not a["d"].visible,"dialog closed after Z")
	a["d"].queue_free();await process_frame
	# B = X cancels
	var b:Dictionary=await dialog(h,true)
	ck(b["d"].cancel_button_text=="Cancelar","cancel label in Portuguese")
	await send(KEY_X)
	ck(b["cancel"]==1 and b["ok"]==0,"X cancels exactly once")
	b["d"].queue_free();await process_frame
	# Enter stays native (focused OK button), never twice
	var e:Dictionary=await dialog(h,true)
	e["d"].get_ok_button().grab_focus();await process_frame
	await send(KEY_ENTER)
	ck(e["ok"]==1,"Enter confirms once (native ui_accept)")
	e["d"].queue_free();await process_frame
	print("DEV08 dialog routing: %d checks, %d failures" % [checks,failures])
	quit(1 if failures>0 else 0)
