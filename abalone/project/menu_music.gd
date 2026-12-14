extends AudioStreamPlayer
# Maré de Cristal — original procedural PCM, 16 s, mono, no third-party samples.
# Explicit WAV parsing for our fixed canonical file avoids imported-resource
# dependencies in source-based Linux/Windows packages and headless tests.
const TRACK := "res://audio/abalone_menu.wav"
const RATE := 22050
const FRAMES := 352800
var attempted := false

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

func sync(wanted: bool) -> void:
	if not wanted:
		if playing: stop()
		return
	if not attempted:
		attempted = true
		stream = make_stream()
		if stream == null:
			push_warning("Abalone menu soundtrack missing or invalid; continuing without music.")
	if stream != null and not playing:
		play()
