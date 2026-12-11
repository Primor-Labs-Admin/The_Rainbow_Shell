extends RefCounted
## Cópia de uma pasta antiga do jogador para o nome novo (11/12/2026: o produto é só "The Rainbow Shell", sem
## "Time Egg"). Copia arquivos comuns e subpastas para uma pasta temporária ao lado, confere byte a byte e só então
## publica com um renomear (tudo ou nada). A pasta antiga nunca é movida nem apagada. Links simbólicos são recusados.

const SUFIXO_TMP := ".copiando"

static func copiar(antiga: String, nova: String) -> bool:
	if antiga.is_empty() or nova.is_empty() or antiga == nova: return false
	if not DirAccess.dir_exists_absolute(antiga) or _e_link(antiga): return false
	if DirAccess.dir_exists_absolute(nova) or FileAccess.file_exists(nova) or _e_link(nova): return false
	var tmp := nova + SUFIXO_TMP
	if _e_link(tmp) or FileAccess.file_exists(tmp): return false
	# Sobra de uma tentativa interrompida: é só a nossa pasta temporária, nunca dado do jogador.
	if DirAccess.dir_exists_absolute(tmp) and not _apagar_tmp(tmp): return false
	if DirAccess.make_dir_absolute(tmp) != OK: return false
	if not _copiar_arvore(antiga, tmp):
		_apagar_tmp(tmp)
		return false
	if DirAccess.rename_absolute(tmp, nova) != OK:
		_apagar_tmp(tmp)
		return false
	return true

static func _e_link(path: String) -> bool:
	var d := DirAccess.open(path.get_base_dir())
	return d != null and d.is_link(path.get_file())

static func _copiar_arvore(origem: String, destino: String) -> bool:
	var d := DirAccess.open(origem)
	if d == null: return false
	d.include_hidden = true
	d.include_navigational = false
	for nome in d.get_directories():
		if d.is_link(nome): return false
		if DirAccess.make_dir_absolute(destino.path_join(nome)) != OK: return false
		if not _copiar_arvore(origem.path_join(nome), destino.path_join(nome)): return false
	for nome in d.get_files():
		if d.is_link(nome): return false
		var de := origem.path_join(nome)
		var para := destino.path_join(nome)
		var bytes := FileAccess.get_file_as_bytes(de)
		if FileAccess.get_open_error() != OK: return false
		var f := FileAccess.open(para, FileAccess.WRITE)
		if f == null: return false
		f.store_buffer(bytes)
		f.close()
		if FileAccess.get_file_as_bytes(para) != bytes: return false
		if FileAccess.get_file_as_bytes(de) != bytes: return false   # a origem mudou durante a cópia
	return true

# Apaga só a pasta temporária desta cópia (nome terminado em SUFIXO_TMP), sem seguir links.
static func _apagar_tmp(tmp: String) -> bool:
	if not tmp.ends_with(SUFIXO_TMP) or _e_link(tmp): return false
	var d := DirAccess.open(tmp)
	if d == null: return false
	d.include_hidden = true
	d.include_navigational = false
	for nome in d.get_directories():
		if d.is_link(nome):
			if d.remove(nome) != OK: return false
		elif not _apagar_dentro(tmp.path_join(nome)): return false
	for nome in d.get_files():
		if d.remove(nome) != OK: return false
	return DirAccess.remove_absolute(tmp) == OK

static func _apagar_dentro(pasta: String) -> bool:
	var d := DirAccess.open(pasta)
	if d == null: return false
	d.include_hidden = true
	d.include_navigational = false
	for nome in d.get_directories():
		if d.is_link(nome):
			if d.remove(nome) != OK: return false
		elif not _apagar_dentro(pasta.path_join(nome)): return false
	for nome in d.get_files():
		if d.remove(nome) != OK: return false
	return DirAccess.remove_absolute(pasta) == OK
