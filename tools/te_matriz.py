#!/usr/bin/env python3
"""R08: the presentation matrix and a long session, measured on the player's own machine (Linux).

Runs the installed motor as the Abalone runs it (tools/te_host.py: embedded session, the Abalone interface on), from
the player's own prepared data and a COPY of the player's own save, in every width (4:3, 16:10, 16:9, 21:9) and look
(2D, 2.5D leve and luz, voxel), walking for a few seconds in each. Writes numbers only -- no picture, no save, no
game data -- to SAIDA/relatorio.md and SAIDA/dados.json:

- the engine's frame pacing (te_host `gaps`): frames per second it published, p50/p95/p99 and worst wait between
  frames, waits over 25 ms (a frame missed at 60 Hz) and over 100 ms (a pause);
- what was drawn against what was asked ([visual-resumo], R07);
- the 2.5D renderer's own time per frame and the scale the adaptive step chose (CT_25D_TEMPOS);
- the voxel diorama's own time (CT_TE_VOXEL_BENCH);
- the motor's resident memory at the start and the end (Linux /proc), and how it ended.

It measures the motor (CPU). The Abalone's own drawing on the GPU (scaling, filters, the window) is not in these
numbers. Nothing here is a homologation: it is a measurement with its context (CPU, cores, memory, system).

Usage (python3 -I):
  te_matriz.py --motor BIN --dados DADOS --sram SAVE --slot N --saida SAIDA [--rapido] [--longo MIN] [--display :0]
  --rapido: 16:9 only, every look (4 runs). --longo MIN: also two sessions of MIN minutes each (the recommended look
  and the voxel), walking and opening the menu, memory every ~15 s.
"""
import argparse, json, os, platform, re, subprocess, sys, time
from pathlib import Path

HERE = Path(__file__).resolve().parent
LARGURAS = [("4:3", "off"), ("16:10", "16:10"), ("16:9", "16:9"), ("21:9", "21:9")]
LOOKS = [("2D", {}), ("2.5D leve", {"CT_TE_NATIVE_DEPTH": "leve"}), ("2.5D luz", {"CT_TE_NATIVE_DEPTH": "luz"}),
         ("voxel", {"CT_TE_NATIVE_VOXEL": "1"})]
ESCALAS = ["v1_000", "v3_000", "v4_000"]          # (besides v2_000, the Abalone's default) at 16:9

WALK = """wait 14
mem m
down left
gaps a 3
up left
down right
gaps b 3
up right
down up
gaps c 3
up up
down down
gaps d 3
up down
gaps e 4
mem m
quit
"""


def longo_script(minutes):
    blocks = max(1, int(minutes * 60 / 15))
    lines = ["wait 14", "mem m"]
    for i in range(blocks):
        lines += ["down left", "gaps l%04d 4" % i, "up left", "down right", "gaps r%04d 4" % i, "up right",
                  "press y", "wait 1.6", "press b", "wait 1.2", "gaps s%04d 3" % i, "mem m"]
    return "\n".join(lines + ["quit"]) + "\n"


def sistema():
    s = {"so": platform.platform(), "python": platform.python_version()}
    try:
        cpu = [l.split(":", 1)[1].strip() for l in open("/proc/cpuinfo") if l.startswith("model name")]
        s["cpu"] = cpu[0] if cpu else "?"; s["cpus_logicas"] = len(cpu) or os.cpu_count()
    except OSError:
        s["cpu"] = platform.processor(); s["cpus_logicas"] = os.cpu_count()
    try:
        for l in open("/proc/meminfo"):
            if l.startswith("MemTotal:"): s["memoria_gib"] = round(int(l.split()[1]) / 1048576, 1)
    except OSError:
        pass
    try:
        out = subprocess.run(["lspci"], capture_output=True, text=True, timeout=10).stdout
        s["gpu"] = "; ".join(l.split(": ", 1)[1] for l in out.splitlines() if re.search(r"VGA|3D|Display", l)) or "?"
    except (OSError, subprocess.SubprocessError):
        s["gpu"] = "? (lspci ausente)"
    return s


def resumo_visual(log):
    agg = {}
    for l in log.splitlines():
        m = re.match(r"\[visual-resumo\] loc=(\d+) quadros=(\d+) voxel pedido=(\d) desenhado=(\d+).*?\| largura pedida=(\d+) "
                     r"na largura=(\d+) \| 2\.5D pedido=(\d) desenhado=(\d+)", l)
        if not m: continue
        loc, n, vp, vd, wp, wn, dp, dd = m.groups()
        a = agg.setdefault(loc, [0, 0, 0, 0]); a[0] += int(n); a[1] += int(vd); a[2] += int(wn); a[3] += int(dd)
    return {loc: {"quadros": a[0], "voxel": a[1], "na_largura": a[2], "2.5d": a[3]} for loc, a in agg.items()}


def run(a, nome, env_extra, script, pasta):
    pasta.mkdir(parents=True, exist_ok=True, mode=0o700)
    env = dict(env_extra)
    env.setdefault("CT_TE_NATIVE_EFFECT", "v2_000")
    if env.get("CT_TE_NATIVE_DEPTH"): env["CT_25D_TEMPOS"] = str(pasta / "tempos25d.txt")
    if env.get("CT_TE_NATIVE_VOXEL") == "1": env["CT_TE_VOXEL_BENCH"] = "1"
    (pasta / "env.txt").write_text("".join("%s=%s\n" % kv for kv in env.items()))
    (pasta / "roteiro.txt").write_text(script)
    t = time.time()
    r = subprocess.run([sys.executable, "-I", str(HERE / "te_host.py"), "--motor", a.motor, "--dados", a.dados, "--sram", a.sram,
                        "--saida", str(pasta), "--slot", str(a.slot), "--ui", "--display", a.display,
                        "--env", str(pasta / "env.txt"), str(pasta / "roteiro.txt")], capture_output=True, text=True)
    sem_caminho = {k: (Path(v).name if k == "CT_25D_TEMPOS" else v) for k, v in env.items()}   # no home path in the report
    return colher(pasta, nome, sem_caminho, r.stdout, r.returncode, round(time.time() - t, 1))


def colher(pasta, nome, env, stdout, returncode, segundos):
    """Reads one run's folder (gaps, mem, motor.log, tempos25d.txt) and te_host's output into numbers."""
    res = {"nome": nome, "env": env, "segundos": segundos}
    fim = [l for l in stdout.splitlines() if l.startswith("motor:") or l.startswith("motor saiu")]
    res["fim"] = fim[-1] if fim else ("te_host %d" % returncode)
    res["saiu_antes"] = any(l.startswith("motor saiu") for l in stdout.splitlines())
    gaps = [json.loads(g.read_text()) for g in sorted(pasta.glob("*.gaps"))]
    if gaps:
        secs = sum(g["seconds"] for g in gaps); fr = sum(g["frames"] for g in gaps)
        p95 = [g.get("p95_ms") for g in gaps if g.get("p95_ms") is not None]
        p99 = [g.get("p99_ms") for g in gaps if g.get("p99_ms") is not None]
        res["quadros_por_s"] = round(fr / secs, 1) if secs else None
        res["pior_espera_ms"] = max(g["worst_ms"] for g in gaps)
        res["p95_ms_pior_trecho"] = max(p95) if p95 else None
        res["p99_ms_pior_trecho"] = max(p99) if p99 else None
        res["esperas_25ms"] = sum(g.get("over_25ms", 0) for g in gaps)
        res["pausas_100ms"] = sum(len(g["over_100ms"]) for g in gaps)
    mem = []
    for f in pasta.glob("*.mem"):
        mem += [tuple(map(float, l.split())) for l in f.read_text().split("\n") if l.strip()]
    mem.sort()
    if mem: res["rss_mib_inicio"] = round(mem[0][1] / 1024, 1); res["rss_mib_fim"] = round(mem[-1][1] / 1024, 1)
    if len(mem) > 2: res["rss_mib_max"] = round(max(m[1] for m in mem) / 1024, 1)
    log = (pasta / "motor.log").read_text(errors="replace") if (pasta / "motor.log").exists() else ""
    res["visual"] = resumo_visual(log)
    tf = pasta / "tempos25d.txt"
    if tf.exists():
        ms = {}
        for l in tf.read_text().splitlines():
            p = l.split()
            if len(p) == 4: ms.setdefault(p[2], []).append(float(p[3]))
        res["2.5d_ms_por_escala"] = {k: {"quadros": len(v), "p50": round(sorted(v)[len(v) // 2], 2),
                                         "p95": round(sorted(v)[int(len(v) * 0.95)], 2), "max": round(max(v), 2)} for k, v in ms.items()}
    vb = re.findall(r"\[voxel-bench\] loc=(\d+) width=(\d+) frames=(\d+) mean_ms=([\d.]+) worst_ms=([\d.]+)", log)
    if vb: res["voxel_ms"] = {"media": max(float(x[3]) for x in vb), "pior": max(float(x[4]) for x in vb)}
    res["erros"] = [l for l in log.splitlines() if re.search(r"(?i)segmentation|abort|assert|fatal|^FAIL", l)][:5]
    return res


def linha(r):
    v = sum(x["voxel"] for x in r["visual"].values()); q = sum(x["quadros"] for x in r["visual"].values())
    d = sum(x["2.5d"] for x in r["visual"].values())
    pedido = r["env"]
    desenho = ("voxel %d/%d" % (v, q) if pedido.get("CT_TE_NATIVE_VOXEL") == "1" else
               "2.5D %d/%d" % (d, q) if pedido.get("CT_TE_NATIVE_DEPTH") else "2D")
    t25 = r.get("2.5d_ms_por_escala", {})
    t25s = ", ".join("k%s p50 %.1f p95 %.1f" % (k, x["p50"], x["p95"]) for k, x in sorted(t25.items())) or "-"
    vx = r.get("voxel_ms"); vxs = "média %.1f pior %.1f" % (vx["media"], vx["pior"]) if vx else "-"
    return "| %s | %s | %s | %s | %s | %s | %s | %s | %s | %s→%s | %s |" % (
        r["nome"], r.get("quadros_por_s", "-"), r.get("p95_ms_pior_trecho", "-"), r.get("pior_espera_ms", "-"),
        r.get("esperas_25ms", "-"), r.get("pausas_100ms", "-"), desenho, t25s, vxs,
        r.get("rss_mib_inicio", "-"), r.get("rss_mib_fim", "-"), r["fim"])


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--motor", required=True); ap.add_argument("--dados", required=True)
    ap.add_argument("--sram", required=True); ap.add_argument("--slot", type=int, required=True)
    ap.add_argument("--saida", required=True); ap.add_argument("--rapido", action="store_true")
    ap.add_argument("--longo", type=float, default=0); ap.add_argument("--display", default=os.environ.get("DISPLAY", ":0"))
    a = ap.parse_args()
    out = Path(a.saida).resolve()
    if out.exists() and any(out.iterdir()): sys.exit("a pasta de saída precisa estar vazia: %s" % out)
    out.mkdir(parents=True, exist_ok=True, mode=0o700)
    casos = []
    for lnome, lval in ([("16:9", "16:9")] if a.rapido else LARGURAS):
        for look, extra in LOOKS:
            casos.append(("%s %s" % (lnome, look), dict(extra, CT_TE_NATIVE_WIDE=lval)))
    if not a.rapido:
        for esc in ESCALAS:
            for look, extra in LOOKS[2:]:
                casos.append(("16:9 %s %s" % (look, esc), dict(extra, CT_TE_NATIVE_WIDE="16:9", CT_TE_NATIVE_EFFECT=esc)))
    sis = sistema(); resultados = []
    for i, (nome, env) in enumerate(casos):
        print("[%d/%d] %s" % (i + 1, len(casos), nome), flush=True)
        resultados.append(run(a, nome, env, WALK, out / ("c%02d" % i)))
    longos = []
    if a.longo > 0:
        for nome, env in [("longo recomendado (16:9, 2D)", {"CT_TE_NATIVE_WIDE": "16:9"}),
                          ("longo voxel (16:9)", {"CT_TE_NATIVE_WIDE": "16:9", "CT_TE_NATIVE_VOXEL": "1"})]:
            print("[longo] %s, %.0f min" % (nome, a.longo), flush=True)
            longos.append(run(a, nome, env, longo_script(a.longo), out / ("longo%d" % len(longos))))
    (out / "dados.json").write_text(json.dumps({"sistema": sis, "matriz": resultados, "longos": longos}, indent=1, ensure_ascii=False))
    cab = ("| Caso | quadros/s | p95 ms (pior trecho) | pior espera ms | esperas >25 ms | pausas >100 ms | desenhado | "
           "2.5D ms | voxel ms | memória MiB | fim |\n|---|---|---|---|---|---|---|---|---|---|---|")
    md = ["# Matriz de apresentação (R08), medida nesta máquina", "",
          "Sistema: %s · CPU: %s (%s lógicas) · memória: %s GiB · GPU: %s" % (
              sis["so"], sis.get("cpu"), sis.get("cpus_logicas"), sis.get("memoria_gib", "?"), sis.get("gpu")), "",
          "Mede o motor (CPU) como o Abalone o roda; o desenho do Abalone na GPU não entra. Não é homologação.", "",
          "Roteiro: 14 s para abrir o save, depois 12 s andando e 4 s parado. 60 quadros/s é o ritmo do jogo.", "", cab]
    md += [linha(r) for r in resultados]
    falhas = [r for r in resultados if r["erros"]]
    if falhas:
        md += ["", "Erros no log do motor:"] + ["- %s: %s" % (r["nome"], r["erros"][0]) for r in falhas]
    if longos:
        md += ["", "## Sessões longas", "", cab] + [linha(r) for r in longos]
        for r in longos:
            md.append("")
            md.append("- %s: memória máxima %s MiB; erros no log: %s" % (r["nome"], r.get("rss_mib_max", "-"), r["erros"] or "nenhum"))
    (out / "relatorio.md").write_text("\n".join(md) + "\n")
    print((out / "relatorio.md").read_text())


if __name__ == "__main__":
    main()
