extends Control
## Presentation-only view of the native battle state; never drives combat logic.
const Madre = preload("res://madreperola/design.gd")
const Menu = preload("res://menu.gd")
const Temas = preload("res://temas.gd")
const Egg = preload("res://timeegg/janela.gd")
var D: GDScript = Madre
var tema_visual := "abalone"
const BG := Color(0.035,0.075,0.12,0.86)
const CYAN := Color("7ce2df")
const PURPLE := Color("c4a0e7")
const TXT := Color("edf8f7")
const DIM := Color("aac5d4")
const CMDS := ["Ataque", "Técnica", "Item"]
const HELP := ["Ataque com a arma equipada.","Escolha uma técnica disponível.","Utilize um item do inventário."]
var packet := PackedByteArray()
func _ready() -> void:
	mouse_filter=Control.MOUSE_FILTER_IGNORE
	set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	hide()
var egg := false
func aplicar_tema(id: String) -> void:
	var target := Temas.no_jogo(id)
	var novo_egg := id == "timeegg"
	if target != tema_visual or novo_egg != egg:
		tema_visual = target
		egg = novo_egg
		D = Temas.design(target)
		queue_redraw()

func cor_tema(c: Color) -> Color:
	if egg: return {TXT:Menu.EGG_TEXTO, DIM:Menu.EGG_AZUL, CYAN:Menu.EGG_AMBAR, PURPLE:Menu.EGG_CEU}.get(c,c)
	if tema_visual == "rebirth": return {TXT:D.PEARL, DIM:D.SILVER, CYAN:D.GOLD, PURPLE:D.VIOLET}.get(c,c)
	if tema_visual != "madreperola": return c
	var colors := {TXT:Menu.CL_TEXTO, DIM:Menu.CL_SUAVE, CYAN:Menu.CL_TITULO, PURPLE:Menu.CL_CEU}
	return colors.get(c,c)

func set_packet(p: PackedByteArray) -> void:
	if p.size()!=104 or p.slice(0,4).get_string_from_ascii()!="TBH1" or (p[4]>2 and p[4]!=255) or (p[4]<3 and p[5]>2):
		hide();packet=PackedByteArray();return
	if p!=packet:
		packet=p;queue_redraw()
	show()
## 23/12: `ate` = a largura (em unidades de 1280x720) que a linha não pode passar; a letra encolhe (até 60%) para caber na janela.
func label_at(t: String, x: float, y: float, f: int, c: Color=TXT, ate: float=0.0) -> void:
	var fonte := ThemeDB.fallback_font
	if ate > 0.0:
		var w := fonte.get_string_size(t,HORIZONTAL_ALIGNMENT_LEFT,-1,f).x
		if w > ate: f = maxi(int(floorf(float(f)*maxf(ate/w,0.6))),8)
	draw_string(fonte,Vector2(x,y),t,HORIZONTAL_ALIGNMENT_LEFT,-1,f,cor_tema(c))
func panel_at(r: Rect2, accent: Color) -> void:
	if tema_visual == "rebirth":
		var edge: Color = D.GOLD if accent == CYAN else D.BRONZE
		var st: StyleBoxFlat = D.box_style(Color(D.OBSIDIAN,BG.a),edge,1,true)
		st.draw(get_canvas_item(),r)
		D.draw_frame(self,r,true)
	elif tema_visual == "madreperola":
		var st := Madre.box_style(Color(Menu.CL_FUNDO,0.94),Color(Menu.CL_BRONZE,0.95),1,true)
		st.draw(get_canvas_item(),r)
		draw_rect(r.grow(-4),Color(Menu.CL_BRONZE,0.40),false,1.0)
		return
	var x:=r.position.x;var y:=r.position.y;var w:=r.size.x;var h:=r.size.y
	if egg:
		Egg.painel(self,r,2 if accent==CYAN else 0,1.0,720.0/224.0)
		return
	var points:=PackedVector2Array([Vector2(x+10,y),Vector2(x+w-10,y),Vector2(x+w,y+10),Vector2(x+w,y+h-10),Vector2(x+w-10,y+h),Vector2(x+10,y+h),Vector2(x,y+h-10),Vector2(x,y+10)])
	draw_colored_polygon(points,BG)
	for i in points.size():
		var c:=accent.lerp(PURPLE,float(i)/7.0)
		draw_line(points[i],points[(i+1)%points.size()],Color(c,0.7),1.5,true)
	draw_line(Vector2(x,y+11),Vector2(x,y+h-11),accent,3.0,true)
func gauge(x: float,y: float,w: float,v: float,c: Color) -> void:
	if egg:
		Egg.barra(self,Rect2(x,y,w,5),0 if c==CYAN else (1 if c==PURPLE else 2),clampf(v,0.0,1.0))
		return
	if tema_visual == "rebirth":
		var fill: Color = D.JADE if c == CYAN else (D.VIOLET if c == PURPLE else (D.GOLD if v >= 1.0 else D.SILVER))
		if c == CYAN and v < 0.25: fill = D.WARNING
		draw_rect(Rect2(x,y,w,5),D.ABYSS)
	elif tema_visual == "madreperola":
		var fill := Madre.JADE if c == CYAN else (Madre.VIOLET if c == PURPLE else (Menu.CL_TITULO if v >= 1.0 else Menu.CL_SUAVE))
		if c == CYAN and v < 0.25: fill = Madre.WARNING
		draw_rect(Rect2(x,y,w,5),Color(Menu.CL_BRONZE,0.22))
		draw_rect(Rect2(x,y,w*clampf(v,0,1),5),fill)
		return
	draw_rect(Rect2(x,y,w,5),Color(0.37,0.48,0.56,0.36))
	draw_rect(Rect2(x,y,w*clampf(v,0,1),5),c)
func _draw() -> void:
	if packet.size()!=104: return
	var scale_ui := minf(size.x/1280.0,size.y/720.0)
	if scale_ui<=0: return
	draw_set_transform((size-Vector2(1280,720)*scale_ui)/2,0,Vector2.ONE*scale_ui)
	var actor := int(packet[4]);var row := int(packet[5]);var offset := 0
	label_at("COMBATE",30,46,20,CYAN)
	for i in range(3):
		var k:=8+i*18
		if packet[k]!=1: continue
		var y:=28+offset*112;offset+=1
		var accent:=CYAN if actor==i else PURPLE
		panel_at(Rect2(912,y,338,102),accent)
		var nm:=packet.slice(k+12,k+18).get_string_from_ascii().strip_edges()
		if nm.is_empty(): nm="Personagem %d" % (i+1)
		label_at(nm,930,y+26,24,TXT,220.0)
		var hp:=packet.decode_u16(k+2);var mhp:=packet.decode_u16(k+4)
		var mp:=packet.decode_u16(k+6);var mmp:=packet.decode_u16(k+8)
		label_at("HP  %d / %d" % [hp,mhp],930,y+48,16,TXT,130.0)
		gauge(1068,y+43,162,float(hp)/maxi(1,mhp),CYAN)
		label_at("MP  %d / %d" % [mp,mmp],930,y+69,16,TXT,130.0)
		gauge(1068,y+64,162,float(mp)/maxi(1,mmp),PURPLE)
		label_at("ATB",930,y+89,14,DIM)
		var remaining:=int(packet[k+10]);var maximum:=int(packet[k+11])
		if maximum>0: gauge(1068,y+84,162,1.0-float(remaining)/maximum,Color("78bfee"))
		if actor==i: label_at("PRONTO",1160,y+25,12,CYAN)
	var foes: Array[String]=[]
	for i in range(3):
		var k:=64+i*13
		if packet[k]>0:
			var nm:=packet.slice(k+1,k+13).get_string_from_ascii().strip_edges()
			if nm.is_empty(): nm="Inimigo"
			foes.append("%s × %d" % [nm,packet[k]])
	if not foes.is_empty():
		var ey:=660-foes.size()*24
		panel_at(Rect2(932,ey,318,foes.size()*24+38),PURPLE)
		label_at("INIMIGOS",950,ey+23,14,PURPLE)
		for i in foes.size():label_at(foes[i],950,ey+46+i*24,18,TXT,280.0)
	if actor<3:
		panel_at(Rect2(30,526,268,162),CYAN)
		label_at("COMANDOS",49,550,15,CYAN)
		for i in range(3):
			var y:=560+i*40
			if i==row and egg: Egg.painel(self,Rect2(40,y,248,37),4,1.0,720.0/224.0)
			elif i==row: draw_rect(Rect2(40,y,248,37),Color(D.ABYSS,0.95) if tema_visual=="rebirth" else (Color("ead9b0",0.96) if tema_visual=="madreperola" else Color(0.13,0.43,0.55,0.8)))
			label_at(("›  " if i==row else "    ")+tr(CMDS[i]),53,y+26,23,TXT,225.0)
		panel_at(Rect2(314,630,592,58),PURPLE)
		label_at(tr(HELP[row]),332,665,19,TXT,556.0)
