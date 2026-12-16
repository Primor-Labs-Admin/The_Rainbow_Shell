extends SceneTree
const DS=preload("res://madreperola/design.gd")
const Music=preload("res://menu_music.gd")
var checks:=0
var failures:=0
func _initialize() -> void:
	_run.call_deferred()
func ck(ok: bool,msg: String) -> void:
	checks+=1
	if not ok:
		failures+=1
		printerr("FAIL: "+msg)
func _run() -> void:
	var font:=DS.heading_font()
	ck(font is FontFile and font.get_font_name().contains("Crimson Pro"),"portable heading")
	for cp in [0x41,0x61,0x00E3,0x00E7,0x00C9,0x00F4,0x00FA]:
		ck(font.has_char(cp),"font glyph "+str(cp))
	ck(font==DS.heading_font(),"font cached")
	var tx:=DS.nacre_texture()
	ck(tx==DS.nacre_texture() and tx.get_size()==Vector2(128,128),"bounded cached texture")
	var im:=tx.get_image()
	var contrast_ok:=true
	for y in range(0,128,4):
		for x in range(0,128,4):
			if DS.contrast(DS.PEARL,im.get_pixel(x,y))<4.5: contrast_ok=false
	ck(contrast_ok,"sampled nacre text contrast")
	ck(im.get_pixel(0,0)!=im.get_pixel(127,127),"nonuniform material")
	ck(DS.sheen(0.25,true)==DS.sheen(0.75,true),"reduced motion stationary")
	ck(DS.sheen(0.25,false)!=DS.sheen(0.75,false),"motion phase")
	var song:=Music.make_madre_stream()
	ck(song!=null and song.mix_rate==Music.RATE and is_equal_approx(song.get_length(),8.0),"new original loop")
	ck(song.loop_mode==AudioStreamWAV.LOOP_FORWARD and song.loop_end==Music.RATE*8,"loop parameters")
	ck(song.data==Music.make_madre_stream().data,"deterministic PCM")
	var peak:=0
	for j in range(0,song.data.size(),2):
		peak=maxi(peak,absi(song.data.decode_s16(j)))
	ck(peak>1000 and peak<15000,"PCM nonempty and headroom")
	ck(absi(song.data.decode_s16(0)-song.data.decode_s16(song.data.size()-2))<1000,"loop boundary")
	var player:=Music.new()
	root.add_child(player)
	player.sync(true)
	var legacy:=player.stream
	ck(legacy!=null and is_equal_approx(legacy.get_length(),16.0),"legacy music")
	player.aplicar_tema("madreperola")
	ck(not player.playing,"theme switch stops old track")
	player.sync(false)
	ck(not player.playing and not player.attempted,"disabled remains silent")
	player.sync(true)
	var madre:=player.stream
	ck(madre!=null and is_equal_approx(madre.get_length(),8.0),"new theme stream")
	player.sync(false)
	player.aplicar_tema("abalone")
	player.sync(true)
	ck(player.stream==legacy,"legacy audio restored")
	player.aplicar_tema("madreperola")
	player.sync(true)
	ck(player.stream==madre,"new stream cached")
	player.sync(false)
	await create_timer(0.3).timeout
	player.queue_free()
	await create_timer(0.2).timeout
	print("MADRE_R07 checks=",checks," failures=",failures)
	quit(0 if failures==0 else 1)
