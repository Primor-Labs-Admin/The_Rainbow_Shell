extends SceneTree
# 21/12 — menu do Rainbow Shell reorganizado: uma aba por assunto, títulos de grupo dentro das abas, nomes mais claros.
# Confere, nas duas interfaces (Abalone e Madrepérola) e nos dois idiomas:
#   - a ordem das abas e os ids antigos (idioma, teclado, gamepad) ainda abrem a aba nova certa;
#   - nenhuma opção de antes sumiu e cada uma mora em uma aba só;
#   - títulos de grupo não recebem o cursor;
#   - em inglês nenhum nome, valor ou descrição do menu fica em português.
# Com tela (Xvfb) e TRS_TEST_CAPTURE_DIR, grava uma captura de cada aba por tema e idioma.
#   Godot --path <cópia em /tmp/trs-menuorg-…> --script res://test_menu_organizado.gd   (TRS_DADOS=/tmp/trs-menuorg-… nova)
const Language = preload("res://interface_language.gd")
var checks := 0
var failures := 0

func _initialize() -> void:
	_run.call_deferred()

func ck(ok: bool, msg: String) -> void:
	checks += 1
	if not ok:
		failures += 1
		printerr("FAIL: " + msg)

const ORDEM := ["jogar","geral","opcoes","visual","interface","combate","audio","controles","acessibilidade","estados","rom","sobre"]
const AJUSTES := ["geral","opcoes","visual","interface","combate","audio","controles","acessibilidade","estados","rom","sobre"]
# Onde cada opção mora agora (uma aba só).
const CASA_DA_OPCAO := {
	"game_mode":"geral","recommended":"geral","tema_visual":"geral","interface_language":"geral","nomes_originais":"geral","crono_falante":"geral",
	"display_mode":"opcoes","display_ratio":"opcoes","display_vsync":"opcoes","display_pular":"opcoes","video_style":"opcoes","video_crop":"opcoes",
	"ui_abalone":"interface","texto_veloc":"interface","menu_batalha":"interface","map_history":"interface","minimapa":"interface",
	"mapa_hd":"visual",
	"cursor_segue":"combate","ataque_auto":"combate","barra_inimigo":"combate","balanceamento":"combate",
	"vozes":"audio","menu_music":"audio","gain:music":"audio","gain:effects":"audio","gain:voice":"audio",
	"ctrl_dispositivo":"controles","ctrl_restaurar":"controles","ctrl:a":"controles",
	"acess_efeitos":"acessibilidade","acess_texto":"acessibilidade",
	"open_save_folder":"estados","auto_checkpoint":"estados","quick_checkpoint":"estados",
	"instalar_todos":"rom","importar_mod":"rom","update_check":"sobre",
}
# Nomes próprios e números que não se traduzem.
const SEM_TRADUCAO := ["The Rainbow Shell","DEV09","Abalone","Madrepérola","Rainbow Shell","English","Português (Brasil)","Select","LB","RB","F10","F12","Start","Botão L","Botão R"]

func _portugues(t: String) -> bool:
	if t.is_empty() or t in SEM_TRADUCAO: return false
	if t.is_valid_float() or t.ends_with("%") or t.ends_with("x") and t.trim_suffix("x").is_valid_int(): return false
	if t.length() <= 3 or (t.contains(":") and t.replace(":","").is_valid_int()): return false
	# Teclas e caminhos de pasta aparecem como estão.
	if t.begins_with("/") or t.contains("/tmp/") or t.contains("\\"): return false
	return Language.compose(t) == t and Language.EN.has(t) == false

func _run() -> void:
	var data := OS.get_environment("TRS_DADOS").simplify_path()
	var project := ProjectSettings.globalize_path("res://").simplify_path()
	if not data.begins_with("/tmp/trs-menuorg-") or DirAccess.dir_exists_absolute(data) or not project.begins_with("/tmp/trs-menuorg-"):
		printerr("Requer cópia do projeto e TRS_DADOS novos em /tmp/trs-menuorg-")
		quit(2)
		return
	var h = load("res://launcher.tscn").instantiate()
	root.add_child(h)
	await process_frame
	var m = h.menu
	# ---- ordem das abas e ids antigos --------------------------------------------------------------------------------
	ck(m.ABAS.map(func(a): return a.id) == ORDEM, "ordem das abas: %s" % str(m.ABAS.map(func(a): return a.id)))
	var ultima: Control = m.abas_nos[m.ABAS.size()-1].caixa
	ck(ultima.position.y + ultima.custom_minimum_size.y <= 604, "a última aba termina acima de ‹ Início (y=%d)" % int(ultima.position.y + ultima.custom_minimum_size.y))
	m.ir_aba("idioma"); ck(m.ABAS[m.aba].id == "geral", "id antigo idioma abre Geral")
	m.ir_aba("gamepad"); ck(m.ABAS[m.aba].id == "controles" and h.ctrl_dispositivo == 1, "id antigo gamepad abre Controles no controle")
	m.ir_aba("teclado"); ck(m.ABAS[m.aba].id == "controles" and h.ctrl_dispositivo == 0, "id antigo teclado abre Controles no teclado")
	var antes: int = h.ctrl_dispositivo
	h._menu_mudar("ctrl_dispositivo", 1)
	ck(h.ctrl_dispositivo != antes and h._menu_linhas("controles")[0].valor == ("Controle" if h.ctrl_dispositivo == 1 else "Teclado"), "Configurar troca teclado/controle na mesma aba")
	h._menu_mudar("ctrl_dispositivo", 1)
	# ---- cada opção em uma aba só, nada perdido ----------------------------------------------------------------------
	var onde := {}
	for tab in AJUSTES:
		var rows: Array = h._menu_linhas(tab)
		ck(not rows.is_empty(), "aba %s com linhas" % tab)
		for r in rows:
			if r.id in ["info","secao","pagina"]: continue
			if onde.has(r.id) and onde[r.id] != tab: ck(false, "%s aparece em %s e em %s" % [r.id, onde[r.id], tab])
			onde[r.id] = tab
	for id in CASA_DA_OPCAO:
		ck(onde.get(id, "") == CASA_DA_OPCAO[id], "%s em %s (achado em '%s')" % [id, CASA_DA_OPCAO[id], onde.get(id, "")])
	ck(onde.get("native_wide", onde.get("widescreen", "")) == "visual", "tela ampla em Efeitos visuais")
	ck(not onde.has("native_depth") and not onde.has("native_voxel") and not onde.has("video_scale"), "recursos pesados removidos (2.5D, voxel, resolução interna)")
	ck(onde.get("retratos_info", "interface") == "interface", "retratos em Interface")
	# ---- títulos de grupo ------------------------------------------------------------------------------------------
	m.ir_aba("estados")
	var secoes := 0
	for i in m.linhas.size():
		if m.linhas[i].tipo == "secao":
			secoes += 1
			ck(not m._selecionavel(i), "título de grupo não recebe o cursor")
	ck(secoes >= 3, "Salvamentos dividido em grupos")
	ck(m.cursor >= 0 and m.linhas[m.cursor].tipo != "secao", "cursor começa numa opção, não num título")
	# ---- inglês completo -------------------------------------------------------------------------------------------
	Language.apply("en")
	for a in m.ABAS:
		ck(String(TranslationServer.translate(a.nome)) != a.nome or a.nome in ["Interface","Mods"], "aba em inglês: " + a.nome)
		ck(String(TranslationServer.translate(a.desc)) != a.desc, "descrição da aba em inglês: " + a.desc)
	Language.apply("pt")
	var pt_rows := {}
	for tab in AJUSTES:
		pt_rows[tab] = h._menu_linhas(tab)
	Language.apply("en")
	for tab in AJUSTES:
		for r in pt_rows[tab]:
			for k in (["nome","desc"] if tab == "controles" else ["nome","valor","desc"]):   # valor em Controles = nome da tecla
				var t := String(r.get(k, ""))
				if _portugues(t): ck(false, "%s/%s sem inglês: %s" % [tab, k, t])
	Language.apply("pt")
	# ---- capturas (só com tela) ----------------------------------------------------------------------------------------
	var dir := OS.get_environment("TRS_TEST_CAPTURE_DIR")
	if DisplayServer.get_name() != "headless" and not dir.is_empty():
		DirAccess.make_dir_recursive_absolute(dir)
		get_root().size = Vector2i(1280, 720)
		for tema in ["abalone","madreperola","timeegg"]:
			m.aplicar_tema(tema)
			for lingua in ["pt","en"]:
				Language.apply(lingua)
				for tab in AJUSTES:
					m.ir_aba(tab)
					m.foco_abas = false
					m.atualizar()
					for i in 4:
						await process_frame
					await RenderingServer.frame_post_draw
					root.get_texture().get_image().save_png(dir.path_join("%s-%s-%02d-%s.png" % [tema, lingua, ORDEM.find(tab), tab]))
		Language.apply("pt")
		m.aplicar_tema("abalone")
	print("MENU_ORGANIZADO: %d checks, %d failures" % [checks, failures])
	quit(0 if failures == 0 else 1)
