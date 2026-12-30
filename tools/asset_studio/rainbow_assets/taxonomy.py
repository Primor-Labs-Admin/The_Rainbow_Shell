"""Categorias de entidade (missão R02) e atividades de animação (missão R01)."""
CATEGORIES = [
    "01_Personagens", "02_NPCs", "03_Inimigos", "04_Chefes", "05_Armas", "06_Equipamentos", "07_Objetos",
    "08_Magias", "09_Efeitos_Combate", "10_Efeitos_Cenario", "11_Clima", "12_Tilesets", "13_Cenarios",
    "14_Retratos", "15_Interface", "16_Fontes", "17_Cinematicas", "18_Nao_Classificados",
]
UNKNOWN_CATEGORY = "18_Nao_Classificados"
ACTIVITIES = {
    "Exploracao": ["Repouso", "Caminhada", "Corrida", "Transicao"],
    "Combate": ["Postura", "Preparacao_Ataque", "Ataque", "Retorno", "Defesa", "Dano", "Esquiva", "Derrota",
                "Recuperacao", "Vitoria"],
    "Habilidades": ["Preparacao", "Concentracao", "Execucao", "Recuperacao", "Individual", "Combinada"],
    "Interacoes": ["Gesto", "Expressao", "Salto", "Queda", "Narrativo", "Especial"],
    "Eventos": ["Exclusivo"],
}
UNKNOWN_ACTIVITY = "Nao_Classificados"
ALL_ACTIVITIES = [f"{g}/{a}" for g, items in ACTIVITIES.items() for a in items] + [UNKNOWN_ACTIVITY]
ORIENTATIONS = ["frente", "costas", "esquerda", "direita", "diagonal", "desconhecida"]
CONFIDENCE = ["confirmada", "manual", "provavel", "desconhecida"]
APPROVAL = ["rascunho", "gerado_ia", "em_revisao", "aprovado", "rejeitado"]


def guess_activity(name):
    """Só reconhece o nome EXATO de uma atividade (ex.: 'caminhada'); nunca adivinha por semelhança."""
    hits = [a for a in ALL_ACTIVITIES[:-1] if a.split("/")[1].lower() == str(name).strip().lower()]
    return (hits[0], "provavel") if len(hits) == 1 else (UNKNOWN_ACTIVITY, "desconhecida")
