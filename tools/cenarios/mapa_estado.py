"""A foto do mapa do mundo para mapa_le.py: mapa_estado.py ROM PASTA_FOTO [ESTADO ou "-"] [MUNDO] [CORES]

Sem ESTADO, o mapa como está na ROM. Com ele (o motor com CT_MAPA_ESTADO=arquivo grava o mundo que o jogo tem na memória), o mapa como
a história o deixou. MUNDO: 0 o ano 1000 (o de sempre), 1 o ano 600. CORES: o mundo de quem vêm as cores; o ano 600 com as do
ano 1000 é lido pelas mesmas regras de mapa_le.py. São imagens do jogo, da ROM de quem faz: não vão para o Git nem para o pacote.
"""
import os
import sys

import numpy as np
from PIL import Image

sys.dont_write_bytecode = True
A = os.path.dirname(os.path.abspath(__file__))
sys.path[:0] = [A, os.path.join(A, "..", "..", "motor", "assets")]
import mapa_instala as I  # noqa: E402


def principal(rom, pasta, estado=None, mundo=0, cores=None):
    import overworld as o
    from gfx import decode_tiles
    from lz import lz_decompress
    rom = open(rom, "rb").read()
    mundo = int(mundo)
    d = o.decode_overworld(rom, mundo)[0]
    pal = o.decode_overworld(rom, mundo if cores is None else int(cores))[3]
    P = np.array([o.snes15_to_rgb(pal[i * 2] | pal[i * 2 + 1] << 8) for i in range(128)], np.uint8)
    T = np.zeros((1024, 8, 8), int)
    for k in range(7):
        if not d[k] & 0x80:
            t = np.array([list(q) for q in decode_tiles(lz_decompress(rom, o._f(o._ptr3(rom, o.SUB_FE20, d[k]))), 4)]).reshape(-1, 8, 8)[:128]
            T[k * 128:k * 128 + len(t)] = t
    s = I.chips(rom, mundo)[0] if estado in (None, "-") else np.fromfile(estado, "<u2").reshape(2, 128, 192)
    os.makedirs(pasta, exist_ok=True)
    f = []
    for bg in range(2):
        v = s[bg].astype(int)
        t = T[v & 1023]
        t = np.where((v & 0x4000)[..., None, None] > 0, t[..., ::-1], t)
        t = np.where((v & 0x8000)[..., None, None] > 0, t[..., ::-1, :], t)
        c = P[t + (v >> 10 & 7)[..., None, None] * 16]
        f.append((c.transpose(0, 2, 1, 3, 4).reshape(1024, 1536, 3), t.transpose(0, 2, 1, 3).reshape(1024, 1536) > 0))
    (a, ta), (b, _) = f
    Image.fromarray(b).save(os.path.join(pasta, "B.png"))
    Image.fromarray(np.where(ta[..., None], a, b)).save(os.path.join(pasta, "D.png"))


if __name__ == "__main__":
    principal(*sys.argv[1:])
