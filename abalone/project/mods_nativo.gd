extends RefCounted
# R02: ponte declarativa, sem catálogo ou conteúdo específico incorporado.
# Patches com CTMD composto verificado e catálogo externo de interface.
# Outras capacidades recusadas explicitamente até existir carregador testado.
const AudioMapa = preload("res://mods_audio.gd")
const ModFormat = preload("res://mods.gd")
const REVISAO_CTMD := "ctmodmotor-r02c-1"

static func recusar(msg: String) -> Dictionary:
	return {"ok": false, "erro": msg, "env": {}, "selecao": []}

static func preparar_pendente(conjunto: String, motivo: String) -> Dictionary:
	var r := recusar(motivo + ": " + conjunto)
	r["preparar"] = conjunto
	return r

# Pure UI preflight: no filesystem writes, extraction or audio composition.
# Runtime planejar retains all integrity checks independently.
static func conflitos_escolha(mods: Array, escolhas: Dictionary) -> Dictionary:
	var caps := {}
	var audio_count := 0
	var orq_count := 0
	var retratos_count := 0
	var hd_count := 0
	var cenario_count := 0
	var mundo_count := 0
	for m in mods:
		var opts: Array = m["options"]
		if opts.is_empty():
			continue
		var want: String = escolhas.get(m["id"],opts[0]["id"])
		for o in opts:
			if o["id"] != want or o["id"] == opts[0]["id"]:
				continue
			for k in ["tech_rate","temporizacao","profundidade","efeitos_video","apresentacao","margens_locais","regras_sequencia","layout_menu","laterais_objetos","regras_cenario","sprites","texto_nativo"]:
				if o.has(k):
					caps[k] = o[k]
			if o.has("audio_externo"):
				audio_count+=1
			if o.has("instrumentos"):
				orq_count+=1
			if o.has("retratos"):
				retratos_count+=1
			if o.has("personagens_hd"):
				hd_count+=1
			if o.has("cenario_hd"):
				cenario_count+=1
			if o.has("mundo_25d"):
				mundo_count+=1
			if not o["patches"].is_empty():
				caps["patches"] = true
	var result := {}
	if audio_count>1:
		result["audio_multiple"]="Selecione apenas um pacote de músicas e efeitos externos. As vozes são independentes."
	if orq_count>1:
		result["orq_multiple"]="Selecione apenas um conjunto de instrumentos."
	if retratos_count>1:
		result["retratos_multiple"]="Selecione apenas um conjunto de retratos."
	if cenario_count>1:
		result["cenario_multiple"]="Selecione apenas um conjunto de cenários em HD."
	if mundo_count>1:
		result["mundo_multiple"]="Selecione apenas um conjunto em 2.5D."
	if mundo_count>0 and cenario_count>0:
		result["mundo_cenario"]="A Dobra Viva já traz os cenários redesenhados. Desligue os Cenários em HD."
	if mundo_count>0 and caps.has("sprites"):
		result["mundo_sprites"]="A Dobra Viva e outro pacote de sprites são incompatíveis. Desligue um deles."
	if mundo_count>0 and caps.has("profundidade"):
		result["mundo_profundidade"]="A Dobra Viva e o modo profundidade são incompatíveis. Desligue um deles."
	if hd_count>1:
		result["hd_multiple"]="Selecione apenas um conjunto de personagens em HD."
	if hd_count>0 and caps.has("sprites"):
		result["hd_sprites"]="Personagens em HD e outro pacote de sprites são incompatíveis. Desligue um deles."
	if caps.has("tech_rate") and caps.has("temporizacao"):
		result["tech_timing"] = "Magias rápidas e Sincronização alternativa são incompatíveis. Coloque uma delas em Original."
	if caps.has("profundidade") and caps.has("efeitos_video") and caps["efeitos_video"].get("interpolar",false):
		result["depth_interp"] = "Modo 2.5D e interpolação de quadros são incompatíveis. Desligue um deles."
	var wide: bool = (caps.has("apresentacao") and caps["apresentacao"].get("proporcao","off") != "off")
	for key in ["regras_sequencia","layout_menu","laterais_objetos","regras_cenario"]:
		if caps.has(key) and not wide:
			var labels := {"regras_sequencia":"Composição de sequências","layout_menu":"Menus amplos","laterais_objetos":"Objetos laterais","regras_cenario":"Regras de cenário"}
			result["wide_"+key] = labels[key] + " exige widescreen. Configure Tela primeiro."
	if caps.has("margens_locais"):
		result["wide_margins"] = "Margens externas descontinuadas permanentemente."
	if caps.has("sprites") and (caps.has("texto_nativo") or caps.has("patches")):
		result["sprites_text"] = "Sprites e montagens de texto ainda são incompatíveis."
	if caps.has("texto_nativo") and caps.has("patches"):
		result["native_patches"] = "Idioma nativo não pode ser combinado com patches de ROM."
	return result

## `amplo`: interface Abalone ligada. Os diálogos usam a variante sem o limite de letras (nomes completos dos itens), se o mod tiver.
static func planejar(mods: Array, escolhas: Dictionary, raiz: String, dados: String, amplo: bool = false, ingles: bool = false) -> Dictionary:
	var env := {"CT_MODS": "", "CT_MODS_DIR": raiz, "CT_MODS_DADOS": dados.path_join("mods"),
		"CT_MODS_LOG": dados.path_join("mods-motor.log"), "CT_SPRITES_MODS": "", "CT_SPRITE_MOD": "",
		"CT_VOZES": "0", "CT_VOZ_MAPA": "", "CT_VOZ_RAIZ": "", "CT_IDIOMA_CATALOGO": "", "CT_TEXTO_JOGO": "",
		"CT_IDIOMA": "en", "CT_WIDE_DAT": "", "CT_WIDE_MOD": "", "CT_PRESENT_MOD": "", "CT_PRESENT_PROFILE": "", "CT_EFFECT_MOD": "", "CT_EFFECT_PROFILE": "", "CT_SCENE_MOD": "", "CT_SCENE_RULES": "", "CT_TIMING_MOD": "", "CT_TIMING_PROFILE": "", "CT_DEPTH_MOD": "", "CT_DEPTH_PROFILE": "", "CT_SIDE_MOD": "", "CT_SIDE_PROFILE": "", "CT_MENU_MOD": "", "CT_AUDIO_MOD": "", "CT_FX_MOD": "", "CT_ORQ_MOD": "", "TRS_RETRATOS_MOD": "", "CT_SPRITES_HD": "", "CT_CENARIO_HD": "", "CT_CENARIO_25D": "", "CT_MAPA_25D": "", "CT_SPRITES_MUNDO": "", "CT_UI_MOD": "", "CT_UI_PROFILE": "", "CT_TECH_MOD": "", "CT_TECH_PROFILE": "", "CT_SEQ_MOD": "", "CT_SEQ_RULES": ""}
	var wide_pending := ""
	var native_text := ""
	var selecao: Array[String] = []
	var manifestos := {}
	var eventos: Array[String] = []
	var conhecidos := {}
	var id_re := RegEx.new()
	id_re.compile("^[a-z0-9_]{1,40}$")
	var opt_re := RegEx.new()
	opt_re.compile("^[a-zA-Z0-9_-]{1,64}$")
	for m in mods:
		var id := String(m["id"])
		if conhecidos.has(id) or id_re.search(id) == null:
			return recusar("ID inválido ou repetido: " + id)
		conhecidos[id] = true
		var opts: Array = m["options"]
		if opts.is_empty():
			return recusar("Mod sem opções: " + id)
		var off: Dictionary = opts[0]
		if not off["patches"].is_empty() or off.has("core") or off.has("voz") or off.has("sprites") or off.has("catalogo_interface") or off.has("textos_jogo") or off.has("mapa_voz") or off.has("mapa_edicoes") or off.has("margens_locais") or off.has("apresentacao") or off.has("efeitos_video") or off.has("regras_cenario") or off.has("temporizacao") or off.has("profundidade") or off.has("laterais_objetos") or off.has("layout_menu") or off.has("audio_externo") or off.has("instrumentos") or off.has("retratos") or off.has("personagens_hd") or off.has("cenario_hd") or off.has("mundo_25d") or off.has("ui_opacity") or off.has("tech_rate") or off.has("regras_sequencia") or off.has("sprites_hd") or off.has("texto_nativo"):
			return recusar("O mod não tem opção inicial neutra: " + id)
		var want := String(escolhas.get(id, off["id"]))
		if want == off["id"]:
			# Aprimoramento de FX desligado: o motor recebe só o nome do pacote, para dar para ligar com a partida pausada.
			if id == "golpes_novos" and opts.size() == 2 and opts[1].has("audio_externo") and ModFormat.audio_instalado(raiz,id+"="+String(opts[1]["id"])):
				env["CT_FX_MOD"] = id+"="+String(opts[1]["id"])
			continue
		if opt_re.search(want) == null:
			return recusar("Opção inválida: " + id)
		var opt: Dictionary = {}
		for o in opts:
			if o["id"] == want:
				opt = o
				break
		if opt.is_empty():
			return recusar("Opção não encontrada: " + id)
		if opt.has("sprites_hd"):
			return recusar("Sprites HD instalados, mas ativação aguarda prova de origem independente: "+id)
		if opt.has("core") or (opt.has("voz") and not opt.has("mapa_voz")):
			return recusar("Capacidade externa ainda não integrada ao motor: " + id)
		if opt["patches"].is_empty() and not opt.has("catalogo_interface") and not opt.has("textos_jogo") and not opt.has("mapa_voz") and not opt.has("mapa_edicoes") and not opt.has("margens_locais") and not opt.has("apresentacao") and not opt.has("efeitos_video") and not opt.has("sprites") and not opt.has("regras_cenario") and not opt.has("temporizacao") and not opt.has("profundidade") and not opt.has("laterais_objetos") and not opt.has("layout_menu") and not opt.has("audio_externo") and not opt.has("instrumentos") and not opt.has("retratos") and not opt.has("personagens_hd") and not opt.has("cenario_hd") and not opt.has("mundo_25d") and not opt.has("ui_opacity") and not opt.has("tech_rate") and not opt.has("regras_sequencia") and not opt.has("texto_nativo"):
			return recusar("Capacidade externa ainda não integrada ao motor: " + id)
		var dir := raiz.path_join(id).simplify_path()
		if String(m.get("_dir", "")).simplify_path() != dir:
			return recusar("Mod não instalado na raiz externa: " + id)
		var manifest := dir.path_join("mod.json")
		if not AudioMapa.arquivo_seguro(raiz, id + "/mod.json"):
			return recusar("Manifesto instalado ausente: " + id)
		if opt.has("texto_nativo"):
			if not native_text.is_empty() or ModFormat._validate(m) != "":
				return recusar("Perfis de idioma incompatíveis")
			native_text = id+"="+want
			manifestos[id] = FileAccess.get_sha256(manifest)
			selecao.append(native_text)
			continue
		if opt.has("regras_sequencia"):
			if env["CT_SEQ_MOD"] != "" or not ModFormat.sequencias_validas(opt["regras_sequencia"]):
				return recusar("Regras de sequência inválidas ou conflitantes")
			var seq_token := ModFormat.sequencias_token(opt["regras_sequencia"])
			if not ModFormat.sequencias_instaladas(raiz,id+"="+want,seq_token):
				return recusar("Regras de sequência alteradas")
			env["CT_SEQ_MOD"] = id+"="+want
			env["CT_SEQ_RULES"] = seq_token
			continue
		if opt.has("ui_opacity"):
			if env["CT_UI_MOD"] != "" or not ModFormat.ui_instalada(raiz,id+"="+want,String(opt["ui_opacity"])):
				return recusar("Opacidade de janelas inválida, alterada ou conflitante")
			env["CT_UI_MOD"] = id+"="+want
			env["CT_UI_PROFILE"] = opt["ui_opacity"]
			continue
		if opt.has("tech_rate"):
			if env["CT_TECH_MOD"] != "" or not ModFormat.tech_instalada(raiz,id+"="+want,String(opt["tech_rate"])):
				return recusar("Perfil Tech inválido, alterado ou conflitante")
			env["CT_TECH_MOD"] = id+"="+want
			env["CT_TECH_PROFILE"] = opt["tech_rate"]
			continue
		if opt.has("audio_externo"):
			if env["CT_AUDIO_MOD"] != "" or not ModFormat.audio_instalado(raiz,id+"="+want):
				return recusar("Áudio externo inválido, ausente ou conflitante")
			env["CT_AUDIO_MOD"] = id+"="+want
			continue
		if opt.has("instrumentos"):
			if env["CT_ORQ_MOD"] != "" or not ModFormat.orquestra_instalada(raiz,id+"="+want):
				return recusar("Instrumentos da orquestra inválidos, ausentes ou conflitantes")
			env["CT_ORQ_MOD"] = id+"="+want
			continue
		if opt.has("retratos"):
			if env["TRS_RETRATOS_MOD"] != "" or ModFormat.retratos_instalados(raiz,id+"="+want) == "":
				return recusar("Retratos novos inválidos, ausentes ou conflitantes")
			env["TRS_RETRATOS_MOD"] = id+"="+want
			continue
		if opt.has("personagens_hd"):
			var pasta_hd := ModFormat.personagens_hd_instalados(raiz,id+"="+want)
			if env["CT_SPRITES_HD"] != "" or pasta_hd == "":
				return recusar("Personagens em HD inválidos, ausentes ou conflitantes")
			env["CT_SPRITES_HD"] = pasta_hd
			continue
		if opt.has("cenario_hd"):
			var pasta_cen := ModFormat.cenario_hd_instalado(raiz,id+"="+want)
			if env["CT_CENARIO_HD"] != "" or pasta_cen == "":
				return recusar("Cenários em HD inválidos, ausentes ou conflitantes")
			env["CT_CENARIO_HD"] = pasta_cen
			continue
		if opt.has("mundo_25d"):
			var pasta_25d := ModFormat.mundo_25d_instalado(raiz,id+"="+want)
			if env["CT_MAPA_25D"] != "" or env["CT_CENARIO_HD"] != "" or pasta_25d == "":
				return recusar("Dobra Viva inválida, ausente ou conflitante")
			env.merge(ModFormat.mundo_25d_ambiente(pasta_25d),true)
			continue
		if opt.has("layout_menu"):
			if env["CT_MENU_MOD"] != "" or not ModFormat.menus_instalados(raiz,id+"="+want):
				return recusar("Layouts de menu inválidos, alterados ou conflitantes")
			env["CT_MENU_MOD"] = id+"="+want
			continue
		if opt.has("laterais_objetos"):
			if env["CT_SIDE_MOD"] != "" or not ModFormat.laterais_instaladas(raiz,id+"="+want,String(opt["laterais_objetos"])):
				return recusar("Objetos laterais inválidos, alterados ou conflitantes")
			env["CT_SIDE_MOD"] = id+"="+want
			env["CT_SIDE_PROFILE"] = opt["laterais_objetos"]
			continue
		if opt.has("profundidade"):
			if env["CT_DEPTH_MOD"] != "" or not ModFormat.profundidade_valida(opt["profundidade"]):
				return recusar("Perfis de profundidade inválidos ou conflitantes")
			var token := ModFormat.profundidade_token(opt["profundidade"])
			if not ModFormat.profundidade_instalada(raiz,id+"="+want,token):
				return recusar("Perfil de profundidade alterado")
			env["CT_DEPTH_MOD"] = id+"="+want
			env["CT_DEPTH_PROFILE"] = token
			continue
		if opt.has("temporizacao"):
			if env["CT_TIMING_MOD"] != "" or not ModFormat.temporizacao_instalada(raiz,id+"="+want,String(opt["temporizacao"])):
				return recusar("Temporização inválida, alterada ou conflitante")
			env["CT_TIMING_MOD"] = id + "=" + want
			env["CT_TIMING_PROFILE"] = opt["temporizacao"]
			continue
		if opt.has("regras_cenario"):
			if env["CT_SCENE_MOD"] != "" or not ModFormat.regras_cenario_validas(opt["regras_cenario"]):
				return recusar("Regras de cenário inválidas ou conflitantes")
			var selection := id + "=" + want
			var token := ModFormat.regras_cenario_token(opt["regras_cenario"])
			if not ModFormat.regras_cenario_instaladas(raiz,selection,token):
				return recusar("Regras de cenário alteradas")
			env["CT_SCENE_MOD"] = selection
			env["CT_SCENE_RULES"] = token
			continue
		if opt.has("sprites"):
			if env["CT_SPRITE_MOD"] != "":
				return recusar("Um perfil de sprites por sessão até provar composição")
			var sprite_path := ModFormat.sprite_dir_validado(raiz,id,want,dados)
			if sprite_path == "":
				return recusar("Sprites inválidos, HD não suportado ou índice local ausente: " + id)
			env["CT_SPRITE_MOD"] = id + "=" + want
			env["CT_SPRITES_MODS"] = sprite_path
			continue
		if opt.has("efeitos_video"):
			if not ModFormat.efeitos_video_validos(opt["efeitos_video"]) or not opt["patches"].is_empty():
				return recusar("Efeitos de vídeo inválidos: " + id)
			for k in ["core", "voz", "sprites", "catalogo_interface", "mapa_voz", "mapa_edicoes", "margens_locais", "apresentacao", "rom_tamanho"]:
				if opt.has(k):
					return recusar("Efeitos de vídeo incompatíveis: " + id)
			if env["CT_EFFECT_MOD"] != "":
				return recusar("Conflito entre perfis de efeitos de vídeo")
			var installed = JSON.parse_string(FileAccess.get_file_as_string(manifest))
			if ModFormat._validate(installed) != "" or installed.get("id") != id or not installed["options"].has(opt):
				return recusar("Manifesto de efeitos alterado: " + id)
			env["CT_EFFECT_MOD"] = id + "=" + want
			env["CT_EFFECT_PROFILE"] = ModFormat.efeitos_video_token(opt["efeitos_video"])
			continue
		if opt.has("apresentacao"):
			if not ModFormat.apresentacao_valida(opt["apresentacao"]) or not opt["patches"].is_empty():
				return recusar("Perfil de apresentação inválido: " + id)
			for k in ["core", "voz", "sprites", "catalogo_interface", "mapa_voz", "mapa_edicoes", "margens_locais", "rom_tamanho"]:
				if opt.has(k):
					return recusar("Perfil de apresentação incompatível: " + id)
			if env["CT_PRESENT_MOD"] != "":
				return recusar("Conflito entre perfis de apresentação")
			var installed = JSON.parse_string(FileAccess.get_file_as_string(manifest))
			if ModFormat._validate(installed) != "" or installed.get("id") != id or not installed["options"].has(opt):
				return recusar("Manifesto de apresentação alterado: " + id)
			env["CT_PRESENT_MOD"] = id + "=" + want
			env["CT_PRESENT_PROFILE"] = ModFormat.apresentacao_token(opt["apresentacao"])
			continue
		if opt.has("margens_locais"):
			return recusar("Extensão de margens externas descontinuada permanentemente")
		if opt.has("mapa_edicoes"):
			if opt["mapa_edicoes"] != "mapa.ctme" or not opt["patches"].is_empty():
				return recusar("Edições de mapa inválidas: " + id)
			for k in ["core", "voz", "sprites", "catalogo_interface", "mapa_voz", "rom_tamanho"]:
				if opt.has(k):
					return recusar("Edições de mapa incompatíveis: " + id)
			if env.get("CT_MAPEDITS", "") != "":
				return recusar("Conflito entre edições de mapa")
			var rel := id + "/mapa.ctme"
			if not AudioMapa.arquivo_seguro(raiz, rel) or not ModFormat.mapa_edicoes_valido(FileAccess.get_file_as_bytes(raiz.path_join(rel))):
				return recusar("CTME ausente ou inválido: " + id)
			env["CT_MAPEDITS"] = raiz.path_join(rel)
			continue
		if opt.has("mapa_voz"):
			if not AudioMapa.mapa_voz_ok(opt["mapa_voz"]) or not opt["patches"].is_empty() or opt.has("rom_tamanho") or opt.has("catalogo_interface"):
				return recusar("Mapa de áudio inválido: " + id)
			var arq_mapa := String(opt["mapa_voz"])
			if not AudioMapa.arquivo_seguro(raiz, id + "/" + arq_mapa):
				return recusar("Mapa externo ausente ou link: " + id)
			var mapa := AudioMapa.parsear(FileAccess.get_file_as_string(dir.path_join(arq_mapa)))
			if not mapa["ok"]:
				return recusar("Eventos de áudio inválidos: " + id)
			for linha in mapa["linhas"]:
				var parts: PackedStringArray = linha.split("\t")
				if ingles and AudioMapa.fala_em_portugues(parts[0], parts[3]):
					# English game: the recorded English line when the package has it; otherwise the game's own sound.
					var en := "vozes_en/" + parts[3].get_file()
					if not AudioMapa.arquivo_seguro(raiz, id + "/" + en):
						continue
					parts[3] = en
				var rel := id + "/" + parts[3]
				if not AudioMapa.arquivo_seguro(raiz, rel):
					return recusar("Áudio instalado ausente ou link: " + rel)
				parts[3] = rel
				eventos.append("\t".join(parts))
			continue
		if opt.has("catalogo_interface"):
			if opt["catalogo_interface"] != "catalogo.txt" or not opt["patches"].is_empty() or opt.has("rom_tamanho"):
				return recusar("Catálogo de interface inválido: " + id)
			if env["CT_IDIOMA_CATALOGO"] != "":
				return recusar("Conflito entre catálogos de interface")
			var cat := dir.path_join("catalogo.txt")
			if DirAccess.open(raiz) == null or DirAccess.open(raiz).is_link(id) or DirAccess.open(dir).is_link("catalogo.txt"):
				return recusar("Link externo recusado: " + id)
			if not FileAccess.file_exists(cat) or not FileAccess.get_file_as_string(cat).begins_with("TRSCAT/1\n"):
				return recusar("Catálogo ausente ou inválido: " + id)
			env["CT_IDIOMA_CATALOGO"] = cat
			env["CT_IDIOMA"] = "pt"
			continue
		if opt.has("textos_jogo"):
			# DEV09 frente T: tabela TRSTXT/1 dos textos do jogo (nomes, menus, combate) para a interface Abalone.
			# Só ids e PT; o motor casa com o texto original lido dos dados do jogador (motor/src/texto_jogo.h).
			if opt["textos_jogo"] != "textos_jogo.txt" or not opt["patches"].is_empty() or opt.has("rom_tamanho"):
				return recusar("Tabela de textos do jogo inválida: " + id)
			if env["CT_TEXTO_JOGO"] != "":
				return recusar("Conflito entre tabelas de textos do jogo")
			var tab := dir.path_join("textos_jogo.txt")
			if DirAccess.open(raiz) == null or DirAccess.open(raiz).is_link(id) or DirAccess.open(dir).is_link("textos_jogo.txt"):
				return recusar("Link externo recusado: " + id)
			if not FileAccess.file_exists(tab) or not FileAccess.get_file_as_string(tab).begins_with("TRSTXT/1\n"):
				return recusar("Tabela de textos do jogo ausente ou inválida: " + id)
			env["CT_TEXTO_JOGO"] = tab
			continue
		manifestos[id] = FileAccess.get_sha256(manifest)
		selecao.append(id + "=" + want)
	# 1.1.5: o menu do Y em lista lateral (estilo Octopath) vale sempre, também em 4:3 e sem ligar opção alguma: o layout
	# do pacote Widescreen entra sozinho quando está instalado e íntegro; sem ele o menu continua o da ROM.
	if env["CT_MENU_MOD"] == "" and conhecidos.has("menus_amplos"):
		for m in mods:
			if m["id"] == "menus_amplos" and String(m.get("_dir", "")).simplify_path() == raiz.path_join("menus_amplos").simplify_path() \
					and ModFormat.menus_instalados(raiz, "menus_amplos=amplo"):
				env["CT_MENU_MOD"] = "menus_amplos=amplo"
	for id in escolhas:
		if not conhecidos.has(id):
			return recusar("Seleção de mod ausente: " + String(id))
	if env["CT_SEQ_MOD"] != "" and (String(env["CT_PRESENT_PROFILE"]).begins_with("off,") or (env["CT_PRESENT_MOD"] == "" and env["CT_WIDE_MOD"] == "")):
		return recusar("Regras de sequência exigem widescreen")
	if env["CT_TECH_MOD"] != "" and env["CT_TIMING_MOD"] != "":
		return recusar("Tech experimental incompatível com temporização alternativa")
	if env["CT_DEPTH_MOD"] != "" and not String(env["CT_EFFECT_PROFILE"]).is_empty() and String(env["CT_EFFECT_PROFILE"]).split(",")[2] == "1":
		return recusar("Profundidade e interpolação de quadros ainda incompatíveis")
	if env["CT_WIDE_MOD"] != "" and String(env["CT_PRESENT_PROFILE"]).begins_with("off,"):
		return recusar("Margens exigem uma apresentação widescreen")
	if env["CT_SIDE_MOD"] != "" and (String(env["CT_PRESENT_PROFILE"]).begins_with("off,") or (env["CT_PRESENT_MOD"] == "" and env["CT_WIDE_MOD"] == "")):
		return recusar("Objetos laterais exigem widescreen")
	if env["CT_SCENE_MOD"] != "" and (String(env["CT_PRESENT_PROFILE"]).begins_with("off,") or (env["CT_PRESENT_MOD"] == "" and env["CT_WIDE_MOD"] == "")):
		return recusar("Regras de cenário exigem widescreen")
	if env["CT_SPRITE_MOD"] != "" and not selecao.is_empty():
		return recusar("Sprites e CTMD ainda incompatíveis: índice pertence à base original")
	selecao.sort()
	if selecao.size() > 32:
		return recusar("Limite de 32 opções por execução")
	if eventos.size() > AudioMapa.MAX_EVENTOS:
		return recusar("Limite de 1024 eventos de áudio")
	if not selecao.is_empty():
		var conjunto := "+".join(selecao)
		if conjunto.length() > 250:
			return recusar("Nome da montagem composta excede o limite")
		var base := dados.path_join("ct_assets.dat")
		if not FileAccess.file_exists(base):
			return recusar("Dados originais ausentes")
		var diff := dados.path_join("mods").path_join(conjunto + ".ctmd")
		var side := diff + ".json"
		if not native_text.is_empty():
			if selecao.size() != 1:
				return recusar("Idioma nativo não pode ser combinado com patches de ROM nesta versão.")
			# Rebuild from declarative data and the pinned local base, never a ROM.
			# Trusted helper belongs to the launcher, not the mod.
			var py := OS.get_environment("TRS_PYTHON")
			if py.is_empty():
				py = "python3"
			var helper := ProjectSettings.globalize_path("res://preparar_texto.py")
			if not FileAccess.file_exists(helper):
				return recusar("Atualize o Abalone: falta o preparador de idioma.")
			var output: Array = []
			var args := ["-I",helper,dados,raiz,native_text]
			if amplo: args.append("amplo")
			var rc := OS.execute(py,args,output,true)
			if rc != 0:
				return recusar("Não foi possível preparar o idioma: "+str(output).left(250))
		if not FileAccess.file_exists(diff) or not FileAccess.file_exists(side):
			return preparar_pendente(conjunto, "Montagem local composta ausente")
		var meta = JSON.parse_string(FileAccess.get_file_as_string(side))
		if not meta is Dictionary:
			return preparar_pendente(conjunto, "Proveniência da montagem ilegível")
		if meta.get("formato") != "trsctmd/1" or meta.get("gerador") != REVISAO_CTMD or meta.get("selecao") != conjunto or meta.get("manifestos") != manifestos or meta.get("base_sha256") != FileAccess.get_sha256(base) or meta.get("ctmd_sha256") != FileAccess.get_sha256(diff):
			return preparar_pendente(conjunto, "Montagem local desatualizada")
	if wide_pending != "":
		var pending := recusar("CTWD local ausente ou inválido; preparação necessária.")
		pending["preparar_margens"] = wide_pending
		return pending
	env["CT_MODS"] = ",".join(selecao)
	if not eventos.is_empty():
		var mapa_path := dados.path_join("vozes-selecao.txt")
		var tmp := mapa_path + ".tmp"
		var local := DirAccess.open(dados)
		if local == null or local.is_link("vozes-selecao.txt") or local.is_link("vozes-selecao.txt.tmp") or local.dir_exists("vozes-selecao.txt") or local.dir_exists("vozes-selecao.txt.tmp"):
			return recusar("Destino de mapa de áudio inseguro")
		var f := FileAccess.open(tmp, FileAccess.WRITE)
		if f == null:
			return recusar("Não foi possível preparar mapa local")
		f.store_string("\n".join(eventos) + "\n")
		var err := f.get_error()
		f.close()
		if err != OK or DirAccess.rename_absolute(tmp, mapa_path) != OK:
			return recusar("Falha ao gravar mapa local")
		env["CT_VOZES"] = "1"
		env["CT_VOZ_MAPA"] = mapa_path
		env["CT_VOZ_RAIZ"] = raiz
	return {"ok": true, "erro": "", "env": env, "selecao": selecao}
