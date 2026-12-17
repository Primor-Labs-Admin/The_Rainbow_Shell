extends Node
# Optional, read-only update discovery. No credentials, local paths or game
# information are sent. The player must explicitly open the download link.
signal changed
const API := "https://api.github.com/repos/Primor-Labs-Admin/The_Rainbow_Shell/releases/latest"
const DOWNLOAD := "https://github.com/Primor-Labs-Admin/The_Rainbow_Shell/releases/download/"
const LINUX_ASSET := "TheRainbowShell-Linux-x86_64.tar.gz"
const WINDOWS_ASSET := "TheRainbowShell-Windows-x86_64.zip"
const MAX_BODY := 262144
var installed := ""
var latest := ""
var download_url := ""
var state := "idle"
var _http: HTTPRequest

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

static func inspect_release(payload: Variant, current: String, platform: String) -> Dictionary:
	var none := {"state":"unavailable","latest":"","url":""}
	if not payload is Dictionary or version_parts(current).size()!=3: return none
	if payload.get("draft",true)!=false or payload.get("prerelease",true)!=false: return none
	var tag: Variant = payload.get("tag_name")
	if not tag is String or not tag.begins_with("v"): return none
	var remote := version_parts(tag)
	if remote.size()!=3: return none
	var version := "%d.%d.%d" % remote
	if not newer(remote,version_parts(current)):
		return {"state":"current","latest":version,"url":""}
	var asset := LINUX_ASSET if platform=="Linux" else WINDOWS_ASSET if platform=="Windows" else ""
	var assets: Variant = payload.get("assets")
	if asset.is_empty() or not assets is Array: return none
	for item in assets:
		if item is Dictionary and item.get("name")==asset and item.get("state")=="uploaded":
			# Never trust a URL provided by a network response. The tag grammar
			# and exact asset name are validated above; construct the HTTPS URL.
			return {"state":"available","latest":version,"url":DOWNLOAD+tag+"/"+asset}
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
	var answer := {"state":"unavailable","latest":"","url":""}
	if result==HTTPRequest.RESULT_SUCCESS and response_code==200 and body.size()<=MAX_BODY:
		answer=inspect_release(JSON.parse_string(body.get_string_from_utf8()),installed,OS.get_name())
	state=answer["state"]
	# A transient failure does not erase a previously verified link in this
	# session. No stale result is persisted or used to block gameplay.
	if state=="available" or state=="current":
		latest=answer["latest"]
		download_url=answer["url"]
	changed.emit()
