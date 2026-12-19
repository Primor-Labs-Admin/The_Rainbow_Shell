extends SceneTree
# 1.1.2: a verified bundled package updates the modules of an earlier verified bundled version (choices kept).
var checks:=0
var failures:=0
func ck(ok:bool, label:String):
	checks+=1
	if not ok: failures+=1;printerr("FAIL: "+label)
func _initialize(): call_deferred("run")
func run():
	var d:=OS.get_environment("TRS_DADOS")
	if not d.begins_with("/tmp/trs-upd-"): quit(2);return
	var h=load("res://launcher.tscn").instantiate();root.add_child(h);await process_frame
	ck(h.packages.size()==4,"first run imported the four old packages")
	var old_rec:String=h._source_receipt("voz_crono")
	ck(old_rec!="" and old_rec!=h.PLAY_BUNDLED["Vozes.trsmod"],"voices are the OLD version")
	ck(h._source_receipt("orquestra")==old_rec,"orchestra from the old package")
	h.choices["voz_crono"]=h.mods.filter(func(m):return m["id"]=="voz_crono")[0]["options"][1]["id"]
	h._save_choices();var saved=h.choices.duplicate()
	# the newer package arrives in the same folder (what unzipping over the old folder does)
	var newdir:=OS.get_environment("TRS_NOVOS")
	for f in ["Vozes.trsmod","Idioma.trsmod"]:
		DirAccess.copy_absolute(newdir.path_join(f),h.inbox.path_join(f))
	h._scan_inbox()
	h._play_update()
	ck(h._source_receipt("voz_crono")==h.PLAY_BUNDLED["Vozes.trsmod"],"voices updated to the bundled one")
	ck(h._source_receipt("orquestra")==h.PLAY_BUNDLED["Vozes.trsmod"],"orchestra updated")
	print("saved=",saved.get("voz_crono"),"now=",h.choices.get("voz_crono")); ck(h.choices.get("voz_crono","")==saved["voz_crono"],"choice kept")
	h._scan_inbox()
	ck(h.inbox_entries.filter(func(e):return e["state"]=="Conflito").is_empty(),"no Conflito left")
	# a module that is not from a known bundled package is never replaced
	var f:=FileAccess.open(h.root.path_join("voz_crono").path_join(".trs-source-sha256"),FileAccess.WRITE);f.store_string("deadbeef");f.close()
	h._play_update()
	ck(h._source_receipt("voz_crono")=="deadbeef","unknown receipt untouched")
	print("checks=",checks," failures=",failures)
	quit(1 if failures>0 else 0)
