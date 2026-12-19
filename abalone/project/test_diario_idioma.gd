extends SceneTree
## Adventure diary: the chapter and era names in the packet (UTF-8, the player's language) reach the screen as they are,
## and the era line follows the interface language. Packet layout: motor/src/ct_te_journal.h.
const Language = preload("res://interface_language.gd")
const Diario = preload("res://diario_aventura.gd")

func _packet(title: String, era: String) -> PackedByteArray:
	var p := PackedByteArray()
	p.resize(624)
	p.fill(0)
	p.encode_u32(0, 0x32524A54) # "TJR2"
	p.encode_u32(4, 300)
	p.encode_u32(8, 250)        # a story value no rule of the catalogue answers to
	p.encode_u32(12, 512)
	for i in range(title.to_utf8_buffer().size()):
		p[16 + i] = title.to_utf8_buffer()[i]
	for i in range(era.to_utf8_buffer().size()):
		p[80 + i] = era.to_utf8_buffer()[i]
	p[112] = 250
	return p

func _initialize() -> void:
	var failures := 0
	var d: Node = Diario.new()
	root.add_child(d)
	await process_frame
	Language.apply("pt")
	d.show_packet(_packet("Além das Ruínas", "Pré-história"))
	if d.chapter.text != "Além das Ruínas": printerr("FAIL pt chapter: ", d.chapter.text); failures += 1
	if not d.summary.text.begins_with("Época: Pré-história\n\n"): printerr("FAIL pt era: ", d.summary.text); failures += 1
	# the placeholder era of the tables ("=") is not shown
	d.show_packet(_packet("Sem dados", "="))
	if d.summary.text.contains("Época") or d.summary.text.contains("="): printerr("FAIL placeholder era: ", d.summary.text); failures += 1
	# the game in English: the engine hands over the English names, the label is English
	Language.apply("en")
	d.show_packet(_packet("Beyond the Ruins", "Future"))
	if d.chapter.text != "Beyond the Ruins": printerr("FAIL en chapter: ", d.chapter.text); failures += 1
	if not d.summary.text.begins_with("Era: Future\n\n"): printerr("FAIL en era: ", d.summary.text); failures += 1
	Language.apply("pt")
	print("Diary names and era line: 5 checks, ", failures, " failures")
	quit(0 if failures == 0 else 1)
