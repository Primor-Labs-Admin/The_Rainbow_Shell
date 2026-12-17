extends SceneTree
const Updates = preload("res://release_updates.gd")
var checks := 0
var failures := 0
func ck(ok: bool, message: String) -> void:
	checks+=1
	if not ok:
		failures+=1
		push_error(message)
func _initialize() -> void:
	call_deferred("_run")
func _run() -> void:
	ck(Updates.version_parts("v1.09")==[1,0,9],"legacy tag")
	ck(Updates.version_parts("v1.0.10")==[1,0,10],"semantic tag")
	ck(Updates.newer(Updates.version_parts("v1.0.10"),Updates.version_parts("1.0.9")),"numeric comparison")
	for bad in ["v1.0.9-rc1","v1.0.9/evil","v1.0.+9","v1.0.09","v1.0.9999999",""]:
		ck(Updates.version_parts(bad).is_empty(),"reject "+bad)
	ck(Updates.version_from_text("The Rainbow Shell 1.0.9 — pacote montado em 2026-12-17")=="1.0.9","Linux metadata")
	ck(Updates.version_from_text("The Rainbow Shell 1.0.9 para Windows — pacote montado em 2026-12-17\r\n")=="1.0.9","Windows metadata")
	ck(Updates.version_from_text("unknown").is_empty(),"missing metadata")
	var release := {"tag_name":"v1.0.10","draft":false,"prerelease":false,"assets":[
		{"name":Updates.LINUX_ASSET,"state":"uploaded","browser_download_url":"https://evil.invalid"},
		{"name":Updates.WINDOWS_ASSET,"state":"uploaded"}]}
	for platform in ["Linux","Windows"]:
		var a := Updates.inspect_release(release,"1.0.9",platform)
		var expected: String = Updates.LINUX_ASSET if platform=="Linux" else Updates.WINDOWS_ASSET
		ck(a.state=="available" and a.url==Updates.DOWNLOAD+"v1.0.10/"+expected,"correct platform link")
		ck(Updates.inspect_release(release,"1.0.10",platform).state=="current","equal")
		ck(Updates.inspect_release(release,"2.0.0",platform).state=="current","no downgrade")
	for flag in ["draft","prerelease"]:
		var modified := release.duplicate(true)
		modified[flag]=true
		ck(Updates.inspect_release(modified,"1.0.9","Linux").url=="","reject "+flag)
	var missing := release.duplicate(true)
	missing.assets=[]
	ck(Updates.inspect_release(missing,"1.0.9","Linux").state=="unavailable","missing assets")
	ck(Updates.inspect_release(null,"1.0.9","Linux").url=="","invalid JSON")
	ck(Updates.inspect_release(release,"","Linux").url=="","unknown local version")
	var u := Updates.new()
	root.add_child(u)
	u.installed="1.0.9"
	u.check()
	ck(u.state=="unavailable","headless never networks")
	u._completed(HTTPRequest.RESULT_CANT_CONNECT,0,PackedStringArray(),PackedByteArray())
	ck(u.state=="unavailable" and u.download_url.is_empty(),"offline harmless")
	u._completed(HTTPRequest.RESULT_SUCCESS,403,PackedStringArray(),PackedByteArray())
	ck(u.state=="unavailable","rate limit harmless")
	u.queue_free()
	print("Update checker: %d checks, %d failures" % [checks,failures])
	quit(1 if failures else 0)
