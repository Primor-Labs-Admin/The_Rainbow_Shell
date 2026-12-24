#!/usr/bin/env python3
"""Monta Inimigos.trsmod (mod "inimigos_sons"): sons sintetizados de inimigos, sem nada do jogo.
Uso: python3 -I tools/inimigos_pacote.py SAIDA.trsmod [PASTA_VOZES_CHEFES]        (precisa de ffmpeg para MP3; sem ele usa WAV)
Gera os sons com tools/inimigos_sintetiza.py (determinístico), os dois mapas e o mod.json, e empacota com tools/trsmod.py."""
import json, os, shutil, subprocess, sys, tempfile
AQUI = os.path.dirname(os.path.abspath(__file__))
# acao (grupo_tipo) -> arquivo sintetizado. a = ataque comum, g = técnica/golpe forte, d = dor.
FAMILIAS = {"aves":"aves","feras":"feras","dinos":"dinossauros","insetos":"insetos","diabretes":"diabretes","repteis":"repteis",
            "mortos":"mortos","plantas":"plantas","pedra":"pedra","humanoides":"humanoides","bestas":"bestas","robos":"robos"}
MAPA = {}
for g, f in FAMILIAS.items():
    MAPA[g+"_a"] = f"familia_{f}_investida"; MAPA[g+"_g"] = f"familia_{f}_golpe"; MAPA[g+"_d"] = f"familia_{f}_dor"
for g, f in [("heckran","heckran"),("nizbel","nizbel"),("rusttyrant","rust_tyrant"),("blacktyrano","black_tyrano"),("zombor","zombor"),
             ("dragontank","dragon_tank"),("gigagaia","giga_gaia")]:
    MAPA[g+"_g"] = f"chefe_{f}_rugido"; MAPA[g+"_d"] = f"chefe_{f}_dor"
MAPA.update({"yakra_a":"chefe_yakra_riso","yakra_g":"chefe_yakra_investida",
             "mudimp_g":"chefe_mud_imp_rugido","mudimp_d":"chefe_mud_imp_dor",
             "sonofsun_g":"voz_son_of_sun_sopro","sonofsun_d":"voz_son_of_sun_dor",
             "golem_g":"voz_golem_retumbar","golem_d":"voz_golem_dor",
             "maecerebro_g":"voz_mae_cerebro_alerta","maecerebro_d":"voz_mae_cerebro_dor",
             "robor_g":"voz_robo_r_alerta","robor_d":"voz_robo_r_dor",
             "gato_g":"voz_gato_cantiga","gato_d":"voz_gato_dor"})
# Vozes de chefes (23/12/2026): arquivos "<Chefe>_<Fala>_voz.mp3" numa pasta fora do repositório (argumento 2).
# a/g = rodízio das falas de ataque, d = dano, m = derrota (gancho na morte do inimigo em battle.c).
CHEFES = {"magus": ("Magus", ["Queime","Congele","Trovao","Materia_Sombria"]),
          "ozzie": ("Ozzie", ["Me_Acuda","Ninguem_Me_Pega","Toma_Essa"]),
          "slash": ("Slash", ["Em_Guarda","Nada_Mal_Plebeu","Sinta_Meu_Aco"]),
          "flea": ("Flea", ["Fufufu","Lindo_de_Dor","Que_Bobo"]),
          "azala": ("Azala", ["Ajoelhe-se","Insignificante","Meu_Reino"]),
          "zeal": ("Zeal", ["Ajoelhem-se","Gloria","Que_Ousadia"]),
          "dalton": ("Dalton", ["Grandioso","Hohoho","Impossivel_Me_Vencer"])}
# Vozes dos demais personagens (24/12/2026): grupo -> (a = ataque, g = técnica, d = dano) com os arquivos "<Nome>_<Fala>_voz.mp3".
# Convivem em rodízio com os sons sintetizados do mesmo grupo (Yakra, Gato, Mãe Cérebro); "robo" passa a voz por um efeito frio.
NOVOS = {"yakra":     {"a": ["Yakra_Vai_Ser_Rapido"], "g": ["Yakra_Investida"], "d": ["Yakra_Dano"]},
         "masa":      {"a": ["Masa_Juntos"], "g": ["Masa_Ventania"], "d": ["Masa_Dano"]},
         "mune":      {"a": ["Mune_Juntos"], "g": ["Mune_Sopra_Sopra"], "d": ["Mune_Dano"]},
         "masamune":  {"a": ["Masa_Juntos", "Mune_Juntos"], "g": ["Masa_Ventania", "Mune_Sopra_Sopra"], "d": ["Masa_Dano", "Mune_Dano"]},
         "gato":      {"a": ["Gato_Pega_Essa"], "g": ["Gato_Vamos_Lutar"], "d": ["Gato_Dano"]},
         "maecerebro":{"a": ["Mae_Cerebro_Eliminar_Intruso"], "g": ["Mae_Cerebro_Alvo_Detectado"], "d": ["Mae_Cerebro_Dano"], "robo": True},
         "spekkio":   {"a": ["Spekkio_Tente_Me_Acertar"], "g": ["Spekkio_Mostre_Sua_Forca"], "d": ["Spekkio_Dano"]},
         "johnny":    {"a": ["Johnny_Vamos_Correr"], "d": ["Johnny_Dano"]}}
EFEITO_ROBO = "aecho=0.8:0.85:7:0.35,tremolo=f=55:d=0.6,highpass=f=150"
def linhas_novos(vozes):
    """-> (linhas fortes, linhas todos, [(arquivo, robo)]). Falta de arquivo = erro."""
    if not vozes: return [], [], []
    forte, todos, arqs = [], [], []
    for g, d in NOVOS.items():
        for tipo in "agd":
            for f in d.get(tipo, []):
                a = f + "_voz.mp3"
                if not os.path.isfile(os.path.join(vozes, a)): raise SystemExit(f"falta {a} em {vozes}")
                if (a, bool(d.get("robo"))) not in arqs: arqs.append((a, bool(d.get("robo"))))
                l = f"inimigo\t{g}_{tipo}\t0\tvozes/{a}"
                todos.append(l)
                if tipo != "a": forte.append(l)
    return forte, todos, arqs
def linhas_chefes(vozes):
    """-> (linhas fortes, linhas todos, arquivos a copiar). Sem a pasta, nenhuma fala de chefe."""
    if not vozes: return [], [], []
    forte, todos, arqs = [], [], []
    for g, (nome, falas) in CHEFES.items():
        def arq(f): return f"{nome}_{f}_voz.mp3"
        tem_m = os.path.isfile(os.path.join(vozes, arq("Derrota")))   # o Magus não tem fala de derrota
        for f in falas + ["Dano"] + (["Derrota"] if tem_m else []):
            if not os.path.isfile(os.path.join(vozes, arq(f))): raise SystemExit(f"falta {arq(f)} em {vozes}")
            arqs.append(arq(f))
        for f in falas:
            forte.append(f"inimigo\t{g}_g\t0\tvozes/{arq(f)}"); todos.append(f"inimigo\t{g}_a\t0\tvozes/{arq(f)}")
        todos += [f"inimigo\t{g}_g\t0\tvozes/{arq(f)}" for f in falas]
        for l in [f"inimigo\t{g}_d\t0\tvozes/{arq('Dano')}"] + ([f"inimigo\t{g}_m\t0\tvozes/{arq('Derrota')}"] if tem_m else []):
            forte.append(l); todos.append(l)
    return forte, todos, arqs
def main(saida, vozes=None):
    tmp = tempfile.mkdtemp(); wav = os.path.join(tmp, "wav"); mod = os.path.join(tmp, "inimigos_sons")
    subprocess.run([sys.executable, "-I", os.path.join(AQUI, "inimigos_sintetiza.py"), wav], check=True)
    os.makedirs(os.path.join(mod, "sons"))
    ffm = shutil.which("ffmpeg"); ext = "mp3" if ffm else "wav"
    usados = sorted(set(MAPA.values()))
    for n in usados:
        src = os.path.join(wav, n + ".wav"); dst = os.path.join(mod, "sons", f"{n}.{ext}")
        if ffm: subprocess.run([ffm, "-loglevel", "error", "-y", "-i", src, "-b:a", "128k", dst], check=True)
        else: shutil.copy(src, dst)
    forte = [f"inimigo\t{k}\t0\tsons/{v}.{ext}" for k, v in sorted(MAPA.items()) if not k.endswith("_a")]
    todos = [f"inimigo\t{k}\t0\tsons/{v}.{ext}" for k, v in sorted(MAPA.items())]
    cf, ct, arqs = linhas_chefes(vozes)
    if arqs:
        os.makedirs(os.path.join(mod, "vozes"))
        for a in arqs: shutil.copy(os.path.join(vozes, a), os.path.join(mod, "vozes", a))
    forte += cf; todos += ct
    nf, nt, narqs = linhas_novos(vozes)
    if narqs:
        os.makedirs(os.path.join(mod, "vozes"), exist_ok=True)
        for a, robo in narqs:
            dst = os.path.join(mod, "vozes", a)
            if robo and ffm: subprocess.run([ffm, "-loglevel", "error", "-y", "-i", os.path.join(vozes, a), "-af", EFEITO_ROBO, "-b:a", "128k", dst], check=True)
            else: shutil.copy(os.path.join(vozes, a), dst)
    forte += nf; todos += nt
    if len(todos) > 512: raise SystemExit(f"{len(todos)} eventos passam do limite de 512 do mapa")
    open(os.path.join(mod, "eventos_inimigos.txt"), "w").write("\n".join(forte) + "\n")
    open(os.path.join(mod, "eventos_inimigos_todos.txt"), "w").write("\n".join(todos) + "\n")
    json.dump({"id": "inimigos_sons", "name": "Sons dos inimigos",
        "description": "Grunhidos, rugidos e vozes-efeito sintetizados para os inimigos (sem nada do jogo). Só golpes fortes e dor, ou todos os ataques.",
        "options": [{"id": "desligado", "name": "Desligado (original)", "patches": []},
                    {"id": "fortes", "name": "Golpes fortes e dor", "patches": [], "mapa_voz": "eventos_inimigos.txt"},
                    {"id": "todos", "name": "Todos os ataques e dor", "patches": [], "mapa_voz": "eventos_inimigos_todos.txt"}]},
        open(os.path.join(mod, "mod.json"), "w"), indent=2, ensure_ascii=False)
    subprocess.run([sys.executable, "-I", os.path.join(AQUI, "trsmod.py"), "empacotar", mod, "-o", saida, "--nome", "Inimigos", "--versao", "1.1.4-inimigos"], check=True)
    print(len(usados), "sons,", len(forte), "eventos (fortes),", len(todos), "(todos)")
if __name__ == "__main__": main(sys.argv[1], sys.argv[2] if len(sys.argv) > 2 else None)
