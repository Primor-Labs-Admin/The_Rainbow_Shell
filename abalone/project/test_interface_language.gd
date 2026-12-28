extends SceneTree
const Language = preload("res://interface_language.gd")
func _initialize() -> void:
	var failures := 0
	for language in ["pt", "en", "pt", "en"]:
		Language.apply(language)
		for source in ["Jogar", "Idioma da interface", "Menu de combate", "Salvar e sair", "Desligado", "Altera a aparência da interface moderna. O minimapa acompanha o tema ao retomar a partida. Não muda as regras do jogo.", "Tema salvo. O minimapa será sincronizado ao retomar a partida.", "Retomando. Não foi possível sincronizar o minimapa nesta sessão."]:
			var expected: String = Language.EN[source] if language == "en" else source
			if String(TranslationServer.translate(source)) != expected:
				printerr("FAIL: ", language, " / ", source)
				failures += 1
		if String(TranslationServer.translate("TRS_TEST_UNKNOWN")) != "TRS_TEST_UNKNOWN":
			failures += 1
	# 1.1.1: composed messages (literal + value, filled "%s" templates) follow the language too
	Language.apply("en")
	var composed := {
		"Pasta local indisponível.": "Local folder unavailable.",
		"Substituir estado 2?": "Replace state 2?",
		"Estado 3 — Vazio": "State 3 — Empty",
		"Carregar estado 1?": "Load state 1?",
		"Selecionados: 4": "Selected: 4",
		"Captura salva: /tmp/a.png": "Screenshot saved: /tmp/a.png",
		"Dados do jogo ausentes em /tmp/x": "Game data missing in /tmp/x",
		"Pressione a nova tecla para Atacar. Esc cancela.": "Press the new key for Atacar. Esc cancels.",
		"Jogo 3 importado. Prepare a ROM para jogar.": "Game 3 imported. Prepare the ROM to play.",
		"2 válidos": "2 valid",
		"Motor encerrado (código 7). Consulte o log de inicialização. Dados locais preservados.": "Engine exited (code 7). See the startup log. Local data preserved.",
	}
	composed["Jogo 3 importado. Prepare a ROM para jogar."] = "Game 3 imported. Prepare the ROM to play."
	# Remaining Portuguese found by the full audit (mod names, checkpoint names, import errors, preparation steps).
	composed["Checkpoint Rápido"] = "Quick checkpoint"
	composed["Cópia anterior — Automático"] = "Previous backup — Automatic"
	composed["Operação recusada: Slot inválido."] = "Operation refused: Invalid slot."
	composed["1x / Pixels nítidos / Interpolação / Escala normal"] = "1x / Crisp pixels / Interpolation / Normal scale"
	composed["Original (opaco)"] = "Original (opaque)"
	composed["Extrair os dados (35%)"] = "Extract the data (35%)"
	composed["Voz da Lucca"] = "Lucca's voice"
	# Messages the 1.1.6 catalog left in Portuguese, whole or in part.
	composed["Velocidade do texto: rápida (duas por quadro). Vale na próxima partida."] = "Text speed: fast (two per frame). Applies next session."
	composed["Velocidade do texto: original (uma letra por quadro). Vale na próxima partida."] = "Text speed: original (one letter per frame). Applies next session."
	composed["Velocidade do texto: muito rápida (três por quadro). Vale na próxima partida."] = "Text speed: very fast (three per frame). Applies next session."
	composed["Barra de vida dos inimigos: aparece embaixo de cada inimigo. Vale na próxima partida."] = "Enemy HP bars: shown under each enemy. Applies next session."
	composed["Barra de vida dos inimigos: a vida fica com um ? até você derrotar aquele inimigo pela primeira vez. Vale na próxima partida."] = "Enemy HP bars: HP reads ? until you beat that enemy for the first time. Applies next session."
	composed["Com ? até derrotar"] = "? until beaten"
	composed["Barra de vida dos inimigos: desligada, a luta não mostra a vida deles. Vale na próxima partida."] = "Enemy HP bars: off, battles do not show their HP. Applies next session."
	composed["Ataque automático: desligado, você escolhe todos os comandos. Vale na próxima partida."] = "Auto attack: off, you choose every command. Applies next session."
	composed["Ataque automático: o personagem pronto que você não toca ataca sozinho; aperte qualquer tecla no card dele para assumir. Vale na próxima partida."] = "Auto attack: a ready character you leave alone attacks by itself; press any key on their card to take over. Applies next session."
	composed["Preferência gravada. Requer falas homologadas. Vale na próxima partida."] = "Preference saved. Requires approved voices. Applies next session."
	composed["Preferência gravada. Interface moderna no jogo ligada junto: o menu de combate compacto precisa dela."] = "Preference saved. Modern in-game interface turned on as well, required by the compact battle menu."
	composed["Preferência gravada. Interface moderna no jogo ligada junto: os retratos novos precisa dela."] = "Preference saved. Modern in-game interface turned on as well, required by the new portraits."
	composed["Laboratório de sprites já aberto. Se a página não apareceu, abra http://127.0.0.1:8765/ no navegador."] = "Sprite lab already open. If the page did not appear, open http://127.0.0.1:8765/ in the browser."
	composed["Laboratório de sprites indisponível nesta instalação."] = "Sprite lab unavailable in this installation."
	composed["Importe a ROM antes (Jogar): o laboratório usa as imagens extraídas do seu jogo."] = "Import the ROM first (Play): the lab uses the images extracted from your game."
	composed["Pasta de mods indisponível."] = "Mods folder unavailable."
	composed["Laboratório de sprites aberto no navegador. Depois de usar um sprite, ligue o mod Meus sprites em Mods (reinicie o jogo se ele estiver aberto)."] = "Sprite lab opened in the browser. After using a sprite, turn on the My sprites mod under Mods (restart the game if it is open)."
	composed["Não consegui abrir o laboratório de sprites."] = "Could not open the sprite lab."
	composed["Partida atual:"] = "Current game:"
	composed["Filtro aplicado na apresentação."] = "Filter applied to the presentation."
	composed["Sem captura vinculada a este slot."] = "No screenshot linked to this slot."
	composed["Layout de menu inválido ou alterado."] = "Menu layout invalid or modified."
	composed['Pacote recusado: ["pacote vazio (0 arquivos)"]'] = 'Package rejected: ["empty package (0 files)"]'
	composed['Pacote recusado: ["arquivos demais (900)"]'] = 'Package rejected: ["too many files (900)"]'
	composed["Desligados junto (dependem dela): Diorama 3D voxel, Crono falante."] = "Also turned off (they depend on it): 3D voxel diorama, Speaking Crono."
	composed["2 novos pacotes instalados. Escolhas preservadas."] = "2 new packages installed. Choices preserved."
	composed["Crono Nv. 12"] = "Crono Lv. 12"
	composed["3 estados"] = "3 states"
	composed["A (baixo)"] = "A (bottom)"
	composed["✓ Marcado"] = "✓ Selected"
	# English review, 27/12: texts that were still showing in Portuguese
	composed["%s Nv. %d"] = "%s Lv. %d"
	composed["Estado 2 — 24/12/2026 20:31"] = "State 2 — 24/12/2026 20:31"
	for src in composed:
		if Language.compose(src) != composed[src]:
			printerr("FAIL compose: ", src, " -> ", Language.compose(src))
			failures += 1
	Language.apply("pt")
	if Language.compose("Pasta local indisponível.") != "Pasta local indisponível.":
		printerr("FAIL compose in pt")
		failures += 1
	print("Interface language: ", 36 + 30, " checks, ", failures, " failures")
	quit(0 if failures == 0 else 1)
