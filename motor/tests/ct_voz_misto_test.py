"""Roda ct_voz_misto_test com um mapa sintético. Uso: python3 -I tests/ct_voz_misto_test.py EXE"""
import math, os, pathlib, struct, subprocess, sys, tempfile, wave
ok = 0
def confere(c):
    global ok
    assert c, "falhou"; ok += 1
with tempfile.TemporaryDirectory() as t:
    raiz = pathlib.Path(t) / "installed"; raiz.mkdir()
    for nome in ("u", "a", "b"):
        with wave.open(str(raiz / (nome + "_voz.wav")), "wb") as w:
            w.setparams((1, 2, 48000, 0, "NONE", ""))
            w.writeframes(b"".join(struct.pack("<h", int(8000 * math.sin(i * 2 * math.pi * 440 / 48000))) for i in range(480)))
    mapa = pathlib.Path(t) / "mapa.txt"; log = pathlib.Path(t) / "log.txt"
    MISTO = "*\tt57\t0\tu_voz.wav\tabertura\tuni\n*\tt57\t0\ta_voz.wav\tabertura\tdia\n*\tt57\t100\tb_voz.wav\tabertura\tdia\n"
    def rode(linhas, n=1, tec=57, **extra):
        mapa.write_text(linhas)
        env = dict(os.environ, CT_VOZES="1", CT_VOZ_MAPA=str(mapa), CT_VOZ_RAIZ=str(raiz), CT_VOZ_LOG=str(log)); env.update(extra)
        r = subprocess.run([sys.argv[1], str(n), str(tec)], env=env, capture_output=True, text=True, timeout=60)
        return r, (log.read_text().splitlines() if log.exists() else [])
    # 1) proporção: 25% dos golpes em diálogo (padrão: sorteio de 33% só depois de um uníssono), nunca dois diálogos seguidos, 2 falas de diálogo / 1 de uníssono
    r, ls = rode(MISTO, 4000); assert r.returncode == 0, r.stderr
    modos = [("dialogo" if "modo=dialogo" in l else "unissono" if "modo=unissono" in l else "?") for l in ls]
    confere(len(modos) == 4000 and "?" not in modos)
    dia = modos.count("dialogo") / len(modos)
    confere(0.22 < dia < 0.28)
    confere(all(not (a == b == "dialogo") for a, b in zip(modos, modos[1:])))
    confere(modos.count("unissono") > modos.count("dialogo") * 2)
    confere(all(("arquivos=1 " in l) == ("modo=unissono" in l) and ("arquivos=2 " in l) == ("modo=dialogo" in l) for l in ls))
    # 2) controles: 0% = só uníssono; 100% = diálogo alternando com uníssono (nunca seguidos)
    r, ls = rode(MISTO, 200, CT_VOZ_MISTO_DIALOGO="0"); confere(all("modo=unissono" in l for l in ls))
    r, ls = rode(MISTO, 200, CT_VOZ_MISTO_DIALOGO="100"); confere(sum("modo=dialogo" in l for l in ls) == 100 and "modo=unissono" in ls[1])
    # 3) só uníssono, só diálogo ou sem grupo: nada é sorteado e tudo toca como antes
    r, ls = rode("*\tt57\t0\tu_voz.wav\n*\tt57\t100\tb_voz.wav\n", 20); confere(all("arquivos=2 " in l and "modo=" not in l for l in ls))
    r, ls = rode("*\tt57\t0\tu_voz.wav\tabertura\tuni\n", 20); confere(all("arquivos=1 " in l and "modo=" not in l for l in ls))
    # 4) outra técnica não é afetada e ainda sorteia por conta própria
    r, ls = rode(MISTO + MISTO.replace("t57", "t58"), 50, 58); confere(all("arquivos=" in l for l in ls) and any("modo=" in l for l in ls))
    # 5) mapas inválidos são recusados por inteiro (não toca nada)
    for ruim in ("*\tt57\t0\tu_voz.wav\tabertura\tzzz\n", "*\tt57\t0\tu_voz.wav\tanimacao\tuni\n", "*\tataque\t0\tu_voz.wav\tabertura\tuni\n",
                 "*\tt57\t0\tu_voz.wav\tabertura\tuni\textra\n"):
        r, ls = rode(ruim, 5); confere(all("arquivos=0 " in l for l in ls) or not ls)
    print("ct_voz_misto_test:", ok, "OK")
