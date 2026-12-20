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
	for src in composed:
		if Language.compose(src) != composed[src]:
			printerr("FAIL compose: ", src, " -> ", Language.compose(src))
			failures += 1
	Language.apply("pt")
	if Language.compose("Pasta local indisponível.") != "Pasta local indisponível.":
		printerr("FAIL compose in pt")
		failures += 1
	print("Interface language: 36 checks, ", failures, " failures")
	quit(0 if failures == 0 else 1)
