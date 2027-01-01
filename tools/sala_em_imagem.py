#!/usr/bin/env python3
"""Troca salas 3D da Dobra Viva por imagens prontas, na cópia que vai no pacote (docs/SALAS_EM_IMAGEM_PROVA.md).

    python3 -I tools/sala_em_imagem.py GRAVADOR PASTA [sala ...]

GRAVADOR = motor/tools/sala_imagem.c compilado; PASTA = .../dobra_viva/mundo_25d/salas (é mudada no lugar: use uma cópia).
Cada sala passa a ter relevo_<sala>.webp (a cor), fundo_<sala>.webp (a distância de cada ponto) e um relevo_<sala>.txt sem
peças; apoios, rampas, saídas e a luz nos personagens continuam os mesmos.
"""
import os
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor

import numpy as np
from PIL import Image

# de onde a câmera olha: o lugar em que ela descansa no jogo (CT_CENARIO_HD_LOG=1 mostra)
# (só em pousada2, lucca_cozinha e feira7 ela anda: nessas, o meio do caminho)
CAMERA = {
    "mercado": (96, 113), "pousada2": (112, 113), "bilheteria": (112, 113), "cafe53": (112, 113), "casa15": (128, 113),
    "casa56": (112, 113), "casa61": (112, 113), "feira7": (128, 129), "feira8": (128, 113), "loja39": (80, 113),
    "lucca_cozinha": (128, 137), "lucca_pais": (96, 129), "lucca_quarto": (112, 129), "sala": (104, 105),
    "vizinho": (112, 129),
}

LADO = 280                                                   # pixels do mapa


def passos(v):
    """16 bits por ponto -> a mudança do passo ao longo da linha (+32768), em vermelho e verde: quase tudo igual, comprime bem."""
    v = v.astype(np.int64)
    d = np.diff(v, axis=1, prepend=0)
    dd = (np.diff(d, axis=1, prepend=0) + 32768) & 0xFFFF
    o = np.zeros(v.shape + (3,), np.uint8)
    o[..., 0], o[..., 1] = dd >> 8, dd & 255
    return o


def desfaz(o):
    dd = (o[..., 0].astype(np.int64) << 8 | o[..., 1]) - 32768
    return np.cumsum(np.cumsum(dd, axis=1) & 0xFFFF, axis=1) & 0xFFFF


def grava(gravador, pasta, sala):
    txt = os.path.join(pasta, "relevo_%s.txt" % sala)
    with open(txt, encoding="utf-8") as f:
        linhas = [l.rstrip("\n") for l in f if not l.startswith("quadro ")]
    if any(l.startswith("imagem ") for l in linhas):
        return sala + ": já é imagem"
    with tempfile.TemporaryDirectory() as t:
        r = subprocess.run([gravador, pasta, "relevo_%s.txt" % sala, *map(str, CAMERA[sala]), os.path.join(t, "s")],
                           check=True, capture_output=True, text=True).stdout.split()
        w, h = int(r[0]), int(r[1])
        cor = Image.open(os.path.join(t, "s.ppm")).convert("RGB")
        z = np.fromfile(os.path.join(t, "s.z"), "<u2").reshape(h, w)
    ys, xs = np.nonzero(z)                                   # (só até onde há sala)
    meio = int(r[3])                                         # (e dos lados, até onde a tela mais larga alcança: a câmera não anda para os lados)
    x0, y0 = max(int(xs.min()), meio - LADO * 4), int(ys.min())
    w, h = min(int(xs.max()) + 1, meio + LADO * 4) - x0, int(ys.max()) + 1 - y0
    cor, z = cor.crop((x0, y0, x0 + w, y0 + h)), z[y0:y0 + h, x0:x0 + w]
    r[3], r[4] = str(int(r[3]) - x0), str(int(r[4]) - y0)
    fundo = passos(z)
    a, b = os.path.join(pasta, "relevo_%s.webp" % sala), os.path.join(pasta, "fundo_%s.webp" % sala)
    cor.save(a, "WEBP", quality=95, method=6)
    Image.fromarray(fundo).save(b, "WEBP", lossless=True, quality=100, method=6)
    if not np.array_equal(desfaz(np.asarray(Image.open(b).convert("RGB"))), z):
        raise SystemExit(sala + ": a distância gravada não voltou igual")
    i = next(i for i, l in enumerate(linhas) if l.startswith("atlas ")) + 1
    linhas.insert(i, "imagem fundo_%s.png %s" % (sala, " ".join(r[2:])))
    linhas[0] = "# pecas (%s) ja desenhadas numa imagem: tools/sala_em_imagem.py" % sala
    with open(txt, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(linhas) + "\n")
    return ("%s: %d x %d, cor %d KB, distância %d KB" % (sala, w, h, os.path.getsize(a) // 1024, os.path.getsize(b) // 1024))


if __name__ == "__main__":
    if len(sys.argv) < 3:
        raise SystemExit(__doc__)
    with ThreadPoolExecutor(min(4, os.cpu_count() or 1)) as ex:
        for l in ex.map(lambda s: grava(sys.argv[1], sys.argv[2], s), sys.argv[3:] or sorted(CAMERA)):
            print(l, flush=True)
