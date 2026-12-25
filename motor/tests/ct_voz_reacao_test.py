"""Roda ct_voz_reacao_test com um tom sintético. Uso: python3 -I tests/ct_voz_reacao_test.py EXE"""
import math, os, pathlib, struct, subprocess, sys, tempfile, wave
with tempfile.TemporaryDirectory() as t:
    raiz = pathlib.Path(t) / "installed"; (raiz / "reacao").mkdir(parents=True)
    with wave.open(str(raiz / "reacao" / "a_voz.wav"), "wb") as w:
        w.setparams((1, 2, 48000, 0, "NONE", ""))
        w.writeframes(b"".join(struct.pack("<h", int(12000 * math.sin(i * 2 * math.pi * 440 / 48000))) for i in range(4800)))
    evento = pathlib.Path(t) / "mapa.txt"; evento.write_text("crono\tt1\t0\treacao/a_voz.wav\n")
    reac = pathlib.Path(t) / "reacao.tsv"
    ok = 0
    def rode(caso, espera, nivel="3", linhas="crono\tdor\treacao/a_voz.wav\nmarle\tcaiu\treacao/a_voz.wav\nfrog\tcaiu\treacao/a_voz.wav\n", **extra):
        global ok
        reac.write_text(linhas)
        env = dict(os.environ, CT_VOZES="1", CT_VOZ_MAPA=str(evento), CT_VOZ_RAIZ=str(raiz), CT_VOZ_REACAO_MAPA=str(reac), CT_VOZ_REACAO=nivel); env.update(extra)
        r = subprocess.run([sys.argv[1], caso], env=env, capture_output=True, text=True, timeout=30)
        assert r.returncode == 0 and r.stdout.strip() == str(espera), (caso, nivel, extra, espera, r.returncode, r.stdout, r.stderr)
        ok += 1
    rode("dor", 1); rode("nada", 0); rode("inapto", 0); rode("caiu", 1); rode("ultimo", 0); rode("folga", 0)
    rode("fraco", 0, "2"); rode("forte", 1, "2"); rode("dor", 0, "0"); rode("caiu", 0, "0")
    rode("dor", 0, CT_VOZ_REACAO_MAPA=""); rode("dor", 0, CT_VOZES="0")
    rode("dor", 0, linhas="crono\tdor\t../fora_voz.wav\n"); rode("caiu", 0, linhas="crono\tcaiu\treacao/a_voz.wav\n")
    print("ct_voz_reacao_test:", ok, "OK")
