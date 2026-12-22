import os, pathlib, struct, subprocess, sys, tempfile, wave, math
exe = sys.argv[1]
with tempfile.TemporaryDirectory() as t:
    root = pathlib.Path(t); inst = root / "installed"; mod = inst / "inimigos_sons"; mod.mkdir(parents=True)
    with wave.open(str(mod / "tom.wav"), "wb") as w:
        w.setparams((1, 2, 48000, 0, "NONE", ""))
        w.writeframes(b"".join(struct.pack("<h", int(12000 * math.sin(i * 2 * math.pi * 440 / 48000))) for i in range(4800)))
    mapa = root / "mapa.txt"
    def rode(linhas, ident, tipo, espera, **extra):
        mapa.write_text(linhas, encoding="utf-8")
        env = dict(os.environ, CT_VOZ_MAPA=str(mapa), CT_VOZ_RAIZ=str(inst), CT_VOZES="1"); env.update(extra)
        subprocess.run([exe, ident, tipo, str(espera)], check=True, env=env, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    bom = "inimigo\tferas_a\t0\tinimigos_sons/tom.wav\ninimigo\tferas_d\t0\tinimigos_sons/tom.wav\n"
    rode(bom, "03", "a", 1)                       # Kilwala (feras): ataque comum toca
    rode(bom, "03", "d", 1)                       # dor toca
    rode(bom, "03", "g", 0)                       # sem linha de golpe forte: silêncio
    rode(bom, "FF", "a", 0)                       # id sem grupo: silêncio
    rode(bom, "92", "a", 0)                       # Gato é outro grupo (sem linha): silêncio
    rode(bom, "03", "a", 0, CT_VOZES="0")         # opção desligada: silêncio
    rode(bom, "03", "a", 0, CT_VOZ_MAPA="")       # sem mapa: silêncio
    rode(bom + "inimigo\tx_a\t0\tinimigos_sons/tom.wav\n", "03", "a", 0)   # ação inválida: mapa recusado inteiro
    rode(bom + "inimigo\tferas_z\t0\tinimigos_sons/tom.wav\n", "03", "a", 0)  # tipo inválido: recusado
    rode(bom + "inimigo\tferas_a\t0\tinimigos_sons/tom.wav\n", "03", "a", 0)  # duplicata: recusado
    rode(bom + "crono\tferas_a\t0\tinimigos_sons/tom.wav\n", "03", "a", 0)    # ação de inimigo em herói: recusado
print("10 controles de sons de inimigos: OK")
