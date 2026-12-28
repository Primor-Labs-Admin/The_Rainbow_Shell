extends SceneTree
# Isolated synthetic host regression. No ROM, game process, or real save writes.
const Temas=preload("res://temas.gd")
const Madre=preload("res://madreperola/design.gd")
var failures:=0
var checks:=0
func ck(ok: bool, label_: String) -> void:
	checks+=1
	if not ok:
		failures+=1
		printerr("FAIL: "+label_)
func _initialize() -> void:
	call_deferred("run")
func panel_color(n: Control) -> Color:
	return (n.get_theme_stylebox("panel") as StyleBoxFlat).bg_color
func run() -> void:
	var d:=OS.get_environment("TRS_DADOS")
	if not d.begins_with("/tmp/trs-menu-") or FileAccess.file_exists(d.path_join("interface-tema.json")):
		quit(2);return
	var h=load("res://launcher_nativo.gd").new()
	root.add_child(h)
	await process_frame
	ck(h.tema_visual=="abalone","default Abalone")
	# Exercise the actual launcher/home menu using a synthetic release result.
	# No network, browser, game data or user preferences are involved.
	ck(h.menu._casa_count()==3 and not h.menu.casa_nos[3]["caixa"].visible,"no update: original home")
	h.release_updates.installed="1.0.9"
	h._menu_ativar("update_check")
	ck(h.release_updates.state=="unavailable" and h.menu._casa_count()==3,"offline check leaves home usable")
	var update_fixture: Dictionary = {"tag_name":"v1.0.10","draft":false,"prerelease":false,"assets":[{"name":h.ReleaseUpdates.LINUX_ASSET,"state":"uploaded"}]}
	var response: Dictionary = h.ReleaseUpdates.inspect_release(update_fixture,"1.0.9","Linux")
	h.release_updates.latest=response.latest
	h.release_updates.download_url=response.url
	h.release_updates.state=response.state
	h.release_updates.changed.emit()
	ck(h.menu._casa_count()==4 and h.menu.casa_nos[3]["caixa"].visible,"available update: home action")
	h.menu.casa_cursor=2
	h.menu.acao("down")
	ck(h.menu.casa_cursor==3 and h.menu.casa_desc.text.contains("1.0.10"),"update action reachable by controller")
	var about: Array = h._menu_linhas("sobre")
	ck(about.any(func(row): return row.id=="update_download" and row.tipo=="acao"),"About download action")
	h.release_updates.download_url=""
	h.release_updates.state="current"
	h.release_updates.changed.emit()
	ck(h.menu._casa_count()==3 and h.menu.casa_cursor==0 and not h.menu.casa_nos[3]["caixa"].visible,"update disappears safely")

	var pause_base:=panel_color(h.start_pause_panel)
	h._menu_mudar("tema_visual",1)
	ck(h.tema_visual=="madreperola","selector switches")
	ck(h.converter.tema_visual==h.tema_visual and h.menu.tema_visual==h.tema_visual and h.ui_abalone.tema_visual==h.tema_visual and h.battle_hud.tema_visual==h.tema_visual,"launcher TUI1 TBH1 propagation")
	ck(panel_color(h.start_pause_panel)==Color(h.Menu.CL_FUNDO,0.97) and h.start_pause_veu.get_meta("start_madre",false),"pause panel and veil")
	h._embed_confirm_exit(false)
	var exit_dialog=h.embed_dialog
	ck(exit_dialog!=null,"actual exit opens")
	if exit_dialog==null:
		quit(1);return
	ck(panel_color(exit_dialog.painel)==Color(h.Menu.CL_FUNDO,0.97),"exit panel")
	ck(exit_dialog.botoes[0].get_theme_color("font_color")==h.Menu.CL_TEXTO,"exit selected focus")
	exit_dialog.escolher(1)
	h._menu_mudar("tema_visual",-1)
	ck(panel_color(exit_dialog.painel)==pause_base and exit_dialog.foco==1,"live reversal retains focus")
	ck(panel_color(h.start_pause_panel)==pause_base,"reversible panels")
	h._menu_mudar("tema_visual",1)
	ck(panel_color(exit_dialog.painel)==Color(h.Menu.CL_FUNDO,0.97) and exit_dialog.foco==1,"second live switch")
	h._menu_mudar("tema_visual",1)
	ck(h.tema_visual=="timeegg" and h.ui_abalone.tema_visual=="timeegg" and h.ui_abalone.y_egg() and not h.ui_abalone.madre_ativa() and h.battle_hud.egg,"Time Egg has its own windows in the game")
	h._menu_mudar("tema_visual",1)
	ck(h.tema_visual=="rebirth" and h.menu.tema_visual=="rebirth" and h.ui_abalone.tema_visual=="rebirth" and h.battle_hud.tema_visual=="rebirth","Rebirth propagation")
	ck(panel_color(exit_dialog.painel)==Temas.Rebirth.OBSIDIAN and exit_dialog.foco==1,"Rebirth live panel")
	h._tema_carregar()
	ck(h.tema_visual=="rebirth","Rebirth persisted")
	h._menu_mudar("tema_visual",-1)
	h._menu_mudar("tema_visual",-1)
	ck(panel_color(exit_dialog.painel)==Color(h.Menu.CL_FUNDO,0.97),"back to Madrepérola")
	exit_dialog.canceled.emit()
	ck(h.embed_dialog==null,"cancel preserved")
	var modal=h._modal_novo()
	modal.title="Teste"
	modal.adicionar_botao("Extra 1","1")
	modal.adicionar_botao("Extra 2","2")
	modal.popup_centered()
	ck(panel_color(modal.painel)==Color(h.Menu.CL_FUNDO,0.97) and modal.botoes.size()==4,"generic modal and dynamic buttons")
	for button in modal.botoes:
		ck(button.get_meta("start_madre",false),"dynamic button inherits theme")
	h.acess_escala=125
	h._acess_aplicar()
	ck(modal.botoes[0].get_theme_font_size("font_size")==28,"live text scale")
	h._captura_avisar("Teste de captura")
	ck(panel_color(h.captura_aviso)==Color(h.Menu.CL_FUNDO,0.97),"capture notice")
	h._menu_mudar("tema_visual",-1)
	ck(panel_color(h.captura_aviso)==pause_base and not modal.get_meta("start_madre",true),"notice and modal restore")
	h._modal_fechar(modal)
	h._tema_carregar()
	ck(h.tema_visual=="abalone","persisted selection")
	# Exercise the same selector and private session file used by the real motor.
	var session:=d.path_join("theme-session")
	ck(DirAccess.make_dir_absolute(session)==OK,"isolated session")
	h.converter.embedded=true
	h.converter.session_dir=session
	h._menu_mudar("tema_visual",1)
	ck(FileAccess.get_file_as_string(session.path_join("ui-theme"))=="TRST1M","publish live Madrepérola")
	h._menu_mudar("tema_visual",1)
	ck(FileAccess.get_file_as_string(session.path_join("ui-theme"))=="TRST1E","publish live Time Egg")
	h._menu_mudar("tema_visual",-1)
	h._menu_mudar("tema_visual",-1)
	ck(FileAccess.get_file_as_string(session.path_join("ui-theme"))=="TRST1A","publish live Abalone")
	ck(not FileAccess.file_exists(session.path_join("ui-theme.tmp")),"no partial record")
	h.size=Vector2(2388,1000)
	h._janela_publicar_sessao()
	ck(FileAccess.get_file_as_string(session.path_join("ui-janela"))=="TRSJ1%04d" % roundi(h.DisplayPrefs.aperture(h.size,h.display_prefs.ratio).size.aspect()*1000.0),"publish the window shape")
	h.converter.fechar_sessao()
	ck(not DirAccess.dir_exists_absolute(session),"session theme cleanup")
	# Time Egg: a pausa veste a paleta índigo/âmbar, não a do Abalone. (Do Abalone para trás: Rebirth e depois Time Egg.)
	h._menu_mudar("tema_visual",-1)
	h._menu_mudar("tema_visual",-1)
	ck(h.tema_visual=="timeegg","selector reaches Time Egg")
	h._start_pause_aplicar_tema()
	ck(panel_color(h.start_pause_panel)==h.Menu.EGG_NOITE and h.start_pause_veu.get_meta("start_egg",false) and h.start_pause_buttons[0].get_meta("start_egg",false),"pause panel Time Egg")
	h._menu_mudar("tema_visual",1)
	h._menu_mudar("tema_visual",1)
	h._start_pause_aplicar_tema()
	ck(panel_color(h.start_pause_panel)==pause_base and not h.start_pause_veu.get_meta("start_egg",true),"Time Egg pause restores")
	h.queue_free()
	await process_frame
	print("GLOBAL_UI: ",checks," checks, ",failures," failures")
	quit(0 if failures==0 else 1)
