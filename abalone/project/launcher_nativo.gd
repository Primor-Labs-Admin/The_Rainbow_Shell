extends Control
# Native-only Abalone host. No legacy CtCore, ROM patcher or built-in mod catalog.
const Menu = preload("res://menu.gd")
const ReleaseUpdates = preload("res://release_updates.gd")
var release_updates: ReleaseUpdates
const TEMA_ARQUIVO := "interface-tema.json"
var tema_visual := "abalone"
const MenuMusic = preload("res://menu_music.gd")
const InterfaceLanguage = preload("res://interface_language.gd")
const Mods = preload("res://mods.gd")
const Bridge = preload("res://mods_nativo.gd")
const AudioMapa = preload("res://mods_audio.gd")  # mapas de voz aceitos (diálogo e uníssono das duplas e triplas)
const Converter = preload("res://importar_rom.gd")
const DisplayPrefs = preload("res://video_display.gd")
const FiltrosVideo = preload("res://filtros_video.gd")
const MundoRebirth = preload("res://rebirth/mundo.gd")
const UiAbalone = preload("res://ui_abalone.gd")        # DEV09: interface Abalone no jogo (TUI1)
const Temas = preload("res://temas.gd")                 # Abalone, Madrepérola, Rebirth
const PainelAbalone = preload("res://painel_abalone.gd") # DEV09: pausa e confirmação no estilo Abalone
var display_prefs := DisplayPrefs.defaults()
var display_last_full := "fullscreen"
var display_pad_cursor := false
var display_window_size := Vector2i.ZERO
var display_window_position := Vector2i.ZERO
const PAGE = 12
# 21/12: índices fixos (0..4 são os de antes; 5 e 6 nasceram da divisão da antiga aba Vídeo).
const OPTION_GROUPS = ["Tela","Som","Combate","Geral","Acessibilidade","Efeitos visuais","Interface"]
const GRUPO_ABA := {"opcoes":0,"audio":1,"combate":2,"geral":3,"idioma":3,"acessibilidade":4,"visual":5,"interface":6}
var option_group := 0
# Group only existing external widescreen modules; the first option stays neutral.
const WIDE_PROFILE = {"apresentacao_widescreen":"wide_16_9_00","ajustes_mapas":"ligado","regras_cenario":"historico","menus_amplos":"amplo","objetos_laterais":"visual","regras_sequencias":"historico"}
const PT_IDS = ["fonte","ptbr_descricoes","ptbr_lugares","ptbr_menu","ptbr_nome","ptbr_nomes","ptbr_quarto","ptbr_titulos"]
var advanced := false
var browser_kind := ""
var browser_dir := ""
var browser_page := 0
var marked := {}
# The only package inbox: beside JOGAR, never Downloads or the home directory.
var inbox := ""
var inbox_entries: Array = []
const SOURCE_RECEIPT := ".trs-source-sha256"
# 27/12: Vozes 6cdd36d9 (R14.16) = e671d442 plus voz_crono/en/t7.mp3: Confuse now says its own name in English.
# 27/12: Vozes 67becd9b (R14.17) = 6cdd36d9 plus clearer English: Crono's Slash, and the X-Strike and Antipode 1-3 unisons.
# 31/12: Vozes b0044ba1 = 9e2329d9 sem a orquestra antiga (de outro autor).
const VOZES_ANTERIORES := [
	"b0044ba146ef1a69370b1c2abd7aa8d72dda2a13fdd0eace8b8e4857587e72ab",   # 1.1.9 (golpes em WAV)
	"3dd049d3a3a3fc0808275587512e419812362a5d56f72b4f8fd1536d0cb84b0c",   # só no pacote de teste
	"9e2329d9a91fc26aef98e2ac37a90c7369a0781d19e9cc68595a5ad4985e4bcd",
	"6cdd36d9e70b84ce132ab85784de4eb20b2cda609eed71ec3480d4d4c0b05420",
	"642bae7d387d0c26ccf54ece52ccfc301bf7409674ebfef6a5fc11bf8dd41bac",
	"24a3ebf65dfce0828b6e38ee72669ac27de14c5cad3bc6552c42fbe978f4e3ec",
	"8496ad62d9ff5f8ef21a8ab42398702e2293b94b227db624d8a7e9e1d5e14953",
	"6c6d8959dfd3742de160f99df0fa1c6eb9e723970020c462a43683ed4cb0a4cc",
	"55b42fecf1430e8eb4fdd7da60dbda2db933296c1fed63440ffafd49d9523db2",
	"4906f9f518bc7dc9f701ed260a70ac010a2efddac0ebe695eb3da9f1b0e3f213",
	"c4a3ef830566b38100f4d7d261403986db4991fa21c3b9ba9fda6c4409651a8b",
	"b4404363d2c01645408f8fc1f6c35acbe753daf3d7a57ee9f147ba8a20a736fd",
	"98dde596ed1eadc3eeeadc0f9a3736e345ce0df6379d8b8e8d03530cd6127eb1",
	"7cfebb5415501698b0eb1cb9704fb00e3d805887153bc557c51153c6bb6f2cb8",
	"4575149b3ecf144d8291ebdfcd51ffd654e40c3ab5c136412122f3fee3565a17",
	"ff8f2cbdbeb455d7df8cf0703469888e798cc44188fb3129362c0e98f109a75e",
	"d9ee8b0d6fff33d68776929c70059e6a0260fc19e39511f7736b3d791600f37b",
	"77fea71f35ad387290a93636e15f06e818a03bf22c4802ec4f54800587bf6d89",
	"434b491882d7d1b35f587b7908e5bda041b26e28a74aa768c6101c6677abd6db",
	"0f26cdaec70b8bde3110a31cab9f6874d8162778f152686c2b6952460a08a452",
	"979f14d45f50762d88f7ac845a6c2cc5b8c20ad9dd64f62585d9831aa43e57b7",
	"e390031435f5da10ff6bd63e9dba2f2033aff9703153d359960d6f28c1be667c",
	"3e64beaabd803114585f5dd62ad9c8ea9a4cc2bd064148cbe768b14f0112605c",
	"362f6321f5b1570f819183795bb3700aed3353c00347eb0ff3becf737f2e9045",
	"e671d442004a2538e32f09aca173ee4fd8d1d42d7e98a99b3a29dcb95f17e981",
	"eb4066f092b8667d8c606b6d1a6adb4c0a4a3d8788a191824180338add163815",
	"cd462ed54e9dcff7b9234feda71733e5e3c8b4fa9c078350451a357ac7f08d23",
	"355bdcac0548a8955eab52c78bcb46f3edbcd33e0773cda5b9aae2b43cc30c1b",
	"af6e2801aa2997c092957f82fec1fc27425520e08e7e392a7d1800df7d9e12a2",
	"8b54fc5610a91ec31e47132b39742cd0198b3ec32d2303edba8be84f58ee892e",
	"a58011fdc6ceafaa4c916a0f59bc4d12c86d1ee45e51d590b905d6551dfdbb49",
	"440fefddd03d96dedc8584a46268ef9cf0d9e6dd3261296f219b00125f794727",
	"67becd9b1c727d4769f7885aa897fa0228f62f0b37ead373c960fed7e828e00d",
	"b4f2f7fc15a8c99e9a570098495a515ff9a9b6cbab4bd4c2730824ac34c79263",
	"18c159e3e29bf4eb62f37cc7d451976b78a572351ab5205a775c6c80678a4557",
]
# 27/12: Inimigos a096c373 = a967685c (1.1.6) plus vozes_en/: the bosses' spoken lines in English, used by the English game.
# 1.1.6: Inimigos 2a9dbd03 is the 1.1.5 one. An installed older one is replaced like the other bundled packages.
const INIMIGOS_ANTERIORES := [
	"2a9dbd030dfca15de9876a26d3b3e435789edb1cc7c78d97c6053fd19dbf234a",
	"a967685c78bbfd36b4171efd0862ff7f31a1e406ab3a6d308bf1e8fa8146350a",   # 1.1.6
	"a591ae9a051487ed58c5d742845dc9e07b47bd07e7fe10b17a5b57cebb37e90c",
	"a096c3732c575b553d22c6613e11bfad8c591519013f4fdfc8e2f430150be161",
]
# 28/12 (later): Inimigos a591ae9a = a967685c with the approved boss voice effects and fixes: Azala lizard voice, Flea brighter and
# more flamboyant, Mae Cerebro strong robot effect, Zeal "Ajoelhem-se" with the closed e, Masa "Juntos"/"Ventania" re-recorded (and the Masa+Mune mixes).
# 1.1.0: Extensoes R65 = R64 (6b3f14d6…, the 1.0.x one, still accepted) plus the retratos_novos module (new character
# portraits and figures for the new interfaces); the five old modules byte for byte the same.
const EXTENSOES_ANTERIORES := [
	"6b3f14d6ff1514dab8d938d56223b94114bfc17550b0128b99c45cdaeffce72d",
]
# Ayla tech 44 renamed Pedrada -> Joga Bicho (Idioma 3889e172 and Vozes d9ee8b0d are the 1.1.2 ones, still accepted).
# 22/12 (2): Idioma 5a6be4fc = d9ebc124 + full read of every dialogue (15 spoken-register fixes, punctuation/spacing).
# 22/12: Idioma 174b51da = Joga Bicho one (963813f5) + spoken-Portuguese review (esse/isso, bem-vindo, fixes) + textos_abalone.txt (names/descriptions without the letter limit, Abalone only) + dialogos_amplo (full item names in dialogues, Abalone only).
# 1.1.2: Idioma = the 1.1.0 one (8728800…) plus idioma_textos_jogo/crono_en.txt (Crono falante in English).
const IDIOMA_ANTERIORES := [
	"8728800347cecf06be4d063b096168fdda0d3bc16c469244d0e75876bac44499",
	"3889e1727e2728c447e1ad90ac7ef7f0dc7882b40ee7eb14bfe83fa819409c1f",
	"963813f5a68dfc98bf75dfd20910e0de0cc250d6e61712600a6694b9e004e5ea",
	"174b51da7ba8c465c610189f909eea1016364c766f3382af5e108bf493bbc49f",
	"23db99585b7dbbe9987f264cec36fbd5f2906a41f5a1c4e95507bb21eec09548",
	"d9ebc124d7d7c4398e336075c9803e9cb7e1caff829855b4ca1e99d94f97a818",
	"5a6be4fc7c0d684ac6a89975ade9a4c4d8716d23ac4a0e0682cf7029fd910680",
	"87d7115a4de29781ea63a8f4be6b66ecc7500fd7a624b2f50974adc3902f6e08",
	"abd5aec1bee9bde945eb7289dabb9d481faf04bfe616e93c64aad13c6df506f4",
	"b487ed3cf07e4c3dd8c233f0377b710d1c5afc866566324e448475d9bb593685",
	"9153964c96d47969d8f464fc3966634cfa981796a0341c21e56cdfd1bc6d8342",
	"b99a293b5da1af0cd69e06e0c5c122feb13799d5f22b2486658f283ce81c7ce4",
	"d26d3fc829dca33377b82bb7be11874087f5873cb7a4cf63f81c7aee61b05815",
]
# 28/12 (later): all Robo lines re-recorded with the Andhy voice, energetic delivery and the doubled-distortion robot effect (solo PT/EN, dialogue PT/EN with recomputed delays, reactions); Vozes b4f2f7fc = a58011fd with those lines ("Sôco" re-recorded with the closed ô).
# 28/12: Robo tech 29 is now "Reparo Total" (Abalone) / "Reparo" (classic) with a new voice line, and the 8 Portuguese Frog spell shouts were re-recorded with one voice and one delivery: Idioma b99a293b = 9153964c with TECNICA 29; Vozes a58011fd = 8b54fc56 with those voices.
# 27/12 (2): English tech names in the new interfaces (Thunderstorm, Glacier Fall, Firestorm, Deluge, Great Cure, Healing Tongue, Tongue Slash, Toad Drop, Gatling Punch, Rolling Kick): Idioma b487ed3c = abd5aec1 + idioma_textos_jogo/textos_en.txt (CT_NOMES_EN); Vozes af6e2801 = 355bdcac + 8 new English shouts (Crono t5, Marle t14/t15, Magus t49-51, Robo t30 with the robot effect, Ayla t42). Frog and Lucca English shouts still say the old names.
# 27/12 (3): Marle Provocar says "Você não me pega!" and Ayla Charme "Vamos ver o que você tem aí, coração" (new cast voices); Marle+Ayla dupla t81 renamed "Dupla Sedução" (menus, new dialogue and unison shouts): Idioma 9153964c = b487ed3c with TECNICA 81; Vozes 8b54fc56 = af6e2801 with those voices.
# 27/12: Marle tech 14 (Ice 2) is now "Tempestade de Gelo" (Abalone) / "Gelo Duplo" (classic) and Crono tech 4 "Salto Fatal": Idioma abd5aec1 = 5a6be4fc + those names; Vozes cd462ed5 = e671d442 + their new shouts. Magus tech 50 stays Nevasca.
# 26/12 (1.1.6): Vozes e671d442 = 362f6321 (1.1.5, still accepted) with the new Portuguese cast voices. Inimigos a967685c = new
# voices for Spekkio, Gato, Masa, Mune and more varied pain reactions for every boss.
# 24/12: Vozes R14.15 = R14.14 (3e64beaa…, still accepted) with the 175 battle effects redone from the originals, softer (the ElevenLabs ones were far from the originals).
# 24/12: Inimigos 2a9dbd03 = softer synthesized sounds (robot blips were square waves, 2x louder than the rest).
# 22/12: Vozes R14.14 = R14.13 (e3900314…, still accepted) with the repeating field effects looped on their real cycle (up to 2 s).
# 22/12: Vozes R14.13 = R14.12 (979f14d4…, still accepted) with the 203 synthesized sound effects redone softer and at the original's loudness.
# 1.1.7: Vozes 18c159e3, Inimigos 7f2ec6dd and Idioma d26d3fc8 join the two lines of work of 27-28/12 (new cast and boss voices + English boss lines and clearer English), rebuilt from vozes/.
# 1.1.7 (28/12, second build): Vozes 9e2329d9 re-records the 54 double/triple tech dialogue lines with the new tech names; Idioma 032b93ce fixes the five triple-tech stones.
const PLAY_BUNDLED := {
	"Extensoes.trsmod": "209624fdbb1ce608b6a8098ade187e054e350f5a8c8a2907e612224b033095d4",
	"Idioma.trsmod": "032b93ce8903330b9b37b1d6ab28abdf6f8cce76fe28c8e7192a76a50790e176",
	"Vozes.trsmod": "c7008ffd5e33205700f81d394f72480322f29bd4e78dfd7de1919baa1e1535ed",
	"Widescreen.trsmod": "9cc31655975de0ce6631e3e3d208b26910ca89169af41ff2e2686106d45b0d18",
}

# 23/12: pacotes opcionais que podem vir na pasta mods junto dos quatro (hash fixado, como os outros). Nunca impedem a
# instalação dos quatro; instalam e já vêm ligados ("Todos os ataques e dor" nas vozes dos inimigos e chefes).
# 1.1.9: Dobra Viva e Sprites em HD já vêm prontos em mods/.installed (passam do limite de um .trsmod).
const PRONTOS := ["dobra_viva","sprites_hd"]
const PLAY_OPCIONAIS := {
	"Inimigos.trsmod": "7f2ec6dd7e6e72ae4c39f33a074cf9947064a4df040eb0e256427f7e1fe16233",
}

var converter = Converter.new()
var menu
var data := ""
var root := ""
var sprite_lab_pid := -1
var rom := ""
var play_ready := false
var launch_after_prepare := false
var progress_ms := 0
const LocalRom = preload("res://rom_local.gd")
var mods: Array = []
var choices := {}
# Keep the Rainbow profile intact while classic mode is selected.
var game_mode := "rainbow_shell"
var audio_gains := {"music":100,"effects":100,"voice":100}
var menu_music_enabled := true
var menu_music: MenuMusic
var modal_abalone: Control   # DEV09: confirmações e avisos do menu no estilo Abalone (painel_abalone.gd), não Window
var save_pending_hash := ""
var save_pending_source := ""
# Diagnostic host snapshot only; never exported to the game environment.
var hd_epoch: int = 0
var hd_selection := {}
var errors: Array = []
var status := "Pronto."
# The message as written (Portuguese), for logic that tests its prefix; `status` is the translated text shown.
var status_raw := "Pronto."
var converting := false
var session_was_paused := false
var preparing := false
var pending_boot_pick := ""
var pending_boot_sha := ""
var pending_recovery := false
# R07: o motor fechou de forma inesperada com efeitos visuais ligados: a próxima partida abre uma vez em modo visual
# seguro (Converter.visual_seguro), sem mudar as escolhas gravadas.
var visual_seguro_proxima := false
var page := 0
var packages: Array = []
var pkg_idx := 0
var view: TextureRect
var embed_loading: Label
var fast_status: Label
var intro_fundo: ColorRect   # 30/12: vídeo de abertura do jogo novo (marcador intro-video do motor)
var intro_player: VideoStreamPlayer
var desempenho: Label
var painel_recursos: Control   # F3: preload("res://painel_recursos.gd")
var embed_texture: ImageTexture
var embed_seq: int = -1
var embed_logico := Vector2.ZERO   # DEV09: pixels do jogo (TAF2)
var embed_par := 1.0
var embed_counters := PackedInt32Array()
var embed_level := 0
var embed_neutral := true
var embed_active := false
var embed_close_app := false
var embed_confirm_pending := false
var embed_confirm_close_app := false
var embed_exit_pending := false
var embed_dialog: Control   # DEV09: confirmação modal Abalone (painel_abalone.gd), não mais uma Window
var embed_pause_pending := false
var embed_resume_pending := false
var embed_last_frame_ms := 0
var embed_keys: Dictionary = {}
var embed_pads: Dictionary = {}
var embed_stick := true
var play_mode := "main"
var save_settings_flow := false
var rsave_selected := false
var rsave_summary := ""
var srm_name := ""
var srm_digest := ""
var srm_slot := -1
var srm_dest := -1
var srm_dest_digest := ""
var srm_dest_desc := ""
var srm_overwrite := false
var start_pause_panel: PanelContainer
var start_pause_veu: Control
var ui_abalone: Control
var start_pause_buttons: Array[Button] = []
# 1.0.5: Salvar / Salvar e sair da pausa. O motor grava o jogo onde ele está em <saves>/ct_sram.srm.estado (slot 0 de
# uma imagem de 8 KB, à parte dos 9 jogos) e responde em "save-result": 1 salvo, L luta, C lugar sem salvar, F falha.
const ESTADO_ARQ := "ct_sram.srm.estado"
const ESTADO_NOTA := "Salvar e Carregar estado: 3 estados, à parte dos 9 jogos.\nO carregamento reinicia a sessão no ponto guardado."
var start_pause_note: Label
var estado_pedido := ""          # "", "salvar" ou "sair": espera a resposta do motor
var estado_pedido_ms := 0
var estado_pedido_slot := 1
var estado_pedido_incerto := false
var estado_carregar_pendente: Dictionary = {}
var estado_saiu := false         # a partida terminou por Salvar e sair (mensagem da volta ao início)
const EMBED_BITS := {"up":16,"down":32,"left":64,"right":128,"a":256,"b":1,"x":512,"y":2,"l":1024,"r":2048,"select":4,"start":8}


func _ready() -> void:
	# Janela única (o motor desenha no quadro do Abalone): Linux, Windows (desde a 1.0.1) e macOS (experimental).
	converter.som_recente = not load("res://chamado.gd").recebedor().is_empty()
	converter.embedded = OS.get_name() in ["Linux","Windows","macOS"] and DisplayServer.get_name()!="headless"
	get_tree().auto_accept_quit = false
	get_window().gui_embed_subwindows = true
	get_window().close_requested.connect(_embed_close_window)
	get_window().files_dropped.connect(_rom_arrastada)
	var base := OS.get_environment("XDG_DATA_HOME")
	if OS.get_name() == "Windows":
		# Windows: %APPDATA%\the-rainbow-shell (a mesma pasta que tools/primeira_execucao.py usa lá)
		base = OS.get_environment("APPDATA").replace("\\","/")
	elif base.is_empty():
		base = OS.get_environment("HOME").path_join(".local/share")
	base = base.path_join("the-rainbow-shell")
	var override := OS.get_environment("TRS_DADOS")
	data = (override if not override.is_empty() else base.path_join("dados")).simplify_path()
	inbox = ProjectSettings.globalize_path("res://").path_join("../../mods").simplify_path()
	root = inbox.path_join(".installed")
	if not data.is_absolute_path() or DirAccess.make_dir_recursive_absolute(data) != OK or not _prepare_inbox():
		status = "Pasta local indisponível."
	LocalRom.prepare_dir(data)
	rom = LocalRom.existing(data)
	if not rom.is_empty() and rom.get_file() != "ct_usa.sfc":
		# DEV08: a verified dump under another name becomes the local ct_usa.sfc copy (header removed).
		var local: Dictionary = LocalRom.import_file(rom,data)
		rom = String(local["path"]) if local["ok"] else ""
	_limpa_arte_119()
	_refresh_mods()
	_load_choices()
	InterfaceLanguage.apply(converter.interface_language)
	_ctrl_carregar()
	_acess_carregar()
	_tema_carregar()
	converter.tema_visual = tema_visual
	_display_load()
	view = TextureRect.new()
	view.expand_mode = TextureRect.EXPAND_IGNORE_SIZE
	view.stretch_mode = TextureRect.STRETCH_KEEP_ASPECT_CENTERED
	view.texture_filter = CanvasItem.TEXTURE_FILTER_NEAREST
	view.mouse_filter = Control.MOUSE_FILTER_IGNORE
	view.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	view.hide()
	add_child(view)
	ui_abalone=UiAbalone.new()
	ui_abalone.instalar(view)
	# Os rostos do mod só valem com "Retratos e figuras novos" ligado; senão o tema Rebirth usa os seus próprios
	# (rebirth/rosto). Sem isto, a pasta do mod instalado seria lida mesmo com a opção desligada.
	converter.personagens=ui_abalone.personagens.carregar(root if choices.get("retratos_novos","original")=="ligado" else "")
	ui_abalone.aplicar_tema(tema_visual)
	battle_hud=preload("res://battle_hud.gd").new()
	add_child(battle_hud)
	battle_hud.aplicar_tema(tema_visual)
	embed_loading=Label.new()
	embed_loading.text=InterfaceLanguage.compose("Iniciando o jogo…")
	embed_loading.horizontal_alignment=HORIZONTAL_ALIGNMENT_CENTER
	embed_loading.vertical_alignment=VERTICAL_ALIGNMENT_CENTER
	embed_loading.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	embed_loading.mouse_filter=Control.MOUSE_FILTER_IGNORE
	embed_loading.hide()
	PainelAbalone.Janela.atras(embed_loading,"tela")
	add_child(embed_loading)
	fast_status=Label.new()
	fast_status.mouse_filter=Control.MOUSE_FILTER_IGNORE
	fast_status.add_theme_font_size_override("font_size",20)
	fast_status.add_theme_color_override("font_color",Color(0.96,0.84,0.46))
	fast_status.add_theme_color_override("font_shadow_color",Color.BLACK)
	fast_status.add_theme_constant_override("shadow_offset_x",2)
	fast_status.add_theme_constant_override("shadow_offset_y",2)
	fast_status.position=Vector2(20,20)
	fast_status.hide()
	PainelAbalone.Janela.atras(fast_status,"etiqueta")
	add_child(fast_status)
	desempenho=preload("res://desempenho.gd").new()
	PainelAbalone.Janela.atras(desempenho,"etiqueta")
	add_child(desempenho)
	menu = Menu.new(self)
	add_child(menu)
	menu.montar()
	painel_recursos=preload("res://painel_recursos.gd").new(self)
	painel_recursos.z_index=100
	add_child(painel_recursos)
	_acess_aplicar()
	menu.abrir_inicio()
	menu.aplicar_tema(tema_visual)
	menu_music = MenuMusic.new()
	add_child(menu_music)
	menu_music.aplicar_tema(tema_visual)
	_sync_menu_music()
	_start_pause_build()
	_tema_aplicar_global()
	resized.connect(_display_aperture)
	_display_apply()
	_play_first_run()
	_play_update()
	if _ligar_prontos(): _save_choices()   # quem atualiza da 1.1.8 também vê a prévia
	_srm_prepare()
	_release_updates_setup()

var _update_prompted_version := ""
var _update_veu: ColorRect
var _update_modal: PanelContainer
var _update_lbl_ver: Label
var _update_lbl_notes: Label
var _update_bar: ProgressBar
var _update_lbl_prog: Label
var _update_btn_ok: Button
var _update_btn_cancel: Button
var _update_tick_ms := 0

func _release_updates_setup() -> void:
	release_updates=ReleaseUpdates.new()
	add_child(release_updates)
	release_updates.installed=ReleaseUpdates.read_installed_version(ProjectSettings.globalize_path("res://").path_join("../../VERSAO.txt").simplify_path())
	release_updates.changed.connect(_release_updates_changed)
	release_updates.download_changed.connect(_update_modal_refresh)
	if not release_updates.installed.is_empty(): release_updates.call_deferred("check")

func _release_updates_changed() -> void:
	if menu!=null and menu.visible and not _busy(): menu.atualizar()
	if _update_available() and not _game_running() and DisplayServer.get_name()!="headless" and _update_prompted_version!=release_updates.latest:
		_update_prompted_version=release_updates.latest
		call_deferred("_update_modal_open")

func _update_available() -> bool:
	return release_updates!=null and not release_updates.download_url.is_empty() and not _busy()

func _update_description() -> String:
	return tr("Nova versão %s disponível. Veja as novidades e confirme para baixar; o jogo continua disponível offline.") % release_updates.latest if _update_available() else ""

func _update_status() -> String:
	if release_updates==null: return tr("Não verificado")
	if release_updates.state=="checking": return tr("Verificando…")
	if _update_available(): return release_updates.latest
	if release_updates.state=="current": return tr("Atualizado")
	if release_updates.state=="unavailable": return tr("Consulta indisponível — jogo offline liberado")
	return tr("Não verificado")

func _update_fmt_mb(bytes: int) -> String:
	return "%.1f MB" % (float(bytes) / 1048576.0)

func _update_modal_build() -> void:
	if _update_modal!=null: return
	_update_veu=ColorRect.new()
	_update_veu.color=Color(0.03,0.05,0.08,0.72)
	_update_veu.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	_update_veu.mouse_filter=Control.MOUSE_FILTER_STOP
	_update_veu.z_index=89
	add_child(_update_veu)
	_update_modal=PanelContainer.new()
	_update_modal.name="UpdateModal"
	_update_modal.custom_minimum_size=Vector2(660,0)
	_update_modal.add_theme_stylebox_override("panel",PainelAbalone.estilo_painel())
	_update_modal.z_index=90
	var box:=VBoxContainer.new()
	box.add_theme_constant_override("separation",12)
	var tit:=Label.new()
	tit.text=tr("Nova atualização disponível")
	tit.add_theme_font_size_override("font_size",22)
	box.add_child(tit)
	_update_lbl_ver=Label.new()
	_update_lbl_ver.add_theme_font_size_override("font_size",15)
	_update_lbl_ver.modulate=Color(0.89,0.78,0.55,1.0)
	box.add_child(_update_lbl_ver)
	var sub:=Label.new()
	sub.text=tr("O que há de novo nesta versão:")
	sub.add_theme_font_size_override("font_size",15)
	box.add_child(sub)
	var sc:=ScrollContainer.new()
	sc.custom_minimum_size=Vector2(610,230)
	sc.horizontal_scroll_mode=ScrollContainer.SCROLL_MODE_DISABLED
	_update_lbl_notes=Label.new()
	_update_lbl_notes.autowrap_mode=TextServer.AUTOWRAP_WORD_SMART
	_update_lbl_notes.size_flags_horizontal=Control.SIZE_EXPAND_FILL
	_update_lbl_notes.add_theme_font_size_override("font_size",14)
	sc.add_child(_update_lbl_notes)
	box.add_child(sc)
	_update_bar=ProgressBar.new()
	_update_bar.min_value=0.0
	_update_bar.max_value=100.0
	_update_bar.custom_minimum_size=Vector2(0,22)
	_update_bar.hide()
	box.add_child(_update_bar)
	_update_lbl_prog=Label.new()
	_update_lbl_prog.autowrap_mode=TextServer.AUTOWRAP_WORD_SMART
	_update_lbl_prog.add_theme_font_size_override("font_size",13)
	_update_lbl_prog.hide()
	box.add_child(_update_lbl_prog)
	var btns:=HBoxContainer.new()
	btns.alignment=BoxContainer.ALIGNMENT_END
	btns.add_theme_constant_override("separation",12)
	_update_btn_cancel=Button.new()
	_update_btn_cancel.text=tr("Agora não")
	_update_btn_cancel.pressed.connect(_update_modal_secondary)
	btns.add_child(_update_btn_cancel)
	_update_btn_ok=Button.new()
	_update_btn_ok.text=tr("Baixar atualização")
	_update_btn_ok.pressed.connect(_update_modal_primary)
	btns.add_child(_update_btn_ok)
	box.add_child(btns)
	_update_modal.add_child(box)
	add_child(_update_modal)
	_update_modal.set_anchors_and_offsets_preset(Control.PRESET_CENTER,Control.PRESET_MODE_MINSIZE)
	_update_modal.hide()
	_update_veu.hide()

func _update_modal_open() -> void:
	if not _update_available(): return
	_update_modal_build()
	_update_modal_refresh()
	_update_veu.show()
	_update_modal.show()
	_update_modal.set_anchors_and_offsets_preset(Control.PRESET_CENTER,Control.PRESET_MODE_MINSIZE)
	_update_btn_ok.grab_focus()

func _update_modal_close() -> void:
	if _update_modal!=null: _update_modal.hide()
	if _update_veu!=null: _update_veu.hide()

func _update_modal_primary() -> void:
	if release_updates==null: return
	if release_updates.download_state=="done":
		OS.shell_open(release_updates.downloaded_path.get_base_dir())
		return
	if release_updates.download_state=="downloading": return
	release_updates.start_download()

func _update_modal_secondary() -> void:
	if release_updates!=null and release_updates.download_state=="downloading":
		release_updates.cancel_download()
		return
	_update_modal_close()

func _update_modal_refresh() -> void:
	if _update_modal==null or release_updates==null: return
	var sz := "  •  " + _update_fmt_mb(release_updates.asset_size) if release_updates.asset_size>0 else ""
	var rname := " — " + release_updates.release_name if not release_updates.release_name.is_empty() and release_updates.release_name!=("v"+release_updates.latest) else ""
	_update_lbl_ver.text="v%s  →  v%s%s%s" % [release_updates.installed, release_updates.latest, rname, sz]
	_update_lbl_notes.text=release_updates.notes if not release_updates.notes.is_empty() else tr("Sem notas detalhadas nesta release. Você pode baixar o pacote oficial abaixo.")
	match release_updates.download_state:
		"downloading":
			_update_bar.show()
			_update_lbl_prog.show()
			_update_btn_ok.disabled=true
			_update_btn_ok.text=tr("Baixando…")
			_update_btn_cancel.text=tr("Cancelar")
			_update_modal_tick(true)
		"done":
			_update_bar.value=100.0
			_update_bar.show()
			_update_lbl_prog.text=tr("Download concluído! Salvo em:\n%s") % release_updates.downloaded_path
			_update_lbl_prog.show()
			_update_btn_ok.disabled=false
			_update_btn_ok.text=tr("Abrir pasta")
			_update_btn_cancel.text=tr("Fechar")
			_msg("Atualização v%s baixada em %s" % [release_updates.latest, release_updates.downloaded_path])
		"error":
			_update_bar.hide()
			_update_lbl_prog.text=release_updates.download_error
			_update_lbl_prog.show()
			_update_btn_ok.disabled=false
			_update_btn_ok.text=tr("Tentar novamente")
			_update_btn_cancel.text=tr("Fechar")
		"cancelled":
			_update_bar.hide()
			_update_lbl_prog.text=tr("Download cancelado.")
			_update_lbl_prog.show()
			_update_btn_ok.disabled=false
			_update_btn_ok.text=tr("Baixar atualização")
			_update_btn_cancel.text=tr("Agora não")
		_:
			_update_bar.hide()
			_update_lbl_prog.hide()
			_update_btn_ok.disabled=false
			_update_btn_ok.text=tr("Baixar atualização")
			_update_btn_cancel.text=tr("Agora não")

func _update_modal_tick(force: bool = false) -> void:
	if release_updates==null or release_updates.download_state!="downloading" or _update_modal==null or not _update_modal.visible:
		return
	var agora := Time.get_ticks_msec()
	if not force and agora-_update_tick_ms<100: return
	_update_tick_ms=agora
	var prog := release_updates.download_progress()
	var got := prog[0]
	var tot := prog[1]
	if tot>0:
		_update_bar.value=clampf(100.0*float(got)/float(tot),0.0,100.0)
		_update_lbl_prog.text=tr("Baixando… %s / %s (%.0f%%)") % [_update_fmt_mb(got), _update_fmt_mb(tot), _update_bar.value]
	else:
		_update_lbl_prog.text=tr("Baixando… %s") % _update_fmt_mb(got)

# R14-PLAY: initialize only a fresh inbox with the four verified bundled files.
# Never change an existing installation, custom selection or game data.
func _play_first_run() -> void:
	if not Mods.native_root_safe(root) or not Mods.native_root_safe(inbox):
		return
	var d := DirAccess.open(root)
	# Instalação "vazia": nenhum módulo instalado (sobra de abertura anterior, como .choices.json, não conta).
	if d == null or Array(d.get_directories()).any(func(x): return not x in PRONTOS):
		return
	for f in d.get_files():
		if f != ".choices.json" or d.is_link(f):
			return
	var todas := _source_files()
	var sources: Array = []
	var presentes := {}
	for path in todas:
		var nm := String(path).get_file()
		if PLAY_BUNDLED.has(nm):
			presentes[nm] = true
			sources.append(path)
		elif PLAY_OPCIONAIS.has(nm) and FileAccess.get_sha256(path) == PLAY_OPCIONAIS[nm]:
			sources.append(path)
		# qualquer outro arquivo da pasta (LEIA-ME, pacote do jogador) é ignorado: não impede os quatro
	if presentes.size() != PLAY_BUNDLED.size():
		if not todas.is_empty(): _msg("Pacotes locais disponíveis. Instale em Configurações > Mods.")
		return
	var ids := {}
	for path in sources:
		var name_ := String(path).get_file()
		var hash_ := FileAccess.get_sha256(path)
		if PLAY_OPCIONAIS.has(name_):
			pass
		# Older verified voice archives stay accepted (VOZES_ANTERIORES, EXTENSOES_ANTERIORES, IDIOMA_ANTERIORES);
		# never overwrite an installed version.
		elif hash_ != PLAY_BUNDLED[name_] and not (name_=="Vozes.trsmod" and hash_ in VOZES_ANTERIORES) and not (name_=="Extensoes.trsmod" and hash_ in EXTENSOES_ANTERIORES) and not (name_=="Idioma.trsmod" and hash_ in IDIOMA_ANTERIORES):
			_msg("Recurso inicial divergente: "+name_+". Confira Configurações > Mods.")
			return
		var check := Mods.pacote_conferir(path)
		if not check["ok"]:
			_msg("Pacote inicial recusado: " + name_ + " — " + str(check["erros"]))
			return
		for id in check["mods"]:
			if ids.has(id):
				return
			ids[id] = true
	for path in sources:
		_import_mod(path)
		if not status_raw.begins_with("Pacote instalado"):
			return
	_configuracao_recomendada()
	# 1x native crisp pixels without CPU interpolation for maximum performance.
	choices["efeitos_video"] = "original"
	choices["janelas_transparentes"] = "medio"
	converter.map_history=true
	_ligar_prontos()
	_save_choices()
	_msg("Recursos iniciais instalados: português, vozes, sons novos de batalha, tela ampla e perfil visual. Ajuste-os nas configurações.")

# 1.1.2: unzipping a newer package over an older install used to leave the old modules (receipt of the old .trsmod) and
# the new package as "Conflito", so voices, orchestra and alternate tracks stayed off with no way to enable them.
# Here the verified bundled packages replace the modules of an EARLIER verified bundled version, and nothing else:
# a module whose receipt is not a known bundled hash (a player's own, or edited) is never touched.
func _play_prev_hashes(name_: String) -> Array:
	var prev: Array = []
	if name_ == "Vozes.trsmod": prev = VOZES_ANTERIORES
	elif name_ == "Extensoes.trsmod": prev = EXTENSOES_ANTERIORES
	elif name_ == "Idioma.trsmod": prev = IDIOMA_ANTERIORES
	elif name_ == "Inimigos.trsmod": prev = INIMIGOS_ANTERIORES
	return prev

# 1.2.0: a arte veio compactada (X.webp no lugar de X.png) e, havendo os dois, vale o PNG. Quem extrai por cima da 1.1.9 ficaria
# com a arte velha debaixo das listas novas. Sai só o PNG que é o da 1.1.9 (nome e tamanho em arte_119.txt) e que já tem o WebP
# ao lado; um PNG posto por quem joga não é tocado.
func _limpa_arte_119() -> void:
	if not Mods.native_root_safe(root):
		return
	for linha in FileAccess.get_file_as_string("res://arte_119.txt").split("\n", false):
		var t := linha.split(" ")
		if t.size() != 2 or ".." in t[1] or not t[1].ends_with(".png"):
			continue
		var p := root.path_join(t[1])
		if not FileAccess.file_exists(p) or not FileAccess.file_exists(p.trim_suffix(".png")+".webp"):
			continue
		var d := DirAccess.open(p.get_base_dir())
		var f := FileAccess.open(p,FileAccess.READ)
		if d == null or d.is_link(p.get_file()) or f == null or f.get_length() != int(t[0]):
			continue
		f.close()
		d.remove(p.get_file())

# Dobra Viva e Sprites em HD começam ligados; a escolha de quem joga, depois de feita, fica como está.
func _ligar_prontos() -> bool:
	var mudou := false
	for m in mods:
		if m["id"] in PRONTOS and not choices.has(m["id"]):
			choices[m["id"]] = "ligado"
			mudou = true
	return mudou

func _play_update_precisa(d: DirAccess) -> bool:
	var atuais := PLAY_BUNDLED.values() + PLAY_OPCIONAIS.values()
	for id in d.get_directories():
		if d.is_link(id) or not Mods._id_ok(id):
			continue
		var rec := _source_receipt(id)
		if rec != "" and not (rec in atuais):
			return true
	return false

func _play_update() -> void:
	if not Mods.native_root_safe(root) or not Mods.native_root_safe(inbox):
		return
	var d := DirAccess.open(root)
	if d == null:
		return
	# Abertura rápida: a atualização só age sobre módulos de uma versão anterior. Se todos os recibos instalados já são
	# os dos pacotes atuais, não há o que trocar, e calcular o SHA-256 dos pacotes (centenas de MB) e conferi-los a cada
	# abertura só atrasava a janela.
	if not _play_update_precisa(d):
		return
	# A refresh forgets the choices of modules whose old package left the folder: the file on disk still has them.
	# A orquestra antiga saiu do pacote de vozes na 1.1.9: sai também de quem atualiza.
	if not d.is_link("orquestra") and _source_receipt("orquestra") in VOZES_ANTERIORES:
		Mods._apagar(root.path_join("orquestra"))
		choices.erase("orquestra")
	var kept := choices.duplicate()
	if d.file_exists(".choices.json") and not d.is_link(".choices.json"):
		var v = JSON.parse_string(FileAccess.get_file_as_string(_choice_path()))
		if v is Dictionary:
			for k in v:
				if not String(k).begins_with(".") and v[k] is String and not kept.has(k):
					kept[k] = v[k]
	for path in _source_files():
		var name_ := String(path).get_file()
		if not PLAY_BUNDLED.has(name_) and not PLAY_OPCIONAIS.has(name_):
			continue
		var hash_ := FileAccess.get_sha256(path)
		if hash_ != PLAY_BUNDLED.get(name_, PLAY_OPCIONAIS.get(name_, "")):
			continue
		var check: Dictionary = Mods.pacote_conferir(path)
		if not check["ok"]:
			continue
		var old_ids: Array = []
		var safe := true
		var current := 0
		for id in check["mods"]:
			if not (d.dir_exists(id) or d.file_exists(id) or d.is_link(id)):
				continue
			if d.is_link(id) or not Mods._id_ok(id):
				safe = false
				break
			var rec := _source_receipt(id)
			if rec == hash_:
				current += 1
			elif rec in _play_prev_hashes(name_) or (rec != "" and rec in PLAY_BUNDLED.values() + PLAY_OPCIONAIS.values()):
				old_ids.append(id)
			else:
				safe = false
				break
		if not safe or old_ids.is_empty():
			continue
		_invalidate_hd()
		for id in old_ids:
			Mods._apagar(root.path_join(id))
		_refresh_mods()
		_import_mod(path)
		if status_raw.begins_with("Pacote instalado"):
			for id in old_ids:
				if kept.has(id) and d.dir_exists(id):
					choices[id] = kept[id]
			_save_choices()
			_msg("Pacote atualizado: "+name_+". Suas escolhas foram mantidas. A Dobra Viva e os Sprites em HD vêm ligados: desligue em Dobra Viva, se preferir.")

func _prepare_inbox() -> bool:
	if not Mods.native_root_safe(inbox.get_base_dir()):
		return false
	var parent := DirAccess.open(inbox.get_base_dir())
	if parent.is_link(inbox.get_file()):
		return false
	if not parent.dir_exists(inbox.get_file()) and parent.make_dir(inbox.get_file()) != OK:
		return false
	if not Mods.native_root_safe(inbox):
		return false
	var d := DirAccess.open(inbox)
	if d.is_link(".installed"):
		return false
	if not d.dir_exists(".installed") and d.make_dir(".installed") != OK:
		return false
	return Mods.native_root_safe(root)

func _inbox_path_ok(path: String) -> bool:
	if not Mods.native_root_safe(inbox) or not path.is_absolute_path() or path != path.simplify_path() or path.get_base_dir() != inbox or path.get_extension().to_lower() != "trsmod":
		return false
	var d := DirAccess.open(inbox)
	return d != null and not d.is_link(path.get_file()) and d.file_exists(path.get_file()) and not d.dir_exists(path.get_file())

func _source_files() -> Array:
	var out: Array = []
	if not Mods.native_root_safe(inbox):
		return out
	var d := DirAccess.open(inbox)
	d.include_hidden = false
	var files := d.get_files()
	files.sort()
	for n in files:
		var path := inbox.path_join(n)
		if _inbox_path_ok(path):
			out.append(path)
	return out

func _source_receipt(id: String) -> String:
	if not Mods._id_ok(id):
		return ""
	var dir := root.path_join(id)
	if not Mods.native_root_safe(dir):
		return ""
	var d := DirAccess.open(dir)
	if d.is_link(SOURCE_RECEIPT) or not d.file_exists(SOURCE_RECEIPT):
		return ""
	return FileAccess.get_file_as_string(dir.path_join(SOURCE_RECEIPT)).strip_edges()

func _choice_path() -> String:
	return root.path_join(".choices.json")

func _load_choices() -> void:
	if not Mods.native_root_safe(root):
		return
	var d := DirAccess.open(root)
	if d.is_link(".choices.json") or not d.file_exists(".choices.json"):
		return
	var v = JSON.parse_string(FileAccess.get_file_as_string(_choice_path()))
	if not v is Dictionary:
		return
	game_mode = "original" if v.get(".game_mode","rainbow_shell") == "original" else "rainbow_shell"
	converter.auto_checkpoint = v.get(".auto_checkpoint",false)==true
	converter.quick_checkpoint = v.get(".quick_checkpoint",false)==true
	converter.map_history = v.get(".map_history",false)==true
	converter.minimapa = v.get(".minimapa",true)!=false
	converter.adaptive_render = false
	converter.mmpx = false
	dedither_on = false
	var f_salvo := str(v.get(".filtro_abalone",""))
	filtro_abalone = f_salvo if f_salvo in FILTROS_ABALONE else ""
	converter.interface_language = "en" if v.get(".interface_language","pt") == "en" else "pt"
	converter.ui_abalone = v.get(".ui_abalone",true)!=false   # DEV09: padrão ligado
	converter.menu_batalha_compacto = v.get(".menu_batalha","compacto") != "classico"   # 13/12/2026: padrão compacto
	converter.crono_falante = v.get(".crono_falante",false) == true
	converter.nomes_originais = v.get(".nomes_originais",false) == true
	converter.cursor_segue = v.get(".cursor_segue",true) != false   # 1.0.7: padrão ligado
	converter.ataque_auto = v.get(".ataque_auto",false) == true
	converter.barra_inimigo = 0 if v.get(".barra_inimigo",false) != true else (2 if v.get(".barra_inimigo_derrotados",false) == true else 1)
	converter.mapa_hd = v.get(".mapa_hd",false) == true
	converter.balanceamento = maxi(["original","equilibrado","desafiador"].find(str(v.get(".balanceamento","original"))),0)   # 25/12: padrão Original
	converter.texto_veloc = clampi(int(v.get(".texto_veloc",2)),1,3)   # 23/12: padrão Rápido (2 letras por quadro)
	vozes_duplas = str(v.get(".vozes_duplas","unissono")) if str(v.get(".vozes_duplas","unissono")) in ["dialogo","misto"] else "unissono"   # 1.0.6: padrão Uníssono; Misto (28/12): sorteia a cada golpe
	native_voxel = false
	native_depth = "off"
	var native = v.get(".native_visual",{})
	if native is Dictionary:
		var effect = native.get("effect","original")
		var wide = native.get("wide","off")
		if effect is String and _native_effect_valid(effect):
			native_effect = effect
		else:
			native_effect = "original"
		if wide in NATIVE_WIDE: native_wide=wide
	menu_music_enabled = v.get(".menu_music",true) != false
	var saved_gains = v.get(".audio_gains",{})
	if saved_gains is Dictionary:
		for k in audio_gains:
			var g = saved_gains.get(k,100)
			if (g is int or g is float) and g >= 0 and g <= 100 and g == int(g):
				audio_gains[k] = int(g)
	for m in mods:
		var want = v.get(m["id"])
		for opt in m["options"]:
			# nos PRONTOS a primeira opção (desligado) também é escolha: sem ela _ligar_prontos religava a cada abertura
			if want is String and opt["id"] == want and (opt["id"] != m["options"][0]["id"] or m["id"] in PRONTOS) and not opt.has("sprites_hd"):
				choices[m["id"]] = want
	# Voices on: the duo/trio module follows the "Falas das técnicas em dupla e trio" preference, so a choices file
	# from 1.0.4 (no preference yet, duo module on "ligado") moves to the new default; voices off stay off.
	# 27/12: the interface and game languages became one option; a file from before with the two apart follows the
	# interface once (individual Idioma modules changed later under Mods stay as chosen).
	if v.get(".idioma_unico",false) != true and _jogo_em_ingles() != (converter.interface_language == "en"):
		_language_set(converter.interface_language != "en")
	_vozes_duplas_atualiza()
	_group_set("profundidade",false)
	if choices.has("efeitos_video") and not _native_effect_valid(String(choices["efeitos_video"])):
		choices["efeitos_video"] = "original"

func _save_choices() -> void:
	if not Mods.native_root_safe(root):
		return
	var d := DirAccess.open(root)
	for name_ in [".choices.json",".choices.tmp"]:
		if d.is_link(name_) or d.dir_exists(name_):
			return
	var tmp := root.path_join(".choices.tmp")
	var f := FileAccess.open(tmp,FileAccess.WRITE)
	if f == null:
		return
	var saved := choices.duplicate()
	saved[".game_mode"] = game_mode
	saved[".audio_gains"] = audio_gains
	saved[".menu_music"] = menu_music_enabled
	saved[".auto_checkpoint"] = converter.auto_checkpoint
	saved[".quick_checkpoint"] = converter.quick_checkpoint
	saved[".map_history"] = converter.map_history
	saved[".minimapa"] = converter.minimapa
	saved[".adaptive_render"] = converter.adaptive_render
	saved[".mmpx"] = converter.mmpx
	saved[".filtro_abalone"] = filtro_abalone
	saved[".dedither"] = dedither_on
	saved[".interface_language"] = converter.interface_language
	saved[".idioma_unico"] = true
	saved[".ui_abalone"] = converter.ui_abalone
	saved[".menu_batalha"] = "compacto" if converter.menu_batalha_compacto else "classico"
	saved[".crono_falante"] = converter.crono_falante
	saved[".nomes_originais"] = converter.nomes_originais
	saved[".cursor_segue"] = converter.cursor_segue
	saved[".ataque_auto"] = converter.ataque_auto
	saved[".barra_inimigo"] = converter.barra_inimigo > 0
	saved[".barra_inimigo_derrotados"] = converter.barra_inimigo == 2
	saved[".mapa_hd"] = converter.mapa_hd
	saved[".balanceamento"] = ["original","equilibrado","desafiador"][converter.balanceamento]
	saved[".texto_veloc"] = converter.texto_veloc
	saved[".vozes_duplas"] = vozes_duplas
	saved[".native_visual"] = {"effect":native_effect,"wide":native_wide,"depth":native_depth,"voxel":native_voxel}
	f.store_string(JSON.stringify(saved))
	var err := f.get_error()
	f.close()
	if err == OK:
		DirAccess.rename_absolute(tmp,_choice_path())

func _invalidate_hd() -> void:
	hd_selection.clear()
	# Exhaustion is fail-closed; never reuse a generation.
	if hd_epoch >= 0 and hd_epoch < 9223372036854775807:
		hd_epoch += 1
	else:
		hd_epoch = -1

func _refresh_mods() -> void:
	_invalidate_hd()
	if not Mods.native_root_safe(root):
		mods.clear()
		choices.clear()
		packages.clear()
		errors = ["Pasta de extensões insegura ou indisponível."]
		return
	var scan := Mods.scan([root])
	# A cached module is usable only while its exact package is in this inbox.
	var hashes := {}
	for path in _source_files():
		var digest := FileAccess.get_sha256(path)
		if not digest.is_empty():
			hashes[digest] = true
	mods = []
	for m in scan["mods"]:
		if hashes.has(_source_receipt(m["id"])) or m["id"] in PRONTOS:
			if m["id"] == "magias_rapidas":   # 27/12: no longer experimental; the published package still says so
				m["name"] = String(m["name"]).replace(" (experimental)","")
				for opt in m["options"]: opt["name"] = String(opt["name"]).replace(" experimental","")
			mods.append(m)
	errors = scan["errors"]
	var known := {}
	for m in mods:
		known[m["id"]] = true
		if m["options"].size() == 2 and m["options"][1].has("sprites_hd"):
			choices.erase(m["id"])
			var digest := Mods.hd_receipt(root,String(m["id"]))
			if hd_epoch > 0 and not digest.is_empty():
				hd_selection[m["id"]] = {"manifest_sha256":digest,"epoch":hd_epoch}
	for id in choices.keys():
		if not known.has(id):
			choices.erase(id)
	packages = Mods.pacotes_instalados(root).keys()
	packages.sort()
	pkg_idx = clampi(pkg_idx, 0, maxi(0, packages.size()-1))
	page = clampi(page, 0, maxi(0, ceili(float(mods.size())/PAGE)-1))

# The package's pinned hash is the authority, not the mutable installation receipt.
# A missing/corrupt receipt is recoverable only after verifying the exact original bytes.
var base_error := ""
func _read_base_json(path: String) -> Variant:
	if not FileAccess.file_exists(path):
		return null
	var parsed := JSON.new()
	if parsed.parse(FileAccess.get_file_as_string(path)) != OK:
		return null
	return parsed.data

func _base_ok() -> bool:
	base_error = ""
	var d := DirAccess.open(data)
	if d == null or d.is_link("ct_assets.dat") or d.is_link("estado.json"):
		base_error = "Pasta de dados indisponível ou insegura."
		return false
	var dat := data.path_join("ct_assets.dat")
	var state_path := data.path_join("estado.json")
	if not FileAccess.file_exists(dat):
		base_error = "Dados do jogo ausentes em " + data
		return false
	var expected = _read_base_json("res://primeira_execucao_esperado.json")
	if not expected is Dictionary or not expected.get("ct_assets.dat") is Dictionary:
		base_error = "Registro de integridade do pacote inválido. Não extraia novamente."
		return false
	var record: Dictionary = expected["ct_assets.dat"]
	var pinned := String(record.get("sha256",""))
	var sha := FileAccess.get_sha256(dat)
	if pinned.length() != 64 or sha.is_empty() or sha != pinned:
		base_error = "Dados existentes não correspondem a esta versão. Foram preservados. SHA-256: " + sha
		return false
	var state = _read_base_json(state_path)
	if state is Dictionary and state.get("sha256") == sha:
		return true
	# The original data is authentic. Repair metadata only; no ROM, sprites,
	# saves, or CTMD files are touched. Never overwrite a symlink.
	var tmp := data.path_join("estado.json.recovery")
	if d.is_link("estado.json.recovery") or d.dir_exists("estado.json.recovery") or d.dir_exists("estado.json"):
		base_error = "Registro local inseguro. Dados originais preservados."
		return false
	var out := FileAccess.open(tmp,FileAccess.WRITE)
	if out == null:
		base_error = "Não foi possível recuperar o registro de instalação."
		return false
	var opened := FileAccess.open(dat,FileAccess.READ)
	var size := opened.get_length() if opened != null else 0
	if opened != null:
		opened.close()
	out.store_string(JSON.stringify({"sha256":sha,"bytes":size,"recuperado":true}))
	var err := out.get_error()
	out.close()
	if err != OK or DirAccess.rename_absolute(tmp,state_path) != OK:
		base_error = "Não foi possível salvar o registro recuperado; dados originais preservados."
		return false
	print("[Abalone] Registro recuperado sem extrair a ROM.")
	return true

func _busy() -> bool:
	return converting or preparing or (converter.pid_jogo > 0 and OS.is_process_running(converter.pid_jogo))

func _msg(s: String) -> void:
	status_raw = s
	status = InterfaceLanguage.compose(s)
	if menu != null:
		menu.atualizar()

func _line(id: String, name_: String, value: String, type_: String, desc: String = "") -> Dictionary:
	return {"id":id, "nome":InterfaceLanguage.compose(name_), "valor":InterfaceLanguage.compose(value), "tipo":type_, "desc":InterfaceLanguage.compose(desc)}

# Group existing installed capabilities; no game content is bundled.
func _option_for(m: Dictionary, key: String) -> Dictionary:
	for opt in m["options"]:
		if opt.has(key):
			return opt
	return {}

func _voice_mods() -> Array:
	var result: Array = []
	for m in mods:
		if not _option_for(m,"mapa_voz").is_empty():
			result.append(m)
	return result

func _group_on(key: String) -> bool:
	for m in mods:
		if Mods.chosen(m,choices).has(key):
			return true
	return false

func _group_set(key: String, on: bool) -> void:
	for m in mods:
		var opt := _option_for(m,key)
		if key == "mapa_voz":
			opt = _option_voz(m)
			if m["id"] == "inimigos_sons":      # vozes dos inimigos e chefes: todos os ataques e dor (23/12)
				for o2 in m["options"]:
					if o2["id"] == "todos":
						opt = o2
		if not opt.is_empty():
			choices.erase(m["id"])
			if on:
				choices[m["id"]] = opt["id"]

# Falas das técnicas duplas e triplas (2026-12-12): "unissono" = todos dizem o nome da técnica juntos (o padrão novo);
# "dialogo" = um chama e o outro responde (a gravação anterior, sem mudança). Vale para o módulo que oferece as duas.
# 28/12: "misto" = o motor sorteia a cada golpe (uníssono em 75% das vezes, diálogo em 25%, nunca dois diálogos seguidos);
# se o módulo não tiver o mapa Misto (Vozes antigo), vale o uníssono.
var vozes_duplas := "unissono"

func _option_mapa(m: Dictionary, arquivo: String) -> Dictionary:
	for opt in m["options"]:
		if opt.has("mapa_voz") and String(opt["mapa_voz"]) == arquivo:
			return opt
	return {}

# 1.1.0: com o jogo em inglês (nenhum recurso de português escolhido), o uníssono diz os nomes originais em inglês, se o
# módulo tiver essa opção (Vozes R14.9); em português, o uníssono em português. O diálogo é um só.
func _jogo_em_ingles() -> bool:
	return not (_group_on("catalogo_interface") or _group_on("texto_nativo") or _group_on("textos_jogo"))

func _option_voz(m: Dictionary) -> Dictionary:
	# 1.1.1: the solo techs follow the game language too (Vozes R14.10): English names when the game is in English.
	if _jogo_em_ingles():
		var solo_en := _option_mapa(m,AudioMapa.MAPA_SOLO_EN)
		if not solo_en.is_empty():
			return solo_en
		# 1.1.2: with Vozes R14.12 the English game also has the call-and-response version (same two options as Portuguese).
		if vozes_duplas == "dialogo":
			var dial_en := _option_mapa(m,AudioMapa.MAPA_DIALOGO_EN)
			if not dial_en.is_empty():
				return dial_en
		if vozes_duplas == "misto":
			var misto_en := _option_mapa(m,AudioMapa.MAPA_MISTO_EN)
			if not misto_en.is_empty():
				return misto_en
		# 1.1.1: with an older Vozes (no English dialogue) an English game always uses the English unison (the preference
		# is kept for when the game goes back to Portuguese or the pack is updated).
		var duplas_en := _option_mapa(m,AudioMapa.MAPA_UNISSONO_EN)
		if not duplas_en.is_empty():
			return duplas_en
	if vozes_duplas == "misto" and not _jogo_em_ingles():
		var misto := _option_mapa(m,AudioMapa.MAPA_MISTO)
		if not misto.is_empty():
			return misto
	if vozes_duplas != "dialogo":
		if _jogo_em_ingles():
			var en := _option_mapa(m,AudioMapa.MAPA_UNISSONO_EN)
			if not en.is_empty():
				return en
		var uni := _option_mapa(m,AudioMapa.MAPA_UNISSONO)
		if not uni.is_empty():
			return uni
	var dial := _option_mapa(m,"eventos_voz.txt")
	return dial if not dial.is_empty() else _option_for(m,"mapa_voz")

# True only when English unison is the one possible choice (older Vozes without the English dialogue).
func _uni_ingles_ativo() -> bool:
	if not _jogo_em_ingles():
		return false
	var tem_uni_en := false
	for m in mods:
		if not _option_mapa(m,AudioMapa.MAPA_DIALOGO_EN).is_empty():
			return false
		if not _option_mapa(m,AudioMapa.MAPA_UNISSONO_EN).is_empty():
			tem_uni_en = true
	return tem_uni_en

func _dialogo_ingles_tem() -> bool:
	for m in mods:
		if not _option_mapa(m,AudioMapa.MAPA_DIALOGO_EN).is_empty():
			return true
	return false

# O Misto precisa do mapa certo do idioma do jogo (Vozes de 28/12 em diante).
func _tem_misto() -> bool:
	var arq := AudioMapa.MAPA_MISTO_EN if _jogo_em_ingles() else AudioMapa.MAPA_MISTO
	for m in mods:
		if not _option_mapa(m,arq).is_empty():
			return true
	return false

func _vozes_duplas_modos() -> Array:
	var modos := ["unissono","dialogo"]
	if _tem_misto():
		modos.append("misto")
	return modos

func _vozes_duplas_rotulo() -> String:
	var ing := _jogo_em_ingles()
	var modo := vozes_duplas
	if modo == "misto" and not _tem_misto():
		modo = "unissono"
	if _uni_ingles_ativo():
		return "Uníssono em inglês"
	if modo == "misto":
		return "Misto em inglês" if ing else "Misto"
	if modo == "dialogo":
		return "Diálogo em inglês" if (ing and _dialogo_ingles_tem()) else "Diálogo"
	return "Uníssono em inglês" if (ing and _dialogo_ingles_tem()) else "Uníssono"

func _tem_unissono() -> bool:
	for m in mods:
		if not _option_mapa(m,AudioMapa.MAPA_UNISSONO).is_empty():
			return true
	return false

func _language_set(on: bool) -> void:
	# Historical ROM patches remain blocked until full native translation is proven.
	for id in PT_IDS:
		choices.erase(id)
	_group_set("catalogo_interface",false)
	_group_set("texto_nativo",false)
	_group_set("textos_jogo",false)
	if on:
		_group_set("textos_jogo",true)   # DEV09: nomes, menus e combate em PT na interface Abalone
		for m in mods:
			if m["id"] == "idioma_ptbr_nativo":
				var text_opt := _option_for(m,"texto_nativo")
				if not text_opt.is_empty():
					choices[m["id"]] = text_opt["id"]
					break
		for m in mods:
			if m["id"] == "idioma_interface":
				var opt := _option_for(m,"catalogo_interface")
				if not opt.is_empty():
					choices[m["id"]] = opt["id"]
	_vozes_duplas_atualiza()

# The duo/trio module follows the duo preference and, in unison, the game language (1.1.0). Voices off stay off.
func _vozes_duplas_atualiza() -> void:
	for m in mods:
		var segue_idioma := not _option_mapa(m,AudioMapa.MAPA_UNISSONO).is_empty() or not _option_mapa(m,AudioMapa.MAPA_SOLO_EN).is_empty()
		if choices.has(m["id"]) and segue_idioma and Mods.chosen(m,choices).has("mapa_voz"):
			choices[m["id"]] = _option_voz(m)["id"]

func _wide_options() -> Dictionary:
	var selected := {}
	for m in mods:
		var id: String = m["id"]
		if not WIDE_PROFILE.has(id):
			continue
		for opt in m["options"]:
			if opt["id"] == WIDE_PROFILE[id]:
				selected[id] = opt["id"]
				break
	# Dependencies must not activate without the installed 16:9 module.
	if not selected.has("apresentacao_widescreen"):
		return {}
	return selected

func _wide_on() -> bool:
	for m in mods:
		if WIDE_PROFILE.has(m["id"]) and Mods.chosen(m,choices)["id"] != m["options"][0]["id"]:
			return true
	return false

func _wide_complete() -> bool:
	var selected := _wide_options()
	if selected.is_empty():
		return false
	for id in selected:
		if choices.get(id,"") != selected[id]:
			return false
	return true

func _wide_set(on: bool) -> void:
	choices.erase("margens_widescreen")
	var selected := _wide_options() if on else {}
	for id in WIDE_PROFILE:
		choices.erase(id)
	for id in selected:
		choices[id] = selected[id]

func _advanced_mods() -> Array:
	var result: Array = []
	for m in mods:
		if m["id"] == "margens_widescreen" or WIDE_PROFILE.has(m["id"]) or m["id"] in PT_IDS or not _option_for(m,"texto_nativo").is_empty() or not _option_for(m,"catalogo_interface").is_empty() or not _option_for(m,"textos_jogo").is_empty() or not _option_for(m,"mapa_voz").is_empty():
			continue
		result.append(m)
	return result

func _scan_inbox() -> void:
	inbox_entries.clear()
	marked.clear()
	_refresh_mods()
	var d := DirAccess.open(root)
	for path in _source_files():
		var check: Dictionary = Mods.pacote_conferir(path)
		var e := {"path":path,"name":String(path).get_file(),"dir":false,"ids":[],"digest":"","state":"Inválido","desc":"Pacote inválido ou incompatível."}
		if check["ok"]:
			var ids: Array = check["mods"].keys()
			e["ids"] = ids
			e["digest"] = FileAccess.get_sha256(path)
			var existing := 0
			var matching := 0
			for id in ids:
				if d != null and (d.dir_exists(id) or d.file_exists(id) or d.is_link(id)):
					existing += 1
					if _source_receipt(id) == e["digest"]:
						matching += 1
			if existing == 0:
				e["state"] = "Disponível"
				e["desc"] = "Marque para instalar. Depois configure as opções."
			elif matching == ids.size() and existing == ids.size():
				e["state"] = "Instalado"
				e["desc"] = "Já instalado. Configure em Mods; não precisa importar novamente."
			else:
				e["state"] = "Conflito"
				e["desc"] = "Já existem módulos de outra versão. Remova o pacote antigo em Mais opções."
		inbox_entries.append(e)

func _inbox_value(e: Dictionary) -> String:
	if e["state"] == "Disponível":
		return "✓ Marcado" if marked.has(e["path"]) else "□ Disponível"
	if e["state"] == "Instalado":
		var active := 0
		for m in mods:
			if m["id"] in e["ids"] and Mods.chosen(m,choices)["id"] != m["options"][0]["id"]:
				active += 1
		return "✓ Ativo %d/%d" % [active,e["ids"].size()] if active > 0 else "✓ Instalado"
	return String(e["state"])

func _browser_entries() -> Array:
	if browser_kind == "mod":
		return inbox_entries
	var out: Array = []
	if browser_dir.is_empty():
		for c in LocalRom.pastas_comuns():
			out.append({"path":c["path"],"name":"📁 "+String(c["nome"]),"dir":true})
		return out
	var d := DirAccess.open(browser_dir)
	if d == null:
		return out
	d.include_hidden = false
	var dirs := d.get_directories()
	dirs.sort()
	for n in dirs:
		out.append({"path":browser_dir.path_join(n),"name":"📁 "+n,"dir":true})
	var files := d.get_files()
	files.sort()
	for n in files:
		var ext := n.get_extension().to_lower()
		if (browser_kind == "mod" and ext == "trsmod") or (browser_kind != "mod" and (ext in LocalRom.EXT_ROM or ext in LocalRom.EXT_COMPACTADO)):
			out.append({"path":browser_dir.path_join(n),"name":n,"dir":false})
	return out

func _browser_rows() -> Array:
	var entries := _browser_entries()
	if browser_kind == "mod":
		var pages_mod := maxi(1,ceili(float(entries.size())/PAGE))
		browser_page = clampi(browser_page,0,pages_mod-1)
		var items: Array = [_line("browser_cancel","Voltar aos recursos","","acao","Fecha a lista de arquivos sem alterar os recursos instalados."),
			_line("browser_refresh","Atualizar pasta mods","","acao","Copie os arquivos .trsmod para a pasta mods ao lado de JOGAR e atualize a lista."),
			_line("browser_apply","Instalar marcados",str(marked.size()),"acao","Instala somente os arquivos marcados, sem ativar automaticamente.")]
		if pages_mod > 1:
			items.append(_line("browser_page","Página","%d / %d" % [browser_page+1,pages_mod],"escolha","Exibe os demais arquivos disponíveis."))
		for i in range(browser_page*PAGE,mini(entries.size(),(browser_page+1)*PAGE)):
			var e: Dictionary = entries[i]
			items.append(_line("browser_item:"+str(i),e["name"],_inbox_value(e),"acao" if e["state"] == "Disponível" else "info",e["desc"]))
		if entries.is_empty():
			items.append(_line("browser_empty","Pasta mods vazia","","info","Copie os arquivos .trsmod para: "+inbox))
		return items
	var pages := maxi(1,ceili(float(entries.size())/PAGE))
	browser_page = clampi(browser_page,0,pages-1)
	var rows: Array = [_line("browser_cancel","Voltar","", "acao","Cancela a seleção sem alterar seus arquivos."),
		_line("browser_auto","Procurar a ROM sozinho","","acao","Olha Downloads, Área de trabalho, Documentos e a pasta pessoal atrás do arquivo certo e usa o que achar. Só lê; nada é alterado nem enviado."),
		_line("browser_parent","Pasta anterior" if not browser_dir.is_empty() else "Início da lista","↑","acao",browser_dir if not browser_dir.is_empty() else "Você está na lista de lugares comuns. Escolha uma pasta abaixo.")]
	if DisplayServer.has_feature(DisplayServer.FEATURE_NATIVE_DIALOG_FILE) and browser_kind != "mod":
		rows.append(_line("browser_native","Abrir o seletor do sistema","","acao","Abre a janela de escolher arquivo do seu computador. Você também pode arrastar o arquivo da ROM para esta janela."))
	else:
		rows.append(_line("info","Dica: arraste o arquivo","","info","Você também pode arrastar o arquivo da ROM (.sfc ou .smc) de uma pasta para esta janela."))
	if browser_kind == "mod":
		rows.append(_line("browser_apply","Importar selecionados","%d" % marked.size(),"acao","Importa os arquivos marcados, sem ativá-los automaticamente."))
	if pages > 1:
		rows.append(_line("browser_page","Página","%d / %d" % [browser_page+1,pages],"escolha",browser_dir))
	for i in range(browser_page*PAGE,mini(entries.size(),(browser_page+1)*PAGE)):
		var e: Dictionary = entries[i]
		var value: String = "›" if e["dir"] else (("✓" if marked.has(e["path"]) else "□") if browser_kind == "mod" else "›")
		rows.append(_line("browser_item:"+str(i),e["name"],value,"acao",e["path"]))
	if entries.is_empty():
		rows.append(_line("browser_empty","Nenhum arquivo .sfc ou .smc aqui","","info",browser_dir+"\nSe a ROM estiver dentro de um .zip, extraia antes. Use \"Pasta anterior\" para procurar em outro lugar."))
	return rows

# Acrescenta "Precisa de / Conflita com" na descricao das linhas de mods que declaram relacoes.
func _menu_linhas(tab: String) -> Array:
	var rows: Array = _menu_linhas_base(tab)
	for r in rows:
		var id := String(r.get("id", ""))
		if id.begins_with("mod:"):
			var m := Mods._achar(mods, id.trim_prefix("mod:"))
			if not m.is_empty():
				r["desc"] = String(r["desc"]) + Mods.relacoes_texto(mods, m, InterfaceLanguage.compose("Precisa de:"), InterfaceLanguage.compose("Conflita com:"))
	return rows

func _menu_linhas_base(tab: String) -> Array:
	var rows: Array = []
	if _game_running() and (not converter.embedded or tab=="jogar"):
		rows.append(_line("continuar","Retomar partida","","acao","Volta à mesma partida, na mesma janela. Home (teclado ou controle) também retoma." if converter.embedded else "Volta à janela do jogo sem reiniciar."))
		if converter.embedded and not pending_recovery:
			rows.append(_line("salvar_partida","Salvar","","acao","Grava o jogo neste ponto, à parte dos 9 jogos (substitui o anterior salvo pela pausa). Em luta, cena ou transição não dá: o motivo aparece aqui."))
			rows.append(_line("encerrar_partida","Salvar e sair","","acao","Grava o jogo neste ponto e fecha a partida. Para voltar: Jogar › Continuar de onde parei."))
		rows.append(_line("info","Partida pausada","","info","As opções podem ser consultadas. Alterações que exigem reinício estão bloqueadas até encerrar a partida."))
		return rows
	if (browser_kind=="mod" and tab=="rom") or (browser_kind in ["rom","rom_preparo"] and tab=="jogar"):
		return _browser_rows()
	if GRUPO_ABA.has(tab):
		if option_group != GRUPO_ABA[tab]:
			page = 0
		option_group = GRUPO_ABA[tab]
		tab = "opcoes"
	match tab:
		"jogar":
			return _play_rows()
		"rom":
			rows.append(_line("secao","Instalar","","secao"))
			rows.append(_line("instalar_todos","Instalar todos os mods da pasta","%d arquivos" % _source_files().size(),"acao","Instala os pacotes .trsmod compatíveis da pasta mods, preservando as escolhas já feitas."))
			rows.append(_line("importar_mod","Escolher mods para instalar","","acao","Mostra os arquivos .trsmod da pasta mods para marcar um por um."))
			if not packages.is_empty():
				rows.append(_line("secao","Remover","","secao"))
				rows.append(_line("pacote","Mod instalado",str(packages[pkg_idx]),"escolha","Escolha o mod que deseja remover."))
				rows.append(_line("remover","Remover o mod escolhido","","acao","Pede confirmação antes de remover; não apaga partidas."))
			rows.append(_line("secao","Criar","","secao"))
			rows.append(_line("sprite_lab","Laboratório de sprites","Abrir","acao","Troque um sprite oficial por um sprite seu: escolha a imagem do jogo, envie o seu PNG, veja a prévia e clique em Usar novo sprite. Depois ligue o mod Meus sprites aqui na lista. Abre uma página no seu navegador, só neste computador."))
			rows.append(_line("secao","Ajuda","","secao"))
			rows.append(_line("info","Onde ficam os arquivos","","info",_rom_guidance()))
			rows.append(_line("info","A ROM não se instala aqui","","info","A preparação da ROM acontece ao escolher Jogar. Esta aba cuida só dos mods."))
		"sobre":
			rows.append(_line("info","The Rainbow Shell",release_updates.installed if release_updates!=null and not release_updates.installed.is_empty() else "DEV09","info","Produção e direção criativa: Capivara Elétrica. Canal: @CapivaraEletricaLab. Projeto independente; Chrono Trigger pertence aos seus titulares."))
			rows.append(_line("chamado_abrir","Enviar chamado","","acao","Relate um bug, dê uma sugestão ou peça uma inclusão. O texto vai direto para o canal, sem sair daqui."))
			rows.append(_line("update_check","Verificar atualizações",_update_status(),"acao","Consulta opcional ao GitHub oficial. Nenhuma conexão é necessária para jogar."))
			if _update_available(): rows.append(_line("update_download","Baixar atualização",release_updates.latest,"acao",_update_description()))
			rows.append(_line("info","Licenças","","info","Consulte os arquivos de licença e créditos fornecidos no pacote. Nenhuma ROM é distribuída com o motor."))
		"estados":
			var save_path := Converter.pasta_save(data).path_join("ct_sram.srm")
			var current := _save_bytes(save_path)
			var backup := _save_bytes(save_path+".bak")
			rows.append(_line("secao","Seus jogos","","secao"))
			rows.append(_line("info","Salve dentro do jogo","","info","Esta edição usa uma pasta própria. Outros saves não são migrados automaticamente."))
			rows.append(_line("info","Jogos 1–3",_save_summary(current),"info",save_path))
			for n in [2,3]:
				rows.append(_line("info","Jogos %d–%d" % [(n-1)*3+1,n*3],_save_summary(_save_bytes(save_path+".page%d" % n)),"info","Página independente; use esquerda/direita no menu do jogo."))
			rows.append(_line("open_save_folder","Abrir pasta de saves e capturas","","acao","Abre a pasta local para copiar seus saves e capturas sem alterá-los."))
			if not _game_running():
				rows.append(_line("srm_open","Importar save (.srm / .rsave)","","acao","Copie arquivos para a pasta de importação do Rainbow Shell."))
				if _save_total_slots()>0: rows.append(_line("rsave_export_menu","Exportar save (.rsave)","","acao","Cria uma cópia independente de um slot convencional."))
			rows.append(_line("secao","Cópias automáticas","","secao"))
			rows.append(_line("auto_checkpoint","Cópia ao salvar (checkpoint automático)","Ligado" if converter.auto_checkpoint and game_mode!="original" else "Desligado","info" if game_mode=="original" else "escolha","Cria uma cópia ao abrir a tela nativa de salvar. Não grava fora dos pontos permitidos."))
			rows.append(_line("quick_checkpoint","Cópia rápida com F6 (checkpoint rápido)","Ligado" if converter.quick_checkpoint and game_mode!="original" else "Desligado","info" if game_mode=="original" else "escolha","F6 na tela nativa de salvar; restaure aqui com o jogo fechado."))
			rows.append(_line("secao","Recuperar um save","","secao"))
			rows.append(_line("info","Cópia anterior",_save_summary(backup),"info","Verificação de tamanho, assinatura e checksum dos slots."))
			if _save_slots(backup)>0:
				rows.append(_line("restore_battery","Recuperar cópia anterior","","acao","Exige confirmação. Preserva o save atual em arquivo separado. Feche todas as instâncias do jogo."))
			for item in [[".auto","Automático","restore_auto"],[".quick","Rápido","restore_quick"]]:
				var checkpoint := _save_bytes(save_path+item[0])
				rows.append(_line("info","Checkpoint "+item[1],_save_summary(checkpoint),"info","Cópia SRAM separada, não um estado instantâneo."))
				var previous := _save_bytes(save_path+item[0]+".bak")
				rows.append(_line("info","Cópia anterior — "+item[1],"Válida" if _slot_valid(previous,0) else "Ausente ou inválida","info","Backup independente do checkpoint."))
				if not FileAccess.file_exists(Converter.pasta_save(data).path_join("ct_sram.recovery.srm")):
					if _slot_valid(checkpoint,0):
						rows.append(_line(item[2],"Preparar recuperação "+item[1],"","acao","Cria sessão separada; não substitui o save manual."))
					if _slot_valid(previous,0):
						rows.append(_line(item[2]+"_backup","Recuperar cópia anterior — "+item[1],"","acao","Usa o backup validado em sessão separada."))
			var recovery := _save_bytes(Converter.pasta_save(data).path_join("ct_sram.recovery.srm"))
			rows.append(_line("info","Sessão de recuperação",_save_summary(recovery),"info","Save independente. Para iniciar outra recuperação, arquive esta sessão com o jogo fechado."))
			if _save_slots(recovery)>0:
				rows.append(_line("play_recovery","Jogar recuperação","","acao","Carregue o slot 1 no menu do jogo. Saves normais preservados; checkpoints desligados nesta sessão."))
			var legacy := _save_bytes(data.path_join("ct_sram.srm"))
			rows.append(_line("secao","Save antigo","","secao"))
			rows.append(_line("info","Save compartilhado antigo",_save_summary(legacy),"info","O original permanece intacto."))
			if _save_slots(legacy)>0 and not FileAccess.file_exists(save_path) and not FileAccess.file_exists(save_path+".bak"):
				rows.append(_line("import_legacy_save","Copiar save antigo","","acao","Não sobrescreve os saves do jogo. Feche todas as instâncias do jogo."))
		"opcoes":
			var original := game_mode=="original"
			if option_group==3:
				rows.append(_line("secao","Modo de jogo","","secao"))
				rows.append(_line("game_mode","Modo de jogo","Original" if original else "Rainbow Shell","escolha","Original desativa todos os mods e aprimoramentos na próxima partida. Rainbow Shell recupera suas preferências anteriores."))
				rows.append(_line("secao","Aparência","","secao"))
				rows.append(_line("tema_visual","Tema da interface",_tema_nome(tema_visual),"escolha","Altera a aparência do menu. Os quatro temas também vestem as janelas do jogo; o Time Egg (azul-índigo e âmbar) traz as abas no alto. Não muda as regras."))
				rows.append(_line("secao","Idioma","","secao"))
				if original:
					rows.append(_line("interface_language","Idioma","English" if converter.interface_language=="en" else "Português (Brasil)","escolha","Idioma do launcher; o jogo original permanece em inglês."))
				else:
					# 27/12: one language option. It switches the launcher, the in-game screens, the dialogue and the voices together.
					rows.append(_line("interface_language","Idioma","English" if converter.interface_language=="en" else "Português (Brasil)","escolha","Troca tudo de uma vez: menus, telas do jogo, diálogos e vozes. Vale na próxima partida."))
					rows.append(_line("crono_falante","Crono falante","Ligado" if converter.crono_falante else "Desligado","escolha","Experimental: somente falas homologadas do catálogo Idioma. Sem catálogo aprovado, nada muda. Requer a interface moderna no jogo ligada. Vale na próxima partida."))
					if converter.interface_language!="en":
						rows.append(_line("nomes_originais","Nomes originais","Ligado" if converter.nomes_originais else "Desligado","escolha","Textos, menus e descrições em português, mas os nomes de itens, técnicas, inimigos e cidades ficam como no jogo original (em inglês). Para quem quer a nostalgia de antigamente. Desligado: tudo em português. Vale na próxima partida."))
			elif original:
				rows.append(_line("mode_disabled","Mods e aprimoramentos","Desligado","info","Vozes, tradução, tela ampla, instrumentos, filtros, modo profundidade, voxel e alterações de combate ficam desativados no modo Original. Para ligar, use Geral › Modo de jogo."))
			if original:
				if option_group==0: _display_rows(rows)
				if option_group==1: _append_menu_music_row(rows)
				if option_group==4: _append_acess_rows(rows)
				return rows
			if option_group==0:
				rows.append(_line("secao","Janela","","secao"))
				_display_rows(rows)
				rows.append(_line("secao","Imagem","","secao"))
				_append_video_rows(rows)
			if option_group==5:
				rows.append(_line("secao","Câmera","","secao"))
				if _wide_options().is_empty():
					rows.append(_line("native_wide","Tela ampla", "Original" if native_wide=="off" else native_wide,"escolha","Amplia a câmera nos cenários compatíveis sem margens Steam. Não altera colisões. Vale na próxima partida."))
				else:
					rows.append(_line("widescreen","Tela ampla (16:9)","Ligado" if _wide_complete() else ("Parcial" if _wide_on() else "Desligado"),"escolha","Perfil externo de campo amplo. Vale na próxima partida."))
				rows.append(_line("secao","Mapa-múndi","","secao"))
				rows.append(_line("mapa_hd","Sprites HD - Mapa","Ligado" if converter.mapa_hd else "Desligado","escolha","Os sete personagens do grupo e a Epoch redesenhados em alta definição no mapa-múndi, com caminhada e poses de espera. Só o mapa muda: cidades e batalhas continuam com os originais. No tema Rebirth, as nuvens e a água do mapa voltam a ser as do jogo. Vale na próxima partida."))
			if option_group==6:
				rows.append(_line("secao","Janelas do jogo","","secao"))
				rows.append(_line("ui_abalone","Interface moderna no jogo","Ligado" if converter.ui_abalone else "Desligado","escolha","Menus, diálogos e combate desenhados com os painéis e a fonte lisa do tema escolhido, por cima da imagem do jogo. Desligado: janelas e letras originais. Vale na próxima partida."))
				rows.append(_line("menu_batalha","Menu de combate","Compacto" if converter.menu_batalha_compacto else "Clássico","escolha","Compacto: a lista de comandos abre ao lado de quem vai agir e a equipe fica em cartões pequenos no canto de cima. Clássico: a faixa larga embaixo. Requer a interface moderna. Vale na próxima partida."))
				rows.append(_line("texto_veloc","Velocidade do texto dos diálogos",["Original","Rápida","Muito rápida"][converter.texto_veloc-1],"escolha","Quantas letras aparecem por quadro nas janelas de diálogo. Original: uma por quadro, como no cartucho. Rápida (padrão): duas. Muito rápida: três. Só vale com a interface moderna ligada. Vale na próxima partida."))
				_append_extras(rows, 6)
				rows.append(_line("secao","Retratos","","secao"))
				_append_retratos_row(rows)
				rows.append(_line("secao","Mapa","","secao"))
				rows.append(_line("minimapa","Minimapa do mapa-múndi","Ligado" if converter.minimapa else "Desligado","escolha","Um mapinha sempre visível no canto superior esquerdo enquanto você anda pelo mundo. Também pode ser ligado ou desligado durante a partida, na caixa do Start."))
				rows.append(_line("map_history","Minimapa e áreas exploradas","Ligado" if converter.map_history else "Desligado","escolha","Mostra as células visitadas no mapa-múndi. F7 alterna entre pequeno, ampliado e oculto. Dourado: posição atual; verde: visitado; escuro: desconhecido. Histórico gravado com o slot. Vale na próxima partida."))
			if option_group==1:
				rows.append(_line("secao","Vozes","","secao"))
				rows.append(_line("vozes","Vozes de combate","Ligado" if _group_on("mapa_voz") else "Desligado","escolha" if not _voice_mods().is_empty() else "info","Ativa as falas de golpes e técnicas dos personagens. Não é dublagem dos diálogos narrativos."))
				if _tem_unissono():
					rows.append(_line("vozes_duplas","Falas das técnicas em dupla e trio",_vozes_duplas_rotulo(),"info" if _uni_ingles_ativo() else "escolha","Diálogo: um personagem chama e o outro responde com o nome da técnica. Uníssono: todos dizem o nome da técnica ao mesmo tempo; com o jogo em inglês, dizem o nome original em inglês. Misto: a cada golpe o jogo sorteia, uníssono na maioria das vezes e diálogo de vez em quando (nunca dois diálogos seguidos). Vale na próxima partida."))
				rows.append(_line("secao","Música e efeitos","","secao"))
				_append_audio_rows(rows)
				_append_extras(rows, 1, "Sincronização")
				rows.append(_line("secao","Menu","","secao"))
				_append_menu_music_row(rows)
			if option_group==4:
				_append_acess_rows(rows)
				rows.append(_line("info","Vale na hora","","info","Preferência do launcher, aplicada imediatamente."))
				return rows
			if option_group==2:
				rows.append(_line("secao","Durante a luta","","secao"))
				rows.append(_line("cursor_segue","Cursor segue quem está pronto","Ligado" if converter.cursor_segue else "Desligado","escolha","Quando a barra de um personagem enche e o cursor está parado no card de outro em que você ainda não mexeu, o cursor passa para quem acabou de ficar pronto. Desligado: como no original (o cursor fica com o primeiro; esquerda e direita trocam). Vale na próxima partida."))
				rows.append(_line("ataque_auto","Ataque automático","Ligado" if converter.ataque_auto else "Desligado","escolha","Na luta, o personagem que fica pronto e que você não toca ataca sozinho com o ataque físico (como na versão da Steam). Para assumir o comando, é só apertar qualquer tecla no card dele: ele não ataca mais naquela vez. Desligado: você escolhe tudo. Vale na próxima partida."))
				if not original: rows.append(_line("barra_inimigo","Barra de vida dos inimigos",["Desligado","Sempre","Com ? até derrotar"][converter.barra_inimigo],"escolha","Mostra embaixo de cada inimigo a vida que resta e, na linha fina laranja, quanto falta para ele agir. O que ele acabou de perder fica em vermelho por um instante, e o nome aparece em quem você escolhe como alvo. Sempre: em todas as lutas, inclusive chefes. Com ? até derrotar: a vida fica com um ? até você vencer aquele inimigo pela primeira vez; a lista fica com cada save e vai junto para o New Game+. Precisa da interface do Abalone ligada. Vale na próxima partida."))
			if option_group==0: _append_extras(rows, 0, "Personagens")
			if option_group==2: _append_extras(rows, 2, "Animações e ritmo")
			if option_group==3: _append_extras(rows, 3, "Outros recursos")
			if option_group==3 and not original:
				rows.append(_line("secao","Restaurar","","secao"))
				rows.append(_line("recommended","Restaurar configuração recomendada","","acao","Volta às escolhas recomendadas de idioma, vozes e apresentação; mantém seus salvamentos."))
			if option_group==2:
				rows.append(_line("secao","Balanceamento","","secao"))
				rows.append(_line("balanceamento","Balanceamento de combate",["Original","Equilibrado","Desafiador"][converter.balanceamento],"escolha","Equilibrado: técnicas e tiros fracos ganham força, e ter nível alto não tira a graça das lutas. Desafiador: além disso, inimigos batem mais e chefes resistem mais. Original: os números do cartucho. Vale na próxima partida."))
			if rows.is_empty():
				rows.append(_line("info","Sem recursos disponíveis","","info","Mods podem ser instalados em Configurações > Mods."))
		"controles", "teclado", "gamepad":
			if tab == "teclado": ctrl_dispositivo = 0
			elif tab == "gamepad": ctrl_dispositivo = 1
			rows.append(_line("ctrl_dispositivo","Configurar","Teclado" if ctrl_dispositivo == 0 else "Controle","escolha","Escolha se vai trocar as teclas do teclado ou os botões do controle."))
			rows.append(_line("secao","Teclas" if ctrl_dispositivo == 0 else "Botões","","secao"))
			for acao in CTRL_ACOES:
				rows.append(_line("ctrl:"+acao,String(CTRL_NOMES[acao]),_ctrl_valor(acao),"acao","Confirme e pressione a nova %s. Esc cancela. Teclas/botões já usados são recusados." % ("tecla" if ctrl_dispositivo == 0 else "botão do controle")))
			rows.append(_line("ctrl_restaurar","Restaurar padrão","","acao","Volta ao mapa oficial do jogo: A aceita, B cancela, X corre, Y abre o menu, Start pausa."))
			rows.append(_line("secao","Atalhos","","secao"))
			rows.append(_line("info","Mapa do jogo","Personalizado" if ctrl_personalizado else "Padrão","info","Home ou F1 abre o Abalone; no controle, também Start > Menu do Rainbow Shell (no Windows o botão central do controle pode abrir a Xbox Game Bar). Os comandos especiais do jogo continuam separados das ações de navegação."))
			rows.append(_line("info","Navegar nos menus","","info","Setas ou direcional: navegar. Enter ou A: confirmar; Esc ou B: voltar; Q/E ou LB/RB: abas."))
			rows.append(_line("info","Captura PNG","F12","info","Salva a tela como você vê (filtro, janelas e letras do Abalone), na resolução da janela, na pasta de saves da edição."))
			rows.append(_line("info","Modo fotografia","F10","info","Pausa no próximo quadro apresentado. F12 captura; F10 ou Esc retoma. HUD do jogo permanece; controles virtuais ocultos."))
	return rows

func _append_acess_rows(rows: Array) -> void:
	rows.append(_line("secao","Luz e movimento","","secao"))
	rows.append(_line("acess_efeitos","Reduzir efeitos luminosos","Ligado" if acess_reduzir else "Desligado","escolha","Reduz as luzes decorativas e as transições do Abalone. Não muda o jogo."))
	rows.append(_line("secao","Texto","","secao"))
	rows.append(_line("acess_texto","Escala do texto","%d%%" % acess_escala,"escolha","Aumenta as letras do launcher e da interface moderna no jogo (100, 115 ou 125%). Células densas mantêm o tamanho seguro; interface original não muda."))

# Abas antigas "teclado" e "gamepad" viraram "controles": ao pedir uma delas, já abre no dispositivo certo.
func _aba_alias(id: String) -> void:
	if id == "teclado": ctrl_dispositivo = 0
	elif id == "gamepad": ctrl_dispositivo = 1

func _feature_description(id: String, blocked: bool) -> Array:
	match id:
		"personagens_hd": return ["Personagens em HD","Crono e companheiros redesenhados em alta definição nas cenas de campo: cada passo segue a pose do sprite original. Mapa-múndi e batalhas continuam com os sprites do jogo. Vale na próxima partida."]
		"modo_25d": return ["Modo profundidade","Simula profundidade, sombras e luz no campo. Leve ou forte ajusta a intensidade; o modo luz e profundidade é experimental. Não é voxel 3D."]
		"janelas_transparentes": return ["Aparência das janelas de diálogo e combate","Altera a transparência dos painéis ou aplica o tema perolado Abalone. Os textos e comandos originais são preservados."]
		"magias_rapidas": return ["Velocidade das animações de magia","Acelera animações de técnicas (150% ou 200%). Não é um ajuste de dano ou dificuldade."]
		"temporizacao": return ["Sincronização de som e carregamento","Original mantém a sincronização quadro a quadro. As alternativas experimentais podem mudar a espera pelo áudio; use Original em caso de falhas."]
	if blocked:
		return ["Sprites em alta definição","Ainda não homologado; os sprites originais permanecem ativos."]
	return [id.capitalize(),"Recurso adicional instalado. Consulte a documentação do pacote antes de alterar; vale na próxima partida."]

const NATIVE_WIDE := ["off","16:9","16:10","21:9"]
const NATIVE_DEPTH := ["off"]
const NATIVE_DEPTH_LABELS := {"off":"Desligado"}
var native_effect := "original"
var native_wide := "16:9"
var native_depth := "off"
var native_voxel := false
func _native_effect_valid(token: String) -> bool:
	return token in ["original","scanlines","v1_000","v1_001","v1_100","v1_101"]
func _has_depth_module() -> bool:
	return false
func _depth_active() -> bool:
	return false
func _voxel_video_conflict() -> bool:
	return false
func _voxel_normalize() -> bool:
	native_depth = "off"
	native_voxel = false
	converter.mmpx = false
	_group_set("profundidade",false)
	return false
func _native_visual_prepare() -> void:
	converter.native_voxel = false
	converter.mmpx = false
	converter.adaptive_render = false
	converter.native_effect = native_effect if _video_choice().is_empty() else ""
	converter.native_wide = native_wide if _wide_options().is_empty() else ""
	converter.native_depth = ""
func _video_choice() -> String:
	for m in mods:
		if m["id"] == "efeitos_video":
			return String(Mods.chosen(m,choices)["id"])
	return ""

func _video_state() -> Array:
	var id := _video_choice()
	if id.is_empty(): id = native_effect
	var crop := id in ["v1_001","v1_101"]
	if filtro_abalone in FILTROS_ABALONE:
		return [filtro_abalone,1,false,crop]
	if id == "scanlines":
		return ["scanlines",1,false,false]
	if id in ["v1_000","v1_001","v1_100","v1_101"]:
		return ["suave" if id[3]=="1" else "nitido",1,false,crop]
	return ["nitido",1,false,false]

func _append_video_rows(rows: Array) -> void:
	var v := _video_state()
	var special: bool = v[0] in VIDEO_FIXOS
	var shown_style: String = video_candidate if not video_candidate.is_empty() else String(v[0])
	if not VIDEO_LABELS.has(shown_style): shown_style = "nitido"
	rows.append(_line("video_style","Estilo da imagem",String(VIDEO_LABELS[shown_style]),"escolha","← → troca o filtro na hora (vale também na partida em pausa). Roda em 1x nativo para máximo desempenho."))
	rows.append(_line("video_crop","Recorte de bordas (overscan)","Ligado" if v[3] else "Desligado","info" if special else "escolha","Recorta as bordas excedentes da imagem original. Desligue se algum elemento ficar cortado."))

func _video_change(id: String, delta: int) -> void:
	var v := _video_state()
	var special: bool = v[0] in VIDEO_FIXOS
	match id:
		"video_style":
			v[0] = VIDEO_STYLES[posmod(VIDEO_STYLES.find(v[0])+delta,VIDEO_STYLES.size())]
		"video_crop":
			if special: return
			v[3] = not v[3]
	converter.mmpx = false
	filtro_abalone = String(v[0]) if v[0] in FILTROS_ABALONE else ""
	var next: String = "scanlines" if v[0] == "scanlines" else "v1_%d0%d" % [int(v[0]=="suave"),int(v[3])]
	if next == "v1_000": next = "original"
	if _video_choice().is_empty():
		native_effect = next
		return
	for m in mods:
		if m["id"] == "efeitos_video":
			for opt in m["options"]:
				if opt["id"] == next:
					choices[m["id"]] = next
					return

func _append_menu_music_row(rows: Array) -> void:
	rows.append(_line("menu_music",{"madreperola":"Música do menu Madrepérola","timeegg":"Música do menu Time Egg"}.get(tema_visual,"Música do menu Abalone"),"Ligado" if menu_music_enabled else "Desligado","escolha","Trilha original do launcher. Vale na hora; não toca durante a partida nem altera a música do jogo."))

func _sync_menu_music() -> void:
	if menu_music != null:
		menu_music.sync(menu_music_enabled and menu != null and menu.visible and get_window().visible and not _busy() and DisplayServer.get_name() != "headless")

# 22/12: "Sons novos" junta os mods golpes_novos (sons de golpes e tecnicas) e orquestra (instrumentos) numa linha so.
# Sem um dos dois instalados, cada um continua com a sua linha. Para desfazer, apague a funcao _sons_novos_ativo e os usos.
func _sons_novos_ativo() -> bool:
	return false   # 31/12: cada um com a sua linha (Aprimoramento de FX e Instrumentos)

func _sons_novos_estado() -> int:
	var g := Mods.ativo(Mods._achar(mods,"golpes_novos"),choices)
	var o := Mods.ativo(Mods._achar(mods,"orquestra"),choices)
	return (1 if g else 0) + (2 if o else 0)          # 0 original, 1 so golpes, 2 so orquestra, 3 tudo

const SONS_NOVOS_NOMES := ["Original", "Só golpes", "Só orquestra", "Tudo"]

func _append_audio_rows(rows: Array) -> void:
	var audio_found := false
	if _sons_novos_ativo():
		rows.append(_line("sons_novos","Sons novos",SONS_NOVOS_NOMES[_sons_novos_estado()],"escolha","Golpes e técnicas com sons novos e músicas com instrumentos de verdade (orquestra). Original: o som do chip do jogo. Vale na próxima partida."))
		audio_found = true
	for m in mods:
		if _option_for(m,"audio_externo").is_empty() or (m["id"] == "golpes_novos" and _sons_novos_ativo()):
			continue
		audio_found = true
		var audio_opt: Dictionary = Mods.chosen(m,choices)
		if m["id"] == "golpes_novos" and m["name"] == "Aprimoramento de FX":
			rows.append(_line("mod:golpes_novos","Aprimoramento de FX",String(audio_opt["name"]),"escolha","Efeitos sonoros de golpes, técnicas e campo recriados com menos chiado e mais nitidez. Desligado: o som do chip do jogo. Durante a partida: pause com Home ou F1, mude aqui e retome; vale na hora."))
			continue
		rows.append(_line("mod:"+String(m["id"]),"Áudio: "+String(m["name"]),String(audio_opt["name"]),"escolha","Trilhas e efeitos externos. Apenas um pacote de áudio ativo; vozes de combate independentes."))
	if not audio_found:
		rows.append(_line("audio_info","Trilhas alternativas","Original","info","Importe um pacote de áudio compatível para escolher trilhas alternativas."))
	for m in mods:
		if _option_for(m,"instrumentos").is_empty() or (m["id"] == "orquestra" and _sons_novos_ativo()):
			continue
		var orq_opt: Dictionary = Mods.chosen(m,choices)
		rows.append(_line("mod:"+String(m["id"]),"Instrumentos",String(orq_opt["name"]),"escolha","Orquestra: as músicas do jogo tocam com gravações de instrumentos de verdade (cordas, metais, madeiras, piano, harpa e percussão), nas mesmas notas. Original: o som do chip. Vale na próxima partida."))
	rows.append(_line("gain:music","Volume das músicas externas","%d%%" % audio_gains["music"],"escolha","Não altera a música SPC original."))
	rows.append(_line("gain:effects","Volume dos efeitos externos","%d%%" % audio_gains["effects"],"escolha","Não altera os efeitos SPC originais."))
	rows.append(_line("gain:voice","Volume das vozes","%d%%" % audio_gains["voice"],"escolha","Ajusta o ganho sem alterar o sincronismo."))

# 1.1.0: "Retratos e figuras novos" (capacidade "retratos", no pacote Extensoes): liga e desliga a arte nova dos
# personagens nos menus do jogo. Sem o módulo instalado a linha só informa de onde ele vem.
func _append_retratos_row(rows: Array) -> void:
	var desc := "Troca os rostos e as figuras dos personagens nos menus do jogo (botão Y, salvar, nome) pelas ilustrações novas, nas interfaces Abalone e Madrepérola. Desligado: a arte original do jogo. Requer a interface Abalone. Vale na próxima partida."
	for m in mods:
		if not _option_for(m,"retratos").is_empty():
			rows.append(_line("mod:"+String(m["id"]),"Retratos e figuras novos",String(Mods.chosen(m,choices)["name"]),"escolha",desc))
			return
	rows.append(_line("retratos_info","Retratos e figuras novos","Não instalado","info","Vem no pacote Extensoes.trsmod 1.1.0 ou mais novo. Instale-o em Configurações > Mods."))

# 22/12: ajustes de mods instalados que pertencem ao grupo (com paginas, como antes). Titulo de grupo so se houver linhas.
func _append_extras(rows: Array, group: int, titulo: String = "") -> void:
	var saved := option_group
	option_group = group
	var extra := _grouped_options()
	option_group = saved
	if extra.is_empty():
		return
	if titulo != "":
		rows.append(_line("secao",titulo,"","secao"))
	var pages := maxi(1,ceili(float(extra.size())/PAGE))
	page = clampi(page,0,pages-1)
	for i in range(page*PAGE,mini(extra.size(),(page+1)*PAGE)):
		var m: Dictionary = extra[i]
		var opt: Dictionary = Mods.chosen(m,choices)
		var blocked := not _option_for(m,"sprites_hd").is_empty()
		var detail := _feature_description(String(m["id"]),blocked)
		rows.append(_line("mod:"+String(m["id"]),detail[0],"Indisponível" if blocked else String(opt.get("name",opt["id"])),"info" if blocked else "escolha",detail[1]))
	if pages > 1:
		rows.append(_line("pagina","Mais ajustes","%d / %d" % [page+1,pages],"escolha","Navegue para os demais ajustes desta categoria."))

func _grouped_options() -> Array:
	var out: Array=[]
	for m in _advanced_mods():
		if m["id"] == "efeitos_video" or not _option_for(m,"profundidade").is_empty() or not _option_for(m,"retratos").is_empty() or not _option_for(m,"cenario_hd").is_empty() or not _option_for(m,"mundo_25d").is_empty():   # HD-World: tem página própria no menu principal
			continue
		# 21/12: cada ajuste de mod vai para a aba do seu assunto (3 = Geral, para o que não se encaixa em outra).
		var category:=3
		if not _option_for(m,"audio_externo").is_empty() or not _option_for(m,"instrumentos").is_empty():
			continue                                   # ja tem linha propria em Som (_append_audio_rows): nao repetir como ajuste extra
		if not _option_for(m,"temporizacao").is_empty():
			category=1
		elif not _option_for(m,"tech_rate").is_empty():
			category=2
		elif not _option_for(m,"ui_opacity").is_empty():
			category=6
		else:
			for k in ["efeitos_video","sprites","sprites_hd","personagens_hd"]:
				if not _option_for(m,k).is_empty():
					category=0
					break
		if category==option_group:
			out.append(m)
	return out

func _configuracao_recomendada() -> void:
	# Explicit player action; never silently remove a selection.
	var cenas := {}   # Dobra Viva e Sprites em HD têm botão próprio na tela inicial: o perfil recomendado não os desliga
	for id in ["dobra_viva","sprites_hd"]:
		if choices.has(id): cenas[id] = choices[id]
	choices.clear()
	choices.merge(cenas)
	native_effect="original"; native_wide="16:9"; native_depth="off"; native_voxel=false
	converter.mmpx = false
	filtro_abalone = ""
	_language_set(converter.interface_language != "en")   # restoring never turns an English setup into Portuguese
	_group_set("mapa_voz",true)
	_wide_set(true)
	# R65: 2.5D remains off by default. 1.0.2: the new battle hits, cursor and full time bar (golpes_novos, in Vozes)
	# are on, like the voices; "Original" in Som brings back the chip's own sounds.
	# 1.0.7: the orchestra (orquestra, in Orquestra) is on too; "Instrumentos: Original" in Som brings back the chip's instruments.
	# 1.1.0: the new portraits and figures (retratos_novos, in Extensoes) are on too; the row in Imagem turns them off.
	var profile := {"golpes_novos": "on", "orquestra": "on", "retratos_novos": "ligado"}
	for m in mods:
		if profile.has(m["id"]):
			for opt in m["options"]:
				if opt["id"] == profile[m["id"]]:
					choices[m["id"]] = opt["id"]
	if not _option_present("apresentacao"):
		for id in ["regras_cenario","menus_amplos","objetos_laterais","regras_sequencias"]:
			choices.erase(id)
	_save_choices()
	_msg("Perfil recomendado aplicado. Magias rápidas e temporização alternativa desligadas.")

func _option_present(key: String) -> bool:
	for m in mods:
		if Mods.chosen(m,choices).has(key):
			return true
	return false

func _effective_original(one_shot: bool = false) -> bool:
	return one_shot or game_mode=="original"

# Regras entre recursos nativos (22/12). Dependencia: diorama voxel, Crono falante e menu de combate compacto so existem
# com a "Interface moderna no jogo" (ela desenha as janelas que eles usam); ligar um deles liga a interface junto, e
# desligar a interface desliga os tres. Conflito: HD-2D e diorama voxel nao ficam juntos (o voxel desliga o HD-2D ao ligar,
# e o HD-2D recusa ligar com o voxel ativo); voxel nao convive com MMPX, movimentos suaves, suave e xBR.
func _req_ui(que: String) -> String:
	if converter.ui_abalone:
		return ""
	converter.ui_abalone = true
	return InterfaceLanguage.compose(" Interface moderna no jogo ligada junto: %s precisa dela.") % InterfaceLanguage.compose(que)

func _ui_dependentes() -> Array:
	var nomes: Array = []
	if native_voxel: nomes.append("Diorama 3D voxel")
	if converter.crono_falante: nomes.append("Crono falante")
	if converter.menu_batalha_compacto: nomes.append("Menu de combate compacto")
	for m in mods:
		if not _option_for(m,"retratos").is_empty() and Mods.ativo(m,choices): nomes.append("Retratos e figuras novos")
	return nomes

# Sem a interface moderna nenhum tema aparece dentro da partida: um toque sem querer não pode desligá-la.
func _ui_desligar_confirmar() -> void:
	var dialog := _modal_novo()
	if dialog == null: return
	dialog.title = InterfaceLanguage.compose("Desligar a interface moderna?")
	dialog.dialog_text = InterfaceLanguage.compose("O tema %s deixa de aparecer dentro da partida: menus, diálogos e combate voltam às janelas e letras originais do jogo.") % _tema_nome(tema_visual)
	var nomes := _ui_dependentes()
	if not nomes.is_empty():
		dialog.dialog_text += "\n\n" + InterfaceLanguage.compose("Também desliga: %s.") % ", ".join(nomes.map(func(n): return InterfaceLanguage.compose(n)))
	dialog.ok_button_text = "Desligar"
	dialog.cancel_button_text = "Manter ligada"
	dialog.confirmed.connect(func():
		_modal_fechar(dialog)
		converter.ui_abalone = false
		var cascata := _ui_desliga_dependentes()
		_save_choices()
		_msg("Preferência atualizada. Vale ao iniciar o jogo." + cascata)
		if menu != null: menu.atualizar())
	dialog.canceled.connect(_modal_fechar.bind(dialog))
	dialog.popup_centered()
	dialog.escolher(1)                             # abre em Manter ligada

func _ui_desliga_dependentes() -> String:
	var nomes: Array = []
	if native_voxel:
		native_voxel = false
		nomes.append("Diorama 3D voxel")
	if converter.crono_falante:
		converter.crono_falante = false
		nomes.append("Crono falante")
	if converter.menu_batalha_compacto:
		converter.menu_batalha_compacto = false
		nomes.append("Menu de combate compacto")
	for m in mods:                                    # Retratos e figuras novos: desenhados pela interface moderna
		if not _option_for(m,"retratos").is_empty() and Mods.ativo(m,choices):
			choices[m["id"]] = m["options"][0]["id"]
			nomes.append("Retratos e figuras novos")
	return "" if nomes.is_empty() else InterfaceLanguage.compose(" Desligados junto (dependem dela): %s.") % ", ".join(nomes.map(func(n): return InterfaceLanguage.compose(n)))

var _regras_msg := ""

func _menu_mudar(id: String, delta: int) -> void:
	if id=="tema_visual":
		if delta==0 or converting or preparing: return
		var target: String = TEMAS[posmod(TEMAS.find(tema_visual) + (1 if delta > 0 else -1), TEMAS.size())]
		if not _tema_salvar(target):
			_msg("Não foi possível salvar o tema do launcher.")
			return
		tema_visual = target
		_tema_aplicar_global()
		_sync_menu_music()
		if not _tema_publicar_sessao():
			_msg("Tema salvo. O minimapa será sincronizado ao retomar a partida.")
		return
	if id=="menu_music":
		if delta==0 or _busy(): return
		menu_music_enabled = not menu_music_enabled
		_save_choices()
		_sync_menu_music()
		_msg("Música do menu atualizada.")
		return
	if id=="game_mode":
		if _busy() or delta==0: return
		game_mode = "rainbow_shell" if game_mode=="original" else "original"
		_video_cancel_candidate()
		_invalidate_hd()
		_save_choices()
		_msg("Modo de jogo: Original." if game_mode=="original" else "Modo de jogo: Rainbow Shell.")
		return
	if game_mode=="original" and id in ["mod:dobra_viva","mod:sprites_hd"]:
		game_mode = "rainbow_shell"
	if game_mode=="original" and id not in ["display_mode","display_ratio","display_vsync","display_pular","interface_language","acess_efeitos","acess_texto","option_group","ctrl_dispositivo","browser_page","pacote"]:
		_msg("Recurso desativado no modo Original.")
		return
	if id in ["display_mode","display_ratio","display_vsync","display_pular"]:
		_display_change(id,delta)
		return
	if id in ["video_dedither","video_scale","video_motion"]:
		return   # removidos (desempenho): o motor roda sempre em 1x, sem interpolação
	if id=="video_style":
		var style: String = video_candidate if not video_candidate.is_empty() else String(_video_state()[0])
		var idx_cur: int = maxi(0, VIDEO_STYLES.find(style))
		video_candidate = VIDEO_STYLES[posmod(idx_cur + delta, VIDEO_STYLES.size())]
		_video_apply_candidate()
		return
	if _busy():
		return
	if id in ["native_voxel","native_depth","adaptive_render"]:
		return   # removidos (desempenho): sem 2.5D, voxel nem ajuste automático
	if id in ["native_wide","native_depth"]:
		if _game_running(): return
		if id=="native_wide" and _wide_options().is_empty(): native_wide=NATIVE_WIDE[posmod(NATIVE_WIDE.find(native_wide)+delta,NATIVE_WIDE.size())]
		_save_choices();_msg("Preferência nativa atualizada. Vale ao iniciar o jogo.");return
	if id=="browser_page":
		browser_page = posmod(browser_page+delta,maxi(1,ceili(float(_browser_entries().size())/PAGE)))
		_msg("Página de arquivos atualizada.")
		return
	if id=="vozes_duplas":
		if _uni_ingles_ativo():
			_msg("Com o jogo em inglês, as técnicas em dupla e trio usam sempre o uníssono em inglês (o diálogo é em português).")
			return
		var modos := _vozes_duplas_modos()
		var pos := modos.find("unissono" if (vozes_duplas == "misto" and not _tem_misto()) else vozes_duplas)
		vozes_duplas = modos[posmod(pos + (1 if delta >= 0 else -1),modos.size())]
		if _group_on("mapa_voz"):
			for m in mods:
				if not _option_mapa(m,AudioMapa.MAPA_UNISSONO).is_empty():
					choices[m["id"]] = _option_voz(m)["id"]
		_save_choices()
		_msg("Falas das técnicas em dupla e trio: " + {"unissono":"todos juntos (uníssono).","dialogo":"um chama e o outro responde (diálogo).","misto":"sorteadas a cada golpe (uníssono na maioria das vezes, diálogo de vez em quando)."}[vozes_duplas] + " Vale na próxima partida.")
		return
	if id=="texto_veloc":
		converter.texto_veloc = converter.texto_veloc % 3 + 1
		_save_choices()
		_msg("Velocidade do texto: " + ["original (uma letra por quadro)","rápida (duas por quadro)","muito rápida (três por quadro)"][converter.texto_veloc-1] + ". Vale na próxima partida.")
		return
	if id=="balanceamento":
		converter.balanceamento = (converter.balanceamento + 1) % 3
		_save_choices()
		_msg(["Balanceamento de combate: os números originais do jogo. Vale na próxima partida.","Balanceamento de combate: técnicas esquecidas mais fortes e lutas que não perdem a graça com nível alto. Vale na próxima partida.","Balanceamento de combate: inimigos batem mais e chefes resistem mais. Vale na próxima partida."][converter.balanceamento])
		return
	if id=="mapa_hd":
		converter.mapa_hd = not converter.mapa_hd
		_save_choices()
		_msg("Sprites HD - Mapa: " + ("os sete e a Epoch redesenhados no mapa-múndi." if converter.mapa_hd else "desligado, os bonecos originais.") + " Vale na próxima partida.")
		return
	if id=="barra_inimigo":
		converter.barra_inimigo = posmod(converter.barra_inimigo + delta,3)
		_save_choices()
		_msg("Barra de vida dos inimigos: " + ["desligada, a luta não mostra a vida deles.","aparece embaixo de cada inimigo.","a vida fica com um ? até você derrotar aquele inimigo pela primeira vez."][converter.barra_inimigo] + " Vale na próxima partida.")
		return
	if id=="ataque_auto":
		converter.ataque_auto = not converter.ataque_auto
		_save_choices()
		_msg("Ataque automático: " + ("o personagem pronto que você não toca ataca sozinho; aperte qualquer tecla no card dele para assumir." if converter.ataque_auto else "desligado, você escolhe todos os comandos.") + " Vale na próxima partida.")
		return
	if id=="cursor_segue":
		converter.cursor_segue = not converter.cursor_segue
		_save_choices()
		_msg("Cursor na luta: " + ("vai para quem acabou de ficar pronto." if converter.cursor_segue else "fica com o primeiro pronto, como no original.") + " Vale na próxima partida.")
		return
	if id=="nomes_originais":
		converter.nomes_originais = not converter.nomes_originais
		_save_choices()
		_msg("Nomes originais: " + ("itens, técnicas, inimigos e cidades com os nomes do jogo original; o resto em português." if converter.nomes_originais else "desligado, os nomes também em português.") + " Vale na próxima partida.")
		return
	if id=="crono_falante":
		converter.crono_falante = not converter.crono_falante
		var junto_cf := _req_ui("o Crono falante") if converter.crono_falante else ""
		_save_choices()
		_msg("Preferência gravada. Requer falas homologadas. Vale na próxima partida." + junto_cf)
		return
	if id=="menu_batalha":
		converter.menu_batalha_compacto = not converter.menu_batalha_compacto
		var junto_mb := _req_ui("o menu de combate compacto") if converter.menu_batalha_compacto else ""
		_save_choices()
		_msg("Menu de combate: " + ("compacto, ao lado de quem age." if converter.menu_batalha_compacto else "clássico, a faixa larga embaixo.") + " Vale na próxima partida." + junto_mb)
		return
	if id=="minimapa":
		_minimapa_alternar()
		_msg("Minimapa ligado." if converter.minimapa else "Minimapa desligado.")
		return
	if id in ["map_history","adaptive_render","ui_abalone"]:
		if id=="ui_abalone":
			if converter.ui_abalone:
				_ui_desligar_confirmar()
				return
			converter.ui_abalone=true
		elif id=="map_history":
			converter.map_history=not converter.map_history
		else:
			converter.adaptive_render=not converter.adaptive_render
		_save_choices()
		_msg("Preferência atualizada. Vale ao iniciar o jogo.")
		return
	if id=="auto_checkpoint" or id=="quick_checkpoint":
		if id=="auto_checkpoint":
			converter.auto_checkpoint=not converter.auto_checkpoint
		else:
			converter.quick_checkpoint=not converter.quick_checkpoint
		_save_choices()
		_msg("Opção de checkpoint atualizada. Vale ao iniciar o jogo.")
		return
	if id=="ctrl_dispositivo":
		ctrl_dispositivo = posmod(ctrl_dispositivo+delta,2)
		ctrl_captura = ""
		_msg("Remapeando o " + ("teclado." if ctrl_dispositivo == 0 else "controle."))
		return
	if id=="acess_efeitos" or id=="acess_texto":
		var antes := [acess_reduzir,acess_escala]
		if id=="acess_efeitos":
			acess_reduzir = not acess_reduzir
		else:
			acess_escala = ACESS_ESCALAS[posmod(ACESS_ESCALAS.find(acess_escala)+delta,ACESS_ESCALAS.size())]
		if not _acess_salvar():
			acess_reduzir = antes[0]
			acess_escala = antes[1]
			_msg("Não foi possível gravar a acessibilidade.")
			return
		_acess_aplicar()
		_msg("Acessibilidade do launcher atualizada.")
		return
	if id=="option_group":
		option_group=posmod(option_group+delta,OPTION_GROUPS.size())
		page=0
		_msg("Categoria: "+OPTION_GROUPS[option_group])
		return
	if id.begins_with("gain:"):
		var key := id.trim_prefix("gain:")
		if audio_gains.has(key):
			audio_gains[key] = clampi(int(audio_gains[key])+delta*10,0,100)
			_save_choices()
			_msg("Volume atualizado. Vale ao iniciar o jogo.")
		return
	var previous: Dictionary = choices.duplicate()
	var previous_mmpx: bool = converter.mmpx
	var previous_native: String = native_effect
	var previous_filtro: String = filtro_abalone
	var before := Bridge.conflitos_escolha(mods,previous)
	if id in ["video_style","video_scale","video_motion","video_crop"]:
		_video_change(id,delta)
	elif id == "interface_language" or id == "idioma":   # "idioma": the old id of the separate game language row
		converter.interface_language = "pt" if converter.interface_language == "en" else "en"
		InterfaceLanguage.apply(converter.interface_language)
		_language_set(converter.interface_language != "en")
		_save_choices()
		_msg("Idioma atualizado: menus, diálogos e vozes. Vale na próxima partida.")
		return
	elif id == "vozes":
		_group_set("mapa_voz",not _group_on("mapa_voz"))
	elif id == "widescreen":
		_wide_set(not _wide_on())
	elif id == "browser_page":
		browser_page = posmod(browser_page+delta,maxi(1,ceili(float(_browser_entries().size())/PAGE)))
	elif id == "pagina":
		page = posmod(page+delta,maxi(1,ceili(float((_grouped_options() if GRUPO_ABA.has(menu.ABAS[menu.aba]["id"]) else _advanced_mods()).size())/PAGE)))
	elif id == "pacote" and not packages.is_empty():
		pkg_idx = posmod(pkg_idx+delta,packages.size())
	elif id == "sons_novos" and _sons_novos_ativo():
		var prox := posmod(_sons_novos_estado() + (1 if delta >= 0 else -1), 4)
		var gm := Mods._achar(mods,"golpes_novos")
		var om := Mods._achar(mods,"orquestra")
		choices[gm["id"]] = gm["options"][1]["id"] if prox & 1 else gm["options"][0]["id"]
		choices[om["id"]] = om["options"][1]["id"] if prox & 2 else om["options"][0]["id"]
	elif id.begins_with("mod:"):
		var mid := id.trim_prefix("mod:")
		for m in mods:
			if m["id"] != mid:
				continue
			var opts: Array = m["options"]
			var cur: Dictionary = Mods.chosen(m,choices)
			var index := opts.find(cur)
			var res := Mods.resolver(mods,choices,mid,opts[posmod(index+delta,opts.size())]["id"])
			if String(res["bloqueado"]) != "":
				var bq := String(res["bloqueado"]).split("|")
				if bq[0] == "REQUER_AUSENTE":
					_msg(InterfaceLanguage.compose("Não alterado: %s precisa do mod '%s', que não está instalado.") % [bq[1],bq[2]])
				else:
					_msg(InterfaceLanguage.compose("Não alterado: as regras de %s e de %s se contradizem.") % [bq[1],bq[2]])
				return
			choices = res["choices"]
			if not _option_for(m,"retratos").is_empty() and Mods.ativo(m,choices):
				_regras_msg += _req_ui("os retratos novos")
			for av in res["avisos"]:
				_regras_msg += " " + InterfaceLanguage.compose(String(av["modelo"])) % [av["a"],av["b"]]
	if native_voxel and (_depth_active() or _voxel_video_conflict()):
		choices = previous
		converter.mmpx = previous_mmpx
		native_effect = previous_native
		filtro_abalone = previous_filtro
		_msg("Desative o diorama voxel antes de escolher um efeito incompatível."); return
	if _depth_active() and (converter.mmpx or _video_state()[2]):
		choices = previous
		converter.mmpx = previous_mmpx
		native_effect=previous_native
		filtro_abalone=previous_filtro
		_msg("MMPX ou interpolação não podem ser usados com o modo profundidade. Desative um deles.")
		return
	var after := Bridge.conflitos_escolha(mods,choices)
	for key in after:
		if not before.has(key):
			choices = previous
			converter.mmpx = previous_mmpx
			native_effect=previous_native
			filtro_abalone=previous_filtro
			_msg("Não alterado: "+String(after[key]))
			return
	_save_choices()
	if not after.is_empty():
		_msg("Corrija: "+String(after.values()[0]))
	else:
		_msg("Escolhas atualizadas. Valem ao iniciar o jogo." + _regras_msg)
		# Aprimoramento de FX com a partida pausada: o motor lê o marcador ao retomar e troca na hora.
		if id == "mod:golpes_novos" and converter.embedded and _game_running():
			var fx_on := Mods.ativo(Mods._achar(mods,"golpes_novos"),choices)
			DirAccess.remove_absolute(converter.session_dir.path_join("fx-off" if fx_on else "fx-on"))
			if _embed_marker("fx-on" if fx_on else "fx-off"):
				_msg("Aprimoramento de FX ligado. Vale ao retomar a partida." if fx_on else "Aprimoramento de FX desligado. Vale ao retomar a partida.")
	_regras_msg = ""

func _choose(kind: String) -> void:
	browser_kind = kind
	browser_page = 0
	marked.clear()
	if kind == "mod":
		menu.ir_aba("rom")
		browser_kind = kind
		browser_dir = inbox
		_scan_inbox()
		_msg("Marque os disponíveis e instale. Pasta: mods")
		return
	if not LocalRom.prepare_dir(data):
		browser_kind = ""
		_msg("Pasta da ROM indisponível ou insegura: " + LocalRom.folder(data))
		return
	browser_dir = ""
	menu.abrir_jogar(false)
	_msg("Escolha a ROM original: use \"Procurar a ROM sozinho\", navegue pelas pastas ou arraste o arquivo para a janela.")

func _browser_action(id: String) -> void:
	if id == "browser_cancel":
		browser_kind = ""
		marked.clear()
	elif id == "browser_refresh" and browser_kind == "mod":
		_scan_inbox()
		browser_page = 0
		_msg("Pasta mods atualizada.")
		return
	elif id == "browser_parent":
		if browser_kind == "mod":
			return
		var acima := browser_dir.get_base_dir()
		browser_dir = "" if (acima.is_empty() or acima == browser_dir) else acima
		browser_page = 0
	elif id == "browser_auto":
		_rom_procurar()
		return
	elif id == "browser_native":
		_rom_dialogo_nativo()
		return
	elif id == "browser_apply" and browser_kind == "mod":
		if marked.is_empty():
			_msg("Marque pelo menos um arquivo .trsmod.")
			return
		var paths := marked.keys()
		paths.sort()
		marked.clear()
		var failures: Array = []
		var installed := 0
		for path in paths:
			_import_mod(String(path))
			if status_raw.begins_with("Pacote instalado"):
				installed += 1
			else:
				failures.append(String(path).get_file()+": "+status)
		_scan_inbox()
		_msg("%d de %d pacotes instalados. %s" % [installed,paths.size()," | ".join(failures)])
		return
	elif id.begins_with("browser_item:"):
		var entries := _browser_entries()
		var index := int(id.trim_prefix("browser_item:"))
		if index < 0 or index >= entries.size():
			return
		var e: Dictionary = entries[index]
		var path: String = e["path"]
		if e["dir"]:
			browser_dir = path
			browser_page = 0
		elif browser_kind == "mod":
			if e["state"] != "Disponível" or not _inbox_path_ok(path):
				return
			if marked.has(path):
				marked.erase(path)
			else:
				marked[path] = true
		else:
			_rom_escolhida(path)
			return
	_msg("Selecionados: %d" % marked.size() if browser_kind == "mod" else "Escolha uma pasta ou arquivo.")

func _rom_guidance() -> String:
	return "Chrono Trigger original USA, .sfc ou .smc (4 MiB, cabeçalho de 512 B aceito).\nEscolha o arquivo pela lista, pelo seletor do sistema, com \"Procurar a ROM sozinho\" ou arrastando-o para esta janela. Se preferir, copie-o para: " + LocalRom.folder(data) + "\nNada é enviado à internet."

func _check_play_ready() -> void:
	play_ready = Converter.motor() != "" and _base_ok()

func _home_play() -> void:
	if converting or preparing: return
	if _game_running(): _resume_game(); return
	_play_reset()
	_check_play_ready()
	menu.abrir_jogar(false)

# Um arquivo escolhido (lista, seletor do sistema ou arrastado): confere, explica a recusa e segue.
func _rom_escolhida(path: String) -> void:
	if _busy(): return
	var kind := browser_kind if browser_kind == "rom_preparo" else "rom"
	if DirAccess.dir_exists_absolute(path):
		_rom_procurar([path])
		return
	if kind == "rom_preparo":
		var local: Dictionary = LocalRom.import_file(path,data)
		if not local["ok"]: _msg(local["erro"]); return
		browser_kind = ""
		rom = local["path"]
		_play(false,pending_recovery,pending_boot_pick,pending_boot_sha)
	else:
		var ok := not LocalRom.verified_bytes(path).is_empty()
		if ok: browser_kind = ""
		_import_rom(path)

func _rom_procurar(pastas: Array = []) -> void:
	if _busy(): return
	var r: Dictionary = LocalRom.procurar(pastas)
	if String(r["achou"]) != "":
		_msg("Achei a ROM: " + String(r["achou"]).get_file())
		_rom_escolhida(String(r["achou"]))
		return
	var txt := "Não achei a ROM certa nessas pastas."
	if not (r["recusados"] as Array).is_empty():
		txt += " Achei arquivo parecido, mas recusado: " + String((r["recusados"] as Array)[0])
	elif not (r["compactados"] as Array).is_empty():
		txt += " Achei «%s», que está compactado: extraia-o e tente de novo." % String((r["compactados"] as Array)[0]).get_file()
	else:
		txt += " Procurei em Downloads, Área de trabalho, Documentos e na pasta pessoal. Use a lista de pastas ou arraste o arquivo para cá."
	_msg(txt)

func _rom_dialogo_nativo() -> void:
	var inicio := ""
	var comuns := LocalRom.pastas_comuns()
	if not comuns.is_empty(): inicio = String(comuns[0]["path"])
	var err := DisplayServer.file_dialog_show("Escolha a ROM de Chrono Trigger (.sfc ou .smc)", inicio, "", false, DisplayServer.FILE_DIALOG_MODE_OPEN_FILE,
		PackedStringArray(["*.sfc,*.smc,*.bin,*.rom ; ROM de Super Nintendo", "* ; Todos os arquivos"]), _rom_dialogo_volta)
	if err != OK:
		_msg("O seletor do sistema não abriu neste computador. Use a lista de pastas ou arraste o arquivo para a janela.")

func _rom_dialogo_volta(ok: bool, caminhos: PackedStringArray, _filtro: int) -> void:
	if ok and not caminhos.is_empty():
		_rom_escolhida.call_deferred(caminhos[0])

func _rom_arrastada(arquivos: PackedStringArray) -> void:
	if arquivos.is_empty() or _busy(): return
	if browser_kind == "mod" or (browser_kind == "" and play_ready): return
	_rom_escolhida(arquivos[0])

func _open_rom() -> void:
	if _busy(): return
	var existing := LocalRom.existing(data)
	if not existing.is_empty(): _import_rom(existing)
	else: _choose("rom")

func _import_rom(path: String) -> void:
	if _busy(): return
	var local: Dictionary = LocalRom.import_file(path,data)
	if not local["ok"]:
		_msg(local["erro"])
		return
	rom = local["path"]
	if Converter.motor().is_empty():
		_msg("ROM conferida e guardada. O executável do motor está ausente; repare o pacote Linux para jogar.")
		return
	var result: Dictionary = converter.iniciar(rom,data)
	converting = result["ok"]
	launch_after_prepare = converting
	_msg("Preparando os dados localmente." if converting else String(result["erro"]))

func _import_mod(path: String) -> void:
	if _busy():
		return
	if not _inbox_path_ok(path):
		_msg("Importação recusada: use apenas a pasta mods ao lado de JOGAR.")
		return
	var source_hash := FileAccess.get_sha256(path)
	if source_hash.is_empty():
		_msg("Não foi possível ler o pacote.")
		return
	if not Mods.native_root_safe(root):
		_invalidate_hd()
		_msg("Pasta de extensões insegura.")
		return
	var check: Dictionary = Mods.pacote_conferir(path)
	if not check["ok"]:
		_msg("Pacote recusado: "+str(check["erros"]))
		return
	var d := DirAccess.open(root)
	if d == null:
		_msg("Pasta de extensões indisponível.")
		return
	for id in check["mods"]:
		if d.dir_exists(id) or d.file_exists(id) or d.is_link(id):
			_msg("Já instalado: "+id+". Remova o pacote anterior antes de importar.")
			return
	var stage := root.path_join(".import-"+str(Time.get_ticks_usec()))
	if DirAccess.make_dir_absolute(stage) != OK:
		_msg("Falha ao criar área temporária.")
		return
	_invalidate_hd()
	var result: Dictionary = Mods.pacote_instalar_validado(check,stage,[])
	if not result["ok"]:
		Mods._apagar(stage)
		_refresh_mods()
		_msg("Importação recusada: "+str(result["erros"]))
		return
	if not _inbox_path_ok(path) or FileAccess.get_sha256(path) != source_hash:
		Mods._apagar(stage)
		_msg("Pacote alterado durante a importação.")
		return
	for id in result["ids"]:
		var receipt := FileAccess.open(stage.path_join(id).path_join(SOURCE_RECEIPT),FileAccess.WRITE)
		if receipt == null:
			Mods._apagar(stage)
			_msg("Falha ao registrar a origem do pacote.")
			return
		receipt.store_string(source_hash)
		var err := receipt.get_error()
		receipt.close()
		if err != OK:
			Mods._apagar(stage)
			_msg("Falha ao registrar a origem do pacote.")
			return
	var moved: Array = []
	for id in result["ids"]:
		if d.dir_exists(id) or d.file_exists(id) or d.is_link(id) or DirAccess.rename_absolute(stage.path_join(id),root.path_join(id)) != OK:
			for done in moved:
				DirAccess.rename_absolute(root.path_join(done),stage.path_join(done))
			Mods._apagar(stage)
			_refresh_mods()
			_msg("Importação interrompida. Confira a pasta local.")
			return
		moved.append(id)
	DirAccess.remove_absolute(stage)
	_refresh_mods()
	if "idioma_ptbr_nativo" in result["ids"] and converter.interface_language != "en":
		_language_set(true)   # one language option: the Idioma package follows the language already chosen
	_msg("Pacote instalado. As opções iniciam desligadas.")

func _remove_confirm() -> void:
	if packages.is_empty():
		return
	var name_: String = packages[pkg_idx]
	var dialog := _modal_novo()
	if dialog == null: return
	dialog.title = "Remover pacote"
	dialog.dialog_text = InterfaceLanguage.compose("Remover somente o pacote de mods '"+name_+"'? Os dados originais não serão removidos.")
	dialog.ok_button_text = "Remover"
	dialog.cancel_button_text = "Cancelar"
	dialog.confirmed.connect(func():
		_modal_fechar(dialog)
		if not _busy():
			if not Mods.native_root_safe(root):
				_invalidate_hd()
				_msg("Remoção recusada: pasta de extensões insegura.")
				return
			var ids: Array = Mods.pacotes_instalados(root).get(name_,[])
			var d := DirAccess.open(root)
			for id in ids:
				if d == null or d.is_link(id) or not Mods._id_ok(id):
					_msg("Remoção recusada: caminho inseguro.")
					return
			_invalidate_hd()
			for id in ids:
				choices.erase(id)
			# Mover para a lixeira evita seguir links internos e permite recuperação.
			for id in ids:
				if OS.move_to_trash(root.path_join(id)) != OK:
					_msg("Remoção parcial; confira os pacotes restantes.")
					_refresh_mods()
					return
			_refresh_mods()
			_save_choices()
			_msg("Pacote removido. O .trsmod original permanece na pasta mods."))
	dialog.canceled.connect(func(): _modal_fechar(dialog))
	dialog.popup_centered()

# Give the player an actionable reason instead of silently returning to the tiles.
func _launch_error(reason: String, selected: Array = [], boot_pick: String = "", boot_sha: String = "") -> void:
	_msg(reason)
	var details := reason
	if not selected.is_empty():
		details += "\n\nExtensões selecionadas:\n" + "\n".join(selected)
	print("[Abalone] início recusado: ", details)
	if DisplayServer.get_name() == "headless":
		return
	var dialog := _modal_novo()
	if dialog == null: return
	dialog.title = "Não foi possível iniciar"
	dialog.dialog_text = InterfaceLanguage.compose(details)
	dialog.ok_button_text = "Fechar"
	dialog.sem_voltar = true                       # B/Esc também fecham
	dialog.adicionar_botao("Jogar no modo original", "original")
	dialog.adicionar_botao("Aplicar perfil recomendado", "recommended")
	dialog.custom_action.connect(func(action):
		_modal_fechar(dialog)
		if action == "original":
			_play(true,false,boot_pick,boot_sha)
		elif action == "recommended":
			if game_mode=="original":
				_msg("Recurso desativado no modo Original.")
				return
			_configuracao_recomendada()
			_play(false,false,boot_pick,boot_sha))
	dialog.confirmed.connect(func(): _modal_fechar(dialog))
	dialog.canceled.connect(func(): _modal_fechar(dialog))
	dialog.popup_centered()

func _selected_labels() -> Array:
	var labels: Array = []
	for m in mods:
		var opt: Dictionary = Mods.chosen(m,choices)
		if opt["id"] != m["options"][0]["id"]:
			labels.append(String(m.get("name",m["id"])) + " — " + String(opt.get("name",opt["id"])))
	return labels

func _native_slot_preview(n: int) -> Texture2D:
	var req := _native_slot_request(n)
	if req.is_empty(): return null
	var path := Converter.pasta_save(data).path_join("ct_sram.srm")
	if n>=3: path += ".page%d" % (floori(n/3.0)+1)
	path += ".preview.slot%d" % (n%3)
	var d := DirAccess.open(path.get_base_dir())
	if d==null or d.is_link(path.get_file()) or not d.file_exists(path.get_file()): return null
	var f := FileAccess.open(path,FileAccess.READ)
	if f==null or f.get_length()!=72+256*224*3: return null
	var b := f.get_buffer(72+256*224*3)
	if b.size()!=72+256*224*3 or b.slice(0,8).get_string_from_ascii()!="TRSPREV1" or b.slice(8,40).hex_encode()!=req["sha"]: return null
	var rgb := b.slice(72)
	var hash := HashingContext.new()
	hash.start(HashingContext.HASH_SHA256); hash.update(rgb)
	if hash.finish()!=b.slice(40,72): return null
	var image := Image.create_from_data(256,224,false,Image.FORMAT_RGB8,rgb)
	return ImageTexture.create_from_image(image)

# ---- 1.0.5: o jogo salvo pela pausa (ct_sram.srm.estado) ------------------------------------------------------------
func _estado_path(slot: int) -> String:
	if slot<1 or slot>3: return ""
	return Converter.pasta_save(data).path_join(ESTADO_ARQ+("" if slot==1 else str(slot)))

func _estado_pick(slot: int) -> String:
	return "estado"+("" if slot==1 else str(slot))

func _estado_marker(slot: int) -> String:
	return "save-state"+("" if slot==1 else "-"+str(slot))

func _estado_bytes(slot: int = 1) -> PackedByteArray:
	if slot<1 or slot>3: return PackedByteArray()
	var b := _save_bytes(_estado_path(slot))
	# Selo do motor fora do slot (0x1FE4 "TRSE"): só um arquivo que o próprio Salvar gravou.
	if b.size()!=8192 or not _slot_valid(b,0) or b.slice(0x1fe4,0x1fe8).get_string_from_ascii()!="TRSE":
		return PackedByteArray()
	return b

func _estado_request(slot: int = 1) -> Dictionary:
	var b := _estado_bytes(slot)
	if b.is_empty(): return {}
	var hash := HashingContext.new()
	hash.start(HashingContext.HASH_SHA256)
	hash.update(b.slice(0,0xa00))
	return {"pick":_estado_pick(slot),"sha":hash.finish().hex_encode()}

func _date_for_slot(path: String, slot: int, sha: String) -> String:
	var date_path := path+".date.slot%d" % slot
	if not Mods.native_root_safe(path.get_base_dir()): return ""
	var d := DirAccess.open(path.get_base_dir())
	if d==null or d.is_link(date_path.get_file()) or not d.file_exists(date_path.get_file()): return ""
	var f := FileAccess.open(date_path,FileAccess.READ)
	if f==null or f.get_length()!=56: return ""
	var b := f.get_buffer(56)
	if b.size()!=56 or b.slice(0,8).get_string_from_ascii()!="TRSDATE1" or b.slice(8,40).hex_encode()!=sha: return ""
	var value := b.slice(40,56).get_string_from_ascii()
	var rx := RegEx.new()
	rx.compile("^[0-9]{2}/[0-9]{2}/[0-9]{4} [0-9]{2}:[0-9]{2}$")
	if rx.search(value)==null: return ""
	var dd:=int(value.substr(0,2)); var mm:=int(value.substr(3,2)); var yy:=int(value.substr(6,4))
	if yy<1970 or mm<1 or mm>12 or int(value.substr(11,2))>23 or int(value.substr(14,2))>59: return ""
	var days: Array[int]=[31,28,31,30,31,30,31,31,30,31,30,31]
	var limit: int=days[mm-1]+int(mm==2 and yy%4==0 and (yy%100!=0 or yy%400==0))
	return value if dd>=1 and dd<=limit else ""

func _estado_info(slot: int = 1) -> Dictionary:
	var req := _estado_request(slot)
	if req.is_empty(): return {}
	var path := _estado_path(slot)
	var mtime := FileAccess.get_modified_time(path)
	var quando := _date_for_slot(path,0,req["sha"])
	if quando.is_empty():
		var stamp := Time.get_datetime_string_from_unix_time(mtime + int(Time.get_time_zone_from_system().get("bias",0))*60, true)
		quando=stamp.substr(8,2)+"/"+stamp.substr(5,2)+"/"+stamp.substr(0,4)+" "+stamp.substr(11,5)+" (arquivo)"
	return {"slot":slot,"pick":req["pick"],"sha":req["sha"],"mtime":mtime,"quando":quando,"desc":_slot_desc(_estado_bytes(slot),0)}

func _estados_disponiveis() -> Array[Dictionary]:
	var states: Array[Dictionary]=[]
	for slot in range(1,4):
		var info:=_estado_info(slot)
		if not info.is_empty(): states.append(info)
	return states

func _estado_latest() -> Dictionary:
	var best: Dictionary={}
	for info in _estados_disponiveis():
		if best.is_empty() or int(info["mtime"])>int(best["mtime"]): best=info
	return best

func _estado_target_safe(slot: int) -> bool:
	var path:=_estado_path(slot)
	if path.is_empty() or not Mods.native_root_safe(path.get_base_dir()): return false
	var d:=DirAccess.open(path.get_base_dir())
	if d==null: return false
	for candidate in [path,path+".bak"]:
		var name_: String=candidate.get_file()
		if d.is_link(name_) or d.dir_exists(name_): return false
		if d.file_exists(name_):
			var b:=_save_bytes(candidate)
			if not _slot_valid(b,0) or b.slice(0x1fe4,0x1fe8).get_string_from_ascii()!="TRSE": return false
	return true

func _save_latest_mtime() -> int:
	var base := Converter.pasta_save(data).path_join("ct_sram.srm")
	var latest := 0
	for pg in range(3):
		var path := base + ("" if pg==0 else ".page%d" % (pg+1))
		if _save_slots(_save_bytes(path))>0: latest=maxi(latest,FileAccess.get_modified_time(path))
	return latest

# A legacy PNG is preserved on disk but is not displayed without a matching proof.
# This is integrity binding, not authentication against a malicious local editor.
func _estado_previa_bytes(path: String, limit: int) -> PackedByteArray:
	if not Mods.native_root_safe(path.get_base_dir()): return PackedByteArray()
	var d := DirAccess.open(path.get_base_dir())
	if d==null or d.is_link(path.get_file()) or not d.file_exists(path.get_file()): return PackedByteArray()
	var f := FileAccess.open(path,FileAccess.READ)
	if f==null or f.get_length()<1 or f.get_length()>limit: return PackedByteArray()
	return f.get_buffer(f.get_length())

func _estado_previa_hash(bytes: PackedByteArray) -> String:
	var h := HashingContext.new()
	h.start(HashingContext.HASH_SHA256)
	h.update(bytes)
	return h.finish().hex_encode()

func _estado_previa_textura(slot: int = 1) -> Texture2D:
	var req := _estado_request(slot)
	if req.is_empty(): return null
	var path := _estado_path(slot)+".png"
	var proof := _estado_previa_bytes(path+".sha256",129)
	if proof.size()!=129: return null
	var png := _estado_previa_bytes(path,16*1024*1024)
	if png.is_empty(): return null
	if proof.get_string_from_ascii()!=String(req["sha"])+" "+_estado_previa_hash(png): return null
	var img := Image.new()
	if img.load_png_from_buffer(png)!=OK or img.is_empty(): return null
	return ImageTexture.create_from_image(img)

# Optional previews use new temporary names; failure never changes the SRAM or backup.
func _estado_previa_publicar(path: String, bytes: PackedByteArray) -> bool:
	if not Mods.native_root_safe(path.get_base_dir()): return false
	var d := DirAccess.open(path.get_base_dir())
	if d==null or d.is_link(path.get_file()) or d.dir_exists(path.get_file()): return false
	var tmp := path+".tmp-"+Crypto.new().generate_random_bytes(16).hex_encode()
	if d.is_link(tmp.get_file()) or d.file_exists(tmp.get_file()) or d.dir_exists(tmp.get_file()): return false
	var f := FileAccess.open(tmp,FileAccess.WRITE)
	if f==null: return false
	f.store_buffer(bytes)
	f.flush()
	var ok := f.get_error()==OK
	f.close()
	if ok and _estado_previa_bytes(tmp,16*1024*1024)==bytes:
		if not d.is_link(path.get_file()) and not d.dir_exists(path.get_file()) and DirAccess.rename_absolute(tmp,path)==OK: return true
	DirAccess.remove_absolute(tmp)
	return false

func _estado_aviso(texto: String) -> void:
	if start_pause_note != null and start_pause_panel != null and start_pause_panel.visible:
		start_pause_note.text = InterfaceLanguage.compose(texto)
		if start_pause_buttons.size()>6:
			start_pause_buttons[6].disabled=pending_recovery or estado_pedido_incerto or embed_exit_pending or not estado_pedido.is_empty() or _estados_disponiveis().is_empty()
	_msg(texto)

# Choose an independent state. Existing saves require an explicit second confirmation.
func _estado_dialog_fechar(dialog: Control) -> void:
	if embed_dialog==dialog: embed_dialog=null
	if is_instance_valid(dialog):
		dialog.hide()
		dialog.queue_free()

func _estado_escolher(sair: bool) -> void:
	if embed_dialog!=null or not estado_pedido.is_empty() or embed_exit_pending: return
	if not _game_running() or not converter.embedded or not converter.sessao_pausada() or pending_recovery:
		_estado_aviso("Pause uma partida normal para salvar.")
		return
	var dialog:=_novo_dialogo_tema()
	embed_dialog=dialog
	dialog.painel.set_meta("icone",5)                 # o disquete no losango do Rebirth
	dialog.title=InterfaceLanguage.compose("Salvar e sair" if sair else "Salvar estado")
	var rows: PackedStringArray=[]
	for slot in range(1,4):
		var info:=_estado_info(slot)
		var label: String="Indisponível (arquivo protegido)" if not _estado_target_safe(slot) else ("Vazio" if info.is_empty() else info["quando"])
		rows.append(InterfaceLanguage.compose("Estado %d — %s" % [slot,label]))
	dialog.dialog_text=InterfaceLanguage.compose("Escolha um dos 3 estados, separados dos 9 jogos nativos.\n\n"+"\n".join(rows))
	dialog.ok_button_text="Estado 1"
	dialog.adicionar_botao("Estado 2","2")
	dialog.adicionar_botao("Estado 3","3")
	dialog.cancel_button_text="Voltar"
	add_child(dialog)
	dialog.confirmed.connect(func():
		_estado_dialog_fechar(dialog)
		_estado_confirmar(sair,1))
	dialog.custom_action.connect(func(id: String):
		_estado_dialog_fechar(dialog)
		_estado_confirmar(sair,int(id)))
	dialog.canceled.connect(func(): _estado_dialog_fechar(dialog))
	dialog.popup_centered()
	dialog.escolher(3)

# Loading uses the existing authenticated boot path; never overwrite the chosen slot.
func _estado_pode_carregar() -> bool:
	return _game_running() and converter.embedded and converter.sessao_pausada() and not pending_recovery and not embed_exit_pending and not embed_resume_pending and not embed_confirm_pending and estado_pedido.is_empty() and not estado_pedido_incerto and estado_carregar_pendente.is_empty()

func _estado_carregar_escolher() -> void:
	if embed_dialog!=null or not _estado_pode_carregar(): return
	var states:=_estados_disponiveis()
	if states.is_empty():
		_estado_aviso("Nenhum estado válido para carregar.")
		return
	var dialog:=_novo_dialogo_tema()
	embed_dialog=dialog
	dialog.painel.set_meta("icone",8)
	dialog.title=InterfaceLanguage.compose("Carregar estado")
	var rows: PackedStringArray=[]
	for slot in range(1,4):
		var info:=_estado_info(slot)
		rows.append(InterfaceLanguage.compose("Estado %d — %s" % [slot,"Vazio ou inválido" if info.is_empty() else info["quando"]]))
	dialog.dialog_text=InterfaceLanguage.compose("Escolha um estado salvo.\n\n"+"\n".join(rows))
	dialog.ok_button_text=InterfaceLanguage.compose("Estado %d" % states[0]["slot"])
	for i in range(1,states.size()):
		dialog.adicionar_botao("Estado %d" % states[i]["slot"],str(states[i]["slot"]))
	dialog.cancel_button_text="Voltar"
	add_child(dialog)
	dialog.confirmed.connect(func():
		_estado_dialog_fechar(dialog)
		_estado_carregar_confirmar(states[0]))
	dialog.custom_action.connect(func(id: String):
		_estado_dialog_fechar(dialog)
		for info in states:
			if int(info["slot"])==int(id): _estado_carregar_confirmar(info); return)
	dialog.canceled.connect(func(): _estado_dialog_fechar(dialog))
	dialog.popup_centered()
	dialog.escolher(states.size())

func _estado_carregar_confirmar(info: Dictionary) -> void:
	if embed_dialog!=null or not _estado_pode_carregar(): return
	if _estado_info(int(info["slot"]))!=info:
		_estado_aviso("O estado mudou. Escolha novamente.")
		return
	var dialog:=_novo_dialogo_tema()
	embed_dialog=dialog
	dialog.title=InterfaceLanguage.compose("Carregar estado %d?" % info["slot"])
	dialog.dialog_text=InterfaceLanguage.compose("Salvo em: %s\n%s\n\nO progresso não salvo da partida atual será perdido. Os arquivos salvos serão preservados." % [info["quando"],info["desc"]])
	dialog.ok_button_text=InterfaceLanguage.compose("Carregar")
	dialog.cancel_button_text="Voltar"
	add_child(dialog)
	dialog.confirmed.connect(func():
		_estado_dialog_fechar(dialog)
		_estado_carregar_solicitar(info))
	dialog.canceled.connect(func(): _estado_dialog_fechar(dialog))
	dialog.popup_centered()
	dialog.escolher(1)

func _estado_carregar_solicitar(info: Dictionary) -> void:
	if embed_dialog!=null or not _estado_pode_carregar(): return
	if _estado_info(int(info["slot"]))!=info:
		_estado_aviso("O estado mudou. Escolha novamente.")
		return
	_embed_send(0)
	if not _embed_marker("quit"):
		_estado_aviso("Não foi possível encerrar a sessão atual. Tente novamente.")
		return
	estado_carregar_pendente={"slot":info["slot"],"pick":info["pick"],"sha":info["sha"],"original":live_original}
	embed_close_app=false
	embed_exit_pending=true
	_estado_aviso("Carregando o estado %d…" % info["slot"])

func _estado_carregar_apos_saida(code: int, request: Dictionary) -> void:
	if code!=0:
		_msg("A sessão anterior não encerrou normalmente. O estado não foi carregado.")
		return
	var atual:=_estado_request(int(request["slot"]))
	if atual.is_empty() or atual["pick"]!=request["pick"] or atual["sha"]!=request["sha"]:
		_msg("O estado mudou ou está inválido. Escolha novamente.")
		return
	_play(bool(request["original"]),false,String(request["pick"]),String(request["sha"]))

func _estado_confirmar(sair: bool, slot: int) -> void:
	if not _estado_target_safe(slot):
		_estado_aviso("Estado indisponível. O arquivo e o backup foram preservados.")
		return
	var info:=_estado_info(slot)
	if info.is_empty():
		_estado_salvar(sair,slot)
		return
	var dialog:=_novo_dialogo_tema()
	embed_dialog=dialog
	dialog.title=InterfaceLanguage.compose("Substituir estado %d?" % slot)
	dialog.dialog_text=InterfaceLanguage.compose("Último salvamento: %s\n%s\nA versão anterior ficará no backup." % [info["quando"],info["desc"]])
	dialog.ok_button_text="Substituir"
	dialog.cancel_button_text="Voltar"
	add_child(dialog)
	dialog.confirmed.connect(func():
		_estado_dialog_fechar(dialog)
		if _estado_info(slot)!=info:
			_estado_aviso("O estado mudou. Escolha novamente.")
			return
		_estado_salvar(sair,slot))
	dialog.canceled.connect(func(): _estado_dialog_fechar(dialog))
	dialog.popup_centered()
	dialog.escolher(1)

# Pede ao motor (parado na pausa) que grave o jogo. A resposta chega em _estado_tick.
func _estado_salvar(sair: bool, slot: int = 1) -> void:
	if not estado_pedido.is_empty() or embed_exit_pending or embed_dialog != null: return
	if not _game_running() or not converter.embedded or not converter.sessao_pausada():
		_estado_aviso("Pause a partida (Start ou Home) para salvar.")
		return
	if pending_recovery:
		_estado_aviso("Sessão de recuperação: Salvar fica para a partida normal.")
		return
	if estado_pedido_incerto:
		_estado_aviso("Resultado anterior incerto. Reinicie a sessão antes de salvar outro estado.")
		return
	if not _estado_target_safe(slot):
		_estado_aviso("Estado indisponível. Nenhum arquivo foi substituído.")
		return
	DirAccess.remove_absolute(converter.session_dir.path_join("save-result"))
	if not _embed_marker(_estado_marker(slot)):
		_estado_aviso("Não foi possível pedir o salvamento. Tente de novo.")
		return
	estado_pedido_slot=slot
	estado_pedido = "sair" if sair else "salvar"
	estado_pedido_ms = Time.get_ticks_msec()
	_estado_aviso("Salvando…")

func _estado_tick() -> void:
	if estado_pedido.is_empty() or converter.session_dir.is_empty(): return
	var path: String = converter.session_dir.path_join("save-result")
	if not FileAccess.file_exists(path):
		if Time.get_ticks_msec() - estado_pedido_ms > 5000:
			estado_pedido = ""
			estado_pedido_incerto=DirAccess.remove_absolute(converter.session_dir.path_join(_estado_marker(estado_pedido_slot)))!=OK
			_estado_aviso("O jogo não respondeu. Resultado não confirmado; confira os estados.")
		return
	var r := FileAccess.get_file_as_string(path)
	DirAccess.remove_absolute(path)
	var sair := estado_pedido == "sair"
	estado_pedido = ""
	match r:
		"1":
			_estado_guardar_previa(estado_pedido_slot)
			if sair:
				_embed_send(0)
				if _embed_marker("quit"):
					estado_saiu = true
					embed_close_app = false
					embed_exit_pending = true
					_estado_aviso("Jogo salvo. Saindo da partida…")
				else:
					_estado_aviso("Jogo salvo, mas não foi possível sair. Use Sair.")
			else:
				_estado_aviso("Jogo salvo neste ponto. Para voltar: Start › Carregar estado, ou Jogar › Continuar de onde parei.")
		"L": _estado_aviso("Durante a luta não dá para salvar. Termine a luta e salve de novo.")
		"C": _estado_aviso("Aqui não dá para salvar (cena, transição ou tela de título). Ande um pouco e tente de novo.")
		_: _estado_aviso("Não foi possível gravar. O jogo salvo antes e os 9 jogos continuam como estavam.")

# Uma foto do momento, só para a lista do início (o motor não depende dela).
func _estado_guardar_previa(slot: int = 1) -> void:
	if embed_texture == null: return
	var req := _estado_request(slot)
	if req.is_empty(): return
	var img := embed_texture.get_image()
	if img == null or img.is_empty(): return
	var png := img.save_png_to_buffer()
	if png.is_empty() or png.size()>16*1024*1024: return
	var path := _estado_path(slot)+".png"
	if _estado_previa_publicar(path,png) and _estado_request(slot)==req:
		var proof := (String(req["sha"])+" "+_estado_previa_hash(png)).to_ascii_buffer()
		_estado_previa_publicar(path+".sha256",proof)

func _native_slot_request(n: int) -> Dictionary:
	if n<0 or n>=9: return {}
	var path := Converter.pasta_save(data).path_join("ct_sram.srm")
	if n>=3: path += ".page%d" % (floori(n/3.0)+1)
	var bytes := _save_bytes(path)
	if not _slot_valid(bytes,n%3): return {}
	var hash := HashingContext.new()
	hash.start(HashingContext.HASH_SHA256)
	hash.update(bytes.slice((n%3)*0xa00,(n%3+1)*0xa00))
	return {"pick":str(n+1),"sha":hash.finish().hex_encode()}

func _play(original: bool = false, recovery: bool = false, boot_pick: String = "", boot_sha: String = "", retried_preparation: bool = false) -> void:
	original = _effective_original(original)
	if _busy():
		_msg("Aguarde a operação em curso ou feche o jogo.")
		return
	if boot_pick.begins_with("mais"):
		var mais := _native_slot_request(int(boot_pick.trim_prefix("mais"))-1)
		if mais.is_empty() or mais["sha"]!=boot_sha:
			_msg("A partida selecionada mudou ou está inválida. Escolha novamente.")
			return
	elif not boot_pick.is_empty() and boot_pick!="new":
		var request := _estado_request(["estado","estado2","estado3"].find(boot_pick)+1) if boot_pick in ["estado","estado2","estado3"] else _native_slot_request(int(boot_pick)-1)
		if request.is_empty() or request["pick"]!=boot_pick or request["sha"]!=boot_sha:
			_msg("A partida selecionada mudou ou está inválida. Escolha novamente.")
			return
	pending_boot_pick=boot_pick; pending_boot_sha=boot_sha; pending_recovery=recovery
	if recovery and _save_slots(_save_bytes(Converter.pasta_save(data).path_join("ct_sram.recovery.srm")))==0:
		_msg("Sessão de recuperação inválida.")
		return
	if Converter.motor().is_empty() or not _base_ok():
		play_ready=false
		menu.abrir_jogar(false)
		_msg("Motor executável ausente; repare o pacote Linux." if Converter.motor().is_empty() else base_error + " Selecione a ROM local.")
		return
	if not recovery:
		var current_path := Converter.pasta_save(data).path_join("ct_sram.srm")
		if _save_total_slots()==0:
			if not FileAccess.file_exists(current_path) and not FileAccess.file_exists(current_path+".bak") and _save_slots(_save_bytes(data.path_join("ct_sram.srm")))>0:
				menu.ir_aba("estados")
				_confirm_restore_battery(true)
				_msg("Save antigo encontrado. Confirme a cópia antes de jogar.")
				return
			if _save_slots(_save_bytes(current_path+".bak"))>0:
				menu.ir_aba("estados")
				_msg("O save atual não tem slots válidos; existe uma cópia anterior. Recupere-a ou arquive os arquivos antes de começar outra partida.")
				return
	if not converter.usar_dados_existentes(data):
		_msg("Dados locais indisponíveis.")
		return
	if not _aplicar_controles_motor() or not _display_native_prepare():
		_launch_error("Não foi possível aplicar os controles ou o vídeo em ct_settings.ini. Verifique a pasta local.",[],boot_pick,boot_sha)
		return
	converter.visual_seguro = visual_seguro_proxima   # (R07: uma sessão segura depois de um fim inesperado)
	if original:
		if menu_music != null: menu_music.stop()
		if converter.jogar(recovery,boot_pick,boot_sha):
			visual_seguro_proxima = false
			ui_abalone.definir_retratos(converter.retratos_imagens)
			if converter.embedded: _embed_begin(true)
			_msg("Motor iniciado sem mods. Seleção preservada.")
		else:
			_launch_error(converter.erro_jogo,[],boot_pick,boot_sha)
		return
	_refresh_mods()
	if native_voxel and _voxel_normalize(): _save_choices()
	var conflicts := Bridge.conflitos_escolha(mods,choices)
	if not conflicts.is_empty():
		menu.ir_aba("rom")
		advanced = true
		_launch_error("\n".join(PackedStringArray(conflicts.values())),[],boot_pick,boot_sha)
		return
	if _depth_active() and (converter.mmpx or _video_state()[2]):
		_launch_error("Escolha o modo profundidade ou MMPX/interpolação, não ambos.",[],boot_pick,boot_sha)
		return
	var active := _selected_labels()
	if not errors.is_empty():
		_launch_error("Manifestos inválidos: "+str(errors),active,boot_pick,boot_sha)
		return
	var plan: Dictionary = Bridge.planejar(mods,choices,root,data,converter.ui_abalone and converter.embedded,_jogo_em_ingles())
	if not plan["ok"]:
		var res: Dictionary = {}
		if plan.has("preparar"):
			if retried_preparation:
				_launch_error("A preparação não produziu os recursos esperados. " + String(plan["erro"]),active,boot_pick,boot_sha)
				return
			if rom.is_empty() or not FileAccess.file_exists(rom):
				_choose("rom_preparo")
				_msg("Selecione a ROM original local para preparar os patches.")
				return
			res = converter.preparar_mods(plan["preparar"],root,rom)
		if not res.is_empty():
			preparing = res["ok"]
			if preparing:
				_msg("Preparando dados da sessão.")
			else:
				_launch_error(String(res["erro"])+"\n"+String(plan["erro"]),active,boot_pick,boot_sha)
		else:
			_launch_error(String(plan["erro"]),active,boot_pick,boot_sha)
		return
	plan["env"]["CT_AUDIO_GAINS"] = "%d,%d,%d" % [audio_gains["music"],audio_gains["effects"],audio_gains["voice"]]
	_native_visual_prepare()
	if menu_music != null: menu_music.stop()
	converter.pular_quadros = display_prefs.pular
	_janela_limitar()
	if converter.jogar_com_mods(plan["env"],recovery,boot_pick,boot_sha):
		var seguro := visual_seguro_proxima and not recovery
		visual_seguro_proxima = false
		ui_abalone.definir_retratos(converter.retratos_imagens)
		if converter.embedded: _embed_begin()
		_msg("Sessão de recuperação iniciada; save normal preservado." if recovery else
			"Motor iniciado em modo visual seguro (só nesta partida; suas escolhas continuam gravadas)." if seguro else "Motor iniciado.")
	else:
		_launch_error(converter.erro_jogo,active,boot_pick,boot_sha)

# Chamados do público (31/12/2026): a janela (chamado.gd) abre da tela inicial, da aba Sobre e da pausa.
func _chamado_sistema() -> String:
	var sistema: String = OS.get_name()
	if sistema=="Linux" and OS.get_distribution_name().to_lower().contains("steamos"): return "Steam Deck"
	return sistema if sistema in ["Windows","Linux","Android"] else "Não sei"

var chamado_tela: Image                   # o jogo como estava ao pausar; só na memória, some ao retomar

func _chamado_imagens() -> Array:
	var lista := []
	if converter.embedded and _game_running() and converter.sessao_pausada(): lista.append(["Tela desta pausa",chamado_tela])
	var pasta: String = Converter.pasta_save(data) if data.is_absolute_path() else ""
	var d := DirAccess.open(pasta) if not pasta.is_empty() else null
	var ultima := ""
	var quando := -1
	if d!=null:
		for n in d.get_files():
			var partes := n.trim_prefix("captura-").get_slice("-",0)
			if n.begins_with("captura-") and n.ends_with(".png") and partes.is_valid_int() and int(partes)>quando and not d.is_link(n):
				ultima=n
				quando=int(partes)
	if not ultima.is_empty():
		var f := FileAccess.open(pasta.path_join(ultima),FileAccess.READ)
		if f!=null and f.get_length()<=32*1024*1024:
			var img := Image.new()
			if img.load_png_from_buffer(f.get_buffer(f.get_length()))==OK: lista.append(["Última captura (F12)",img])
	return lista

## Os últimos 15 segundos, gravados pelo motor ao pausar (ct_som_recente.h), na pasta da sessão.
func _chamado_som() -> PackedByteArray:
	if not (converter.embedded and _game_running() and converter.sessao_pausada()): return PackedByteArray()
	var f := FileAccess.open(converter.session_dir.path_join("som-recente.wav"),FileAccess.READ)
	return f.get_buffer(f.get_length()) if f!=null and f.get_length()>44 and f.get_length()<=load("res://chamado.gd").SOM_MAX else PackedByteArray()

func _chamado_abrir() -> void:
	if modal_abalone!=null or embed_dialog!=null: return
	if embed_keys.is_empty(): _embed_load_bindings()
	var d = load("res://chamado.gd").new()
	d.estilo_aplicar=func(node: Control, id: String, scale_: int): PainelAbalone.aplicar_start(node,id,scale_)
	if not d.recebedor().is_empty(): d.oferecer(_chamado_imagens(),_chamado_som())
	d.preparar(release_updates.installed if release_updates!=null else "",_chamado_sistema(),func(s: String) -> String: return InterfaceLanguage.compose(s))
	d.aplicar_tema(tema_visual,acess_escala)
	modal_abalone=d
	add_child(d)
	d.confirmed.connect(d.enviar)
	d.custom_action.connect(func(_a: String):
		d.guardar()
		if OS.shell_open(d.link())!=OK: d.avisar("Não foi possível abrir o navegador."))
	d.canceled.connect(func():
		d.guardar()
		_chamado_fechar(d))
	d.enviado.connect(func():
		_chamado_fechar(d)
		var ok := _modal_novo()
		if ok==null: return
		ok.title=InterfaceLanguage.compose("Chamado recebido")
		ok.dialog_text=InterfaceLanguage.compose("Obrigado por ajudar! Seu chamado já está na lista do canal.")
		ok.ok_button_text=InterfaceLanguage.compose("Fechar")
		ok.sem_voltar=true
		ok.confirmed.connect(func(): _chamado_fechar(ok))
		ok.canceled.connect(func(): _chamado_fechar(ok))
		ok.popup_centered())
	d.popup_centered()
	d._ir(0)

func _chamado_fechar(d: Control) -> void:
	_modal_fechar(d)
	if start_pause_panel.visible: start_pause_buttons[7].grab_focus()

func _menu_ativar(id: String) -> void:
	if id=="sair" and _game_running() and converter.embedded:
		_embed_confirm_exit(false)
		return
	if id in ["salvar_partida","encerrar_partida"] and _game_running() and converter.embedded:
		_estado_escolher(id=="encerrar_partida")
		return
	if id == "continuar" and _game_running():
		_resume_game()
		return
	if id=="chamado_abrir":   # antes do _busy(): também vale com a partida pausada
		_chamado_abrir()
		return
	if _busy():
		_msg("Conclua a operação ou feche o jogo.")
		return
	if id=="update_check":
		_update_prompted_version=""
		if release_updates!=null: release_updates.check()
		return
	if id=="update_download":
		if _update_available(): _update_modal_open()
		return
	if id=="play_back" and play_mode=="hd_world":
		_play_reset(); menu._mostrar_casa(true); return
	if id=="play_back":
		_play_back(); _msg("Seleção cancelada."); return
	if id=="load_state":
		var states:=_estados_disponiveis()
		if states.is_empty(): _msg("Nenhum jogo salvo pela pausa."); return
		if states.size()>1:
			play_mode="states"; _msg("Escolha um estado da pausa."); return
		_play(false,false,String(states[0]["pick"]),String(states[0]["sha"])); return
	if id.begins_with("pause_slot:"):
		if play_mode!="states": return
		var est:=_estado_info(int(id.trim_prefix("pause_slot:")))
		if est.is_empty(): _msg("Estado inválido ou ausente."); return
		_play(false,false,String(est["pick"]),String(est["sha"])); return
	if id=="continue_saved":
		var est := _estado_latest()
		if not est.is_empty() and int(est["mtime"])>=_save_latest_mtime():
			_play(false,false,String(est["pick"]),String(est["sha"])); return
		var n := _continue_slot()
		var req := _native_slot_request(n)
		if req.is_empty():
			play_mode="native"; _msg("Escolha a partida válida que deseja continuar."); return
		_play(false,false,req["pick"],req["sha"]); return
	if id=="native_slots":
		play_mode="native"; _msg("Selecione uma partida."); return
	if id.begins_with("native_slot:"):
		if play_mode!="native": return
		var request := _native_slot_request(int(id.trim_prefix("native_slot:")))
		if request.is_empty(): _msg("Partida inválida ou ausente."); return
		_play(false,false,request["pick"],request["sha"]); return
	if id=="novo_mais":
		play_mode="mais"; _msg("Escolha a partida que entrega os níveis e os itens."); return
	if id.begins_with("mais_slot:"):
		if play_mode!="mais": return
		var request := _native_slot_request(int(id.trim_prefix("mais_slot:")))
		if request.is_empty(): _msg("Partida inválida ou ausente."); return
		_play(false,false,"mais"+String(request["pick"]),request["sha"]); return
	if id=="new_game":
		_play(false,false,"new"); return
	if id=="rsave_open":
		if not _rsave_prepare(): _msg("Pasta Rainbow insegura."); return
		play_mode="rsave_files"; _msg("Selecione um arquivo Rainbow convencional."); return
	if id=="rsave_folder":
		if _rsave_prepare(): OS.shell_open(_rsave_dir())
		return
	if id=="rsave_refresh":
		_msg("Lista de saves Rainbow atualizada."); return
	if id.begins_with("rsave_file:"):
		if play_mode!="rsave_files": return
		var file_name:=id.trim_prefix("rsave_file:")
		if not _rsave_files().has(file_name): _msg("Arquivo não permitido."); return
		var result:=_rsave_run(["inspect",_rsave_dir(),file_name])
		if not result["ok"]: _msg(result["text"]); return
		var info=JSON.parse_string(result["text"])
		if typeof(info)!=TYPE_DICTIONARY or not info.has("sha") or not info.has("summary"): _msg("Resposta inválida."); return
		rsave_selected=true; rsave_summary=String(info["summary"]); srm_name=file_name; srm_digest=String(info["sha"]); srm_slot=0; play_mode="srm_dest"
		_msg("Escolha o destino. O arquivo Rainbow original será preservado."); return
	if id=="rsave_export_menu":
		save_settings_flow=true
		if not _rsave_prepare(): _msg("Pasta Rainbow insegura."); return
		play_mode="rsave_export"; menu.abrir_jogar(false); _msg("Escolha o jogo convencional a exportar."); return
	if id.begins_with("rsave_export:"):
		if play_mode!="rsave_export": return
		var n:=int(id.trim_prefix("rsave_export:"))
		var req:=_native_slot_request(n)
		if req.is_empty(): _msg("Partida inválida."); return
		var result:=_rsave_run(["export",Converter.pasta_save(data),str(n),req["sha"],_rsave_dir()])
		_msg(result["text"]); return
	if id=="srm_open":
		save_settings_flow=not menu.play_screen
		rsave_selected=false; rsave_summary=""
		if not _srm_prepare(): _msg("Pasta de importação insegura."); return
		play_mode="srm_files"
		menu.abrir_jogar(false)
		_msg("Selecione um arquivo ou Atualizar lista."); return
	if id=="srm_folder":
		if Mods.native_root_safe(_srm_dir()): OS.shell_open(_srm_dir())
		return
	if id=="srm_refresh":
		_msg("Lista de SRM atualizada."); return
	if id.begins_with("srm_file:"):
		var name_:=id.trim_prefix("srm_file:")
		if not _srm_files().has(name_): _msg("Arquivo não permitido."); return
		var bytes:=_save_bytes(_srm_dir().path_join(name_))
		if _save_slots(bytes)==0: _msg("Nenhum dos três slots tem checksum válido."); return
		var hash:=HashingContext.new()
		hash.start(HashingContext.HASH_SHA256); hash.update(bytes)
		srm_name=name_; srm_digest=hash.finish().hex_encode(); play_mode="srm_slots"
		_msg("Escolha o slot de origem."); return
	if id.begins_with("srm_src:"):
		if play_mode!="srm_slots": return
		var slot:=int(id.trim_prefix("srm_src:"))
		if not _slot_valid(_save_bytes(_srm_dir().path_join(srm_name)),slot): _msg("Origem inválida."); return
		srm_slot=slot; play_mode="srm_dest"
		_msg("Escolha o destino. Slots ocupados exigem confirmação."); return
	if id.begins_with("srm_dst:"):
		if play_mode=="srm_dest": _srm_import_confirm(int(id.trim_prefix("srm_dst:")))
		return
	if id=="srm_commit":
		if play_mode=="srm_confirm": _srm_commit()
		return
	if id.begins_with("browser_"):
		_browser_action(id)
		return
	if id.begins_with("ctrl:"):
		var acao := id.trim_prefix("ctrl:")
		if CTRL_ACOES.has(acao):
			ctrl_captura = acao
			_msg("Pressione a nova %s para %s. Esc cancela." % ["tecla" if ctrl_dispositivo == 0 else "botão do controle", CTRL_NOMES[acao]])
		return
	match id:
		"ctrl_restaurar":
			ctrl_captura = ""
			_msg("Controles restaurados ao padrão. Valem ao iniciar o jogo." if _ctrl_restaurar() else "Não foi possível gravar os controles.")
		"advanced":
			advanced = not advanced
			page = 0
			_msg("Opções avançadas." if advanced else "Opções simples.")
		"abrir_mods":
			advanced = false
			menu.ir_aba("geral")
		"abrir_video":
			option_group=0
			page = 0
			menu.ir_aba("opcoes")
		"abrir_audio":
			option_group=1
			page=0
			menu.ir_aba("audio")
		"instalar_todos":
			_scan_inbox()
			var count := 0
			var failures: Array = []
			for e in inbox_entries.duplicate():
				if e["state"] == "Disponível":
					_import_mod(String(e["path"]))
					if status_raw.begins_with("Pacote instalado"):
						count += 1
					else:
						failures.append(String(e["name"])+": "+status)
				elif e["state"] in ["Conflito","Inválido"]:
					failures.append(String(e["name"])+": "+String(e["state"]))
			_msg("%d novos pacotes instalados. %s" % [count,"Escolhas preservadas." if failures.is_empty() else " | ".join(failures)])
		"continuar": _play()
		"jogar_original": _play(true)
		"importar_rom": _open_rom()
		"importar_mod": _choose("mod")
		"recommended":
			if game_mode=="original": _msg("Recurso desativado no modo Original.")
			else: _configuracao_recomendada()
		"desligar":
			if game_mode=="original": return
			choices.clear()
			_save_choices()
			_invalidate_hd()
			_msg("Todas as extensões desativadas.")
		"restore_battery": _confirm_restore_battery()
		"restore_auto": _confirm_restore_battery(false,".auto")
		"restore_quick": _confirm_restore_battery(false,".quick")
		"restore_auto_backup": _confirm_restore_battery(false,".auto.bak")
		"restore_quick_backup": _confirm_restore_battery(false,".quick.bak")
		"play_recovery": _play(false,true)
		"import_legacy_save": _confirm_restore_battery(true)
		"open_save_folder":
			if Converter.preparar_pasta_save(data):
				OS.shell_open(Converter.pasta_save(data))
		"sprite_lab": _sprite_lab_open()
		"remover": _remove_confirm()
		"sair": _embed_close_window()


# Laboratório de sprites: tools/sprite_lab.py (mesma pasta do extrator) serve uma página local e abre o navegador.
func _sprite_lab_open() -> void:
	if sprite_lab_pid > 0 and OS.is_process_running(sprite_lab_pid):
		OS.shell_open("http://127.0.0.1:8765/")
		_msg("Laboratório de sprites já aberto. Se a página não apareceu, abra http://127.0.0.1:8765/ no navegador.")
		return
	var ex: Dictionary = Converter.extrator()
	if ex.is_empty() or not FileAccess.file_exists(String(ex["script"]).get_base_dir().path_join("sprite_lab.py")):
		_msg("Laboratório de sprites indisponível nesta instalação.")
		return
	if not FileAccess.file_exists(data.path_join("sprites/indice.txt")):
		_msg("Importe a ROM antes (Jogar): o laboratório usa as imagens extraídas do seu jogo.")
		return
	if not Mods.native_root_safe(root):
		_msg("Pasta de mods indisponível.")
		return
	var script: String = String(ex["script"]).get_base_dir().path_join("sprite_lab.py")
	sprite_lab_pid = OS.create_process(String(ex["python"]), PackedStringArray(["-I", script, "servir", "--dados", data, "--mods", root, "--abrir", "--idioma", "en" if converter.interface_language == "en" else "pt"]))
	if sprite_lab_pid > 0:
		_msg("Laboratório de sprites aberto no navegador. Depois de usar um sprite, ligue o mod Meus sprites em Mods (reinicie o jogo se ele estiver aberto).")
	else:
		_msg("Não consegui abrir o laboratório de sprites.")

# Exact SNES SRAM slot checksum; no game data or save bytes leave this machine.
func _save_bytes(path: String) -> PackedByteArray:
	if not Mods.native_root_safe(path.get_base_dir()):
		return PackedByteArray()
	var d := DirAccess.open(path.get_base_dir())
	if d == null or d.is_link(path.get_file()) or not d.file_exists(path.get_file()):
		return PackedByteArray()
	var f := FileAccess.open(path,FileAccess.READ)
	if f == null or f.get_length()!=8192:
		return PackedByteArray()
	return f.get_buffer(8192)

# Layout 3: read-only summaries; no promise of exact resume before state support.
func _slot_valid(bytes: PackedByteArray, slot: int) -> bool:
	if bytes.size()!=8192 or slot<0 or slot>2 or bytes.decode_u16(0x1ff8+slot*2)!=0xe41b:
		return false
	var sum := 0
	var carry := 0
	for y in range(0x9fe,-1,-2):
		var v := sum+bytes.decode_u16(slot*0xa00+y)+carry
		carry=1 if v>65535 else 0
		sum=v&65535
	return sum==bytes.decode_u16(0x1ff0+slot*2)

func _slot_desc(bytes: PackedByteArray, slot: int) -> String:
	if not _slot_valid(bytes,slot): return "Slot vazio ou inválido."
	var base := slot*0xa00
	var names := ["Crono","Marle","Lucca","Robo","Frog","Ayla","Magus"]
	var gold := int(bytes[base+0x5e0]) | int(bytes[base+0x5e1])<<8 | int(bytes[base+0x5e2])<<16
	var levels: Array[String]=[]
	for i in range(3):
		var member:=int(bytes[base+0x580+i])
		if member<names.size(): levels.append(InterfaceLanguage.compose("%s Nv. %d") % [names[member],bytes[base+0x200+0x50*member+0x12]])
	var digits:=bytes.slice(base+0x5e5,base+0x5e9)
	var time_text:="Não identificado"
	if digits.size()==4 and digits[0]<=9 and digits[1]<=5 and digits[2]<=9 and digits[3]<=9:
		time_text="%d%d:%d%d" % [digits[3],digits[2],digits[1],digits[0]]
	return InterfaceLanguage.compose("Equipe: %s\nTempo: %s · Ouro: %d G\nRegistros: %d\nLocal (ID): %03X") % [", ".join(levels) if not levels.is_empty() else InterfaceLanguage.compose("Não identificada"),InterfaceLanguage.compose(time_text),gold,bytes.decode_u16(base+0x59c),bytes.decode_u16(base+0x5f3)&0x1ff]

func _srm_dir() -> String:
	return ProjectSettings.globalize_path("user://importar_srm").simplify_path()

func _srm_prepare() -> bool:
	var folder:=_srm_dir()
	if not Mods.native_root_safe(folder.get_base_dir()): return false
	var parent:=DirAccess.open(folder.get_base_dir())
	if parent==null or parent.is_link(folder.get_file()) or parent.file_exists(folder.get_file()): return false
	if not parent.dir_exists(folder.get_file()) and parent.make_dir(folder.get_file())!=OK: return false
	return Mods.native_root_safe(folder)

func _srm_guidance() -> String:
	return "O Rainbow Shell importa arquivos .srm somente desta pasta.\n\nCopie seu arquivo de salvamento para o local indicado abaixo e selecione Atualizar lista.\n\nPasta de importação: "+_srm_dir()

func _srm_files() -> Array[String]:
	var out: Array[String]=[]
	if not Mods.native_root_safe(_srm_dir()): return out
	var d:=DirAccess.open(_srm_dir())
	if d==null: return out
	for n in d.get_files():
		if n.get_extension().to_lower()=="srm" and not d.is_link(n): out.append(n)
	out.sort()
	return out

func _rsave_dir() -> String:
	return ProjectSettings.globalize_path("user://saves_rainbow").simplify_path()

func _rsave_prepare() -> bool:
	var folder:=_rsave_dir()
	if not Mods.native_root_safe(folder.get_base_dir()): return false
	var parent:=DirAccess.open(folder.get_base_dir())
	if parent==null or parent.is_link(folder.get_file()) or parent.file_exists(folder.get_file()): return false
	if not parent.dir_exists(folder.get_file()) and parent.make_dir(folder.get_file())!=OK: return false
	return Mods.native_root_safe(folder)

func _rsave_files() -> Array[String]:
	var out: Array[String]=[]
	if not Mods.native_root_safe(_rsave_dir()): return out
	var d:=DirAccess.open(_rsave_dir())
	if d==null: return out
	for n in d.get_files():
		if n.get_extension().to_lower()=="rsave" and not d.is_link(n): out.append(n)
	out.sort()
	return out

func _rsave_run(args: Array) -> Dictionary:
	var command:=PackedStringArray(["-E","-s",ProjectSettings.globalize_path("res://rsave_bridge.py")])
	for arg in args: command.append(str(arg))
	var output: Array=[]
	var rc:=OS.execute(Converter.python(),command,output,true)
	return {"ok":rc==0,"text":str(output[0]).strip_edges() if not output.is_empty() else "Falha na operação Rainbow."}

# HD-World (menu principal): cenários redesenhados, em desenvolvimento. A página só liga e desliga o módulo instalado.
func _home_hd_world() -> void:
	if converting or preparing: return
	if _game_running():
		_msg("Encerre a partida para mudar a Dobra Viva."); return
	_play_reset()
	play_mode="hd_world"
	menu.abrir_jogar(false)

func _hd_world_rows() -> Array:
	var rows: Array=[]
	var aviso := "Prévia: por enquanto só a região de Truce e Guardia, em 1000 e 600 A.D. (casas, Feira do Milênio, castelo, cânion, floresta e parte do mapa). O resto do jogo continua no original."
	for m in mods:
		if not _option_for(m,"mundo_25d").is_empty():
			rows.append(_line("mod:"+String(m["id"]),"Dobra Viva","Ligado" if Mods.ativo(m,choices) else "Desligado","escolha","Casas de Truce, Feira do Milênio, castelo de Guardia, cânion, floresta, portal do tempo e parte do mapa de 1000 e 600 A.D. remodelados em 3D. Pede mais da placa de vídeo.\nVale na próxima partida."))
			break
	for m in mods:
		if not _option_for(m,"personagens_hd").is_empty():
			rows.append(_line("mod:"+String(m["id"]),"Sprites em HD","Ligado" if Mods.ativo(m,choices) else "Desligado","escolha","Personagens redesenhados em alta definição: o grupo inteiro e moradores de Truce, da Feira e do castelo. Quem ainda não foi redesenhado, e algumas poses de batalha, aparecem no original.\nVale na próxima partida."))
			break
	rows.append(_line("hd_world_aviso","Em desenvolvimento","","info",aviso+" Pode haver falhas: se algo parecer errado, desligue aqui. Suas partidas não mudam."))
	rows.append(_line("play_back","Voltar","","acao","Retorna ao menu principal."))
	return rows

func _play_reset() -> void:
	save_settings_flow=false
	browser_kind = ""
	rsave_selected=false; rsave_summary=""
	play_mode="main"; srm_name=""; srm_digest=""; srm_slot=-1; srm_dest=-1; srm_dest_digest=""; srm_dest_desc=""; srm_overwrite=false

func _play_back() -> bool:
	if not browser_kind.is_empty():
		browser_kind=""; return true
	if play_mode=="main": return false
	if play_mode=="hd_world":
		_play_reset(); return false   # volta ao menu principal
	if save_settings_flow and play_mode in ["srm_files","rsave_export"]:
		menu.ir_aba("estados")
		return true
	match play_mode:
		"srm_confirm":
			play_mode="srm_dest"; srm_dest=-1; srm_dest_digest=""; srm_dest_desc=""; srm_overwrite=false
		"srm_dest": play_mode="rsave_files" if rsave_selected else "srm_slots"
		"rsave_files":
			rsave_selected=false; rsave_summary=""; play_mode="srm_files"
		"rsave_export": play_mode="native"
		"srm_slots": play_mode="srm_files"
		_: _play_reset()
	return true

# Continue from the latest written battery page and its original last-slot marker.
# Tied timestamps or invalid markers with multiple saves require explicit selection.
func _continue_slot() -> int:
	var base := Converter.pasta_save(data).path_join("ct_sram.srm")
	var latest := -1
	var candidate := -1
	var tied := false
	for pg in range(3):
		var path := base + ("" if pg==0 else ".page%d" % (pg+1))
		var b := _save_bytes(path)
		if _save_slots(b)==0: continue
		var stamp := FileAccess.get_modified_time(path)
		var n := int(b[0x1fe0])
		if not _slot_valid(b,n):
			n=-1
			if _save_slots(b)==1:
				for k in range(3):
					if _slot_valid(b,k): n=k
		if stamp>latest:
			latest=stamp; candidate=pg*3+n if n>=0 else -1; tied=false
		elif stamp==latest: tied=true
	return -1 if tied else candidate

func _play_rows() -> Array:
	if preparing:
		return [_line("preparing","Preparando recursos","","info","Os recursos selecionados estão sendo preparados. A partida será iniciada se a verificação passar.")]
	if converting:
		var progress: Array=[]
		for step in converter.etapas(): progress.append("%s — %s" % [InterfaceLanguage.compose(String(step["nome"])),InterfaceLanguage.compose(String(step["estado"]))])
		return [_line("preparing","Preparando o jogo","","info","\n".join(progress))]
	if play_mode=="hd_world":
		return _hd_world_rows()
	if play_mode=="main" and not play_ready:
		return [_line("importar_rom","Abrir ROM","","acao",_rom_guidance())]
	var rows: Array=[]
	var base:=Converter.pasta_save(data).path_join("ct_sram.srm")
	if play_mode=="states":
		for info in _estados_disponiveis():
			rows.append(_line("pause_slot:%d" % int(info["slot"]),"Estado %d" % int(info["slot"]),String(info["quando"]),"acao",String(info["desc"])))
		rows.append(_line("play_back","Voltar","","acao","Retorna ao menu Jogar."))
	elif play_mode=="native":
		for n in range(9):
			var suffix: String="" if n<3 else ".page%d" % (floori(n/3.0)+1)
			var bytes:=_save_bytes(base+suffix)
			if _slot_valid(bytes,n%3):
				var request:=_native_slot_request(n)
				var date:=_date_for_slot(base+suffix,n%3,request.get("sha",""))
				rows.append(_line("native_slot:%d" % n,"Jogo %d" % (n+1),date if not date.is_empty() else "Data desconhecida","acao",_slot_desc(bytes,n%3)+"\nA: iniciar diretamente a partida selecionada."))
		rows.append(_line("novo_mais","Novo jogo +","","acao","Começa a história de novo levando de uma partida salva os níveis, as técnicas e os itens. Como no original, o ouro e os itens da história ficam para trás, e todos começam com o equipamento simples (o bom vai na bolsa). A partida escolhida não é alterada."))
		rows.append(_line("play_back","Voltar","","acao","Retorna ao menu Jogar."))
	elif play_mode=="mais":
		for n in range(9):
			var suffix: String="" if n<3 else ".page%d" % (floori(n/3.0)+1)
			var bytes:=_save_bytes(base+suffix)
			if _slot_valid(bytes,n%3):
				var request:=_native_slot_request(n)
				var date:=_date_for_slot(base+suffix,n%3,request.get("sha",""))
				rows.append(_line("mais_slot:%d" % n,"Jogo %d" % (n+1),date if not date.is_empty() else "Data desconhecida","acao",_slot_desc(bytes,n%3)+"\nA: começar um Novo jogo + a partir desta partida."))
		rows.append(_line("play_back","Voltar","","acao","Retorna ao menu Jogar."))
	elif play_mode=="rsave_export":
		for n in range(9):
			var suffix: String="" if n<3 else ".page%d" % (floori(n/3.0)+1)
			var bytes:=_save_bytes(base+suffix)
			if _slot_valid(bytes,n%3): rows.append(_line("rsave_export:%d" % n,"Exportar jogo %d" % (n+1),".rsave","acao",_slot_desc(bytes,n%3)+"\nDestino: "+_rsave_dir()))
		rows.append(_line("rsave_folder","Abrir pasta Rainbow","","acao",_rsave_dir()))
		rows.append(_line("play_back","Voltar","","acao","Retorna à lista de jogos."))
	elif play_mode=="rsave_files":
		rows.append(_line("rsave_guide","Arquivos Rainbow v1","","info","Copie o .rsave convencional para: "+_rsave_dir()+"\nExtensões não representáveis são recusadas sem perder dados. Não é save state."))
		rows.append(_line("rsave_refresh","Atualizar lista","","acao"))
		rows.append(_line("rsave_folder","Abrir pasta Rainbow","","acao",_rsave_dir()))
		for n in _rsave_files(): rows.append(_line("rsave_file:"+n,n,".rsave","acao","Verifica selo SHA-256 e conversão reversível."))
		rows.append(_line("play_back","Voltar","","acao"))
	elif play_mode=="srm_files":
		rows.append(_line("srm_guide","Como importar","","info",_srm_guidance()))
		rows.append(_line("srm_refresh","Atualizar lista","","acao",_srm_guidance()))
		rows.append(_line("srm_folder","Abrir pasta de importação","","acao",_srm_guidance()))
		rows.append(_line("rsave_open","Importar formato Rainbow (.rsave)","","acao","Usa uma pasta separada e verifica a compatibilidade do formato."))
		var files:=_srm_files()
		if files.is_empty(): rows.append(_line("srm_empty","Nenhum arquivo .srm","","info",_srm_guidance()))
		for n in files: rows.append(_line("srm_file:"+n,n,".srm","acao",_srm_dir().path_join(n)))
		rows.append(_line("play_back","Voltar","","acao","Não altera nenhum arquivo."))
	elif play_mode=="srm_slots":
		var bytes:=_save_bytes(_srm_dir().path_join(srm_name))
		for n in range(3):
			var ok:=_slot_valid(bytes,n)
			rows.append(_line("srm_src:%d" % n,"Origem %d" % (n+1),"Válido" if ok else "Vazio/inválido","acao" if ok else "info",_slot_desc(bytes,n)))
		rows.append(_line("play_back","Voltar","","acao","Escolha outro arquivo."))
	elif play_mode=="srm_dest":
		for n in range(9):
			var suffix: String="" if n<3 else ".page%d" % (floori(n/3.0)+1)
			var path:=base+suffix
			var bytes:=_save_bytes(path)
			var free:=not FileAccess.file_exists(path) and not FileAccess.file_exists(path+".bak")
			if bytes.size()==8192:
				var b:=bytes.slice((n%3)*0xa00,(n%3+1)*0xa00)
				var sig:=bytes.decode_u16(0x1ff8+(n%3)*2)
				free=sig in [0,65535] and (b.count(0)==0xa00 or b.count(255)==0xa00)
			var occupied:=_slot_valid(bytes,n%3)
			var detail:=InterfaceLanguage.compose(("Origem Rainbow: %s\n%s" % [srm_name,rsave_summary]) if rsave_selected else ("Origem %s, slot %d. Os demais slots ficam intactos." % [srm_name,srm_slot+1]))
			if occupied: detail+="\n\nPartida atual:\n"+_slot_desc(bytes,n%3)+"\nSubstituição exige confirmação."
			rows.append(_line("srm_dst:%d" % n,"Destino %d" % (n+1),"Livre" if free else ("Ocupado" if occupied else "Protegido"),"acao" if free or occupied else "info",detail))
		rows.append(_line("play_back","Voltar","","acao","Cancela a seleção de destino."))
	elif play_mode=="srm_confirm":
		var detail:=InterfaceLanguage.compose(("Origem Rainbow: %s\nDestino: jogo %d\n" % [srm_name,srm_dest+1]) if rsave_selected else ("Origem: %s, slot %d\nDestino: jogo %d\n" % [srm_name,srm_slot+1,srm_dest+1]))
		if srm_overwrite: detail+="ATENÇÃO: substitui a partida abaixo. Uma cópia de segurança será preservada.\n"+srm_dest_desc
		else: detail+="O espaço está livre. O arquivo original e os demais slots serão preservados."
		rows.append(_line("play_back","Cancelar","","acao","Volta aos destinos sem alterar arquivos.\n"+detail))
		rows.append(_line("srm_commit","Confirmar substituição" if srm_overwrite else "Confirmar importação","","acao",detail))
	else:
		var slots:=_save_total_slots()
		var estado:=_estado_latest()
		# A linha fica sempre no mesmo lugar (2ª): com o jogo salvo pela pausa é ação; sem ele, só explica.
		var estado_linha:=_line("load_state","Continuar de onde parei",String(estado["quando"]),"acao","O jogo salvo pela pausa (Salvar ou Salvar e sair), à parte dos 9 jogos.\n"+String(estado["desc"])+"\nVolta ao mesmo lugar; a música e os inimigos do lugar recomeçam.") if not estado.is_empty() else \
			_line("load_state","Continuar de onde parei","Nenhum","info","Na partida, aperte Start e escolha Salvar (ou Salvar e sair): o jogo fica guardado onde você está, à parte dos 9 jogos, e volta por aqui.")
		if _estados_disponiveis().size()>1:
			estado_linha["valor"]=InterfaceLanguage.compose("%d estados" % _estados_disponiveis().size())
		if slots==0:
			if not estado.is_empty(): rows.append(estado_linha)
			rows.append(_line("new_game","Novo jogo","","acao","Inicia o motor para uma nova aventura."))
			rows.append(_line("srm_open","Importar save",".srm / .rsave","acao","Importa uma partida convencional para um dos nove slots. O arquivo original é preservado."))
		else:
			rows.append(_line("continue_saved","Continuar jogo","","acao","Carrega o mais recente: o jogo salvo pela pausa ou o último dos 9 jogos. Se houver dúvida, permite selecionar um slot."))
			rows.append(estado_linha)
			rows.append(_line("native_slots","Carregar jogo nativo",("1 válido" if slots==1 else "%d válidos" % slots),"acao","Selecione um dos nove espaços convencionais para carregar diretamente."))
			rows.append(_line("srm_open","Importar save",".srm / .rsave","acao","Importa uma partida convencional para um dos nove slots."))
			rows.append(_line("new_game","Novo jogo","","acao","Inicia a nova aventura sem apagar partidas existentes."))
	return rows

func _srm_import_confirm(dest: int) -> void:
	if _busy() or dest<0 or dest>8 or srm_slot<0 or not Converter.preparar_pasta_save(data): return
	var path:=Converter.pasta_save(data).path_join("ct_sram.srm")
	if dest>=3: path+=".page%d" % (floori(dest/3.0)+1)
	var bytes:=_save_bytes(path)
	var occupied:=_slot_valid(bytes,dest%3)
	var free:=not FileAccess.file_exists(path) and not FileAccess.file_exists(path+".bak")
	if bytes.size()==8192:
		var block:=bytes.slice((dest%3)*0xa00,(dest%3+1)*0xa00)
		free=bytes.decode_u16(0x1ff8+(dest%3)*2) in [0,65535] and (block.count(0)==0xa00 or block.count(255)==0xa00)
	if not free and not occupied: _msg("Destino protegido ou inválido."); return
	srm_dest=dest; srm_overwrite=occupied; srm_dest_desc=_slot_desc(bytes,dest%3) if occupied else ""
	srm_dest_digest="absent"
	if bytes.size()==8192:
		var hash:=HashingContext.new()
		hash.start(HashingContext.HASH_SHA256); hash.update(bytes)
		srm_dest_digest=hash.finish().hex_encode()
	play_mode="srm_confirm"
	_msg("Confirme explicitamente ou cancele com B.")

func _srm_commit() -> void:
	if _busy() or srm_dest<0 or srm_dest_digest.is_empty(): return
	var dest := srm_dest+1
	var ok := false
	var message := ""
	if rsave_selected:
		var result:=_rsave_run(["import",_rsave_dir(),srm_name,srm_digest,Converter.pasta_save(data),str(srm_dest),srm_dest_digest])
		ok=result["ok"]; message=String(result["text"])
	else:
		var args:=PackedStringArray([ProjectSettings.globalize_path("res://importar_srm.py"),_srm_dir(),srm_name,srm_digest,str(srm_slot),Converter.pasta_save(data),str(srm_dest),srm_dest_digest])
		var output: Array=[]
		var rc:=OS.execute(Converter.python(),args,output,true)
		ok=rc==0; message=str(output[0]).strip_edges() if not output.is_empty() else "Falha ao executar a importação."
	if ok:
		menu.abrir_jogar()
		_msg("Jogo %d importado. %s" % [dest,"Escolha Continuar jogo ou Carregar jogo nativo." if play_ready else "Prepare a ROM para jogar."])
	else:
		# The confirmed selection remains intact on lock refusal. Never remove lock files.
		_msg(message)

func _save_total_slots() -> int:
	var path := Converter.pasta_save(data).path_join("ct_sram.srm")
	return _save_slots(_save_bytes(path))+_save_slots(_save_bytes(path+".page2"))+_save_slots(_save_bytes(path+".page3"))

func _save_slots(bytes: PackedByteArray) -> int:
	if bytes.size()!=8192:
		return 0
	var count := 0
	for slot in range(3):
		if bytes.decode_u16(0x1ff8+slot*2)!=0xe41b:
			continue
		var sum := 0
		var carry := 0
		for y in range(0x9fe,-1,-2):
			var v := sum+bytes.decode_u16(slot*0xa00+y)+carry
			carry=1 if v>65535 else 0
			sum=v&65535
		if sum==bytes.decode_u16(0x1ff0+slot*2):
			count+=1
	return count

func _save_summary(bytes: PackedByteArray) -> String:
	return "Ausente ou inválido" if bytes.size()!=8192 else "%d slots válidos" % _save_slots(bytes)

func _confirm_restore_battery(legacy: bool = false, suffix: String = ".bak") -> void:
	if _busy() or suffix not in [".bak",".auto",".quick",".auto.bak",".quick.bak"]:
		return
	var source := data.path_join("ct_sram.srm") if legacy else Converter.pasta_save(data).path_join("ct_sram.srm"+suffix)
	var backup := _save_bytes(source)
	if (_save_slots(backup)==0 or (suffix!=".bak" and not legacy and not _slot_valid(backup,0))):
		_msg("Cópia anterior sem slot válido para recuperação.")
		return
	var hash := HashingContext.new()
	hash.start(HashingContext.HASH_SHA256)
	hash.update(backup)
	save_pending_hash=hash.finish().hex_encode()
	save_pending_source=source
	var save_confirm := _modal_novo()
	if save_confirm==null: return
	save_confirm.title="Recuperar salvamento"
	save_confirm.ok_button_text="Confirmar"
	save_confirm.cancel_button_text="Cancelar"
	save_confirm.confirmed.connect(func():
		_modal_fechar(save_confirm)
		_restore_battery())
	save_confirm.canceled.connect(func(): _modal_fechar(save_confirm))
	save_confirm.dialog_text=InterfaceLanguage.compose("Copiar o save compartilhado antigo para os saves do jogo? O original não será alterado. Feche todas as instâncias do jogo." if legacy else "Restaurar a cópia anterior? Feche todas as instâncias do jogo. O arquivo atual será preservado em uma cópia separada.")
	if suffix in [".auto",".quick",".auto.bak",".quick.bak"] and not legacy:
		save_confirm.dialog_text=InterfaceLanguage.compose("Criar sessão de recuperação separada? O checkpoint e os saves manuais não serão alterados. Feche todas as instâncias do jogo.")
	save_confirm.popup_centered()

func _restore_battery() -> void:
	if _busy() or not Converter.preparar_pasta_save(data):
		return
	var folder := Converter.pasta_save(data)
	var path := folder.path_join("ct_sram.srm")
	var legacy := save_pending_source == data.path_join("ct_sram.srm")
	if not legacy and save_pending_source not in [path+".bak",path+".auto",path+".quick",path+".auto.bak",path+".quick.bak"]:
		return
	var backup := _save_bytes(save_pending_source)
	var hash := HashingContext.new()
	hash.start(HashingContext.HASH_SHA256)
	hash.update(backup)
	if _save_slots(backup)==0 or hash.finish().hex_encode()!=save_pending_hash:
		_msg("Cópia anterior mudou ou é inválida. Nada restaurado.")
		return
	if save_pending_source in [path+".auto",path+".quick",path+".auto.bak",path+".quick.bak"]:
		_prepare_recovery(folder,save_pending_source.substr(path.length()))
		return
	var d := DirAccess.open(folder)
	if d==null or d.is_link("ct_sram.srm") or d.dir_exists("ct_sram.srm") or d.is_link("ct_sram.srm.bak") or d.dir_exists("ct_sram.srm.bak"):
		_msg("Caminho do save não é seguro.")
		return
	if legacy and (d.file_exists("ct_sram.srm") or d.file_exists("ct_sram.srm.bak")):
		_msg("Já existe um save do jogo. Nada copiado.")
		return
	var stamp := "%d-%d" % [int(Time.get_unix_time_from_system()),Time.get_ticks_usec()]
	var preserved := "ct_sram.pre-restore-"+stamp+".srm"
	if d.file_exists("ct_sram.srm"):
		if d.file_exists(preserved) or d.is_link(preserved) or d.copy(path,folder.path_join(preserved))!=OK:
			_msg("Não foi possível preservar o arquivo atual.")
			return
	var tmp := "ct_sram.restore-"+stamp+".tmp"
	if d.file_exists(tmp) or d.is_link(tmp) or d.dir_exists(tmp):
		_msg("Arquivo temporário já existe.")
		return
	var f := FileAccess.open(folder.path_join(tmp),FileAccess.WRITE)
	if f==null:
		_msg("Não foi possível gravar a recuperação.")
		return
	f.store_buffer(backup)
	f.flush()
	var ok := f.get_error()==OK
	f.close()
	if not ok or _save_bytes(folder.path_join(tmp))!=backup or d.rename(tmp,"ct_sram.srm")!=OK:
		d.remove(tmp)
		_msg("Falha ao restaurar. A cópia anterior foi preservada.")
		return
	save_pending_hash=""
	save_pending_source=""
	_msg("Save antigo copiado. Original preservado." if legacy else "Cópia anterior restaurada. Arquivo anterior preservado.")

# Copy a verified checkpoint to a separate battery. Never replace a prior recovery.
func _prepare_recovery(folder: String, suffix: String) -> void:
	var result:=_rsave_run(["recover",folder,suffix,save_pending_hash])
	if result.ok:
		save_pending_hash=""
		save_pending_source=""
	_msg(result.text)

func _menu_fechar() -> void:
	if _game_running():
		_resume_game()
	else:
		menu.abrir_inicio()
# Original calibration chart; no ROM pixels or external assets.
var battle_hud: Control
var video_candidate := ""
var live_filter := "nitido"
var live_mmpx := false
var live_original := false
const VIDEO_STYLES := ["nitido","suave","scanlines","crt_leve","lcd_grade","cores_quentes","cinematografico","nitidez_extra"]
const VIDEO_LABELS := {
	"nitido":"Original — pixels nítidos",
	"suave":"Suavizado",
	"scanlines":"Varredura suave",
	"crt_leve":"CRT leve",
	"lcd_grade":"LCD / Portátil",
	"cores_quentes":"Cores quentes (CRT)",
	"cinematografico":"Cinematográfico",
	"nitidez_extra":"Nitidez reforçada",
}
const FILTROS_ABALONE := ["crt_leve","lcd_grade","cores_quentes","cinematografico","nitidez_extra"]
const VIDEO_FIXOS := ["scanlines"]
var filtro_abalone := ""
var dedither_on := false          # 22/12: funde o pontilhado de 1 pixel do SNES (shader, vale com qualquer estilo)
const VIDEO_SHADER := """
shader_type canvas_item;
uniform int mode = 0;
void fragment(){
 vec4 c=texture(TEXTURE,UV);
 float y=mod(floor(UV.y/TEXTURE_PIXEL_SIZE.y),2.0);
 float x=mod(floor(UV.x/TEXTURE_PIXEL_SIZE.x),3.0);
 if(mode==1)c.rgb*=1.0-y*0.10;
 if(mode==2){c.rgb*=1.0-y*0.12; c.rgb*=mix(vec3(0.92),vec3(1.0),vec3(x<0.5?1.0:0.0,x>=0.5&&x<1.5?1.0:0.0,x>=1.5?1.0:0.0));}
 if(mode==3)c.rgb*=mix(vec3(0.95),vec3(1.0),vec3(x<0.5?1.0:0.0,x>=0.5&&x<1.5?1.0:0.0,x>=1.5?1.0:0.0));
 COLOR=c;
}
"""
var filter_shader: Shader
func _video_material(style: String) -> Material:
	if style != "scanlines": return null
	if filter_shader==null:
		filter_shader=Shader.new();filter_shader.code=VIDEO_SHADER
	var mat:=ShaderMaterial.new();mat.shader=filter_shader
	mat.set_shader_parameter("mode",1)
	return mat
func _video_set_live(style: String) -> void:
	live_filter=style
	# DEV09: filtros reais sobre o quadro nativo; o shader antigo só valia para o quadro já ampliado (TAF1).
	view.material=FiltrosVideo.material(style,embed_logico if embed_logico.x>0 else Vector2(256,224),false)
	MundoRebirth.repor(view.material)
	view.texture_filter=FiltrosVideo.filtro_textura(style)
func _video_preview_filter() -> int:
	var style:=video_candidate if not video_candidate.is_empty() else String(_video_state()[0])
	if embed_logico.x>0: return FiltrosVideo.filtro_textura(style)
	return CanvasItem.TEXTURE_FILTER_LINEAR if style=="suave" else CanvasItem.TEXTURE_FILTER_NEAREST
func _video_cancel_candidate() -> void:
	video_candidate=""
func _video_apply_candidate() -> void:
	if game_mode=="original":
		_video_cancel_candidate()
		return
	if video_candidate.is_empty(): return
	var target:=video_candidate
	video_candidate=""
	if target=="mmpx" and _depth_active():
		_msg("MMPX exige desativar a profundidade antes de iniciar.");return
	if _game_running() and (not converter.embedded or not converter.sessao_pausada() or live_mmpx or target=="mmpx" or live_original):
		_msg("Este perfil exige iniciar outra sessão. A partida atual foi preservada.");return
	var cur:=String(_video_state()[0]);var old:=choices.duplicate();var old_mmpx:bool=converter.mmpx;var old_native:=native_effect;var old_filtro:=filtro_abalone
	_video_change("video_style",VIDEO_STYLES.find(target)-VIDEO_STYLES.find(cur))
	if String(_video_state()[0])!=target or not Bridge.conflitos_escolha(mods,choices).is_empty():
		choices=old;converter.mmpx=old_mmpx;native_effect=old_native;filtro_abalone=old_filtro;_msg("Perfil indisponível ou em conflito. Nenhuma mudança aplicada.");return
	_save_choices()
	if _game_running(): _video_set_live(target)
	_msg("Filtro aplicado na apresentação.")
var preview_chart: ImageTexture
var preview_scanlines: ImageTexture
func _menu_previa(id: String) -> Texture2D:
	if id=="video_style" or id=="video_dedither":
		var style:=video_candidate if not video_candidate.is_empty() else String(_video_state()[0])
		if style=="mmpx" and not live_mmpx: return null
		if live_mmpx and style!="mmpx": return null
		return embed_texture if _game_running() else null
	if not id.begins_with("mod:"):
		return null
	for m in mods:
		if m["id"] != id.trim_prefix("mod:") or _option_for(m,"efeitos_video").is_empty():
			continue
		var opt: Dictionary = Mods.chosen(m,choices)
		var effect: Dictionary = opt.get("efeitos_video", {})
		# Only spatial texture sampling is previewed here. Native redraw,
		# interpolation and overscan require live gameplay.
		if preview_chart == null:
			var img := Image.create(128,112,false,Image.FORMAT_RGB8)
			img.fill(Color("#172c43"))
			for y in range(112):
				for x in range(128):
					var color := Color("#172c43")
					if y < 24:
						color = Color.from_hsv(floorf(float(x) / 16.0) / 8.0,0.75,0.9)
					elif y < 56:
						color = Color("#f4dc9c") if (x + y) % 8 < 4 else Color("#305970")
					elif y < 88:
						color = Color("#65c8ad") if (floori(float(x) / 4.0) + floori(float(y) / 4.0)) % 2 == 0 else Color("#302a50")
					else:
						color = Color(float(x)/127.0,float(x)/127.0,float(x)/127.0)
					img.set_pixel(x,y,color)
			preview_chart = ImageTexture.create_from_image(img)
		if effect.get("scanlines",false):
			if preview_scanlines == null:
				var sample := preview_chart.get_image()
				for y in range(1,sample.get_height(),2):
					for x in range(sample.get_width()):
						var c := sample.get_pixel(x,y)
						sample.set_pixel(x,y,Color(c.r*0.75,c.g*0.75,c.b*0.75))
				preview_scanlines = ImageTexture.create_from_image(sample)
			return preview_scanlines
		return preview_chart
	return null
func _menu_previa_mat(id: String) -> Material:
	if id=="video_style" or id=="video_dedither":
		var style:=video_candidate if not video_candidate.is_empty() else String(_video_state()[0])
		# DEV09: com o quadro nativo (TAF2) a prévia usa os mesmos filtros da partida (cor-chave incluída).
		if embed_logico.x>0: return FiltrosVideo.material(style,embed_logico,dedither_on)
		return _video_material(style)
	return null
func _menu_modo_texto() -> String:
	if _game_running():
		return "Partida aberta"
	return tr("Modo Original") if game_mode=="original" else tr("Modo Rainbow Shell")
func _menu_pendente() -> String:
	return status
func _menu_situacao() -> String:
	if _game_running():
		return "Partida aberta — retome sem reiniciar"
	return "Preferências locais"

func _game_running() -> bool:
	return converter.pid_jogo > 0 and OS.is_process_running(converter.pid_jogo)

# Home in the native motor minimizes its window and pauses while focus is away.
# The launcher must remain navigable when it actually owns focus, but never
# mutate runtime settings/saves while the game process exists.
func _input_bloqueado() -> bool:
	return converter.pid_jogo > 0 and (not _game_running() or not get_window().has_focus() or (converter.embedded and embed_active))

func _resume_game() -> void:
	if embed_exit_pending or embed_confirm_pending or embed_dialog!=null or not estado_pedido.is_empty(): return
	if not _game_running():
		return
	if converter.embedded:
		if not converter.sessao_pausada() or embed_resume_pending:
			return
		_video_cancel_candidate()
		embed_neutral=true
		_embed_send(0)
		var theme_synced := _tema_publicar_sessao()
		if converter.pedir_retomada():
			embed_resume_pending=true
			_msg("Retomando a partida na mesma janela." if theme_synced else "Retomando. Não foi possível sincronizar o minimapa nesta sessão.")
		return
	if converter.pedir_retomada():
		_msg("Retomando a mesma sessão. Se o compositor bloquear o foco, use Alt+Tab.")
		return
	# Optional X11/XWayland window activation, matched by the actual child PID.
	# No shell, signals, process termination or saves modified.
	var output: Array = []
	if OS.get_name() == "Linux" and OS.execute("wmctrl", ["-lp"], output, true) == 0 and not output.is_empty():
		for line in String(output[0]).split("\n",false):
			var fields := line.split(" ",false)
			if fields.size() < 3 or not fields[2].is_valid_int() or fields[2].to_int() != converter.pid_jogo:
				continue
			var window_id := fields[0]
			if window_id.begins_with("0x") and window_id.substr(2).is_valid_hex_number(false):
				if OS.execute("wmctrl", ["-ia",window_id]) == 0:
					return
	_msg("Volte à janela do jogo com Alt+Tab ou pela barra de tarefas. A partida não foi reiniciada.")

func _notification(what: int) -> void:
	if what == NOTIFICATION_WM_CLOSE_REQUEST and sprite_lab_pid > 0 and OS.is_process_running(sprite_lab_pid):
		OS.kill(sprite_lab_pid)
	if what == NOTIFICATION_APPLICATION_FOCUS_OUT and display_pad_cursor:
		Input.mouse_mode=Input.MOUSE_MODE_VISIBLE
		display_pad_cursor=false
	if what == NOTIFICATION_APPLICATION_FOCUS_OUT and embed_active:
		embed_neutral=true
		_embed_send(0)
	if what == NOTIFICATION_APPLICATION_FOCUS_IN and menu != null and _game_running() and not converter.embedded:
		menu.ir_aba("jogar")
		_msg("Partida aberta. Retome sem reiniciar. Alterações de mods exigem fechar o jogo.")

func _painel_alternar() -> void:
	painel_recursos.alternar()
	if desempenho.ligado!=painel_recursos.ligado: desempenho.alternar()
	if not painel_recursos.ligado: desempenho.hide()

func _input(event: InputEvent) -> void:
	_display_cursor(event)
	if intro_player != null and not (event is InputEventKey and event.physical_keycode == KEY_F11):
		if (event is InputEventKey and event.pressed and not event.echo) or (event is InputEventJoypadButton and event.pressed) or (event is InputEventMouseButton and event.pressed):
			_intro_fim()
		get_viewport().set_input_as_handled()
		return
	_dica_do_menu(event)
	if event is InputEventMouse and painel_recursos.mouse(event):
		get_viewport().set_input_as_handled()
		return
	if event is InputEventKey and event.pressed and not event.echo and ctrl_captura.is_empty() and painel_recursos.tecla(event.physical_keycode):
		get_viewport().set_input_as_handled()
		return
	# F3: o painel de recursos, em qualquer tela (docs/PAINEL_DE_RECURSOS.md); o rótulo da placa acompanha, só na partida
	if event is InputEventKey and event.pressed and not event.echo and event.physical_keycode==KEY_F3 and ctrl_captura.is_empty():
		_painel_alternar()
		get_viewport().set_input_as_handled()
		return
	if _update_modal!=null and _update_modal.visible:
		if event is InputEventKey and event.pressed and not event.echo and event.physical_keycode==KEY_ESCAPE:
			_update_modal_secondary()
			get_viewport().set_input_as_handled()
		elif event is InputEventJoypadButton and event.pressed and event.button_index==JOY_BUTTON_B:
			_update_modal_secondary()
			get_viewport().set_input_as_handled()
		return
	if embed_dialog!=null:
		# Use the player's configured A/B buttons first (then Enter/Esc and the pad's A/B), never the OS defaults.
		if embed_dialog.entrada(event,self):
			get_viewport().set_input_as_handled()
		return
	if modal_abalone!=null:
		if modal_abalone.entrada(event,self):
			get_viewport().set_input_as_handled()
		return
	if embed_exit_pending:
		get_viewport().set_input_as_handled()
		return
	if event is InputEventKey and event.pressed and not event.echo and event.physical_keycode==KEY_F11 and ctrl_captura.is_empty() and _display_can_change():
		var next := display_prefs.duplicate()
		next.mode = display_last_full if display_prefs.mode=="window" else "window"
		_display_commit(next)
		get_viewport().set_input_as_handled()
		return
	if converter.embedded and _game_running() and embed_dialog==null:
		var home: bool = (event is InputEventJoypadButton and event.pressed and event.button_index==JOY_BUTTON_GUIDE) or (event is InputEventKey and event.pressed and not event.echo and event.physical_keycode in [KEY_HOME,KEY_F1])
		if home:
			if start_pause_panel.visible and converter.sessao_pausada():
				_start_pause_abrir_menu()
			elif converter.sessao_pausada():
				_resume_game()
			elif not embed_pause_pending:
				embed_pause_pending=_embed_marker("pause")
				embed_neutral=true
				_embed_send(0)
			get_viewport().set_input_as_handled()
			return
		if start_pause_panel.visible:
			if _start_pause_input(event): get_viewport().set_input_as_handled()
			return
		if embed_active:
			if not embed_pause_pending and not embed_neutral and _start_pause_action(event,"start"):
				_embed_marker("start-pause") # native context decides whether to pause or leave Start as raw input
			if not embed_pause_pending and event is InputEventKey and event.pressed and not event.echo:
				var commands := {KEY_F6:"f6",KEY_F7:"f7",KEY_F10:"f10"}
				if commands.has(event.physical_keycode): _embed_marker(commands[event.physical_keycode])
				# DEV09: o F12 é do Abalone: janelas, letras e filtros são desenhados aqui, o quadro do motor não os tem
				if event.physical_keycode==KEY_F12: _captura_tela()
				if event.physical_keycode==KEY_F9 and not live_original: _embed_marker("f9")
			_embed_poll_input()
			get_viewport().set_input_as_handled()
			return
	# TE-03: while waiting for a new binding, the next key/button is the binding, not navigation.
	if not _busy() and not _input_bloqueado() and _ctrl_capturar(event):
		if is_inside_tree():
			get_viewport().set_input_as_handled()
		return
	# Consume controller events before GUI navigation, even if SDL/Godot both see them.
	if _input_bloqueado() and (event is InputEventJoypadButton or event is InputEventJoypadMotion):
		get_viewport().set_input_as_handled()

func _unhandled_input(event: InputEvent) -> void:
	if embed_dialog!=null or modal_abalone!=null or _input_bloqueado():
		return
	if menu != null and menu.entrada(event):
		get_viewport().set_input_as_handled()

func _process(_delta: float) -> void:
	_sync_menu_music()
	_update_modal_tick()
	if intro_player != null and not _game_running():
		_intro_limpar()
	if converter.embedded and _game_running():
		_embed_tick()
	var paused: bool = _game_running() and converter.sessao_pausada()
	if paused and not session_was_paused and not converter.embedded:
		menu.ir_aba("jogar")
		get_window().show()
		get_window().grab_focus()
		_msg("Partida pausada. Retome sem reiniciar. Preferências que exigem reinício ficam bloqueadas.")
	session_was_paused=paused
	if converting and Time.get_ticks_msec()-progress_ms>=250:
		progress_ms=Time.get_ticks_msec()
		if menu.play_screen: menu.atualizar()
	if converting and converter.terminou():
		converting = false
		var result: Dictionary = converter.resultado()
		var auto_launch := launch_after_prepare
		launch_after_prepare=false
		_check_play_ready()
		if result["ok"] and play_ready and auto_launch:
			menu.abrir_jogar()
			_msg("Preparação concluída. Escolha como jogar.")
		else:
			_msg(("Dados preparados." if play_ready else "Preparação não validada: " + base_error) if result["ok"] else String(result["erro"]))
	elif preparing:
		var result: Dictionary = converter.preparo_resultado()
		if result["fim"]:
			preparing = false
			if result["ok"]: _play(false,pending_recovery,pending_boot_pick,pending_boot_sha,true)
			else: _msg(String(result["erro"]))
	elif converter.pid_jogo > 0 and not OS.is_process_running(converter.pid_jogo):
		var code := OS.get_process_exit_code(converter.pid_jogo)
		if code>255 and (code&127)==0: code=code>>8
		converter.pid_jogo = -1
		quadro_fixo.fechar()   # (no Windows, um arquivo aberto não se apaga)
		converter.fechar_sessao()
		if converter.embedded:
			_embed_end()
			if embed_close_app:
				get_tree().quit()
				return
		menu.eixo = Vector2i.ZERO
		var saiu_salvo := estado_saiu
		estado_saiu = false
		var load_request:=estado_carregar_pendente
		estado_carregar_pendente={}
		if not load_request.is_empty():
			_estado_carregar_apos_saida(code,load_request)
			return
		_msg(_fim_motor(code,saiu_salvo))

# R07: a mensagem do fim da partida e o modo visual seguro de uma sessão. Um código fora dos conhecidos (0, 73, 74, 75:
# fim normal ou recusa explicada) é um fim inesperado; se a sessão tinha efeitos visuais nativos, a próxima abre sem
# eles uma vez. Uma sessão segura que termina bem devolve tudo como estava (as escolhas nunca mudaram).
func _fim_motor(code: int, saiu_salvo: bool) -> String:
	var tinha_efeitos: bool = _efeitos_visuais_ligados() and not converter.visual_seguro
	converter.visual_seguro = false
	match code:
		0: return "Jogo salvo e partida encerrada. Para voltar: Jogar › Continuar de onde parei." if saiu_salvo else "Partida encerrada. Dados locais preservados."
		73: return "Outra sessão está usando os salvamentos ou o bloqueio é inseguro. Feche a outra instância do jogo e tente novamente. Não apague o arquivo .lock."
		74: return "A partida selecionada mudou ou está inválida. Escolha um slot válido novamente."
		75: return "O motor recusou os dados preparados. Consulte o log de inicialização. Nenhum save foi substituído."
	if tinha_efeitos:
		visual_seguro_proxima = true
		return "Motor encerrado (código %d). A próxima partida abre uma vez em modo visual seguro (sem voxel, 2.5D, widescreen e filtros do motor); suas escolhas continuam gravadas. Consulte o log de inicialização. Dados locais preservados." % code
	return "Motor encerrado (código %d). Consulte o log de inicialização. Dados locais preservados." % code

func _efeitos_visuais_ligados() -> bool:
	var env: Dictionary = converter.native_visual_env(false,false,{})
	return env["CT_TE_NATIVE_VOXEL"]=="1" or env["CT_TE_MMPX"]=="1" or not String(env["CT_TE_NATIVE_DEPTH"]) in ["","off"] \
		or not String(env["CT_TE_NATIVE_WIDE"]) in ["","off"] or not String(env["CT_TE_NATIVE_EFFECT"]) in ["","original"]

# One visible Godot window; the native SDL child has a memory-only surface.
var captura_aviso: PanelContainer
var capturas := 0                         # capturas gravadas nesta abertura do Abalone (o teste confere)
# TE-07 (DEV09): captura o que o jogador vê. Espera o quadro desenhado, lê a janela e grava PNG na pasta de saves da
# edição (a mesma de antes). O aviso só aparece depois da leitura, então não entra na imagem.
func _captura_tela() -> String:
	await RenderingServer.frame_post_draw
	var img: Image = get_viewport().get_texture().get_image()
	var base := DirAccess.open(data) if data.is_absolute_path() else null
	var pasta: String = Converter.pasta_save(data) if base != null and not base.is_link(Converter.pasta_save(data).get_file()) else ""
	var d := DirAccess.open(pasta) if not pasta.is_empty() else null
	var nome := "captura-%d-%d.png" % [int(Time.get_unix_time_from_system()), Time.get_ticks_msec()]
	if img == null or img.is_empty() or d == null or d.is_link(nome) or d.file_exists(nome):
		_captura_avisar("Captura não salva: pasta de saves indisponível.")
		return ""
	var err := img.save_png(pasta.path_join(nome))
	if err != OK:
		_captura_avisar("Captura não salva (erro %d)." % err)
		return ""
	capturas += 1
	_captura_avisar("Captura salva: " + nome)
	return pasta.path_join(nome)
func _captura_avisar(texto: String) -> void:
	if captura_aviso == null:
		captura_aviso = PanelContainer.new()
		captura_aviso.add_theme_stylebox_override("panel", PainelAbalone.estilo_painel())
		captura_aviso.mouse_filter = Control.MOUSE_FILTER_IGNORE
		captura_aviso.set_meta("janela","aviso")
		captura_aviso.draw.connect(func():
			if PainelAbalone.Janela.ativo(captura_aviso): PainelAbalone.Janela.painel(captura_aviso))
		captura_aviso.add_child(Menu._rotulo("", 18, Menu.TEXTO))
		add_child(captura_aviso)
	PainelAbalone.aplicar_start(captura_aviso,tema_visual,acess_escala)
	(captura_aviso.get_child(0) as Label).text = InterfaceLanguage.compose(texto)
	captura_aviso.reset_size()
	captura_aviso.position = Vector2(24, size.y - captura_aviso.size.y - 24)
	captura_aviso.modulate.a = 1.0
	captura_aviso.show()
	captura_aviso.move_to_front()
	var tw := create_tween()
	tw.tween_interval(2.0)
	tw.tween_property(captura_aviso, "modulate:a", 0.0, 0.5)
	tw.tween_callback(captura_aviso.hide)

func _embed_marker(name_: String) -> bool:
	if converter.session_dir.is_empty(): return false
	var f := FileAccess.open(converter.session_dir.path_join(name_),FileAccess.WRITE)
	if f==null: return false
	f.store_8(49)
	f.close()
	return true

func _embed_begin(original: bool=false) -> void:
	estado_pedido=""
	estado_pedido_incerto=false
	live_original=original
	live_mmpx=converter.mmpx and not original
	_video_set_live("nitido" if original else String(_video_state()[0]))
	embed_counters.resize(12)
	embed_counters.fill(0)
	embed_level=0
	embed_seq=-1
	quadro_fixo.fechar()
	embed_logico=Vector2.ZERO
	MundoRebirth.aplicar(view.material,1,1,PackedByteArray())
	embed_neutral=true
	embed_close_app=false
	embed_confirm_pending=false
	embed_confirm_close_app=false
	embed_exit_pending=false
	embed_pause_pending=false
	embed_resume_pending=false
	embed_active=true
	embed_last_frame_ms=Time.get_ticks_msec()
	desempenho.comecar()
	_display_apply()
	embed_texture=null
	view.texture=null
	ui_abalone.limpar()
	_embed_load_bindings()
	_embed_send(0,true)
	_janela_publicar_sessao()
	menu.definir_cena_visivel(false)
	menu.hide()
	view.show()
	embed_loading.text=InterfaceLanguage.compose("Iniciando o jogo…  |  Home: voltar ao Abalone")
	embed_loading.show()

func _embed_end() -> void:
	estado_pedido=""
	estado_pedido_incerto=false
	fast_status.hide()
	desempenho.terminar()
	_display_apply()
	battle_hud.hide()
	video_candidate=""
	start_pause_panel.hide()
	embed_active=false
	embed_pause_pending=false
	embed_resume_pending=false
	embed_confirm_pending=false
	embed_confirm_close_app=false
	embed_exit_pending=false
	if embed_dialog!=null:
		embed_dialog.queue_free()
		embed_dialog=null
	embed_loading.hide()
	view.hide()
	view.texture=null
	embed_texture=null
	ui_abalone.limpar()
	menu.definir_cena_visivel(false)
	menu.abrir_inicio()

func _embed_load_bindings() -> void:
	# Preserve both native INI bindings, including previously customized ones.
	embed_keys={}
	embed_pads=ctrl_pad.duplicate()
	embed_stick=true
	for a in CTRL_ACOES:
		embed_keys[a]=[ctrl_teclado[a],CTRL_TECLADO_FIXO.get(a,"")]
	var path := data.path_join("ct_settings.ini")
	if FileAccess.file_exists(path):
		var section := ""
		for raw in FileAccess.get_file_as_string(path).split("\n"):
			var line := raw.strip_edges()
			if line.begins_with("[") and line.ends_with("]"):
				section=line.substr(1,line.length()-2)
			elif section=="controls" and line.contains("="):
				var k := line.get_slice("=",0).strip_edges()
				var value := line.substr(line.find("=")+1).strip_edges()
				if k=="pad_stick": embed_stick=value.to_int()!=0
				for a in CTRL_ACOES:
					if k=="key_"+a: embed_keys[a][0]=value
					if k=="key2_"+a: embed_keys[a][1]=value
					if k=="pad_"+a: embed_pads[a]=value
	# Upgrade only the exact legacy face-button defaults, never an explicitly saved custom map.
	if not ctrl_personalizado and embed_pads["a"]=="b" and embed_pads["b"]=="a" and embed_pads["x"]=="y" and embed_pads["y"]=="x":
		for a in ["a","b","x","y"]: embed_pads[a]=CTRL_PAD_PADRAO[a]
	var keys := ctrl_teclas_validas()
	for a in CTRL_ACOES:
		var codes: Array[int] = []
		for key in keys:
			for name_ in embed_keys[a]:
				if String(keys[key]).nocasecmp_to(String(name_))==0: codes.append(key)
		embed_keys[a]=codes
		var button := -1
		for b in range(JOY_BUTTON_MAX):
			if not ctrl_pad_nome(b).is_empty() and ctrl_pad_nome(b)==embed_pads[a]: button=b
		embed_pads[a]=button
	_dica_do_menu()

## O botão que abre o menu, como o jogador o configurou e no aparelho que ele usou por último (dica do tema Rebirth).
const PAD_CURTO := {"a":"A","b":"B","x":"X","y":"Y","back":"Select","start":"Start","leftstick":"L3","rightstick":"R3","leftshoulder":"LB","rightshoulder":"RB","dpup":"↑","dpdown":"↓","dpleft":"←","dpright":"→","misc1":"+"}
var dica_no_controle := false
func _dica_do_menu(event: InputEvent = null) -> void:
	if event is InputEventKey and event.pressed: dica_no_controle=false
	elif (event is InputEventJoypadButton and event.pressed) or (event is InputEventJoypadMotion and absf(event.axis_value)>0.5): dica_no_controle=true
	elif event!=null: return
	if ui_abalone==null or not embed_keys.has("y"): return
	var teclas: Array=embed_keys["y"]
	var nome: String="" if teclas.is_empty() else ctrl_tecla_nome(int(teclas[0]))
	if dica_no_controle or nome.is_empty(): nome=String(PAD_CURTO.get(ctrl_pad_nome(int(embed_pads["y"])),nome))
	ui_abalone.campo.definir_botao(nome)

func _embed_sample_pad() -> int:
	if not get_window().has_focus(): return 0
	var mask := 0
	var connected := Input.get_connected_joypads()
	var device := -1 if connected.is_empty() else int(connected[0])
	for a in CTRL_ACOES:
		var pressed := false
		for key in embed_keys[a]:
			if Input.is_physical_key_pressed(key): pressed=true
		if device>=0 and embed_pads[a]>=0 and Input.is_joy_button_pressed(device,embed_pads[a]): pressed=true
		if pressed: mask|=EMBED_BITS[a]
	if device>=0 and embed_stick:
		var x := Input.get_joy_axis(device,JOY_AXIS_LEFT_X)
		var y := Input.get_joy_axis(device,JOY_AXIS_LEFT_Y)
		if x>0.49: mask|=128
		elif x< -0.49: mask|=64
		if y>0.49: mask|=32
		elif y< -0.49: mask|=16
	return mask

func _embed_send(mask: int, force: bool=false) -> void:
	if converter.session_dir.is_empty() or (mask==embed_level and not force): return
	var rising := mask & ~embed_level
	for i in 12:
		if rising & (1<<i): embed_counters[i]+=1
	var packet := PackedByteArray()
	packet.resize(60)
	packet[0]=84;packet[1]=65;packet[2]=73;packet[3]=49
	packet.encode_u32(4,mask)
	for i in 12: packet.encode_u32(8+i*4,embed_counters[i])
	var tmp: String = converter.session_dir.path_join("input.tmp")
	var f := FileAccess.open(tmp,FileAccess.WRITE)
	if f==null: return
	f.store_buffer(packet)
	f.close()
	if DirAccess.rename_absolute(tmp,converter.session_dir.path_join("input"))==OK:
		embed_level=mask

func _embed_poll_input() -> void:
	if not embed_active or embed_pause_pending or embed_resume_pending or not get_window().has_focus(): return
	var mask := _embed_sample_pad()
	if embed_neutral:
		if mask==0: embed_neutral=false
		else: return
	_embed_send(mask)

## Ritmo da imagem (registrado a cada minuto em inicializacao.log): quadros mostrados, repetidos (nenhum novo no
## refresco), mostrados da fila (um atrás do mais novo) e pulados, e refrescos do Godot que levaram mais de 20 ms.
var embed_ritmo := {"t0":0,"ultimo_us":0,"mostrados":0,"repetidos":0,"fila":0,"pulados":0,"lentos":0}
var _embed_aux_ms := 0
func _embed_ritmo_conta(chave: String) -> void:
	embed_ritmo[chave]=int(embed_ritmo[chave])+1
	var agora:=Time.get_ticks_msec()
	if int(embed_ritmo.t0)==0: embed_ritmo.t0=agora
	if agora-int(embed_ritmo.t0)>=60000:
		print("[ritmo-abalone] %d s: mostrados %d, repetidos %d, da fila %d, pulados %d, refrescos do Godot acima de 20 ms %d" % [
			(agora-int(embed_ritmo.t0))/1000,embed_ritmo.mostrados,embed_ritmo.repetidos,embed_ritmo.fila,embed_ritmo.pulados,embed_ritmo.lentos])
		for k in ["mostrados","repetidos","fila","pulados","lentos"]: embed_ritmo[k]=0
		embed_ritmo.t0=agora

var quadro_fixo = preload("res://quadro_fixo.gd").new()   # a imagem num arquivo só (Windows)
const FIXO_PARADO_MS := 300   # sem imagem nova nele por mais que isto: olha também o caminho antigo, para onde o motor volta se algo falhar

func _embed_frame() -> void:
	var agora_us:=Time.get_ticks_usec()
	if int(embed_ritmo.ultimo_us)>0 and agora_us-int(embed_ritmo.ultimo_us)>20000 and agora_us-int(embed_ritmo.ultimo_us)<250000: embed_ritmo.lentos=int(embed_ritmo.lentos)+1
	embed_ritmo.ultimo_us=agora_us
	var fixo: Dictionary = quadro_fixo.ler(converter.session_dir,embed_seq)
	if fixo.has("corpo"):
		if fixo["fila"]: _embed_ritmo_conta("fila")
		embed_ritmo.pulados=int(embed_ritmo.pulados)+int(fixo["pulados"])
		_embed_ritmo_conta("mostrados")
		_embed_mostrar(fixo["cabecalho"],fixo["corpo"],fixo["seq"])
		return
	if not fixo.is_empty() and Time.get_ticks_msec()-embed_last_frame_ms<FIXO_PARADO_MS:
		_embed_ritmo_conta("repetidos")
		return
	var f := FileAccess.open(converter.session_dir.path_join("frame"),FileAccess.READ)
	if f==null or f.get_length()<16: return
	var h := f.get_buffer(16)
	var magic := h.slice(0,4).get_string_from_ascii()
	if magic!="TAF1" and magic!="TAF2": return
	var seq := h.decode_u32(4)
	if seq==embed_seq:
		_embed_ritmo_conta("repetidos")
		return
	var aponta := magic=="TAF2" and f.get_length()==32   # Windows: só o cabeçalho; a imagem está em fq<seq % 4>
	# Um quadro por refresco, em ordem: o motor (60 Hz dele) e o monitor são dois relógios. Mostrar sempre o mais novo
	# fazia um quadro publicado logo depois do refresco ficar para o próximo e o seguinte chegar junto: um repetido e um
	# pulado, a imagem "enroscando". Com 2 de atraso, mostra o seguinte ao último mostrado (fq0..fq3 do motor) e fica um
	# quadro atrás, estável; mais que isso (Godot lento), alcança o mais novo sem acumular atraso. Motor antigo, sem a
	# fila: o mais novo, como antes.
	if embed_seq>=0 and seq>embed_seq+1:
		if seq-embed_seq==2:
			var quer:=embed_seq+1
			var q := FileAccess.open(converter.session_dir.path_join("fq%d" % (quer%4)),FileAccess.READ)
			if q!=null and q.get_length()>=16:
				var hq := q.get_buffer(16)
				if hq.slice(0,4).get_string_from_ascii()==magic and hq.decode_u32(4)==quer:
					f=q;h=hq;seq=quer;aponta=false
					_embed_ritmo_conta("fila")
		if seq>embed_seq+1: embed_ritmo.pulados=int(embed_ritmo.pulados)+seq-embed_seq-1
	if aponta:
		f = FileAccess.open(converter.session_dir.path_join("fq%d" % (seq%4)),FileAccess.READ)
		if f==null or f.get_length()<=32: return
		h = f.get_buffer(16)
		if h.slice(0,4).get_string_from_ascii()!=magic or h.decode_u32(4)!=seq: return   # o motor já passou à frente: o próximo refresco pega o novo
	_embed_ritmo_conta("mostrados")
	if magic=="TAF2": h.append_array(f.get_buffer(16))
	if h.size()!=(32 if magic=="TAF2" else 16) or f.get_length()-h.size()>4096*4096*7+32: return
	_embed_mostrar(h,f.get_buffer(f.get_length()-h.size()),seq)

## h: o cabeçalho inteiro (TAF1, 16 bytes; TAF2, 32); corpo: os pixels e, no mapa-múndi do Rebirth, o plano.
func _embed_mostrar(h: PackedByteArray, corpo: PackedByteArray, seq: int) -> void:
	var w := h.decode_u32(8)
	var height := h.decode_u32(12)
	var logico := Vector2(w,height)
	var par := 1.0
	var com_plano := false       # o plano do mapa-múndi do Rebirth vem depois da imagem
	if h.size()==32:
		logico=Vector2(h.decode_u32(16),h.decode_u32(20))
		par=clampf(float(h.decode_u32(24))/1000.0,0.5,2.0)
		if logico.x<1 or logico.y<1 or logico.x>w or logico.y>height: return
		com_plano=h.decode_u32(28)==1
	if w<1 or w>4096 or height<1 or height>4096: return
	var n := w*height*3
	if corpo.size()!=n+(MundoRebirth.bytes(w,height) if com_plano else 0): return
	if logico!=embed_logico or par!=embed_par:
		embed_logico=logico;embed_par=par
		_view_fit()
		if view.material is ShaderMaterial: (view.material as ShaderMaterial).set_shader_parameter("jogo",embed_logico)
	MundoRebirth.aplicar(view.material,w,height,corpo.slice(n) if com_plano else PackedByteArray())
	var pixels := corpo.slice(0,n) if com_plano else corpo
	var img := Image.create_from_data(w,height,false,Image.FORMAT_RGB8,pixels)
	if embed_texture==null or embed_texture.get_width()!=w or embed_texture.get_height()!=height:
		embed_texture=ImageTexture.create_from_image(img)
		view.texture=embed_texture
	else: _embed_envia(img)
	ui_abalone.guardar_cena(img,embed_logico)
	embed_seq=seq
	embed_last_frame_ms=Time.get_ticks_msec()
	embed_loading.hide()

# 30/12: o motor, no jogo novo, publica "intro-video" e espera "intro-video-done" (field.c fieldIntroVideo). Aqui o vídeo
# res://video/introducao.ogv toca por cima da janela, com a proporção própria; qualquer tecla, botão ou clique pula.
func _intro_tick() -> bool:
	if intro_player != null:
		_intro_ajustar()
		return true
	var sd: String = converter.session_dir
	if sd.is_empty() or not FileAccess.file_exists(sd.path_join("intro-video")):
		return false
	var marcador := FileAccess.open(sd.path_join("intro-video"), FileAccess.READ)
	var tipo: String = marcador.get_as_text().strip_edges() if marcador != null else "1"
	marcador = null
	DirAccess.remove_absolute(sd.path_join("intro-video"))
	var arquivo: String = converter.ABERTURA if tipo == "1" else ""   # "1": abertura do jogo novo, o único vídeo que existe
	var stream: VideoStream = load(arquivo) as VideoStream if ResourceLoader.exists(arquivo) else null
	if stream == null:
		_embed_marker("intro-video-done")
		return false
	intro_fundo = ColorRect.new()
	intro_fundo.color = Color.BLACK
	intro_fundo.mouse_filter = Control.MOUSE_FILTER_IGNORE
	intro_fundo.z_index = 100
	intro_fundo.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	intro_player = VideoStreamPlayer.new()
	intro_player.stream = stream
	intro_player.expand = true
	intro_player.mouse_filter = Control.MOUSE_FILTER_IGNORE
	intro_fundo.add_child(intro_player)
	add_child(intro_fundo)
	_intro_ajustar()
	intro_player.finished.connect(_intro_fim)
	intro_player.play()
	return true

func _intro_ajustar() -> void:
	if intro_player == null: return
	var tela: Vector2 = get_viewport_rect().size
	var altura: float = minf(tela.y, tela.x * 9.0 / 16.0)
	var largura: float = altura * 16.0 / 9.0
	intro_player.position = Vector2((tela.x - largura) * 0.5, (tela.y - altura) * 0.5)
	intro_player.size = Vector2(largura, altura)

func _intro_limpar() -> void:
	if intro_player != null:
		intro_player.stop()
	if intro_fundo != null:
		intro_fundo.queue_free()
	intro_player = null
	intro_fundo = null

func _intro_fim() -> void:
	if intro_player == null: return
	_intro_limpar()
	embed_neutral = true
	_embed_send(0)
	_embed_marker("intro-video-done")

func _embed_tick() -> void:
	var inicio_us := Time.get_ticks_usec()
	if embed_exit_pending: return
	if _intro_tick(): return
	_estado_tick()
	if embed_exit_pending: return
	var paused := converter.sessao_pausada()
	var agora_aux: int = Time.get_ticks_msec()
	if paused or agora_aux - _embed_aux_ms >= 150:
		_embed_aux_ms = agora_aux
		var fsf: FileAccess = FileAccess.open(converter.session_dir.path_join("fast-status"), FileAccess.READ)
		var speed: String = fsf.get_as_text() if fsf != null else "1"
		fast_status.visible = not paused and speed in ["2","R"] and not live_original
		if fast_status.visible:
			fast_status.text = InterfaceLanguage.compose("2× · áudio silenciado · F9 para sair" if speed=="2" else "Avanço rápido indisponível nesta fase · F9")
	if paused:
		battle_hud.hide()
		desempenho.hide()
		if embed_active:
			embed_active=false
			embed_pause_pending=false
			_embed_send(0)
			# ainda é o último quadro desenhado, sem o painel da pausa
			if not load("res://chamado.gd").recebedor().is_empty(): chamado_tela=get_viewport().get_texture().get_image()
			_embed_frame()
			ui_abalone.atualizar(converter.session_dir,embed_seq)
			view.visible = embed_texture != null
			embed_loading.hide()
			menu.definir_cena_visivel(view.visible)
			var kind_path: String = converter.session_dir.path_join("pause-kind")
			if FileAccess.file_exists(kind_path) and FileAccess.get_file_as_string(kind_path)=="S":
				_start_pause_show()
			else:
				menu.abrir_inicio()
				_msg("Partida pausada. Home ou Retomar partida volta ao jogo.")
		if embed_confirm_pending:
			var close_app := embed_confirm_close_app
			embed_confirm_pending=false
			_embed_confirm_exit(close_app)
		return
	if not embed_active:
		start_pause_panel.hide()
		embed_active=true
		chamado_tela=null
		embed_resume_pending=false
		embed_neutral=true
		menu.hide()
		view.show()
	_embed_frame()
	ui_abalone.atualizar(converter.session_dir,embed_seq)
	# DEV09: um menu só — com a interface Abalone (TUI1 válido) o painel antigo do combate (TBH1) não aparece.
	var hud_file:=FileAccess.open(converter.session_dir.path_join("battle-hud"),FileAccess.READ) if not ui_abalone.valido() else null
	battle_hud.set_packet(hud_file.get_buffer(104) if hud_file!=null and hud_file.get_length()==104 else PackedByteArray())
	_embed_poll_input()
	desempenho.quadro(embed_seq,Time.get_ticks_usec()-inicio_us)
	if embed_seq<0 and Time.get_ticks_msec()-embed_last_frame_ms>15000:
		embed_loading.text=InterfaceLanguage.compose("O motor ainda não enviou vídeo. Home: pausar | Fechar: encerrar com segurança.")

var embed_envio_us := 0   # soma do tempo entregando imagens à placa: com a sincronização da tela, o driver segura aqui até ela estar pronta
func _embed_envia(img: Image) -> void:
	var antes := Time.get_ticks_usec()
	embed_texture.update(img)
	embed_envio_us+=Time.get_ticks_usec()-antes

func _embed_confirm_exit(close_app: bool) -> void:
	if embed_dialog!=null or embed_exit_pending or embed_confirm_pending: return
	if embed_active:
		if not embed_pause_pending and not _embed_marker("pause"):
			_msg("Não foi possível solicitar pausa. Tente novamente.")
			return
		embed_confirm_pending=true
		embed_confirm_close_app=close_app
		embed_pause_pending=true
		embed_neutral=true
		_embed_send(0)
		return
	# DEV09: painel modal no estilo Abalone (sem a Window cinza do Godot). A entrada chega pelo _input deste nó:
	# A/B do jogador (Z/X ou botões mapeados), Enter/Espaço/Esc e A/B/direcional do controle (ver painel_abalone.gd).
	if embed_keys.is_empty():
		_embed_load_bindings()
	var dialog := _novo_dialogo_tema()
	embed_dialog=dialog
	dialog.title="Encerrar partida"
	dialog.dialog_text=InterfaceLanguage.compose("Encerrar sem criar um estado rápido? O progresso desde o último salvamento pode ser perdido." if start_pause_panel.visible else "Salve no jogo antes de encerrar. O progresso desde o último salvamento pode ser perdido.")
	dialog.ok_button_text="Encerrar"
	dialog.cancel_button_text="Voltar"
	add_child(dialog)
	dialog.confirmed.connect(func():
		_embed_send(0)
		if _embed_marker("quit"):
			embed_close_app=close_app
			embed_exit_pending=true
			_msg("Encerrando a partida. Os saves convencionais são preservados.")
		else:
			_msg("Não foi possível solicitar encerramento. Tente novamente.")
		embed_dialog=null
		dialog.hide()
		dialog.queue_free())
	dialog.canceled.connect(func():
		embed_dialog=null
		dialog.hide()
		dialog.queue_free())
	dialog.popup_centered()

# DEV09: confirmações e avisos do menu (remover pacote, recuperar save, erro ao iniciar) no painel Abalone, com a fonte
# lisa e as teclas do jogador (A/B, Enter/Esc, controle), no lugar das janelas cinza do Godot. Um por vez.
# All host confirmations use the same preference, including late-created buttons.
func _novo_dialogo_tema() -> PainelAbalone.Confirmacao:
	var d := PainelAbalone.Confirmacao.new()
	d.estilo_aplicar=func(node: Control, id: String, scale_: int): PainelAbalone.aplicar_start(node,id,scale_)
	d.aplicar_tema(tema_visual,acess_escala)
	return d

func _modal_novo() -> PainelAbalone.Confirmacao:
	if modal_abalone!=null: return null
	if embed_keys.is_empty():
		_embed_load_bindings()
	var d := _novo_dialogo_tema()
	modal_abalone=d
	add_child(d)
	return d

func _modal_fechar(d: Control) -> void:
	if modal_abalone==d: modal_abalone=null
	if is_instance_valid(d):
		d.hide()
		d.queue_free()

# DEV08 (Claude): a ConfirmationDialog/AcceptDialog is its own embedded Window. While it has
# focus, Godot forwards keys and buttons to that Window, never to this node's _input, so the
# "A: confirmar · B: voltar" keys of the player (keyboard Z/X by default) did nothing and
# "Sair da partida" looked broken. Route the player's A/B here. Enter/Space/Esc and the
# gamepad's A/B stay with Godot's ui_accept/ui_cancel, so one press never acts twice.
func _dialogo_controles(d: AcceptDialog, cancelar: String = "Cancelar") -> void:
	if d is ConfirmationDialog:
		(d as ConfirmationDialog).cancel_button_text = cancelar
	if embed_keys.is_empty():
		_embed_load_bindings()
	d.window_input.connect(func(ev: InputEvent):
		if not d.visible or ev.is_action("ui_accept") or ev.is_action("ui_cancel"):
			return
		if _start_pause_action(ev,"a"):
			d.set_input_as_handled()
			d.get_ok_button().pressed.emit()
		elif _start_pause_action(ev,"b"):
			d.set_input_as_handled()
			if d is ConfirmationDialog:
				(d as ConfirmationDialog).get_cancel_button().pressed.emit()
			else:
				d.hide()
				d.canceled.emit())

# DEV05: independent Start overlay in the same viewport. The save-state actions
# are deliberately unavailable until the native full-state backend is validated.
func _start_pause_build() -> void:
	# DEV09: pausa no estilo Abalone — véu de tela inteira (o menu do jogo fica calmo por trás, sem disputar com o painel),
	# painel opaco com o contorno arco-íris, título em degradê, linhas como as do launcher (realce turquesa + filete).
	start_pause_veu=PainelAbalone.Veu.new()
	start_pause_veu.name="StartPauseVeu"
	start_pause_veu.hide()
	add_child(start_pause_veu)
	start_pause_panel=PanelContainer.new()
	start_pause_panel.name="StartPause"
	start_pause_panel.grow_horizontal=Control.GROW_DIRECTION_BOTH
	start_pause_panel.grow_vertical=Control.GROW_DIRECTION_BOTH
	start_pause_panel.custom_minimum_size=Vector2(540,0)
	start_pause_panel.add_theme_stylebox_override("panel",PainelAbalone.estilo_painel())
	start_pause_panel.set_meta("janela","coluna")
	PainelAbalone.contorno_arco(start_pause_panel)
	var list := VBoxContainer.new()
	list.add_theme_constant_override("separation",8)
	start_pause_panel.add_child(list)
	var title := Menu._titulo_arco(tr("Pausa").to_upper(),32,6)
	list.add_child(title)
	var fio_titulo := PainelAbalone.Fio.new()
	fio_titulo.set_meta("sem_rebirth",true)
	list.add_child(fio_titulo)
	# "Menu do Rainbow Shell" (índice 5, no fim para não mudar os outros): o mesmo que o Home. No Windows a Xbox Game Bar
	# toma o botão central do controle e o Home nunca chega ao jogo; por aqui qualquer controle abre o menu do Abalone.
	for label in ["Continuar","Salvar","Sair","Salvar e sair","Avanço rápido 2× (experimental)","Menu do Rainbow Shell","Carregar estado","Enviar chamado","Minimapa: ligado"]:
		var button := Button.new()
		button.text=label
		button.custom_minimum_size=Vector2(0,48)
		PainelAbalone.estilizar_botao(button,22)
		button.mouse_entered.connect(func():
			if not button.disabled: button.grab_focus())
		list.add_child(button)
		start_pause_buttons.append(button)
	start_pause_buttons[0].pressed.connect(_resume_game)
	start_pause_buttons[1].pressed.connect(func(): _estado_escolher(false))
	start_pause_buttons[2].pressed.connect(func(): _embed_confirm_exit(false))
	start_pause_buttons[3].pressed.connect(func(): _estado_escolher(true))
	start_pause_buttons[4].pressed.connect(func():
		if not live_original and _embed_marker("f9"): _resume_game())
	start_pause_buttons[5].pressed.connect(_start_pause_abrir_menu)
	start_pause_buttons[6].pressed.connect(_estado_carregar_escolher)
	start_pause_buttons[7].pressed.connect(_chamado_abrir)
	start_pause_buttons[8].pressed.connect(_minimapa_alternar)
	var icones := [7,5,9,10,11,12,8,3,2]                  # os do tema Rebirth, na ordem dos botões
	for i in icones.size(): start_pause_buttons[i].set_meta("icone",icones[i])
	title.set_meta("medalha",true)
	title.add_child(PainelAbalone.Janela.Cena.new(start_pause_panel,start_pause_buttons))
	# Keep existing indices for controller mappings/regressions; display load next to save.
	list.move_child(start_pause_buttons[6],start_pause_buttons[2].get_index())
	list.move_child(start_pause_buttons[8],start_pause_buttons[5].get_index())
	list.add_child(PainelAbalone.Fio.new())
	start_pause_note = Menu._rotulo(ESTADO_NOTA,15,Menu.AZUL)
	list.add_child(start_pause_note)
	list.add_child(PainelAbalone.dica([["↑ ↓","escolher"],["A","confirmar"],["B · Start · Esc","continuar"]]))
	add_child(start_pause_panel)
	start_pause_panel.set_anchors_and_offsets_preset(Control.PRESET_CENTER,Control.PRESET_MODE_MINSIZE)
	start_pause_panel.visibility_changed.connect(func(): start_pause_veu.visible=start_pause_panel.visible)
	start_pause_panel.hide()

func _start_pause_aplicar_tema() -> void:
	if start_pause_panel == null or start_pause_veu == null: return
	start_pause_panel.set_meta("quieto",acess_reduzir)
	# Written every time: the language may have changed since the panel was built.
	(start_pause_panel.get_child(0).get_child(0) as Label).text=tr("Pausa") if tema_visual=="rebirth" else tr("Pausa").to_upper()
	var appearance := "%s:%d" % [tema_visual,acess_escala]
	var previous: String=start_pause_panel.get_meta("start_appearance","abalone:100")
	if appearance!=previous:
		var rebirth := tema_visual=="rebirth"             # lá a pausa é a coluna azul da esquerda, como o menu do jogo
		PainelAbalone.aplicar_start(start_pause_panel,tema_visual,acess_escala)
		PainelAbalone.aplicar_start(start_pause_veu,tema_visual,acess_escala)
		start_pause_panel.set_meta("start_appearance",appearance)
		start_pause_panel.custom_minimum_size.x=440 if rebirth else 540
		start_pause_panel.grow_horizontal=Control.GROW_DIRECTION_END if rebirth else Control.GROW_DIRECTION_BOTH

## Com a letra em 125% as opções passavam da altura da tela: o que sobra sai do vão entre as linhas, depois da altura de
## cada botão e, por fim, da folga acima e abaixo do texto dele. A letra escolhida nunca diminui.
func _start_pause_caber() -> void:
	var lista := start_pause_panel.get_child(0) as VBoxContainer
	lista.add_theme_constant_override("separation",8)
	for b in start_pause_buttons: b.custom_minimum_size.y=48
	_start_pause_folga(0.0)
	var livre := get_viewport_rect().size.y-16.0
	var sobra := start_pause_panel.get_combined_minimum_size().y-livre
	if sobra>0.0:
		var vaos := maxi(lista.get_child_count()-1,1)
		var vao := clampi(8-ceili(sobra/vaos),3,8)
		lista.add_theme_constant_override("separation",vao)
		sobra-=(8-vao)*vaos
		if sobra>0.0:
			for b in start_pause_buttons: b.custom_minimum_size.y=48.0-ceilf(sobra/start_pause_buttons.size())
			sobra=start_pause_panel.get_combined_minimum_size().y-livre
			if sobra>0.0: _start_pause_folga(ceilf(sobra/start_pause_buttons.size()/2.0))
	start_pause_panel.reset_size()
	var rebirth := tema_visual=="rebirth"
	start_pause_panel.set_anchors_and_offsets_preset(Control.PRESET_CENTER_LEFT if rebirth else Control.PRESET_CENTER,Control.PRESET_MODE_MINSIZE,24 if rebirth else 0)

## Tira `corte` pixels da folga de cima e da de baixo de cada botão da pausa (0 = a folga original).
func _start_pause_folga(corte: float) -> void:
	for b in start_pause_buttons:
		for k in ["normal","disabled","hover","focus","pressed","hover_pressed"]:
			var caixa: StyleBox=b.get_theme_stylebox(k)
			if not caixa.has_meta("folga"): caixa.set_meta("folga",Vector2(caixa.get_margin(SIDE_TOP),caixa.get_margin(SIDE_BOTTOM)))
			var folga: Vector2=caixa.get_meta("folga")
			caixa.content_margin_top=maxf(folga.x-corte,0.0)
			caixa.content_margin_bottom=maxf(folga.y-corte,0.0)
		b.update_minimum_size()

# O mapinha do canto, no mapa-múndi: vale na hora com a partida aberta, e fica guardado para as próximas.
func _minimapa_alternar() -> void:
	converter.minimapa=not converter.minimapa
	if _game_running() and not converter.session_dir.is_empty():
		DirAccess.remove_absolute(converter.session_dir.path_join("mini-off" if converter.minimapa else "mini-on"))
		_embed_marker("mini-on" if converter.minimapa else "mini-off")
	_save_choices()
	_minimapa_rotulo()

func _minimapa_rotulo() -> void:
	if start_pause_buttons.size()>8:
		start_pause_buttons[8].text="Minimapa: ligado" if converter.minimapa else "Minimapa: desligado"

func _start_pause_show() -> void:
	_start_pause_aplicar_tema()
	menu.hide()
	start_pause_panel.show()
	start_pause_buttons[4].disabled=live_original
	start_pause_buttons[8].disabled=live_original or pending_recovery
	_minimapa_rotulo()
	# Numa sessão de recuperação a bateria é outra: o estado não teria como voltar pelo Continuar.
	start_pause_buttons[1].disabled=pending_recovery
	start_pause_buttons[3].disabled=pending_recovery
	start_pause_buttons[6].disabled=pending_recovery or estado_pedido_incerto or _estados_disponiveis().is_empty()
	start_pause_note.text=InterfaceLanguage.compose(ESTADO_NOTA if not pending_recovery else "Sessão de recuperação: Salvar fica para a partida normal.")
	_start_pause_caber()
	start_pause_buttons[0].grab_focus()

# Com a partida pausada (painel PAUSA ou diário abertos), abre o menu do Abalone por cima dela: o mesmo caminho do Home.
func _start_pause_abrir_menu() -> void:
	if not converter.sessao_pausada():
		return
	start_pause_panel.hide()
	view.visible=embed_texture!=null
	menu.definir_cena_visivel(view.visible)
	menu.abrir_inicio()

func _start_pause_action(event: InputEvent, action: String) -> bool:
	if event is InputEventJoypadButton:
		return event.pressed and event.button_index==embed_pads.get(action,-1)
	if event is InputEventKey:
		return event.pressed and not event.echo and event.physical_keycode in embed_keys.get(action,[])
	return false

func _start_pause_input(event: InputEvent) -> bool:
	if embed_exit_pending or not estado_pedido.is_empty():
		return true   # salvando: espera a resposta do motor (poucos milissegundos)
	if _start_pause_action(event,"start") or _start_pause_action(event,"b") or (event is InputEventKey and event.pressed and event.physical_keycode==KEY_ESCAPE):
		_resume_game()
		return true
	if _start_pause_action(event,"up") or _start_pause_action(event,"down"):
		var available: Array[Button]=[]
		for idx_ in [0,1,6,2,3,4,8,5,7]:
			var b:=start_pause_buttons[idx_]
			if not b.disabled: available.append(b)
		var idx:=0
		for i in available.size():
			if available[i].has_focus(): idx=i
		available[posmod(idx+(1 if _start_pause_action(event,"down") else -1),available.size())].grab_focus()
		return true
	if _start_pause_action(event,"a") or (event is InputEventKey and event.pressed and not event.echo and event.physical_keycode in [KEY_ENTER,KEY_KP_ENTER,KEY_SPACE]):
		for b in start_pause_buttons:
			if b.has_focus() and not b.disabled: b.pressed.emit()
		return true
	return false

func _embed_close_window() -> void:
	if converting or preparing:
		_msg("Conclua a preparação antes de fechar o programa.")
	elif converter.embedded and _game_running():
		_embed_confirm_exit(true)
	else:
		get_tree().quit()

# ---- TE-03: remapeamento de teclado e controle (R14) ------------------------------------------------------
# O motor ja le um mapa configuravel: secao [controls] do ct_settings.ini (key_*, key2_*, pad_*; nomes do SDL) no
# caminho CT_SETTINGS que importar_rom.gd passa ao filho. O Abalone guarda o seu mapa em arquivo proprio
# (abalone_controles.json, separado de .choices.json) e, so quando o jogador mexeu nele, reescreve apenas essas chaves
# do ct_settings.ini antes de abrir o motor. Sem arquivo do Abalone, o ct_settings.ini fica intocado.
const CTRL_ACOES := ["up","down","left","right","a","b","x","y","l","r","select","start"]
const CTRL_NOMES := {"up":"Cima","down":"Baixo","left":"Esquerda","right":"Direita","a":"A — Aceitar / interagir","b":"B — Cancelar / voltar","x":"X — Correr","y":"Y — Menu geral","l":"L — Trocar grupo","r":"Botão R","select":"Select","start":"Start — Pausa"}
# Padrao do motor (settings.c CtSettingsDefaults).
const CTRL_TECLADO_PADRAO := {"up":"Up","down":"Down","left":"Left","right":"Right","a":"Z","b":"X","x":"A","y":"S","l":"D","r":"C","select":"Backspace","start":"Return"}
const CTRL_TECLADO_FIXO := {"start":"Keypad Enter"}   # key2_start do motor: o Abalone mantem e conta como ocupada
const CTRL_PAD_PADRAO := {"up":"dpup","down":"dpdown","left":"dpleft","right":"dpright","a":"a","b":"b","x":"x","y":"y","l":"leftshoulder","r":"rightshoulder","select":"back","start":"start"}
const CTRL_PAD_VALIDOS := ["a","b","x","y","back","start","leftstick","rightstick","leftshoulder","rightshoulder","dpup","dpdown","dpleft","dpright","misc1"]
const CTRL_PAD_ROTULO := {"a":"A (baixo)","b":"B (direita)","x":"X (esquerda)","y":"Y (cima)","back":"Voltar/Select","start":"Start/Menu","leftstick":"Analógico esq. (clique)","rightstick":"Analógico dir. (clique)","leftshoulder":"LB","rightshoulder":"RB","dpup":"Direcional cima","dpdown":"Direcional baixo","dpleft":"Direcional esquerda","dpright":"Direcional direita","misc1":"Botão extra"}
const CTRL_ARQUIVO := "abalone_controles.json"
var ctrl_teclado: Dictionary = CTRL_TECLADO_PADRAO.duplicate()
var ctrl_pad: Dictionary = CTRL_PAD_PADRAO.duplicate()
var ctrl_personalizado := false          # true: existe abalone_controles.json valido; o motor recebe este mapa
var ctrl_dispositivo := 0                # 0 teclado, 1 controle
var ctrl_captura := ""                   # acao esperando a proxima tecla/botao ("" = nenhuma)

# Godot (tecla fisica) -> nome de scancode do SDL2 (SDL_GetScancodeName). Esc e F1..F12 ficam reservados ao motor.
static func ctrl_teclas_validas() -> Dictionary:
	var m := {KEY_UP:"Up",KEY_DOWN:"Down",KEY_LEFT:"Left",KEY_RIGHT:"Right",KEY_ENTER:"Return",KEY_KP_ENTER:"Keypad Enter",
		KEY_SPACE:"Space",KEY_BACKSPACE:"Backspace",KEY_TAB:"Tab",KEY_SHIFT:"Left Shift",KEY_CTRL:"Left Ctrl",KEY_ALT:"Left Alt",
		KEY_END:"End",KEY_PAGEUP:"PageUp",KEY_PAGEDOWN:"PageDown",KEY_INSERT:"Insert",KEY_DELETE:"Delete",
		KEY_COMMA:",",KEY_PERIOD:".",KEY_SLASH:"/",KEY_SEMICOLON:";",KEY_APOSTROPHE:"'",KEY_BRACKETLEFT:"[",KEY_BRACKETRIGHT:"]",
		KEY_MINUS:"-",KEY_EQUAL:"="}
	for i in 26:
		m[KEY_A+i] = String.chr(65+i)
	for i in 10:
		m[KEY_0+i] = str(i)
		m[KEY_KP_0+i] = "Keypad %d" % i
	return m

static func ctrl_tecla_nome(keycode: int) -> String:
	return String(ctrl_teclas_validas().get(keycode,""))

static func ctrl_pad_nome(button: int) -> String:
	var m := {JOY_BUTTON_A:"a",JOY_BUTTON_B:"b",JOY_BUTTON_X:"x",JOY_BUTTON_Y:"y",JOY_BUTTON_BACK:"back",JOY_BUTTON_START:"start",
		JOY_BUTTON_LEFT_STICK:"leftstick",JOY_BUTTON_RIGHT_STICK:"rightstick",JOY_BUTTON_LEFT_SHOULDER:"leftshoulder",
		JOY_BUTTON_RIGHT_SHOULDER:"rightshoulder",JOY_BUTTON_DPAD_UP:"dpup",JOY_BUTTON_DPAD_DOWN:"dpdown",
		JOY_BUTTON_DPAD_LEFT:"dpleft",JOY_BUTTON_DPAD_RIGHT:"dpright",JOY_BUTTON_MISC1:"misc1"}
	return String(m.get(button,""))

# "" = mapa valido; senao o motivo. Mapa inteiro: as 12 acoes, nomes conhecidos, nenhuma repeticao.
static func ctrl_validar(teclado: Dictionary, pad: Dictionary) -> String:
	if teclado.size() != CTRL_ACOES.size() or pad.size() != CTRL_ACOES.size():
		return "mapa incompleto"
	var teclas := ctrl_teclas_validas().values()
	var usadas := {}
	for k in CTRL_TECLADO_FIXO:
		usadas[String(CTRL_TECLADO_FIXO[k]).to_lower()] = k
	var botoes := {}
	for acao in CTRL_ACOES:
		var t = teclado.get(acao)
		var p = pad.get(acao)
		if not t is String or not teclas.has(t):
			return "tecla desconhecida para " + CTRL_NOMES[acao]
		if not p is String or not CTRL_PAD_VALIDOS.has(p):
			return "botão desconhecido para " + CTRL_NOMES[acao]
		var tl := String(t).to_lower()
		if usadas.has(tl) and usadas[tl] != acao:
			return "%s já usada por %s" % [t, CTRL_NOMES[usadas[tl]]]
		usadas[tl] = acao
		if botoes.has(p):
			return "%s já usado por %s" % [CTRL_PAD_ROTULO[p], CTRL_NOMES[botoes[p]]]
		botoes[p] = acao
	return ""

func _ctrl_caminho() -> String:
	return data.path_join(CTRL_ARQUIVO)

func _arquivo_local_ok(nome: String) -> bool:
	if data.is_empty() or not Mods.native_root_safe(data):
		return false
	var d := DirAccess.open(data)
	return d != null and not d.is_link(nome) and not d.dir_exists(nome)

func _ctrl_carregar() -> void:
	ctrl_teclado = CTRL_TECLADO_PADRAO.duplicate()
	ctrl_pad = CTRL_PAD_PADRAO.duplicate()
	ctrl_personalizado = false
	if not _arquivo_local_ok(CTRL_ARQUIVO) or not FileAccess.file_exists(_ctrl_caminho()):
		return
	var v = JSON.parse_string(FileAccess.get_file_as_string(_ctrl_caminho()))
	# Qualquer erro: o padrao inteiro (nunca meio mapa).
	if not v is Dictionary or v.get("versao") != 1 or not v.get("teclado") is Dictionary or not v.get("controle") is Dictionary:
		return
	if ctrl_validar(v["teclado"],v["controle"]) != "":
		return
	for acao in CTRL_ACOES:
		ctrl_teclado[acao] = String(v["teclado"][acao])
		ctrl_pad[acao] = String(v["controle"][acao])
	ctrl_personalizado = true

static func _gravar_atomico(pasta: String, nome: String, texto: String) -> bool:
	var tmp := pasta.path_join(nome + ".tmp")
	var d := DirAccess.open(pasta)
	if d == null or d.is_link(nome + ".tmp") or d.dir_exists(nome + ".tmp"):
		return false
	var f := FileAccess.open(tmp,FileAccess.WRITE)
	if f == null:
		return false
	f.store_string(texto)
	var err := f.get_error()
	f.close()
	return err == OK and DirAccess.rename_absolute(tmp,pasta.path_join(nome)) == OK

func _ctrl_salvar() -> bool:
	if not _arquivo_local_ok(CTRL_ARQUIVO):
		return false
	var ok := _gravar_atomico(data,CTRL_ARQUIVO,JSON.stringify({"versao":1,"teclado":ctrl_teclado,"controle":ctrl_pad},"\t"))
	if ok:
		ctrl_personalizado = true
	return ok

# Troca uma acao; recusa (sem mudar nada) tecla/botao desconhecido, reservado ou ja usado por outra acao.
func _ctrl_definir(dispositivo: int, acao: String, nome: String) -> String:
	if not CTRL_ACOES.has(acao):
		return "Ação desconhecida."
	if nome.is_empty():
		return "Tecla ou botão não suportado."
	var tec := ctrl_teclado.duplicate()
	var pad := ctrl_pad.duplicate()
	if dispositivo == 0:
		tec[acao] = nome
	else:
		pad[acao] = nome
	var erro := ctrl_validar(tec,pad)
	if erro != "":
		return "Não alterado: " + erro + "."
	var antes := [ctrl_teclado,ctrl_pad,ctrl_personalizado]
	ctrl_teclado = tec
	ctrl_pad = pad
	if not _ctrl_salvar():
		ctrl_teclado = antes[0]
		ctrl_pad = antes[1]
		ctrl_personalizado = antes[2]
		return "Não foi possível gravar os controles."
	return ""

func _ctrl_restaurar() -> bool:
	var antes := [ctrl_teclado,ctrl_pad]
	ctrl_teclado = CTRL_TECLADO_PADRAO.duplicate()
	ctrl_pad = CTRL_PAD_PADRAO.duplicate()
	if not _ctrl_salvar():
		ctrl_teclado = antes[0]
		ctrl_pad = antes[1]
		return false
	return true

func _ctrl_linhas_ini() -> PackedStringArray:
	var out := PackedStringArray()
	for acao in CTRL_ACOES:
		out.append("key_%s=%s" % [acao,ctrl_teclado[acao]])
		out.append("key2_%s=%s" % [acao,CTRL_TECLADO_FIXO.get(acao,"")])
		out.append("pad_%s=%s" % [acao,ctrl_pad[acao]])
	return out

# Junta o mapa ao ct_settings.ini existente: troca so key_*, key2_* e pad_* de [controls]; o resto fica como estava.
func _ctrl_mesclar_ini(antigo: String) -> String:
	var out := PackedStringArray()
	var secao := ""
	var tem_controls := false
	for linha in antigo.split("\n"):
		var l := linha.strip_edges()
		if l.begins_with("["):
			secao = l.trim_prefix("[").get_slice("]",0).strip_edges()
			out.append(linha)
			if secao == "controls" and not tem_controls:
				tem_controls = true
				out.append_array(_ctrl_linhas_ini())
			continue
		if secao == "controls" and l.contains("="):
			var k := l.get_slice("=",0).strip_edges()
			if (k.begins_with("key_") or k.begins_with("key2_") or k.begins_with("pad_")) and k != "pad_stick":
				continue
		out.append(linha)
	var texto := "\n".join(out).strip_edges(false,true)
	if not tem_controls:
		texto += ("\n\n" if not texto.is_empty() else "") + "[controls]\n" + "\n".join(_ctrl_linhas_ini())
	return texto + "\n"

# Chamado antes de abrir o motor. Sem mapa do Abalone: nada muda. Falha de gravacao: nao abre o jogo.
func _aplicar_controles_motor() -> bool:
	if not ctrl_personalizado:
		return true
	if not _arquivo_local_ok("ct_settings.ini"):
		return false
	var p := data.path_join("ct_settings.ini")
	var antigo := FileAccess.get_file_as_string(p) if FileAccess.file_exists(p) else ""
	return _gravar_atomico(data,"ct_settings.ini",_ctrl_mesclar_ini(antigo))

func _ctrl_valor(acao: String) -> String:
	if ctrl_captura == acao:
		return "Pressione…"
	if ctrl_dispositivo == 0:
		return String(ctrl_teclado[acao]) + (" / " + String(CTRL_TECLADO_FIXO[acao]) if CTRL_TECLADO_FIXO.has(acao) else "")
	return String(CTRL_PAD_ROTULO.get(ctrl_pad[acao],ctrl_pad[acao]))

func _ctrl_capturar(event: InputEvent) -> bool:
	if ctrl_captura.is_empty():
		return false
	var nome := ""
	var tratou := false
	if event is InputEventKey and event.pressed and not event.echo:
		tratou = true
		if event.physical_keycode == KEY_ESCAPE:
			ctrl_captura = ""
			_msg("Remapeamento cancelado.")
			return true
		if ctrl_dispositivo == 0:
			nome = ctrl_tecla_nome(event.physical_keycode)
			if nome.is_empty():
				ctrl_captura = ""
				_msg("Tecla reservada ou não suportada. Nada mudou.")
				return true
		else:
			return true
	elif event is InputEventJoypadButton and event.pressed:
		tratou = true
		if event.button_index == JOY_BUTTON_GUIDE:
			ctrl_captura = ""
			_msg("Remapeamento cancelado.")
			return true
		if ctrl_dispositivo != 1:
			return true
		nome = ctrl_pad_nome(event.button_index)
		if nome.is_empty():
			ctrl_captura = ""
			_msg("Botão não suportado. Nada mudou.")
			return true
	elif event is InputEventJoypadMotion or event is InputEventMouseButton:
		return true
	if not tratou:
		return false
	var acao := ctrl_captura
	ctrl_captura = ""
	var erro := _ctrl_definir(ctrl_dispositivo,acao,nome)
	_msg(erro if erro != "" else "%s agora é %s. Vale ao iniciar o jogo." % [CTRL_NOMES[acao], _ctrl_valor(acao)])
	return true

# Apply the single visual preference to every modern host presentation.
# The native minimap uses a private session record on the next rendered frame.
# Publication is limited to the existing private embedded session. The native
# renderer validates the fixed record and gates it on TUI1, never on game data.
func _tema_publicar_sessao() -> bool:
	if not converter.embedded or converter.session_dir.is_empty(): return true
	var folder: String=converter.session_dir
	if not Mods.native_root_safe(folder): return false
	var d:=DirAccess.open(folder)
	if d==null or d.is_link("ui-theme") or d.dir_exists("ui-theme"): return false
	_janela_publicar_sessao()
	return _gravar_atomico(folder,"ui-theme",{"madreperola":"TRST1M","timeegg":"TRST1E","rebirth":"TRST1R"}.get(tema_visual,"TRST1A"))

# O formato da área de apresentação, para o menu do Rebirth ser montado na largura da janela (CtTeUiJanela, no motor).
# Registro fixo de nove bytes; sem ele, o menu fica na largura da imagem do jogo.
var _janela_enviada := -1
func _janela_publicar_sessao() -> void:
	if not converter.embedded or converter.session_dir.is_empty(): return
	var area := DisplayPrefs.aperture(size,display_prefs.ratio).size
	if area.x < 1.0 or area.y < 1.0: return
	var folder: String = converter.session_dir
	var valor := clampi(roundi(area.x * 1000.0 / area.y),1000,6000)
	if valor == _janela_enviada and FileAccess.file_exists(folder.path_join("ui-janela")): return
	var d := DirAccess.open(folder)
	if not Mods.native_root_safe(folder) or d == null or d.is_link("ui-janela") or d.dir_exists("ui-janela"): return
	if _gravar_atomico(folder,"ui-janela","TRSJ1%04d" % valor): _janela_enviada = valor

func _tema_aplicar_global() -> void:
	converter.tema_visual=tema_visual
	if menu != null: menu.aplicar_tema(tema_visual)
	if ui_abalone != null: ui_abalone.aplicar_tema(tema_visual)
	if battle_hud != null: battle_hud.aplicar_tema(tema_visual)
	if menu_music != null: menu_music.aplicar_tema(tema_visual)
	_tema_aplicar_paineis()

func _tema_aplicar_paineis() -> void:
	_start_pause_aplicar_tema()
	for dialog in [embed_dialog,modal_abalone]:
		if is_instance_valid(dialog): dialog.aplicar_tema(tema_visual,acess_escala)
	for panel in [captura_aviso,embed_loading,fast_status,desempenho]:
		if is_instance_valid(panel): PainelAbalone.aplicar_start(panel,tema_visual,acess_escala)

# Visual theme is a local host preference; separate from mod choices and saves.
const TEMAS := Temas.IDS
static func _tema_nome(id: String) -> String:
	return Temas.NOMES.get(id, "Abalone")

func _tema_carregar() -> void:
	tema_visual = "abalone"
	if not _arquivo_local_ok(TEMA_ARQUIVO):
		return
	var f := FileAccess.open(data.path_join(TEMA_ARQUIVO), FileAccess.READ)
	if f == null or f.get_length() > 4096:
		return
	var v: Variant = JSON.parse_string(f.get_as_text())
	if v is Dictionary and v.get("versao") == 1 and v.get("tema") in TEMAS:
		tema_visual = v["tema"]

func _tema_salvar(id: String) -> bool:
	return id in TEMAS and _arquivo_local_ok(TEMA_ARQUIVO) and _gravar_atomico(data, TEMA_ARQUIVO, JSON.stringify({"versao":1,"tema":id}))

# ---- TE-11: acessibilidade do launcher (so a interface do Abalone) -----------------------------------------
const ACESS_ARQUIVO := "abalone_acessibilidade.json"
const ACESS_ESCALAS := [100,115,125]
var acess_reduzir := false
var acess_escala := 100

func _acess_carregar() -> void:
	acess_reduzir = false
	acess_escala = 100
	if not _arquivo_local_ok(ACESS_ARQUIVO) or not FileAccess.file_exists(data.path_join(ACESS_ARQUIVO)):
		return
	var v = JSON.parse_string(FileAccess.get_file_as_string(data.path_join(ACESS_ARQUIVO)))
	if not v is Dictionary or v.get("versao") != 1 or not v.get("reduzir_efeitos") is bool:
		return
	var e = v.get("escala_texto")
	if not (e is int or e is float) or e != int(e) or not ACESS_ESCALAS.has(int(e)):
		return
	acess_reduzir = v["reduzir_efeitos"]
	acess_escala = int(e)

func _acess_salvar() -> bool:
	return _arquivo_local_ok(ACESS_ARQUIVO) and _gravar_atomico(data,ACESS_ARQUIVO,JSON.stringify({"versao":1,"reduzir_efeitos":acess_reduzir,"escala_texto":acess_escala}))

func _acess_aplicar() -> void:
	if menu != null and menu.has_method("aplicar_acessibilidade"):
		menu.aplicar_acessibilidade(acess_reduzir,acess_escala / 100.0)
	if ui_abalone != null:
		ui_abalone.reduzir_efeitos = acess_reduzir
		ui_abalone.aplicar_escala_texto(acess_escala / 100.0)
		ui_abalone.efeitos_reduzidos = acess_reduzir
	_tema_aplicar_paineis()

# ABALONE-UI-03: one host window; changes do not restart or send commands to the motor.
func _display_load() -> void:
	display_prefs=DisplayPrefs.defaults()
	# Até 11/12/2026 o arquivo se chamava DisplayPrefs.FILE_ANTIGO: lido enquanto o novo não existe (nunca apagado).
	var arquivo: String = DisplayPrefs.FILE if FileAccess.file_exists(data.path_join(DisplayPrefs.FILE)) else DisplayPrefs.FILE_ANTIGO
	if _arquivo_local_ok(arquivo) and FileAccess.file_exists(data.path_join(arquivo)):
		var path:=data.path_join(arquivo)
		var f:=FileAccess.open(path,FileAccess.READ)
		if f!=null and f.get_length()<=4096:
			var v: Variant=JSON.parse_string(f.get_as_text())
			if DisplayPrefs.valid(v): display_prefs={"versao":1,"mode":String(v.mode),"ratio":String(v.ratio),"vsync":v.vsync,"pular":String(v.get("pular","auto"))}
	elif _arquivo_local_ok("ct_settings.ini") and FileAccess.file_exists(data.path_join("ct_settings.ini")):
		# Migrate the effective legacy host preferences once; no modification to the INI.
		display_prefs.mode="window"
		var section:=""
		for raw in FileAccess.get_file_as_string(data.path_join("ct_settings.ini")).split("\n"):
			var line:=raw.strip_edges()
			if line.begins_with("["): section=line.trim_prefix("[").get_slice("]",0).strip_edges()
			elif section=="video" and line.contains("="):
				var key:=line.get_slice("=",0).strip_edges()
				var value:=line.get_slice("=",1).strip_edges()
				if key=="fullscreen" and value.is_valid_int(): display_prefs.mode="fullscreen" if int(value)!=0 else "window"
				if key=="vsync" and value.is_valid_int(): display_prefs.vsync=int(value)!=0
	if display_prefs.mode!="window": display_last_full=display_prefs.mode
	_janela_limitar()

# Sem isto, com a sincronização desligada a janela redesenha tudo o que a placa aguentar, para mostrar 60 imagens.
func _janela_limitar() -> void:
	if DisplayServer.get_name()!="headless": Engine.max_fps=DisplayPrefs.janela_max(display_prefs.pular)

func _display_save(v: Dictionary) -> bool:
	return DisplayPrefs.valid(v) and _arquivo_local_ok(DisplayPrefs.FILE) and _gravar_atomico(data,DisplayPrefs.FILE,JSON.stringify(v))

func _display_can_change() -> bool:
	return not converting and not preparing and (not _game_running() or converter.embedded)

func _display_apply() -> void:
	if DisplayServer.get_name()!="headless":
		var w:=get_window()
		var target:=DisplayPrefs.window_mode(display_prefs.mode)
		if w.mode!=target:
			if w.mode==Window.MODE_WINDOWED:
				display_window_size=w.size
				display_window_position=w.position
			w.mode=target
			if target==Window.MODE_WINDOWED and display_window_size!=Vector2i.ZERO:
				w.size=display_window_size
				w.position=display_window_position
		DisplayServer.window_set_vsync_mode(DisplayServer.VSYNC_ENABLED if display_prefs.vsync and not desempenho.leve else DisplayServer.VSYNC_DISABLED,w.get_window_id())
	_display_aperture()

func _display_aperture() -> void:
	if view==null or battle_hud==null: return
	var rect:=DisplayPrefs.aperture(size,display_prefs.ratio)
	for node in [view,battle_hud]:
		node.set_anchors_preset(Control.PRESET_TOP_LEFT)
		node.position=rect.position
		node.size=rect.size
	_view_fit()
	_janela_publicar_sessao()

# DEV09: com o quadro nativo (TAF2) o Abalone encaixa a imagem pela proporção do jogo (pixels lógicos x proporção do
# pixel) e amplia uma única vez, no shader; sem TAF2 mantém o comportamento antigo (manter proporção da textura).
func _view_fit() -> void:
	if view==null or embed_logico.x<1 or embed_logico.y<1: return
	var area:=DisplayPrefs.aperture(size,display_prefs.ratio)
	var aspect:=embed_logico.x*embed_par/embed_logico.y
	var fitted:=Vector2(minf(area.size.x,area.size.y*aspect),minf(area.size.y,area.size.x/aspect))
	view.stretch_mode=TextureRect.STRETCH_SCALE
	view.set_anchors_preset(Control.PRESET_TOP_LEFT)
	view.position=area.position+(area.size-fitted)*0.5
	view.size=fitted

func _display_rows(rows: Array) -> void:
	rows.append(_line("display_mode","Modo de exibição",DisplayPrefs.MODE_LABELS[display_prefs.mode],"escolha","Tela cheia, janela sem bordas ou janela. F11 alterna; vale imediatamente na janela integrada." if converter.embedded else "Vale no launcher. O motor separado usa janela ou tela cheia desktop na próxima partida."))
	rows.append(_line("display_ratio","Proporção da apresentação","Automática" if display_prefs.ratio=="auto" else display_prefs.ratio,"escolha","Limita a área de apresentação na janela integrada, sem deformar nem ampliar o cenário. Tela ampla é um recurso separado."))
	rows.append(_line("display_vsync","Sincronização vertical","Ligado" if display_prefs.vsync else "Desligado","escolha","Solicita VSync ao sistema gráfico. O ritmo do motor permanece independente."))
	rows.append(_line("display_pular","Limite de imagens",DisplayPrefs.PULAR_LABELS[display_prefs.pular],"escolha","Quantas imagens por segundo o jogo desenha. Menos imagens aliviam o PC, sem mudar a velocidade do jogo nem o som. Automático vai até 60 e baixa só quando o PC não acompanha. Vale na próxima partida."))

func _display_change(id: String, delta: int) -> void:
	if not _display_can_change(): return
	var v:=display_prefs.duplicate()
	match id:
		"display_mode": v.mode=DisplayPrefs.MODES[posmod(DisplayPrefs.MODES.find(v.mode)+delta,DisplayPrefs.MODES.size())]
		"display_ratio": v.ratio=DisplayPrefs.RATIOS[posmod(DisplayPrefs.RATIOS.find(v.ratio)+delta,DisplayPrefs.RATIOS.size())]
		"display_vsync": v.vsync=not v.vsync
		"display_pular": v.pular=DisplayPrefs.PULAR[posmod(DisplayPrefs.PULAR.find(v.pular)+delta,DisplayPrefs.PULAR.size())]
		_: return
	_display_commit(v)

func _display_commit(v: Dictionary) -> void:
	if not _display_can_change() or not _display_save(v):
		_msg("Não foi possível gravar a preferência de vídeo.")
		return
	display_prefs=v
	if v.mode!="window": display_last_full=v.mode
	_display_apply()
	_msg("Vídeo atualizado. O sistema gráfico pode limitar o modo solicitado.")

func _display_native_prepare() -> bool:
	if converter.embedded: return true
	# Standalone SDL supports only desktop fullscreen/window and VSync, not the host aperture.
	if not _arquivo_local_ok("ct_settings.ini"): return false
	var path:=data.path_join("ct_settings.ini")
	var old:=FileAccess.get_file_as_string(path) if FileAccess.file_exists(path) else ""
	return _gravar_atomico(data,"ct_settings.ini",DisplayPrefs.native_ini(old,display_prefs))

func _display_cursor(event: InputEvent) -> void:
	if (event is InputEventJoypadButton and event.pressed) or (event is InputEventJoypadMotion and absf(event.axis_value)>0.5):
		if not display_pad_cursor:
			Input.mouse_mode=Input.MOUSE_MODE_HIDDEN
			display_pad_cursor=true
	elif event is InputEventMouseButton or (event is InputEventMouseMotion and event.relative.length_squared()>0):
		if display_pad_cursor:
			Input.mouse_mode=Input.MOUSE_MODE_VISIBLE
			display_pad_cursor=false
