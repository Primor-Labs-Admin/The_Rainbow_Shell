#!/usr/bin/env python3
"""Real regression: walking in the widescreen must not freeze the picture (Mt. Woe, loc 393, 16:9).

Runs the installed motor as the Abalone runs it (tools/te_host.py: embedded session, the player's own prepared data and
a COPY of the player's own save), holds DOWN for SECONDS seconds in 4:3 and in 16:9, and counts the waits over 100 ms
between two published pictures. A machine that cannot hold 60 frames a second used to show one picture every ~0.45 s
(every present skipped until caught up); the picture now drops at most every other frame. Numbers only: no picture,
save or game data is kept.

  python3 -I tests/rainbow/andar_sem_congelar_prova.py --motor BIN --dados DADOS --sram SAVE --slot 3 --saida PASTA_VAZIA
                                                       [--display :99] [--segundos 12] [--maximo 2]

Exit 0 = both widths have at most --maximo (default 2) waits over 100 ms in the walk (the first pass is the loading's
own one-off). 1 = a freeze. Negative control: the 1.1.0 motor gives 13 to 15 in 16:9 on the cloud machine (CPU, no GPU).
Save used in the report: ctsave09 slot 3 (Mt. Woe, in front of the gargoyles).
"""
import argparse, json, subprocess, sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
HOST = HERE.parent.parent / "tools" / "te_host.py"


def rodar(a, largura):
    pasta = Path(a.saida) / largura.replace(":", "x"); pasta.mkdir(parents=True, exist_ok=False, mode=0o700)
    (pasta / "env.txt").write_text("CT_TE_NATIVE_WIDE=%s\nCT_TE_NATIVE_EFFECT=v2_000\n" % largura)
    (pasta / "roteiro.txt").write_text("wait 12\ndown down\ngaps v %s\nup down\nquit\n" % a.segundos)
    r = subprocess.run([sys.executable, "-I", str(HOST), "--motor", a.motor, "--dados", a.dados, "--sram", a.sram,
                        "--saida", str(pasta), "--slot", str(a.slot), "--display", a.display,
                        "--env", str(pasta / "env.txt"), str(pasta / "roteiro.txt")], capture_output=True, text=True)
    g = pasta / "v.gaps"
    if not g.exists():
        print("sem medida em %s:\n%s" % (largura, (r.stdout + r.stderr)[-600:])); return None
    d = json.loads(g.read_text())
    return {"largura": largura, "quadros": d["frames"], "pior_ms": d["worst_ms"], "pausas_100ms": len(d["over_100ms"])}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--motor", required=True); ap.add_argument("--dados", required=True); ap.add_argument("--sram", required=True)
    ap.add_argument("--slot", type=int, default=3); ap.add_argument("--saida", required=True); ap.add_argument("--display", default=":99")
    ap.add_argument("--segundos", type=int, default=12); ap.add_argument("--maximo", type=int, default=2)
    a = ap.parse_args()
    ok = True
    for largura in ("off", "16:9"):
        m = rodar(a, largura)
        if m is None: ok = False; continue
        bom = m["pausas_100ms"] <= a.maximo
        ok &= bom
        print("%s: %d quadros em %ds, pior espera %.0f ms, esperas > 100 ms: %d (limite %d) -> %s"
              % (largura, m["quadros"], a.segundos, m["pior_ms"], m["pausas_100ms"], a.maximo, "ok" if bom else "FALHOU"))
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
