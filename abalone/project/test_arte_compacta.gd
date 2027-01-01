extends SceneTree
# docs/PACOTE_COMPACTO.md: os validadores aceitam a arte em .webp e os golpes em .mp3, citados nos textos como .png e .wav.
# Uso: [TRS_ARTE=CÓPIA_DOS_MÓDULOS] godot --headless --path COPIA_DO_PROJETO -s res://test_arte_compacta.gd
# TRS_ARTE: pasta em /tmp com dobra_viva/, sprites_hd/ e golpes_novos/; o teste esconde um arquivo de cada e põe de volta.
const Mods = preload("res://mods.gd")
var falhas := 0
func ck(ok: bool, o: String):
	print(("ok   " if ok else "FALHOU ")+o)
	if not ok: falhas += 1
func _init():
	var nomes := {"x.webp":1, "y.png":1, "y.webp":1, "s.mp3":1}
	var tem := func(n): return nomes.has(n)
	ck(Mods.arquivo_irmao("x.png",tem) == "x.webp" and Mods.arquivo_irmao("s.wav",tem) == "s.mp3","sem .png/.wav vale .webp/.mp3")
	ck(Mods.arquivo_irmao("y.png",tem) == "y.png" and Mods.arquivo_irmao("nada.png",tem) == "nada.png","havendo .png vale ele; sem nenhum, o pedido")
	ck(not Mods.audio_mp3_cabecalho("lixo".repeat(99).to_ascii_buffer()),"MP3 falso: recusado")
	ck(not Mods.personagens_hd_png("RIFFxxxxWAVE".repeat(9).to_ascii_buffer()),"WebP falso: recusado")
	ck(mapa_com(64) == "","mapa do mundo com 64 regiões, 4 minimapas e nuvens: aceito")
	ck(mapa_com(76) == "mapa/mapa.txt","mapa do mundo com linhas demais: recusado")
	var raiz := OS.get_environment("TRS_ARTE")
	if raiz.begins_with("/tmp/"):
		um(raiz,"dobra_viva","/mundo_25d/mapa/",".webp",func(s): return Mods.mundo_25d_instalado(raiz,s) != "","Dobra Viva")
		um(raiz,"dobra_viva","/mundo_25d/salas/",".webp",func(s): return Mods.mundo_25d_instalado(raiz,s) != "","Dobra Viva, salas")
		um(raiz,"sprites_hd","/personagens_hd/",".webp",func(s): return Mods.personagens_hd_instalados(raiz,s) != "","Sprites em HD")
		um(raiz,"golpes_novos","/audio/",".mp3",func(s): return Mods.audio_instalado(raiz,s),"golpes")
	quit(1 if falhas else 0)
func um(raiz: String, id: String, pasta: String, fim: String, vale: Callable, nome: String):
	var m = JSON.parse_string(FileAccess.get_file_as_string(raiz.path_join(id+"/mod.json")))
	var sel: String = id+"="+m["options"][1]["id"]
	ck(vale.call(sel),nome+": aceito")
	for f in DirAccess.get_files_at(raiz.path_join(id+pasta)):
		if f.ends_with(fim) and not f.begins_with("viagem") and not f.begins_with("portal"):
			var c := raiz.path_join(id+pasta+f)
			DirAccess.rename_absolute(c,c+".fora")
			ck(not vale.call(sel),nome+" sem "+f+": recusado")
			DirAccess.rename_absolute(c+".fora",c)
			return
	ck(false,nome+": nenhum arquivo "+fim)
# Uma pasta inventada do Dobra Viva, com n regiões no mapa do mundo.
func mapa_com(n: int) -> String:
	var png := PackedByteArray([137,80,78,71,13,10,26,10])
	png.resize(80)
	var mapa := "mini a.png\n".repeat(4)+"nuvens a.png a395845f\n"+"regiao F1 0 0 a.png a.png a.txt a.png\n".repeat(n)
	var textos := {"salas/cenario.txt":"area 1 0 0 a.txt a.png\nrelevo a.png relevo_a.txt\n","mapa/mapa.txt":mapa,"personagens_mapa/mundo.txt":"escala 4\nfolha a.png\ncelula 1 1 1 1\n"}
	return Mods.mundo_25d_problema(func(c): return textos[c].to_ascii_buffer() if textos.has(c) else png if c.ends_with(".png") else "marcas 1 1\n0123456789abcdef\n".to_ascii_buffer())
