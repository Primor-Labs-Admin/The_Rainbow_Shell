extends PanelContainer
## TE-15 read-only, fresh snapshot per opening; no story inference from slots.
signal voltar
var chapter: Label
var objective: Label
var summary: Label
var tip: Label
var tip_button: Button
var back: Button
var hint := ""
const Rules=preload("res://te15_regras.gd")
const Lang=preload("res://interface_language.gd")
var catalog: Variant=JSON.parse_string(FileAccess.get_file_as_string("res://te15_catalogo.json"))

func _label(t: String, size_: int, color: Color) -> Label:
	var l := Label.new()
	l.text=t
	l.add_theme_font_size_override("font_size",size_)
	l.add_theme_color_override("font_color",color)
	l.autowrap_mode=TextServer.AUTOWRAP_WORD_SMART
	return l

func _column(parent: HBoxContainer, title_: String) -> VBoxContainer:
	var panel := PanelContainer.new()
	panel.size_flags_horizontal=Control.SIZE_EXPAND_FILL
	var style := StyleBoxFlat.new()
	style.bg_color=Color(0.035,0.08,0.12,0.77)
	style.border_color=Color(0.34,0.65,0.68,0.6)
	style.set_border_width_all(1)
	style.set_content_margin_all(14)
	panel.add_theme_stylebox_override("panel",style)
	parent.add_child(panel)
	var scroll := ScrollContainer.new()
	scroll.horizontal_scroll_mode=ScrollContainer.SCROLL_MODE_DISABLED
	panel.add_child(scroll)
	var v := VBoxContainer.new()
	v.size_flags_horizontal=Control.SIZE_EXPAND_FILL
	v.add_theme_constant_override("separation",12)
	scroll.add_child(v)
	v.add_child(_label(title_,18,Color("96dbd8")))
	v.add_child(HSeparator.new())
	return v

func _ready() -> void:
	var style := StyleBoxFlat.new()
	style.bg_color=Color(0.035,0.07,0.12,0.87)
	style.border_color=Color("548b94")
	style.set_border_width_all(1)
	style.set_content_margin_all(18)
	add_theme_stylebox_override("panel",style)
	set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	offset_left=24;offset_right=-24;offset_top=24;offset_bottom=-24
	var root := VBoxContainer.new()
	root.add_theme_constant_override("separation",12)
	add_child(root)
	root.add_child(_label("MISSÕES  /  DIÁRIO DE AVENTURA",26,Color("d6f6ef")))
	var cols := HBoxContainer.new()
	cols.size_flags_vertical=Control.SIZE_EXPAND_FILL
	cols.add_theme_constant_override("separation",10)
	root.add_child(cols)
	var left := _column(cols,"MISSÕES PRINCIPAIS")
	chapter=_label("",20,Color("e0faf6"));left.add_child(chapter)
	left.add_child(_label("Em andamento",15,Color("8edaca")))
	left.add_child(HSeparator.new())
	left.add_child(_label("SECUNDÁRIAS",18,Color("96dbd8")))
	left.add_child(_label("Nenhuma cadastrada",15,Color("b1c1ce")))
	left.add_child(HSeparator.new())
	left.add_child(_label("CONCLUÍDAS",18,Color("96dbd8")))
	left.add_child(_label("Sem etapas verificadas",15,Color("b1c1ce")))
	var center := _column(cols,"OBJETIVO ATUAL")
	objective=_label("",20,Color("f4e6b7"));center.add_child(objective)
	tip_button=Button.new();tip_button.text="Ver dica adicional";center.add_child(tip_button)
	tip_button.pressed.connect(toggle_hint)
	tip=_label("",17,Color("d7e7eb"));center.add_child(tip)
	var right := _column(cols,"DIÁRIO DE AVENTURA")
	summary=_label("",18,Color("d7e7eb"));right.add_child(summary)
	back=Button.new();back.text="Voltar ao menu Y";back.pressed.connect(func(): voltar.emit());root.add_child(back)
	root.add_child(_label("A  Dica  ·  B  Voltar  ·  Mouse / teclado / controle",14,Color("b1c1ce")))
	hide()

func toggle_hint() -> void:
	if hint.is_empty(): return
	tip.visible=not tip.visible
	tip_button.text="Ocultar dica" if tip.visible else "Ver dica adicional"

func show_packet(p: PackedByteArray) -> void:
	chapter.text="Aventura atual"
	objective.text="Objetivo ainda não verificado para esta etapa."
	summary.text="Não há orientação validada para o ponto atual. Nenhuma etapa futura será revelada."
	hint=""
	if p.size()==624 and p.slice(0,4).get_string_from_ascii()=="TJR2" and p.decode_u32(4)<512 and p.decode_u32(8)<256 and p.decode_u32(12)==512 and p[112]==p.decode_u32(8):
		var title_ := p.slice(16,80).get_string_from_ascii().strip_edges()
		if not title_.is_empty(): chapter.text=title_
		var era := p.slice(80,112).get_string_from_ascii().strip_edges()
		if not era.is_empty(): summary.text=Lang.compose("Época (nome original): %s\n\n%s" % [era,summary.text])
		var rule := Rules.resolve(p,catalog)
		if not rule.is_empty():
			chapter.text=Lang.compose(rule["title"])
			objective.text=Lang.compose(rule["objective"])
			summary.text=Lang.compose(rule["summary"])
			hint=Lang.compose(rule["hint"])
	tip.text=hint;tip.hide();tip_button.disabled=hint.is_empty();tip_button.text="Ver dica adicional"
	show();back.grab_focus()
