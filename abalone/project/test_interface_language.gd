extends SceneTree
const Language = preload("res://interface_language.gd")
func _initialize() -> void:
	var failures := 0
	for language in ["pt", "en", "pt", "en"]:
		Language.apply(language)
		for source in ["Jogar", "Idioma da interface", "Menu de combate", "Salvar e sair", "Desligado"]:
			var expected: String = Language.EN[source] if language == "en" else source
			if String(TranslationServer.translate(source)) != expected:
				printerr("FAIL: ", language, " / ", source)
				failures += 1
		if String(TranslationServer.translate("TRS_TEST_UNKNOWN")) != "TRS_TEST_UNKNOWN":
			failures += 1
	print("Interface language: 24 checks, ", failures, " failures")
	quit(0 if failures == 0 else 1)
