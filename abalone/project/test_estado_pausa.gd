extends SceneTree
# 1.0.5: Salvar e Salvar e sair na pausa, e Continuar de onde parei. Sessão falsa (sem motor e sem dados do jogo):
# o teste faz o papel do motor (marcador "paused", resposta "save-result" e o arquivo ct_sram.srm.estado).
#   TRS_DADOS=/tmp/trsestado-XXXX godot --headless --path . -s res://test_estado_pausa.gd
class TestHost extends "res://launcher_nativo.gd":
	var ready_fixture := true
	var requests: Array = []
	func _check_play_ready() -> void:
		play_ready=ready_fixture
	func _play(original: bool = false, recovery: bool = false, boot_pick: String = "", boot_sha: String = "", retried_preparation: bool = false) -> void:
		requests.append([original,recovery,boot_pick,boot_sha,retried_preparation])
var checks:=0
var failures:=0
func ck(ok:bool,label:String):
	checks+=1
	if not ok: failures+=1;printerr("FAIL: "+label)
func _initialize(): call_deferred("run")
func put(path:String,b:PackedByteArray):
	var f:=FileAccess.open(path,FileAccess.WRITE);f.store_buffer(b);f.close()
func mark(dir:String,name_:String,text:String="1"):
	var f:=FileAccess.open(dir.path_join(name_),FileAccess.WRITE);f.store_string(text);f.close()
func has(dir:String,name_:String)->bool: return FileAccess.file_exists(dir.path_join(name_))
func slot0()->PackedByteArray:
	# Um slot 0 válido do jeito do jogo: assinatura E41B e soma (de zeros = 0); o resto da bateria fica 0xFF.
	var b:=PackedByteArray();b.resize(8192);b.fill(0xff)
	for i in range(0xa00): b[i]=0
	b[0x580]=0;b[0x581]=1;b[0x582]=0x80;b[0x200+0x12]=7;b[0x250+0x12]=6
	var sum:=0;var carry:=0
	for y in range(0x9fe,-1,-2):
		var v:=sum+b.decode_u16(y)+carry;carry=1 if v>65535 else 0;sum=v&65535
	b.encode_u16(0x1ff0,sum);b.encode_u16(0x1ff8,0xe41b)
	return b
func estado_motor()->PackedByteArray:
	var b:=slot0()
	for i in 4: b[0x1fe4+i]="TRSE".unicode_at(i)
	return b
func sha(b:PackedByteArray)->String:
	var h:=HashingContext.new();h.start(HashingContext.HASH_SHA256);h.update(b.slice(0,0xa00));return h.finish().hex_encode()
func choose_state(h,slot:int=1):
	if h.embed_dialog==null: return
	if slot==1: h.embed_dialog.confirmed.emit()
	else: h.embed_dialog.custom_action.emit(str(slot))
	if h.embed_dialog!=null: h.embed_dialog.confirmed.emit()

func run():
	var d:=OS.get_environment("TRS_DADOS")
	if not d.begins_with("/tmp/trsestado-") or DirAccess.dir_exists_absolute(d.path_join("saves")):quit(2);return
	var h:=TestHost.new();h.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT);root.add_child(h);await process_frame
	var folder:String=h.Converter.pasta_save(d);DirAccess.make_dir_recursive_absolute(folder)
	var base:=folder.path_join("ct_sram.srm");var arq:=folder.path_join("ct_sram.srm.estado")
	put(base,slot0())
	# ---- sem estado: nada novo na tela de jogar ----
	ck(h._estado_info().is_empty(),"sem arquivo: nenhum jogo salvo pela pausa")
	h._check_play_ready()
	var linhas:Array=h._menu_linhas("jogar")
	ck(linhas.map(func(r):return r.id)==["continue_saved","load_state","native_slots","srm_open","new_game"] and linhas[1].tipo=="info","sem arquivo: Continuar de onde parei só explica (mesmo lugar na lista)")
	# ---- partida falsa aberta e pausada ----
	var sess:=d.path_join("sessao");DirAccess.make_dir_recursive_absolute(sess)
	var fim:=d.path_join("fim-do-motor")
	var pid:=OS.create_process("sh",["-c","while [ ! -e '%s' ]; do sleep 0.05; done" % fim])
	h.converter.pid_jogo=pid;h.converter.embedded=true;h.converter.session_dir=sess
	ck(h._game_running(),"motor falso aberto")
	h._estado_salvar(false)
	ck(not has(sess,"save-state") and h.estado_pedido.is_empty(),"sem pausa: não pede")
	mark(sess,"paused");h._start_pause_show()
	ck(not h.start_pause_buttons[1].disabled and not h.start_pause_buttons[3].disabled,"Salvar e Salvar e sair ligados")
	ck(h.start_pause_note.text.contains("à parte dos 9 jogos"),"nota explica onde fica")
	ck(h.start_pause_buttons[6].disabled,"Carregar desativado sem estado")
	# luta, lugar sem salvar, falha: mensagem clara, nada de sair
	for caso in [["L","luta"],["C","Aqui não dá"],["F","Não foi possível gravar"]]:
		h.start_pause_buttons[1].pressed.emit();choose_state(h)
		ck(has(sess,"save-state") and h.estado_pedido=="salvar" and h.start_pause_note.text=="Salvando…","Salvar pede ao motor ("+caso[0]+")")
		var cliques:=h._start_pause_input(InputEventKey.new())
		h._resume_game();ck(cliques and not has(sess,"resume"),"enquanto salva, não retoma ("+caso[0]+")")
		DirAccess.remove_absolute(sess.path_join("save-state"))
		mark(sess,"save-result",caso[0]);h._embed_tick()
		ck(h.estado_pedido.is_empty() and not has(sess,"save-result") and h.status.contains(caso[1]) and h.start_pause_note.text.contains(caso[1]),"resposta "+caso[0]+": "+h.status)
		ck(not has(sess,"quit") and not h.embed_exit_pending,"resposta "+caso[0]+": continua na pausa")
	ck(h._estado_info().is_empty(),"recusas não criam arquivo")
	# o motor não responde
	h.start_pause_buttons[1].pressed.emit();choose_state(h);h.estado_pedido_ms-=6000;h._embed_tick()
	ck(h.estado_pedido.is_empty() and not has(sess,"save-state") and h.status.contains("não respondeu"),"sem resposta em 5 s: desiste e avisa")
	# salvo
	var img:=Image.create(256,224,false,Image.FORMAT_RGB8);img.fill(Color("#305970"));h.embed_texture=ImageTexture.create_from_image(img)
	h.start_pause_buttons[1].pressed.emit();choose_state(h);DirAccess.remove_absolute(sess.path_join("save-state"))
	var est:=estado_motor();put(arq,est);mark(sess,"save-result","1");h._embed_tick()
	ck(h.status.contains("Jogo salvo neste ponto") and not h.embed_exit_pending and not has(sess,"quit"),"Salvar: salvo e continua pausado")
	ck(FileAccess.file_exists(arq+".png") and h._estado_previa_textura()!=null,"foto do momento para a lista")
	var proof := FileAccess.get_file_as_bytes(arq+".png.sha256")
	var png := FileAccess.get_file_as_bytes(arq+".png")
	ck(proof.size()==129,"preview binds save and PNG hashes")
	DirAccess.remove_absolute(arq+".png.sha256")
	ck(h._estado_previa_textura()==null and FileAccess.get_file_as_bytes(arq+".png")==png,"legacy PNG preserved but not trusted")
	put(arq+".png.sha256",proof)
	var corrupt := png.duplicate()
	corrupt[corrupt.size()-1]^=1
	put(arq+".png",corrupt)
	ck(h._estado_previa_textura()==null,"changed PNG rejected")
	put(arq+".png",png)
	put(arq+".png.sha256",("0".repeat(64)+" "+h._estado_previa_hash(png)).to_ascii_buffer())
	ck(h._estado_previa_textura()==null,"wrong save hash rejected")
	put(arq+".png.sha256",proof)
	ck(h._estado_previa_textura()!=null and FileAccess.get_file_as_bytes(arq)==est,"valid preview restored, SRAM unchanged")
	# menu do Home (partida pausada): Salvar e Salvar e sair também
	var ids:Array=h._menu_linhas("jogar").map(func(r):return r.id)
	ck("salvar_partida" in ids and "encerrar_partida" in ids,"menu do Home oferece Salvar e Salvar e sair")
	h._menu_ativar("salvar_partida");choose_state(h);ck(has(sess,"save-state") and h.estado_pedido=="salvar","Home > Salvar pede ao motor")
	DirAccess.remove_absolute(sess.path_join("save-state"));mark(sess,"save-result","1");h._embed_tick()
	ck(h.estado_pedido.is_empty() and h.status.contains("Jogo salvo"),"Home > Salvar: salvo")
	# sessão de recuperação: desligado
	h.pending_recovery=true;h._start_pause_show()
	ck(h.start_pause_buttons[1].disabled and h.start_pause_buttons[3].disabled,"recuperação: Salvar desligado")
	ck(not "encerrar_partida" in h._menu_linhas("jogar").map(func(r):return r.id),"recuperação: sem Salvar e sair no Home")
	h.pending_recovery=false;h._start_pause_show()
	# Salvar e sair: depois do "salvo" vem o pedido de sair
	h.start_pause_buttons[3].pressed.emit();choose_state(h)
	ck(has(sess,"save-state") and h.estado_pedido=="sair","Salvar e sair pede ao motor")
	DirAccess.remove_absolute(sess.path_join("save-state"));mark(sess,"save-result","1");h._embed_tick()
	ck(has(sess,"quit") and h.embed_exit_pending and h.estado_saiu,"Salvar e sair: salvo e pede para sair")
	mark(d,"fim-do-motor");var deadline:=Time.get_ticks_msec()+3000
	while OS.is_process_running(pid) and Time.get_ticks_msec()<deadline: await create_timer(.02).timeout
	await process_frame;await process_frame
	ck(h.converter.pid_jogo==-1 and h.status.contains("Jogo salvo e partida encerrada"),"volta ao início com o aviso: "+h.status)
	# ---- tela de jogar: Continuar de onde parei e Continuar jogo ----
	h._check_play_ready();h.play_mode="main"
	var info:=h._estado_info()
	ck(not info.is_empty() and info["sha"]==sha(est) and String(info["desc"]).contains("Crono Nv. 7"),"estado reconhecido com resumo")
	ids=h._menu_linhas("jogar").map(func(r):return r.id)
	ck(ids==["continue_saved","load_state","native_slots","srm_open","new_game"] and h._menu_linhas("jogar")[1].tipo=="acao","tela de jogar: "+str(ids))
	h._menu_ativar("load_state")
	ck(h.requests.back()[2]=="estado" and h.requests.back()[3]==sha(est) and not h.requests.back()[1],"Continuar de onde parei: pede o estado com o selo")
	h._menu_ativar("continue_saved")
	ck(h.requests.back()[2]=="estado","Continuar jogo: o estado é o mais recente")
	await create_timer(1.2).timeout;put(base,slot0())
	h._menu_ativar("continue_saved")
	ck(h.requests.back()[2]=="1","Continuar jogo: um save do jogo mais novo vence")
	# controles negativos: arquivo que o Salvar não gravou, ou slot estragado
	var falso:=slot0();put(arq,falso)
	ck(h._estado_info().is_empty() and h._menu_linhas("jogar")[1].tipo=="info","sem o selo TRSE: recusado")
	var estragado:=estado_motor();estragado[0x10]^=1;put(arq,estragado)
	ck(h._estado_info().is_empty(),"soma errada: recusado")
	put(arq,est);ck(not h._estado_info().is_empty(),"de volta o bom")
	# o motor só aceita "estado" com o selo de 64 letras
	ck(not h.converter.jogar_com_mods({},false,"estado","curto") and h.converter.erro_jogo=="Seleção de início inválida.","pedido sem selo recusado")
	h.converter.jogar_com_mods({},false,"estado",sha(est))
	ck(h.converter.erro_jogo!="Seleção de início inválida.","pedido com selo passa da checagem: "+h.converter.erro_jogo)
	ck(not h.converter.jogar_com_mods({},true,"estado",sha(est)) and h.converter.erro_jogo=="Seleção de início inválida.","recuperação não carrega o estado")
	var other:=estado_motor()
	put(h._estado_path(2),other)
	ck(h._estado_bytes(2)==other and h._estado_request(2)["pick"]=="estado2","estado 2 independente")
	h._menu_ativar("load_state")
	ck(h.play_mode=="states" and h._play_rows().size()==3,"seletor de estados ocupados")
	h._menu_ativar("pause_slot:2")
	ck(h.requests.back()[2]=="estado2","carrega estado escolhido")
	var stamp:="15/12/2026 14:35"
	var payload: PackedByteArray="TRSDATE1".to_ascii_buffer()+sha(other).hex_decode()+stamp.to_ascii_buffer()
	put(h._estado_path(2)+".date.slot0",payload)
	ck(h._estado_info(2)["quando"]==stamp,"data real por estado")
	put(base+".date.slot0","TRSDATE1".to_ascii_buffer()+sha(slot0()).hex_decode()+stamp.to_ascii_buffer())
	h.play_mode="native"
	ck(h._play_rows()[0]["valor"]==stamp,"data real por slot nativo")
	ck(h._date_for_slot(base,0,"0".repeat(64)).is_empty(),"data de outro save recusada")
	put(h._estado_path(3),falso)
	ck(not h._estado_target_safe(3),"estado inválido protegido")
	# R15: actual launcher handoff after a synthetic child process ends.
	var sess2:=d.path_join("sessao-load");DirAccess.make_dir_recursive_absolute(sess2)
	var fim2:=d.path_join("fim-load")
	var pid2:=OS.create_process("sh",["-c","while [ ! -e '%s' ]; do sleep 0.05; done" % fim2])
	h.converter.pid_jogo=pid2;h.converter.embedded=true;h.converter.session_dir=sess2
	mark(sess2,"paused")
	h.live_original=true;h._start_pause_show()
	ck(not h.start_pause_buttons[6].disabled,"Start offers load when valid state exists")
	var count:=h.requests.size()
	h.start_pause_buttons[6].pressed.emit()
	ck(h.embed_dialog!=null and h.embed_dialog.title=="Carregar estado" and h.embed_dialog.dialog_text.contains(stamp),"select state with real date")
	h.embed_dialog.canceled.emit()
	ck(h.embed_dialog==null and not has(sess2,"quit") and h.requests.size()==count,"cancel selection preserves session")
	h.start_pause_buttons[6].pressed.emit();h.embed_dialog.custom_action.emit("2")
	ck(h.embed_dialog!=null and h.embed_dialog.dialog_text.contains("progresso não salvo"),"explicit destructive progress warning")
	h.embed_dialog.canceled.emit()
	ck(not has(sess2,"quit") and h.requests.size()==count,"cancel confirmation preserves session")
	h.start_pause_buttons[6].pressed.emit();h.embed_dialog.custom_action.emit("2")
	put(h._estado_path(2),falso)
	h.embed_dialog.confirmed.emit()
	ck(not has(sess2,"quit") and h.estado_carregar_pendente.is_empty(),"changed state refused before quitting")
	put(h._estado_path(2),other)
	var request: Dictionary={"slot":2,"pick":"estado2","sha":sha(other),"original":true}
	h._estado_carregar_apos_saida(1,request)
	ck(h.requests.size()==count,"failed previous exit never boots")
	put(h._estado_path(2),falso);h._estado_carregar_apos_saida(0,request)
	ck(h.requests.size()==count,"changed state refused after exit")
	put(h._estado_path(2),other)
	h.pending_recovery=true;h._start_pause_show()
	ck(h.start_pause_buttons[6].disabled,"recovery forbids normal-state load")
	h.pending_recovery=false;h._start_pause_show()
	h.start_pause_buttons[6].pressed.emit();h.embed_dialog.custom_action.emit("2");h.embed_dialog.confirmed.emit()
	ck(has(sess2,"quit") and h.embed_exit_pending and h.estado_carregar_pendente["pick"]=="estado2","confirm queues graceful quit for selected slot")
	ck(h.requests.size()==count and h._start_pause_input(InputEventKey.new()),"no new process or input while old session runs")
	h._resume_game()
	ck(not has(sess2,"resume"),"cannot resume during load")
	mark(d,"fim-load");deadline=Time.get_ticks_msec()+3000
	while OS.is_process_running(pid2) and Time.get_ticks_msec()<deadline: await create_timer(.02).timeout
	await process_frame;await process_frame
	ck(h.converter.pid_jogo==-1 and h.requests.size()==count+1 and h.requests.back()==[true,false,"estado2",sha(other),false],"clean exit boots exact selected slot preserving original mode")
	ck(h.estado_carregar_pendente.is_empty() and h._estado_bytes(1)==est and h._estado_bytes(2)==other and FileAccess.get_file_as_bytes(arq+"3")==falso and FileAccess.get_file_as_bytes(base)==slot0(),"all state and native bytes unchanged")
	print("Estado da pausa: ",checks," checks passed; ",failures," failed");quit(1 if failures else 0)
