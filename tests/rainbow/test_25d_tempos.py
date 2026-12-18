#!/usr/bin/env python3
"""R06: tools/te_25d_tempos.py summarises CT_25D_TEMPOS lines (synthetic times, no game data)."""
import json, subprocess, sys, tempfile
from pathlib import Path

TOOL = Path(__file__).resolve().parents[2] / "tools" / "te_25d_tempos.py"
checks = 0
with tempfile.TemporaryDirectory(prefix="trs-25d-tempos-") as d:
    times = Path(d) / "tempos.txt"
    # 100 frames 398 x 2: 1..100 ms; 3 frames 256 x 1; one broken line.
    lines = ["3 398 2 %.3f" % (i + 1) for i in range(100)] + ["4 256 1 2.0", "4 256 1 4.0", "4 256 1 6.0", "lixo"]
    times.write_text("\n".join(lines) + "\n")
    out = Path(d) / "r.json"
    p = subprocess.run([sys.executable, "-I", str(TOOL), str(times), "--json", str(out)], capture_output=True, text=True)
    assert p.returncode == 0, p.stderr
    r = json.loads(out.read_text())
    g = {(x["width"], x["scale"]): x for x in r["groups"]}
    a = g[(398, 2)]
    assert a["frames"] == 100 and a["p50"] == 51.0 and a["p95"] == 95.0 and a["p99"] == 99.0 and a["max"] == 100.0; checks += 1
    assert a["over_12"] == 88 and a["over_16_67"] == 84 and a["over_33_3"] == 67 and a["over_50"] == 50; checks += 1
    b = g[(256, 1)]
    assert b["frames"] == 3 and b["mean"] == 4.0 and b["p50"] == 4.0 and b["over_12"] == 0; checks += 1
    assert r["unreadable"] == 1 and r["machine"]["cpus"]; checks += 1
    assert "width 398 scale 2: frames=100" in p.stdout; checks += 1
    # Negative: an empty file has no groups (exit 1); no argument prints the usage (exit 2).
    empty = Path(d) / "vazio.txt"; empty.write_text("")
    assert subprocess.run([sys.executable, "-I", str(TOOL), str(empty)], capture_output=True).returncode == 1; checks += 1
    assert subprocess.run([sys.executable, "-I", str(TOOL)], capture_output=True).returncode == 2; checks += 1
print("25d tempos: %d verificações" % checks)
