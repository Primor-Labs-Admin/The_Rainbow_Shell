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
	print("Interface language: 36 checks, ", failures, " failures")
	quit(0 if failures == 0 else 1)
