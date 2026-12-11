extends SceneTree
const Rules=preload("res://te15_regras.gd")
func _initialize()->void:
	var cat=JSON.parse_string(FileAccess.get_file_as_string("res://te15_catalogo.json"))
	var checks:=0
	for r in cat["rules"]:
		for loc in r["locations"]:
			var packet:=PackedByteArray();packet.resize(624);packet.fill(0)
			packet[0]=84;packet[1]=74;packet[2]=82;packet[3]=50
			packet.encode_u32(4,int(loc));packet.encode_u32(8,int(r["story"]));packet.encode_u32(12,512);packet[112]=int(r["story"])
			if r.has("flag"): packet[112+int(r["flag"]["index"])]=int(r["flag"]["value"])
			assert(Rules.resolve(packet,cat).get("id")==r["id"]);checks+=1
			packet.encode_u32(8,0);packet[112]=0
			assert(Rules.resolve(packet,cat).is_empty());checks+=1
	print("DEV056 journal: %d checks, %d rules"%[checks,cat["rules"].size()]);quit(0)
