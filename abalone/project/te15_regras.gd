extends RefCounted
## Declarative, bounded catalogue; no arbitrary scripts and no cache of progress.
static func resolve(packet: PackedByteArray, catalog: Variant) -> Dictionary:
	if packet.size()!=624 or packet.slice(0,4).get_string_from_ascii()!="TJR2" or packet.decode_u32(4)>=512 or packet.decode_u32(8)>=256 or packet.decode_u32(12)!=512 or packet[112]!=packet.decode_u32(8):
		return {}
	if not catalog is Dictionary or catalog.get("format")!="trs-journal/1" or not catalog.get("rules") is Array or catalog["rules"].size()>1024:
		return {}
	var loc := packet.decode_u32(4)
	var story := packet.decode_u32(8)
	var found := {}
	for rule in catalog["rules"]:
		if not rule is Dictionary or not rule.get("locations") is Array or not rule.get("story") is float and not rule.get("story") is int:
			continue
		if float(rule["story"])!=float(story):
			continue
		var at_location := false
		for place in rule["locations"]:
			if (place is int or place is float) and float(place)==float(loc): at_location=true
		if not at_location: continue
		if rule.has("flag"):
			var f: Variant=rule["flag"]
			if not f is Dictionary or not f.has("index") or not f.has("mask") or not f.has("value"):
				continue
			var i := int(f["index"]);var mask := int(f["mask"]);var value := int(f["value"])
			if i<0 or i>=512 or mask<1 or mask>255 or value<0 or value>255 or (value&mask)!=value or (packet[112+i]&mask)!=value:
				continue
		var valid := true
		for key in ["id","title","objective","summary","hint"]:
			if not rule.get(key) is String or String(rule[key]).is_empty() or String(rule[key]).length()>800: valid=false
		if not valid: continue
		if not found.is_empty(): return {} # ambiguous = no guidance
		found=rule
	return found
