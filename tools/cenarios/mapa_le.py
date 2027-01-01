"""Lê a foto do mapa do mundo (ano 1000) e grava ONDE fica cada coisa: mapa_le.py FOTO SAIDA.npz [conferencia.png] [MODELO]

MODELO: a foto do ano 1000, de onde saem os recortes das peças que se repetem, para ler o mapa de outra época.

FOTO tem B.png (a camada do chão por cima) e D.png (a das coisas altas por cima), 1536 x 1024, tiradas da ROM de quem faz. São imagens
do jogo: não vão para o Git nem para o pacote. O que sai daqui são contornos e lugares; nenhuma cor do jogo passa adiante.
"""
import os
import sys

import numpy as np
from PIL import Image, ImageDraw
from scipy import ndimage as N
from scipy.signal import fftconvolve

W, H = 1536, 1024
FUNDO = [(24, 33, 66), (24, 41, 66), (24, 33, 57), (24, 24, 57)]
RASO = [(16, 66, 107), (16, 49, 90), (16, 57, 90), (24, 41, 90)]
ESPUMA = [(49, 99, 107), (165, 173, 206), (198, 206, 206)]
AREIA = [(198, 181, 165), (198, 165, 123), (156, 140, 107), (173, 148, 115)]
DESERTO = [(181, 140, 107), (189, 156, 107), (173, 132, 107), (214, 173, 107)]
GRAMA = [(66, 132, 66), (74, 140, 66), (99, 148, 66), (57, 115, 66)]
MATA = [(16, 57, 49), (16, 24, 33), (8, 99, 41), (8, 82, 49), (123, 165, 90)]
SERRA = [(148, 82, 41), (115, 74, 41), (156, 107, 74), (41, 33, 24), (115, 74, 57), (90, 49, 41), (66, 33, 24)]
# peças que se repetem: o nome, o pedaço da foto onde está a primeira e o mínimo de semelhança (a cor do telhado muda)
PECAS = {"arco": (336, 238, 56, 64, .70), "meio_arco": (345, 240, 44, 26, .70), "porto": (390, 312, 48, 30, .66), "alto": (410, 290, 32, 26, .9), "duas": (416, 244, 32, 26, .85),
         "disco": (330, 408, 26, 24, .9), "poco": (376, 288, 16, 12, .95), "pinho": (396, 243, 7, 14, .66)}


def e(im, cores):
    return np.any([np.all(im == c, -1) for c in cores], 0)


def maiores(m, minimo, borda=None):
    r, n = N.label(m, np.ones((3, 3)))
    t = np.bincount(r.ravel(), minlength=n + 1)
    fica = t >= minimo
    fica[0] = False
    return fica[r]


def acha(L, x, y, w, h, limite, modelo, maximo=400):
    t = modelo[y:y + h, x:x + w]
    t = t - t.mean()
    um = np.ones_like(t)
    s, s2 = fftconvolve(L, um, "valid"), fftconvolve(L * L, um, "valid")
    q = fftconvolve(L, t[::-1, ::-1], "valid") / (np.sqrt(np.maximum(s2 - s * s / t.size, 1)) * np.sqrt((t * t).sum()))
    r = []
    while len(r) < maximo:
        i = np.unravel_index(q.argmax(), q.shape)
        if q[i] < limite:
            break
        r.append((int(i[1]), int(i[0])))
        q[max(0, i[0] - h // 2):i[0] + h // 2 + 1, max(0, i[1] - w // 2):i[1] + w // 2 + 1] = -1
    return r


def principal(foto, saida, conf=None, modelo=None):
    B, D = (np.asarray(Image.open(os.path.join(foto, n + ".png")).convert("RGB")).astype(int) for n in "BD")
    some = e(D, FUNDO + RASO)                                                # (a camada do chão guarda peças de eventos sob o mar)
    some = np.kron(some.reshape(H // 16, 16, W // 16, 16).all((1, 3)), np.ones((16, 16), bool))
    B = np.where(some[..., None], D, B)
    fundo = e(B, FUNDO)
    mar = fundo | e(B, RASO) | e(B, ESPUMA)
    mar = ~N.binary_opening(~maiores(mar, 1500), iterations=1)
    mar[[0, 1, -2, -1]] = True
    mar[:, [0, 1, -2, -1]] = True
    lago = maiores(N.binary_opening(e(B, [(49, 99, 107)]) & ~N.binary_dilation(mar, iterations=6), iterations=1), 25)
    lago = N.binary_closing(lago, iterations=2)
    raso = mar & ~N.binary_opening(N.binary_closing(fundo, iterations=2), iterations=2)
    raso[[0, 1, 2, -3, -2, -1]] = raso[:, [0, 1, 2, -3, -2, -1]] = False
    # o que é terra amarela: a praia encosta no mar; o deserto é largo; a trilha é fina
    terra = ~mar
    dm = N.distance_transform_edt(terra)
    am = N.binary_closing(e(B, AREIA + DESERTO), iterations=1) & terra
    des = N.binary_closing(N.binary_opening(N.uniform_filter(e(B, DESERTO).astype(float), 5) > .55, iterations=3), iterations=3)
    des = maiores(des & (dm > 9), 300)
    clara = N.uniform_filter(e(B, AREIA).astype(float), 5) > .34
    praia = maiores((clara | (dm < 4)) & terra & ~des, 200)
    r, _ = N.label(praia, np.ones((3, 3)))
    toca = np.unique(r[N.binary_dilation(mar, iterations=2) & praia])
    praia = np.isin(r, toca[toca > 0]) & (dm < 22)
    verde = e(B, GRAMA + MATA) & terra
    alto = N.binary_closing(N.uniform_filter(verde.astype(float), 5) > .55, iterations=2) | des | lago
    alto = N.binary_fill_holes(maiores(alto, 300)) & terra & (dm > 5)
    serra = N.binary_opening(N.binary_closing(maiores(N.uniform_filter(e(D, SERRA).astype(float), 5) > .5, 500), iterations=3), iterations=2)
    alto = N.binary_closing(np.pad(alto | (N.binary_erosion(serra, iterations=3) & (dm > 9)), 6), iterations=5)[6:-6, 6:-6] & terra & (dm > 5)
    alto |= terra & ~praia & ((dm > 17) | ~N.binary_dilation(praia, iterations=9))  # (penhasco, só junto da praia)
    alto = N.binary_opening(alto, iterations=1)
    for x, y in ((0, 0), (32, 560)):                                         # (a praia ao pé da muralha dos dois portos)
        f = np.s_[343 + y:358 + y, 380 + x:446 + x]
        praia[f] |= terra[f]
        alto[f] = False
    praia &= ~alto
    penha = terra & ~alto & ~praia
    trilha = maiores(am & ~des & ~N.binary_dilation(~alto, iterations=3), 40) & ~N.binary_dilation(des, iterations=4)
    trilha[165:205, 245:295] = False                                         # (o pátio do castelo)
    mata = N.binary_closing(e(D, MATA), iterations=2)
    mata = maiores(N.binary_opening(mata, iterations=4), 300)
    mata = (N.gaussian_filter(mata.astype(float), 2) > .47) & alto
    # os bosques do ano 600 em volta de um poço escuro: o poço, e o pinhal que o cerca
    fosso = maiores(N.binary_opening(e(D, [(16, 24, 33)]), iterations=4), 900)
    r, _ = N.label(mata)
    pinhal = mata & np.isin(r, np.unique(r[fosso & mata])[1 if (fosso & mata & (r == 0)).any() else 0:]) if fosso.any() else fosso
    L = D.mean(-1)
    MO = np.asarray(Image.open(os.path.join(modelo, "D.png")).convert("RGB")).astype(int).mean(-1) if modelo else L
    pec = {}
    for k, (x, y, w, h, lim) in PECAS.items():
        pec[k] = np.array([(a - x, b - y) for a, b in acha(L, x, y, w, h, lim, MO)])
    pin = pec.pop("pinho") + (396, 243)
    pin = np.array([(x + 3, y + 13) for x, y in pin if not N.binary_erosion(mata, iterations=2)[min(y + 8, H - 1), min(x + 3, W - 1)] and alto[min(y + 12, H - 1), min(x + 3, W - 1)]])
    np.savez_compressed(saida, mar=mar, raso=raso, lago=lago, alto=alto, praia=praia, penha=penha, deserto=des, trilha=trilha, mata=mata, serra=serra, pinho=pin, **({"fosso": fosso, "pinhal": pinhal} if fosso.any() else {}), **{"p_" + k: v for k, v in pec.items()})
    for k, v in pec.items():
        print(k, v.tolist())
    print("pinheiros", len(pin), {k: int(v.sum()) for k, v in dict(mar=mar, alto=alto, praia=praia, penha=penha, deserto=des, trilha=trilha, mata=mata, serra=serra, lago=lago).items()})
    if conf:
        c = np.zeros((H, W, 3), np.uint8)
        for m, q in ((mar, (20, 30, 60)), (raso, (20, 70, 110)), (alto, (90, 160, 80)), (praia, (230, 210, 160)), (penha, (130, 80, 60)), (des, (210, 160, 90)), (lago, (60, 130, 200)), (mata, (20, 90, 40)),
                     (trilha, (255, 240, 120)), (serra, (160, 60, 30)), (pinhal, (10, 60, 50)), (fosso, (0, 0, 0))):
            c[m] = q
        im = Image.fromarray(c)
        d = ImageDraw.Draw(im)
        for x, y in pin:
            d.ellipse((x - 2, y - 2, x + 2, y + 2), fill=(255, 0, 255))
        for k, v in pec.items():
            x, y, w, h, _ = PECAS[k]
            for a, b in v:
                d.rectangle((x + a, y + b, x + a + w, y + b + h), outline=(255, 255, 255))
        im.save(conf)


if __name__ == "__main__":
    principal(*sys.argv[1:])
