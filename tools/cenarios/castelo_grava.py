"""castelo_grava.py FERRAMENTAS PASTA_DAS_SALAS PLANTA...: grava as salas do castelo nos anos 1000 e 600 (instala.py), na ordem dada.

Roda na pasta de trabalho, que tem exr/c_PLANTA.exr (e _ab com a porta ou o baú aberto, _600) e foto/casCENA_0..4.ppm (CT_CEN_FOTO).
"""
import os, subprocess, sys
from unittest.mock import MagicMock
for m in ("bpy", "bmesh", "mathutils"):
    sys.modules[m] = MagicMock()
sys.dont_write_bytecode = True
F, pasta = sys.argv[1:3]
sys.path.insert(0, F)
import castelo as c
for n in sys.argv[3:]:
    p = c.PLANTAS[n]; x, y, w, h = p["area"]; l = c.lado_da(w, h); q = []
    if "porta" in p:
        v = c.vao(n)[0]; a, b = p["porta"]
        q.append("porta=exr/c_%s_ab.exr,%d,%d,%d,%d" % (n, v[0], v[1], *((p["ver"][0] - x, p["ver"][1] - y) if "ver" in p else (a - x - 8, b - y - 40))))
    if n in c.SAIDAS:
        q.append("saida=" + "/".join("%d,%d" % (a - x, b - y) for a, b in c.SAIDAS[n]))
    def i(cena, nome, tom, igual, *m):
        subprocess.run([sys.executable, F + "/instala.py", "exr/c_%s.exr" % n, "foto/cas%d" % cena, pasta, str(cena), nome] + ["%g" % k for k in (x + w / 2, y + h / 2, c.DIST, c.K, l[0], l[1])]
                       + [tom, *m, "area=%d,%d,%d,%d" % (x, y, w, h)] + q + (["igual=" + igual] if igual else []), check=True)
    i(p["cena"], "castelo_" + n, "1,1,1,1,1.05", p.get("igual", ""))
    if "ano600" in p:
        i(p["ano600"][0], "castelo_%s_600" % n, "1.06,.93,.70,.96,1.1", p["ano600"][1], *(["troca=exr/c_salao_600.exr,%d,%d" % tuple(c.tronos()[:2])] if n == "salao" else ["castelo_" + n]), "tapete=.62,1,.70")
