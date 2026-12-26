extends AudioStreamPlayer
# Maré de Cristal — original procedural PCM, 16 s, mono, no third-party samples.
# Explicit WAV parsing for our fixed canonical file avoids imported-resource
# dependencies in source-based Linux/Windows packages and headless tests.
const TRACK := "res://audio/abalone_menu.wav"
# Time Egg: 80 s, stereo, rendered by tools/timeegg_musica.py (procedural, no samples).
const TRACK_EGG := "res://audio/timeegg_menu.ogg"
const RATE := 22050
const FRAMES := 352800
var attempted := false
var tema_visual := "abalone"
var _madre_stream: AudioStreamWAV
var _abalone_stream: AudioStreamWAV
var _egg_stream: AudioStreamOggVorbis

func _ready() -> void:
	volume_db = -12.0

static func make_stream() -> AudioStreamWAV:
	var raw := FileAccess.get_file_as_bytes(TRACK)
	if raw.size() != 44 + FRAMES * 2:
		return null
	if raw.slice(0,4).get_string_from_ascii() != "RIFF" or raw.slice(8,16).get_string_from_ascii() != "WAVEfmt " or raw.slice(36,40).get_string_from_ascii() != "data":
		return null
	if raw.decode_u32(4) != raw.size()-8 or raw.decode_u32(16) != 16 or raw.decode_u16(20) != 1 or raw.decode_u16(22) != 1:
		return null
	if raw.decode_u32(24) != RATE or raw.decode_u16(34) != 16 or raw.decode_u32(40) != FRAMES * 2:
		return null
	var song := AudioStreamWAV.new()
	song.format = AudioStreamWAV.FORMAT_16_BITS
	song.mix_rate = RATE
	song.stereo = false
	song.data = raw.slice(44)
	song.loop_begin = 0
	song.loop_end = FRAMES
	song.loop_mode = AudioStreamWAV.LOOP_FORWARD
	return song

static func make_madre_stream() -> AudioStreamWAV:
	# Eight seconds, integer cycles for seamless loop, soft arpeggios, no samples.
	var n := RATE*8
	var pcm := PackedByteArray()
	pcm.resize(n*2)
	var notes := [261.6256,329.6276,392.0,493.8833,440.0,392.0,329.6276,293.6648]
	for j in n:
		var x := float(j)/RATE
		var beat := int(x)%8
		var local := fmod(x,1.0)
		var hz: float = notes[beat]
		var env := pow(sin(PI*local),2.0)
		var tone := (sin(TAU*hz*local)+0.21*sin(TAU*hz*2.0*local))*env*0.22
		var pad := 0.07*sin(TAU*130.75*x)+0.035*sin(TAU*196.0*x)
		pcm.encode_s16(j*2,roundi(clampf(tone+pad,-1.0,1.0)*32767.0))
	var song := AudioStreamWAV.new()
	song.format = AudioStreamWAV.FORMAT_16_BITS
	song.mix_rate = RATE
	song.data = pcm
	song.loop_begin = 0
	song.loop_end = n
	song.loop_mode = AudioStreamWAV.LOOP_FORWARD
	return song

static func make_egg_stream() -> AudioStreamOggVorbis:
	# Raw bytes, like the WAV above: works without the editor's imported resource.
	var raw := FileAccess.get_file_as_bytes(TRACK_EGG)
	if raw.size() < 4 or raw.slice(0,4).get_string_from_ascii() != "OggS":
		return null
	var song := AudioStreamOggVorbis.load_from_buffer(raw)
	if song != null: song.loop = true
	return song

static func faixa_do_tema(id: String) -> String:
	return id if id in ["madreperola","timeegg"] else "abalone"

func aplicar_tema(id: String) -> void:
	var target := faixa_do_tema(id)
	if target == tema_visual:
		return
	if playing: stop()
	tema_visual = target
	stream = null
	attempted = false

func sync(wanted: bool) -> void:
	if not wanted:
		if playing: stop()
		return
	if not attempted:
		attempted = true
		if tema_visual=="madreperola":
			if _madre_stream == null: _madre_stream = make_madre_stream()
			stream = _madre_stream
		elif tema_visual=="timeegg":
			if _egg_stream == null: _egg_stream = make_egg_stream()
			stream = _egg_stream
		else:
			if _abalone_stream == null: _abalone_stream = make_stream()
			stream = _abalone_stream
		if stream == null:
			push_warning("Menu soundtrack missing or invalid; continuing without music.")
	if stream != null and not playing:
		play()
