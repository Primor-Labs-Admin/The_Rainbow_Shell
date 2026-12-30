extends Node
# Optional, read-only update discovery + user-confirmed in-app download.
# No credentials, local paths or game information are sent.
signal changed
signal download_changed
const API := "https://api.github.com/repos/Primor-Labs-Admin/The_Rainbow_Shell/releases/latest"
const DOWNLOAD := "https://github.com/Primor-Labs-Admin/The_Rainbow_Shell/releases/download/"
const LINUX_ASSET := "TheRainbowShell-Linux-x86_64.tar.gz"
const WINDOWS_ASSET := "TheRainbowShell-Windows-x86_64.zip"
const MAX_BODY := 262144
const MAX_NOTES := 3000
var installed := ""
var latest := ""
var release_name := ""
var notes := ""
var asset_name := ""
var asset_size := 0
var download_url := ""
var state := "idle"
var download_state := "idle"   # idle, downloading, done, error, cancelled
var downloaded_path := ""
var download_error := ""
var _http: HTTPRequest
var _dl: HTTPRequest

static func _digits(s: String) -> bool:
	if s.is_empty() or s.length()>6: return false
	for i in s.length():
		if s.unicode_at(i)<48 or s.unicode_at(i)>57: return false
	return true

static func version_parts(raw: String) -> Array[int]:
	var s := raw.trim_prefix("v")
	var parts := s.split(".")
	# Historical tags v1.08 / v1.09 mean 1.0.8 / 1.0.9.
	# New releases should use unambiguous vMAJOR.MINOR.PATCH.
	if parts.size()==2 and parts[1].length()==2:
		parts = PackedStringArray([parts[0],parts[1].substr(0,1),parts[1].substr(1,1)])
	var out: Array[int] = []
	if parts.size()!=3: return out
	for p in parts:
		if not _digits(p) or (p.length()>1 and p.begins_with("0")): return []
		out.append(int(p))
	return out

static func newer(a: Array[int], b: Array[int]) -> bool:
	if a.size()!=3 or b.size()!=3: return false
	for i in 3:
		if a[i]!=b[i]: return a[i]>b[i]
	return false

static func version_from_text(text: String) -> String:
	const PREFIX := "The Rainbow Shell "
	var first := text.get_slice("\n",0)
	if not first.begins_with(PREFIX): return ""
	var v := first.substr(PREFIX.length()).get_slice(" ",0)
	return v if version_parts(v).size()==3 else ""

static func read_installed_version(path: String) -> String:
	var f := FileAccess.open(path,FileAccess.READ)
	if f==null or f.get_length()>65536: return ""
	return version_from_text(f.get_line())

static func clean_notes(raw: Variant) -> String:
	if not raw is String: return ""
	var s := String(raw).replace("\r\n","\n").replace("\r","\n").strip_edges()
	var lines: Array[String] = []
	for raw_line in s.split("\n"):
		var l := raw_line.strip_edges()
		if l.begins_with("### "): l = l.substr(4).strip_edges()
		elif l.begins_with("## "): l = l.substr(3).strip_edges()
		elif l.begins_with("# "): l = l.substr(2).strip_edges()
		elif l.begins_with("- ") or l.begins_with("* "): l = "• " + l.substr(2).strip_edges()
		l = l.replace("**","").replace("__","")
		lines.append(l)
	var out := "\n".join(lines).strip_edges()
	if out.length() > MAX_NOTES:
		out = out.substr(0, MAX_NOTES).strip_edges() + "\n…"
	return out

static func inspect_release(payload: Variant, current: String, platform: String) -> Dictionary:
	var none := {"state":"unavailable","latest":"","url":"","name":"","notes":"","asset":"","size":0}
	if not payload is Dictionary or version_parts(current).size()!=3: return none
	if payload.get("draft",true)!=false or payload.get("prerelease",true)!=false: return none
	var tag: Variant = payload.get("tag_name")
	if not tag is String or not tag.begins_with("v"): return none
	var remote := version_parts(tag)
	if remote.size()!=3: return none
	var version := "%d.%d.%d" % remote
	var rname := String(payload.get("name","")).strip_edges() if payload.get("name") is String else ""
	var rnotes := clean_notes(payload.get("body",""))
	if not newer(remote,version_parts(current)):
		return {"state":"current","latest":version,"url":"","name":rname,"notes":rnotes,"asset":"","size":0}
	var asset := LINUX_ASSET if platform=="Linux" else WINDOWS_ASSET if platform=="Windows" else ""
	var assets: Variant = payload.get("assets")
	if asset.is_empty() or not assets is Array: return none
	for item in assets:
		if item is Dictionary and item.get("name")==asset and item.get("state")=="uploaded":
			# Never trust a URL provided by a network response. The tag grammar
			# and exact asset name are validated above; construct the HTTPS URL.
			var sz := int(item.get("size",0)) if (item.get("size") is int or item.get("size") is float) else 0
			return {"state":"available","latest":version,"url":DOWNLOAD+tag+"/"+asset,"name":rname,"notes":rnotes,"asset":asset,"size":maxi(sz,0)}
	return none

func check() -> void:
	if state=="checking": return
	if installed.is_empty() or OS.get_name() not in ["Linux","Windows"] or DisplayServer.get_name()=="headless":
		state="unavailable"
		changed.emit()
		return
	if _http==null:
		_http=HTTPRequest.new()
		_http.use_threads=true
		_http.timeout=5.0
		_http.body_size_limit=MAX_BODY
		_http.max_redirects=0
		add_child(_http)
		_http.request_completed.connect(_completed)
	state="checking"
	changed.emit()
	var err := _http.request(API,["Accept: application/vnd.github+json","User-Agent: The-Rainbow-Shell-Launcher","X-GitHub-Api-Version: 2022-11-28"])
	if err!=OK:
		state="unavailable"
		changed.emit()

func _completed(result: int, response_code: int, _headers: PackedStringArray, body: PackedByteArray) -> void:
	var answer := {"state":"unavailable","latest":"","url":"","name":"","notes":"","asset":"","size":0}
	if result==HTTPRequest.RESULT_SUCCESS and response_code==200 and body.size()<=MAX_BODY:
		answer=inspect_release(JSON.parse_string(body.get_string_from_utf8()),installed,OS.get_name())
	state=answer["state"]
	# A transient failure does not erase a previously verified link in this
	# session. No stale result is persisted or used to block gameplay.
	if state=="available" or state=="current":
		latest=answer["latest"]
		download_url=answer["url"]
		release_name=answer["name"]
		notes=answer["notes"]
		asset_name=answer["asset"]
		asset_size=answer["size"]
	changed.emit()

func default_download_dir() -> String:
	var dl := OS.get_system_dir(OS.SYSTEM_DIR_DOWNLOADS)
	if not dl.is_empty() and DirAccess.dir_exists_absolute(dl):
		return dl
	return ProjectSettings.globalize_path("res://").path_join("../..").simplify_path()

func download_progress() -> Array[int]:
	if _dl == null or download_state != "downloading":
		return [asset_size if download_state == "done" else 0, asset_size]
	var got := _dl.get_downloaded_bytes()
	var total := _dl.get_body_size()
	if total <= 0: total = asset_size
	return [got, total]

func start_download(dest_dir: String = "") -> bool:
	if download_state == "downloading" or download_url.is_empty() or asset_name.is_empty():
		return false
	var dir := dest_dir if not dest_dir.is_empty() else default_download_dir()
	DirAccess.make_dir_recursive_absolute(dir)
	var stem := asset_name.replace(".tar.gz","").replace(".zip","")
	var ext := ".tar.gz" if asset_name.ends_with(".tar.gz") else ".zip"
	var fname := "%s-v%s%s" % [stem, latest, ext]
	var target := dir.path_join(fname)
	var part := target + ".part"
	if FileAccess.file_exists(part):
		DirAccess.remove_absolute(part)
	if _dl == null:
		_dl = HTTPRequest.new()
		_dl.use_threads = true
		_dl.timeout = 0.0
		_dl.max_redirects = 5
		_dl.body_size_limit = -1
		add_child(_dl)
		_dl.request_completed.connect(_download_completed)
	_dl.download_file = part
	downloaded_path = target
	download_error = ""
	download_state = "downloading"
	download_changed.emit()
	var err := _dl.request(download_url, ["User-Agent: The-Rainbow-Shell-Launcher"])
	if err != OK:
		download_state = "error"
		download_error = "Não foi possível iniciar o download."
		download_changed.emit()
		return false
	return true

func cancel_download() -> void:
	if download_state != "downloading" or _dl == null:
		return
	_dl.cancel_request()
	var part := downloaded_path + ".part"
	if FileAccess.file_exists(part):
		DirAccess.remove_absolute(part)
	download_state = "cancelled"
	download_error = ""
	download_changed.emit()

func _download_completed(result: int, response_code: int, _headers: PackedStringArray, _body: PackedByteArray) -> void:
	if download_state != "downloading":
		return
	var part := downloaded_path + ".part"
	if result == HTTPRequest.RESULT_SUCCESS and response_code == 200 and FileAccess.file_exists(part):
		if FileAccess.file_exists(downloaded_path):
			DirAccess.remove_absolute(downloaded_path)
		if DirAccess.rename_absolute(part, downloaded_path) == OK:
			download_state = "done"
			download_error = ""
		else:
			download_state = "error"
			download_error = "Arquivo baixado, mas não foi possível salvar no destino."
	else:
		if FileAccess.file_exists(part):
			DirAccess.remove_absolute(part)
		download_state = "error"
		download_error = "Falha no download (HTTP %d)." % response_code if response_code > 0 else "Falha na conexão durante o download."
	download_changed.emit()
