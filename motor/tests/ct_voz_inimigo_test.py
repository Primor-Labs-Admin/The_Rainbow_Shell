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
        env = dict(os.environ, CT_VOZ_MAPA=str(mapa), CT_VOZ_RAIZ=str(inst), CT_VOZES="1", CT_VOZ_FALA_SEMPRE="1"); env.update(extra)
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
    # Chefes (23/12/2026): ids novos, fala de derrota (m) e rodízio de falas da mesma ação
    boss = "".join(f"inimigo\t{g}_{t}\t0\tinimigos_sons/tom.wav\n" for g in ("magus","ozzie","slash","flea","azala","zeal","dalton") for t in "dm")
    for i in ("F9","FA","A6","A7","A8","9D","9E","A5","BA","9F","A0","BB","F0","9A","25","B0","A1","A2"):
        rode(boss, i, "d", 1); rode(boss, i, "m", 1)
    # 24/12/2026: Masa, Mune, os dois, Spekkio (E0-E5) e Johnny (F4 saiu do grupo dos robôs)
    novos = "".join(f"inimigo\t{g}_{t}\t0\tinimigos_sons/tom.wav\n" for g in ("masa","mune","masamune","spekkio","johnny") for t in "ad")
    for i in ("97","98","99","E0","E1","E2","E3","E4","E5","F4"):
        rode(novos, i, "a", 1); rode(novos, i, "d", 1); rode(novos, i, "g", 0)
    rode("inimigo\trobos_a\t0\tinimigos_sons/tom.wav\n", "F4", "a", 0)  # Johnny não é mais "robos"
    rode(boss, "F9", "a", 0)                       # sem fala de ataque: silêncio
    rode(boss, "03", "m", 0)                       # derrota de um id sem linha: silêncio
    import shutil
    with wave.open(str(mod / "tom2.wav"), "wb") as w:
        w.setparams((1, 2, 48000, 0, "NONE", ""))
        w.writeframes(b"".join(struct.pack("<h", int(6000 * math.sin(i * 2 * math.pi * 660 / 48000))) for i in range(4800)))
    mapa.write_text("inimigo\tmagus_g\t0\tinimigos_sons/tom.wav\ninimigo\tmagus_g\t0\tinimigos_sons/tom2.wav\n", encoding="utf-8")
    env = dict(os.environ, CT_VOZ_MAPA=str(mapa), CT_VOZ_RAIZ=str(inst), CT_VOZES="1", CT_VOZ_FALA_SEMPRE="1")
    saida = subprocess.run([exe, "F9", "g", "0", "4"], check=True, env=env, capture_output=True, text=True).stdout
    picos = [int(l.split()[1]) for l in saida.splitlines() if l.startswith("PICO")]
    assert len(picos) == 4 and picos[0] > 10000 and 4000 < picos[1] < 8000 and picos[2] == picos[0] and picos[3] == picos[1], picos  # uma por vez, alternando
# 28/12/2026: chefes raros. Sem CT_VOZ_FALA_SEMPRE, quatro dores seguidas (menos de 5 s) soam no máximo uma vez; a derrota (m) sempre soa.
    mapa.write_text(boss, encoding="utf-8")
    env = dict(os.environ, CT_VOZ_MAPA=str(mapa), CT_VOZ_RAIZ=str(inst), CT_VOZES="1"); env.pop("CT_VOZ_FALA_SEMPRE", None)
    saida = subprocess.run([exe, "F9", "d", "0", "4"], check=True, env=env, capture_output=True, text=True).stdout
    picos = [int(l.split()[1]) for l in saida.splitlines() if l.startswith("PICO")]
    assert len(picos) == 4 and sum(1 for x in picos if x > 0) <= 1, picos
    saida = subprocess.run([exe, "F9", "m", "0", "1"], check=True, env=env, capture_output=True, text=True).stdout
    picos = [int(l.split()[1]) for l in saida.splitlines() if l.startswith("PICO")]
    assert len(picos) == 1 and picos[0] > 10000, picos   # controle: a derrota não é filtrada
print("controles de sons de inimigos e chefes: OK")
print("10 controles de sons de inimigos: OK")
