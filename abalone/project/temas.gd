extends RefCounted
## As interfaces modernas disponíveis, na ordem do seletor "Tema da interface". Abalone é a base (desenho próprio em cada
## arquivo). Madrepérola e Rebirth têm um "design" com a mesma API (cores, molduras e estilos). O Time Egg tem as próprias
## janelas dentro do jogo (timeegg/janela.gd) e a paleta EGG_* do menu do app (menu.gd).
const Madre = preload("res://madreperola/design.gd")
const Rebirth = preload("res://rebirth/design.gd")
const IDS: Array[String] = ["abalone", "madreperola", "timeegg", "rebirth"]
const NOMES := {"abalone": "Abalone", "madreperola": "Madrepérola", "timeegg": "Time Egg", "rebirth": "Rebirth"}

static func valido(id: String) -> String:
	return id if id in IDS else "abalone"

## O tema das janelas dentro do jogo.
static func no_jogo(id: String) -> String:
	return valido(id)

static func com_design(id: String) -> bool:
	return id in ["madreperola", "rebirth"]

static func proximo(id: String, delta: int) -> String:
	return IDS[posmod(IDS.find(valido(id)) + signi(delta), IDS.size())]

## O design do tema (sem um próprio, o do Madrepérola: nunca é desenhado, só evita nulo).
static func design(id: String) -> GDScript:
	return Rebirth if id == "rebirth" else Madre
