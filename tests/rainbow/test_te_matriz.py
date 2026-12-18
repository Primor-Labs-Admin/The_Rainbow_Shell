#!/usr/bin/env python3
"""R08: tools/te_matriz.py reads one run's folder into numbers (synthetic files, no motor, no game data)."""
import importlib.util, json, tempfile
from pathlib import Path

TOOL = Path(__file__).resolve().parents[2] / "tools" / "te_matriz.py"
spec = importlib.util.spec_from_file_location("te_matriz", TOOL)
tm = importlib.util.module_from_spec(spec); spec.loader.exec_module(tm)
checks = 0

LOG = """[visual-resumo] loc=145 quadros=1133 voxel pedido=1 desenhado=1074 (sprite na mistura de cor 802) fade=59 | largura pedida=398 na largura=1133 | 2.5D pedido=0 desenhado=0
algo no meio
[visual-resumo] loc=145 quadros=100 voxel pedido=1 desenhado=90 fade=10 | largura pedida=398 na largura=100 | 2.5D pedido=0 desenhado=0
[visual-resumo] loc=7 quadros=50 voxel pedido=1 desenhado=0 mask=50 | largura pedida=398 na largura=40 | 2.5D pedido=0 desenhado=0
[visual-resumo] loc=9 quadros=xx voxel pedido=1 desenhado=0 | largura pedida=398 na largura=0 | 2.5D pedido=0 desenhado=0
[voxel-bench] loc=145 width=398 frames=600 mean_ms=4.70 worst_ms=6.40
[voxel-bench] loc=7 width=398 frames=60 mean_ms=3.10 worst_ms=9.90
Segmentation fault (core dumped)
"""

# resumo_visual: sums per location, skips lines that do not parse (loc 9 has a broken count).
v = tm.resumo_visual(LOG)
assert set(v) == {"145", "7"}; checks += 1
assert v["145"] == {"quadros": 1233, "voxel": 1164, "na_largura": 1233, "2.5d": 0}; checks += 1
assert v["7"] == {"quadros": 50, "voxel": 0, "na_largura": 40, "2.5d": 0}; checks += 1
assert tm.resumo_visual("nada aqui\n") == {}; checks += 1

# longo_script: blocks of ~15 s, memory after each block, ends with quit.
s = tm.longo_script(1)
assert s.count("mem m") == 1 + 4 and s.count("press y") == 4 and s.rstrip().endswith("quit"); checks += 1
assert tm.longo_script(0.01).count("press y") == 1; checks += 1

with tempfile.TemporaryDirectory(prefix="trs-matriz-") as d:
    pasta = Path(d) / "c00"; pasta.mkdir()
    (pasta / "motor.log").write_text(LOG)
    (pasta / "a.gaps").write_text(json.dumps({"seconds": 3, "frames": 180, "worst_ms": 20.6, "over_100ms": [],
                                              "p50_ms": 16.7, "p95_ms": 18.5, "p99_ms": 19.9, "over_25ms": 0}))
    (pasta / "b.gaps").write_text(json.dumps({"seconds": 3, "frames": 150, "worst_ms": 140.2, "over_100ms": [[1.2, 0.1402]],
                                              "p50_ms": 16.8, "p95_ms": 30.1, "p99_ms": 60.0, "over_25ms": 7}))
    (pasta / "m.mem").write_text("30.0 58000\n2.0 57000\n15.0 61440\n")
    (pasta / "tempos25d.txt").write_text("".join("%d 398 2 %.1f\n" % (i, 4.0 + (i % 10) * 0.1) for i in range(100))
                                         + "5 398 1 9.0\nlixo\n")
    env = {"CT_TE_NATIVE_WIDE": "16:9", "CT_TE_NATIVE_VOXEL": "1"}
    r = tm.colher(pasta, "16:9 voxel", env, "te_host: x\nmotor: 0\n", 0, 31.0)
    assert r["quadros_por_s"] == 55.0 and r["pior_espera_ms"] == 140.2 and r["pausas_100ms"] == 1; checks += 1
    assert r["p95_ms_pior_trecho"] == 30.1 and r["p99_ms_pior_trecho"] == 60.0 and r["esperas_25ms"] == 7; checks += 1
    # memory: first sample in time, last in time, and the largest (KiB -> MiB).
    assert r["rss_mib_inicio"] == round(57000 / 1024, 1) and r["rss_mib_fim"] == round(58000 / 1024, 1) and r["rss_mib_max"] == 60.0; checks += 1
    t = r["2.5d_ms_por_escala"]
    assert t["2"]["quadros"] == 100 and t["2"]["p50"] == 4.5 and t["2"]["max"] == 4.9 and t["1"]["quadros"] == 1; checks += 1
    assert r["voxel_ms"] == {"media": 4.7, "pior": 9.9}; checks += 1
    assert r["fim"] == "motor: 0" and not r["saiu_antes"]; checks += 1
    assert len(r["erros"]) == 1 and "Segmentation" in r["erros"][0]; checks += 1
    row = tm.linha(r)
    assert "| 16:9 voxel | 55.0 | 30.1 | 140.2 | 7 | 1 | voxel 1164/1283 |" in row and "k1 p50 9.0" in row and "57000" not in row; checks += 1

    # Negative: an empty folder and a motor that left early give no numbers and say how it ended.
    vazia = Path(d) / "c01"; vazia.mkdir()
    r2 = tm.colher(vazia, "16:9 2D", {"CT_TE_NATIVE_WIDE": "16:9"}, "motor saiu (139) antes do fim\n", 1, 3.0)
    assert r2["saiu_antes"] and r2["fim"].startswith("motor saiu") and "quadros_por_s" not in r2 and r2["visual"] == {}; checks += 1
    assert "| 16:9 2D | - | - | - | - | - | 2D |" in tm.linha(r2); checks += 1
    r3 = tm.colher(vazia, "x", {}, "", 2, 0.1)
    assert r3["fim"] == "te_host 2"; checks += 1
    # A motor that refuses to start (exit 75) says why in the report.
    recusa = Path(d) / "c02"; recusa.mkdir()
    (recusa / "motor.log").write_text("FAIL: tables: no table pack (ct_tables.dat beside the assets)\n")
    r4 = tm.colher(recusa, "16:9 2D", {}, "motor: 75\n", 0, 1.0)
    assert r4["fim"] == "motor: 75" and r4["erros"] and r4["erros"][0].startswith("FAIL: tables"); checks += 1

print("te_matriz: %d verificações" % checks)
