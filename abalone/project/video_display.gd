extends RefCounted
## ABALONE-UI-03: host display only, independent of native scene geometry.
const FILE := "video.json"
const FILE_ANTIGO := "video-time-egg.json"   # nome até 11/12/2026; só lido
const MODES := ["fullscreen","borderless","window"]
const MODE_LABELS := {"fullscreen":"Tela cheia","borderless":"Janela sem bordas","window":"Janela"}
const RATIOS := ["auto","4:3","16:9","16:10","21:9"]
const RATIO_VALUES := {"4:3":4.0/3.0,"16:9":16.0/9.0,"16:10":16.0/10.0,"21:9":21.0/9.0}
# Limite de imagens. O valor guardado é quantas o motor pula entre duas (CT_PULAR_QUADROS): a velocidade do jogo e o som não mudam.
const PULAR := ["auto","0","1","2","3"]
const PULAR_LABELS := {"auto":"Automático","0":"60","1":"30","2":"20","3":"15"}
# Redesenhos da janela por segundo: o dobro das 60 do motor, porque os dois relógios não batem juntos e, no mesmo ritmo, uma
# imagem ou outra se perderia. De 30 para baixo, 60 já é o dobro.
static func janela_max(pular: String) -> int: return 60 if pular in ["1","2","3"] else 120
static func defaults() -> Dictionary:
	return {"versao":1,"mode":"fullscreen","ratio":"auto","vsync":true,"pular":"auto"}
static func valid(v: Variant) -> bool:
	return v is Dictionary and v.get("versao")==1 and MODES.has(v.get("mode")) and RATIOS.has(v.get("ratio")) and v.get("vsync") is bool and PULAR.has(v.get("pular","auto"))
static func window_mode(mode: String) -> Window.Mode:
	match mode:
		"fullscreen": return Window.MODE_EXCLUSIVE_FULLSCREEN
		"borderless": return Window.MODE_FULLSCREEN
		_: return Window.MODE_WINDOWED
static func aperture(area: Vector2, ratio: String) -> Rect2:
	if area.x<=0 or area.y<=0: return Rect2()
	if not RATIO_VALUES.has(ratio): return Rect2(Vector2.ZERO,area)
	var r: float=RATIO_VALUES[ratio]
	var fitted:=Vector2(minf(area.x,area.y*r),minf(area.y,area.x/r))
	return Rect2((area-fitted)*0.5,fitted)
# Native standalone fallback: reuse the existing SDL settings without touching other sections.
static func native_ini(text: String, v: Dictionary) -> String:
	var out:=PackedStringArray()
	var section:=""
	var inserted:=false
	var lines:=PackedStringArray(["fullscreen=%d" % int(v.mode!="window"),"vsync=%d" % int(v.vsync)])
	for raw in text.split("\n"):
		var line:=raw.strip_edges()
		if line.begins_with("["):
			section=line.trim_prefix("[").get_slice("]",0).strip_edges()
			out.append(raw)
			if section=="video" and not inserted:
				out.append_array(lines);inserted=true
			continue
		if section=="video" and line.contains("=") and line.get_slice("=",0).strip_edges() in ["fullscreen","vsync"]: continue
		out.append(raw)
	if not inserted:
		out.append("[video]");out.append_array(lines)
	return "\n".join(out).strip_edges(false,true)+"\n"
