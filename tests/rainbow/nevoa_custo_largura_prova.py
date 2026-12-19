#!/usr/bin/env python3
"""Real regression: the widescreen's frame must not cost much more than the 4:3's where a mist scrolls (Mt. Woe, loc 393).

Runs the installed motor as the Abalone runs it (tools/te_host.py: embedded session, the player's own prepared data and
a COPY of the player's own save), walks for SECONDS seconds in 4:3 and in 16:9 with CT_HOST_TRACE=2 (the motor's own
line for every pass whose work -- logic, picture, present; not the sleep -- took 1 ms or more), and compares the 90th
percentile pass of the two (the passes that bake the map: the median is the cheap passes between bakes). The mist moves the layers every frame, so the map is baked again nearly every frame; in 16:9 its still
backdrop was drawn over the whole 1024x1024 canvas into a new 4 MB buffer and copied column by column (a bake of 26 ms
against 15 ms in 4:3). Numbers only: no picture, save or game data is kept.

  python3 -I tests/rainbow/nevoa_custo_largura_prova.py --motor BIN --dados DADOS --sram SAVE --slot 3 --saida PASTA_VAZIA
                                                        [--display :99] [--segundos 40] [--razao 1.5]

Exit 0 = the 16:9 p90 pass is at most RAZAO (default 1.5) times the 4:3's. Cloud machine (CPU, no GPU): 1.1.0 motor 1.84,
fixed 1.30 (docs/CORRECAO_NEVOA_ANDAR_WIDESCREEN.md). Save: ctsave09 slot 3 (Mt. Woe, in front of the gargoyles).
"""
import argparse, re, statistics, subprocess, sys
from pathlib import Path

HOST = Path(__file__).resolve().parent.parent.parent / "tools" / "te_host.py"


def rodar(a, largura):
    pasta = Path(a.saida) / largura.replace(":", "x"); pasta.mkdir(parents=True, exist_ok=False, mode=0o700)
    (pasta / "env.txt").write_text("CT_TE_NATIVE_WIDE=%s\nCT_TE_NATIVE_EFFECT=v2_000\nCT_HOST_TRACE=2\nCT_HOST_TRACE_MS=1\n" % largura)
    rot = "wait 14\n"
    for _ in range(max(1, a.segundos // 10)):
        for k in ("up", "left", "down", "right"):
            rot += "down %s\nwait 2.5\nup %s\n" % (k, k)
    (pasta / "roteiro.txt").write_text(rot + "quit\n")
    subprocess.run([sys.executable, "-I", str(HOST), "--motor", a.motor, "--dados", a.dados, "--sram", a.sram,
                    "--saida", str(pasta), "--slot", str(a.slot), "--display", a.display,
                    "--env", str(pasta / "env.txt"), str(pasta / "roteiro.txt")], capture_output=True, text=True)
    log = pasta / "motor.log"
    ms = [float(m.group(1)) for l in (log.read_text(errors="replace").splitlines() if log.exists() else [])
          for m in [re.match(r"host: frame \d+ work ([\d.]+) ms", l)] if m]
    return ms


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--motor", required=True); ap.add_argument("--dados", required=True); ap.add_argument("--sram", required=True)
    ap.add_argument("--slot", type=int, default=3); ap.add_argument("--saida", required=True); ap.add_argument("--display", default=":99")
    ap.add_argument("--segundos", type=int, default=40); ap.add_argument("--razao", type=float, default=1.5)
    a = ap.parse_args()
    med = {}
    for largura in ("off", "16:9"):
        ms = rodar(a, largura)
        if len(ms) < 200:
            print("poucas medidas em %s (%d): o motor rodou?" % (largura, len(ms))); return 1
        med[largura] = statistics.quantiles(ms, n=10)[8]
        print("%s: %d passadas com trabalho >= 1 ms, mediana %.1f ms, p90 %.1f ms, acima de 25 ms: %d"
              % (largura, len(ms), statistics.median(ms), med[largura], sum(1 for x in ms if x > 25)))
    r = med["16:9"] / med["off"]
    ok = r <= a.razao
    print("razão 16:9 / 4:3 dos p90: %.2f (limite %.2f) -> %s" % (r, a.razao, "ok" if ok else "FALHOU"))
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
