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
    "vizinho": (112, 129), "aberta": (80, 89), "fechada": (80, 89), "feira434": (128, 113), "feira6": (128, 129),
    "prefeito_2f": (112, 105), "prefeito_1f": (200, 113), "lucca_salao": (96, 97), "lucca_oficina": (128, 177),
    "pousada1": (128, 145), "feira5": (384, 233), "feira439": (384, 185),
}
# onde a câmera sobe e desce: gravado de mais longe (o jogo usa 520), para nada crescer nem encolher pelo caminho, nem o
# personagem sair da tela na borda de baixo
LONGE = dict.fromkeys(("feira5", "feira439", "feira6", "feira7", "pousada1", "lucca_salao", "lucca_oficina", "lucca_cozinha"), 1600)

LADO = 280                                                   # pixels do mapa
ALTO = 160
# quanto a câmera anda para cada lado (x) e para cima e para baixo (y), onde anda
ANDA = {"feira5": (256, 130), "feira439": (256, 80), "prefeito_1f": (72, 0), "pousada1": (0, 110), "lucca_salao": (0, 50),
        "lucca_oficina": (0, 60), "lucca_cozinha": (0, 90), "feira6": (0, 20), "feira7": (0, 20)}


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


def junta(partes):
    """Põe os recortes lado a lado numa folha só: [(largura, altura)] -> posições e a medida da folha."""
    larg = max(512, max(w for w, _ in partes) + 4)
    pos, x, y, alt = [None] * len(partes), 0, 0, 0
    for i in sorted(range(len(partes)), key=lambda i: -partes[i][1]):
        w, h = partes[i]
        if x + w > larg:
            x, y, alt = 0, y + alt + 4, 0
        pos[i], x, alt = (x, y), x + w + 4, max(alt, h)
    return pos, larg, y + alt


def salva(a, b, cor, z):
    Image.fromarray(cor).save(a, "WEBP", quality=95, method=6)
    Image.fromarray(passos(z)).save(b, "WEBP", lossless=True, quality=100, method=6)
    if not np.array_equal(desfaz(np.asarray(Image.open(b).convert("RGB"))), z):
        raise SystemExit(b + ": a distância gravada não voltou igual")
    return (os.path.getsize(a) + os.path.getsize(b)) // 1024


def grava(gravador, pasta, sala):
    txt = os.path.join(pasta, "relevo_%s.txt" % sala)
    with open(txt, encoding="utf-8") as f:
        linhas = [l.rstrip("\n") for l in f if not l.startswith("quadro ")]
    if any(l.startswith("imagem ") for l in linhas):
        return sala + ": já é imagem"
    with tempfile.TemporaryDirectory() as t:
        saida = subprocess.run([gravador, pasta, "relevo_%s.txt" % sala, *map(str, CAMERA[sala]), os.path.join(t, "s"), str(LONGE.get(sala, 520))],
                               check=True, capture_output=True, text=True).stdout.splitlines()
        r = saida[0].split()

        def le(n, w, h):
            return (np.fromfile(os.path.join(t, "s%d.cor" % n), np.uint8).reshape(h, w, 3),
                    np.fromfile(os.path.join(t, "s%d.z" % n), "<u2").reshape(h, w))
        cor, z = le(0, int(r[0]), int(r[1]))
        mudam = []
        for l in saida[1:]:
            n, x, y, w, h = map(int, l.split())
            mudam.append((n, x, y) + le(n, w, h))
    ys, xs = np.nonzero(z)                                   # (só até onde há sala)
    meio = int(r[3])                                         # (e dos lados, até onde a tela mais larga alcança)
    lado, alto = ((a + b) * 4 for a, b in zip((LADO, ALTO), ANDA.get(sala, (0, 0))))
    x0, y0 = max(int(xs.min()), meio - lado), max(int(ys.min()), int(r[4]) - alto)
    x1, y1 = min(int(xs.max()) + 1, meio + lado), min(int(ys.max()) + 1, int(r[4]) + alto)
    cor, z = cor[y0:y1, x0:x1], z[y0:y1, x0:x1]
    r[3], r[4] = str(int(r[3]) - x0), str(int(r[4]) - y0)
    kb = salva(os.path.join(pasta, "relevo_%s.webp" % sala), os.path.join(pasta, "fundo_%s.webp" % sala), cor, z)
    i = next(i for i, l in enumerate(linhas) if l.startswith("atlas ")) + 1
    novas = ["imagem fundo_%s.png %s" % (sala, " ".join(r[2:]))]
    recorte = {}
    for j, (n, x, y, c, d) in enumerate(mudam):              # (um recorte que passa da borda perde o que sobra)
        d = d.copy()
        d[:max(0, y0 - y)], d[max(0, y1 - y):], d[:, :max(0, x0 - x)], d[:, max(0, x1 - x):] = 0, 0, 0, 0
        mudam[j] = (n, x, y, c, d)
    if mudam:
        justos = []
        for n, x, y, c, d in mudam:
            a, b = np.nonzero(d)
            if len(a):
                a0, a1, b0, b1 = a.min(), a.max() + 1, b.min(), b.max() + 1
                justos.append((n, x + b0, y + a0, c[a0:a1, b0:b1], d[a0:a1, b0:b1]))
        pos, w, h = junta([d.shape[::-1] for *_, d in justos])
        fc, fz = np.zeros((h, w, 3), np.uint8), np.zeros((h, w), np.uint16)
        for (n, x, y, c, d), (sx, sy) in zip(justos, pos):
            c = np.where((d > 0)[..., None], c, c[d > 0].mean(0).astype(np.uint8))   # (em volta, a cor média: a borda não escurece)
            fc[sy:sy + d.shape[0], sx:sx + d.shape[1]], fz[sy:sy + d.shape[0], sx:sx + d.shape[1]] = c, d
            recorte[n] = "recorte %d %d %d %d %d %d" % (x - x0, y - y0, d.shape[1], d.shape[0], sx, sy)
        kb += salva(os.path.join(pasta, "recortes_%s.webp" % sala), os.path.join(pasta, "recortes_fundo_%s.webp" % sala), fc, fz)
        novas.append("recortes recortes_%s.png recortes_fundo_%s.png" % (sala, sala))
    linhas[i:i] = novas
    linhas[0] = "# pecas (%s) ja desenhadas numa imagem: tools/sala_em_imagem.py" % sala
    fim, n = [], 0
    for l in linhas:
        fim.append(l)
        if l.startswith(("quando ", "deitado")):
            n += 1
            if n in recorte:
                fim.append(recorte[n])
    with open(txt, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(fim) + "\n")
    return "%s: %d x %d, %d KB, %d partes que mudam" % (sala, x1 - x0, y1 - y0, kb, len(recorte))


if __name__ == "__main__":
    if len(sys.argv) < 3:
        raise SystemExit(__doc__)
    with ThreadPoolExecutor(min(4, os.cpu_count() or 1)) as ex:
        for l in ex.map(lambda s: grava(sys.argv[1], sys.argv[2], s), sys.argv[3:] or sorted(CAMERA)):
            print(l, flush=True)
