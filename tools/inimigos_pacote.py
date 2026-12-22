#!/usr/bin/env python3
"""Monta Inimigos.trsmod (mod "inimigos_sons"): sons sintetizados de inimigos, sem nada do jogo.
Uso: python3 -I tools/inimigos_pacote.py SAIDA.trsmod        (precisa de ffmpeg para MP3; sem ele usa WAV)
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
def main(saida):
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
    open(os.path.join(mod, "eventos_inimigos.txt"), "w").write("\n".join(forte) + "\n")
    open(os.path.join(mod, "eventos_inimigos_todos.txt"), "w").write("\n".join(todos) + "\n")
    json.dump({"id": "inimigos_sons", "name": "Sons dos inimigos",
        "description": "Grunhidos, rugidos e vozes-efeito sintetizados para os inimigos (sem nada do jogo). Só golpes fortes e dor, ou todos os ataques.",
        "options": [{"id": "desligado", "name": "Desligado (original)", "patches": []},
                    {"id": "fortes", "name": "Golpes fortes e dor", "patches": [], "mapa_voz": "eventos_inimigos.txt"},
                    {"id": "todos", "name": "Todos os ataques e dor", "patches": [], "mapa_voz": "eventos_inimigos_todos.txt"}]},
        open(os.path.join(mod, "mod.json"), "w"), indent=2, ensure_ascii=False)
    subprocess.run([sys.executable, "-I", os.path.join(AQUI, "trsmod.py"), "empacotar", mod, "-o", saida, "--nome", "Inimigos", "--versao", "1.1.5-inimigos"], check=True)
    print(len(usados), "sons,", len(forte), "eventos (fortes),", len(todos), "(todos)")
if __name__ == "__main__": main(sys.argv[1])
