extends SceneTree
## Wall-clock launcher frame intervals, not simulation FPS.
var rows: Array[Dictionary] = []
func _initialize() -> void:
	_run.call_deferred()
func percentile(a: Array[float],p: float) -> float:
	return a[clampi(ceili(p*a.size())-1,0,a.size()-1)]
func _run() -> void:
	var data := OS.get_environment("TRS_DADOS").simplify_path()
	var path := ProjectSettings.globalize_path("res://").simplify_path()
	var out := OS.get_environment("MADRE_PERF")
	if DisplayServer.get_name()=="headless" or not data.begins_with("/tmp/trs-madre-") or not path.begins_with("/tmp/trs-madre-") or out.is_empty():
		quit(2)
		return
	create_timer(240.0).timeout.connect(func(): quit(3))
	DirAccess.make_dir_recursive_absolute(data)
	var f := FileAccess.open(data.path_join("video.json"),FileAccess.WRITE)
	f.store_string('{"versao":1,"mode":"window","ratio":"auto","vsync":false}')
	f.close()
	var host = load("res://launcher.tscn").instantiate()
	root.add_child(host)
	await process_frame
	await process_frame
	Engine.max_fps=0
	DisplayServer.window_set_vsync_mode(DisplayServer.VSYNC_DISABLED)
	var menu = host.menu
	# Exclude music startup and disk writes from timed samples.
	host.menu_music.stop()
	host.menu_music.volume_db=-80
	for dims in [Vector2i(960,720),Vector2i(1280,720),Vector2i(1280,800),Vector2i(1680,720)]:
		root.size=dims
		await process_frame
		for reduced in [false,true]:
			menu.aplicar_acessibilidade(reduced,1.0)
			for page in ["home","settings"]:
				if page=="home":
					menu.abrir_inicio()
				else:
					menu.ir_aba("opcoes")
					menu.acao("accept")
				for repeat in 2:
					var order := ["abalone","madreperola"] if repeat==0 else ["madreperola","abalone"]
					for theme_id in order:
						menu.aplicar_tema(theme_id)
						for n in 12:
							await RenderingServer.frame_post_draw
						var samples: Array[float]=[]
						var t:=Time.get_ticks_usec()
						for n in 45:
							await RenderingServer.frame_post_draw
							var now:=Time.get_ticks_usec()
							samples.append(float(now-t)/1000.0)
							t=now
						samples.sort()
						var row:={"width":dims.x,"height":dims.y,"reduced":reduced,"page":page,"repeat":repeat,"theme":theme_id,"n":samples.size(),"median_ms":percentile(samples,0.5),"p95_ms":percentile(samples,0.95),"max_ms":samples.back()}
						rows.append(row)
						print("MADRE_PERF ",JSON.stringify(row))
	var report := {"engine":Engine.get_version_info(),"renderer":RenderingServer.get_video_adapter_name(),"os":OS.get_name(),"cpu":OS.get_processor_name(),"logical_cpus":OS.get_processor_count(),"method":"45 consecutive frame_post_draw intervals; 12 warmup frames; reversed order; uncapped; software OpenGL; no gameplay","rows":rows}
	var file:=FileAccess.open(out,FileAccess.WRITE)
	file.store_string(JSON.stringify(report,"\t"))
	file.close()
	host.menu_music.stop()
	await create_timer(0.35).timeout
	host.queue_free()
	await create_timer(0.25).timeout
	quit(0 if rows.size()==64 else 4)
