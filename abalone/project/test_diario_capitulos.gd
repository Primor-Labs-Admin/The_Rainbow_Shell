extends SceneTree
## Adventure diary, 1.1.1: the chapters passed (journal-chapters, published by the engine with the diary) become the
## CONCLUÍDAS list, the chapter in progress stays in the left column, and nothing later ever shows. Synthetic names only.
const Diario = preload("res://diario_aventura.gd")
var checks := 0
var failures := 0

func ck(ok: bool, label: String) -> void:
	checks += 1
	if not ok:
		failures += 1
		printerr("FAIL: " + label)

func _lista(cur: int, extra := 0) -> PackedByteArray:
	var t := "TJC1 %d\n" % cur
	for i in range(cur + 1 + extra): t += "Capítulo %d\n" % i
	return t.to_utf8_buffer()

func _textos(d: Node) -> Array:
	var r := []
	for c in d.done_list.get_children(): r.append(String(c.text))
	return r

func _initialize() -> void:
	var d: Node = Diario.new()
	root.add_child(d)
	await process_frame
	# no list published: the placeholder stays, no entry (negative control for what follows)
	d.set_chapters(PackedByteArray())
	ck(d.done_none.visible and d.done_list.get_child_count() == 0, "sem arquivo: 'Sem etapas verificadas' e nenhuma linha")
	# the first chapter in progress: nothing passed yet
	d.set_chapters(_lista(0))
	ck(d.done_none.visible and d.done_list.get_child_count() == 0, "capítulo 0 em andamento: nada concluído")
	# chapter 3 in progress: 0, 1, 2 done, latest first; the current one is not listed as done
	d.set_chapters(_lista(3))
	var t := _textos(d)
	ck(not d.done_none.visible and t.size() == 3 and t[0].ends_with("Capítulo 2") and t[2].ends_with("Capítulo 0"), "capítulo 3: três concluídos, o mais recente primeiro (%s)" % str(t))
	ck(not t.any(func(x): return x.ends_with("Capítulo 3")), "o capítulo em andamento não aparece como concluído")
	# the whole game up to the last chapter
	d.set_chapters(_lista(25))
	ck(d.done_list.get_child_count() == 25, "capítulo 25: 25 concluídos")
	# a list with a later chapter smuggled in, a wrong count or a bad header is no list at all
	d.set_chapters(_lista(3, 1))
	ck(d.done_none.visible and d.done_list.get_child_count() == 0, "nome a mais (capítulo futuro) = lista recusada")
	d.set_chapters("TJC1 3\nA\nB\n".to_utf8_buffer())
	ck(d.done_none.visible and d.done_list.get_child_count() == 0, "nomes a menos = lista recusada")
	d.set_chapters("TJC2 1\nA\nB\n".to_utf8_buffer())
	ck(d.done_none.visible and d.done_list.get_child_count() == 0, "cabeçalho desconhecido = lista recusada")
	d.set_chapters("TJC1 1\nA\n\n".to_utf8_buffer())
	ck(d.done_none.visible and d.done_list.get_child_count() == 0, "nome vazio = lista recusada")
	d.set_chapters("TJC1 99\nA\nB\n".to_utf8_buffer())
	ck(d.done_none.visible and d.done_list.get_child_count() == 0, "capítulo atual fora de 0..25 = lista recusada")
	# opening again with another list replaces the first (a fresh snapshot per opening)
	d.set_chapters(_lista(5))
	d.set_chapters(_lista(1))
	ck(d.done_list.get_child_count() == 1, "nova abertura troca a lista (1 concluído)")
	# accents and UTF-8 intact
	d.set_chapters("TJC1 1\nA Névoa da Fábrica\nÁrvore dos Sonhos\n".to_utf8_buffer())
	ck(_textos(d)[0].ends_with("A Névoa da Fábrica"), "UTF-8 com acentos lido inteiro")
	print("Diary chapter list: %d checks, %d failures" % [checks, failures])
	quit(0 if failures == 0 else 1)
