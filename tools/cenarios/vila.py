"""As casas de Truce no ano 600 (docs/CENARIOS_NO_BLENDER.md): os 13 cômodos do mapa que 17 cenas dividem (114 a 118 em Truce, e as casas das outras vilas), com as peças do castelo.

    blender -b --factory-startup -P RODA.py -- vila.py PLANTA SAIDA.exr [amostras]
    python vila.py grava FOTO114 PASTA_DAS_SALAS [PLANTA...]        põe no jogo o que está em exr/PLANTA.exr

Medidas em pixels do mapa, como em castelo.py: d = a linha do pé no chão, h = a altura; no mapa aparece em d - h.
"""
import math
import os
import random
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
if sys.argv[1:2] == ["grava"]:                                                # (só as medidas: sem Blender)
    from unittest.mock import MagicMock
    for m in ("bpy", "bmesh", "mathutils"):
        sys.modules[m] = MagicMock()
import bpy
import castelo as S
import comum as C
from castelo import M, Parede, bloco, mapa, ret, tubo, volta
from comum import Nos, R2

RND = random.Random(11)
CORTE = None                                                                  # a linha do mapa onde o chão acaba: o que passa dela não se vê


def apara(v, f, lim):
    """Corta os polígonos na linha d - h = lim (no Blender, -y/r2 - z/r2)."""
    s = lambda p: (-p[1] - p[2]) / R2 - lim
    vv, ff = [], []
    for q in f:
        p, o = [v[i] for i in q], []
        for a, b in zip(p, p[1:] + p[:1]):
            sa, sb = s(a), s(b)
            if sa <= 0:
                o.append(a)
            if (sa <= 0) != (sb <= 0):
                t = sa / (sa - sb)
                o.append(tuple(a[k] + (b[k] - a[k]) * t for k in range(3)))
        if len(o) > 2:
            ff.append(list(range(len(vv), len(vv) + len(o))))
            vv += o
    return vv, ff


_junta = S.Monte.junta


def junta(self, v, f, tom=None, *a, **k):
    if CORTE is not None:
        v, f = apara([tuple(p) for p in v], [list(q) for q in f], CORTE)
        if not f:
            return
    return _junta(self, v, f, tom, *a, **k)


S.Monte.junta = junta


def trama(nome, a, b, passo=1.6):
    """Esteira grossa: fios cruzados."""
    n = Nos(nome)
    v = n("ShaderNodeVectorMath", liga={0: n.objeto()}, prop={"operation": "MULTIPLY"})
    v.inputs[1].default_value = (1 / passo, 1 / passo / R2, .01)
    x = n("ShaderNodeTexChecker", liga={0: v.outputs[0]})
    x.inputs["Scale"].default_value = 1.0
    f = n.ruido(.5, 5, n.objeto(), .7)
    return n.fim(n.mistura(1.0, n.mistura(f, a, b), n.rampa(x.outputs["Fac"], (0, (.78, .78, .78)), (1, (1.08, 1.08, 1.08))), "MULTIPLY"), .95, f, .5, .8)


def materiais():
    S.materiais()
    M.update(
        muro=S.pedra("muro", (.20, .155, .12), (.50, .41, .32), grao=.22, forca=.7),
        reboco=S.liso("reboco", (.10, .078, .06), .95, varia=.5),
        viga=S.madeira("viga", (.035, .020, .012), (.13, .075, .042)),
        tabua=S.madeira("tabua", (.085, .047, .024), (.25, .15, .08)),
        carvalho=S.madeira("carvalho", (.20, .10, .032), (.50, .29, .11)),
        esteira=trama("esteira", (.24, .175, .125), (.37, .28, .205)),
        fogo=S.brasa("fogo", (1.0, .22, .025), 3.6),
        fogo2=S.brasa("fogo2", (1.0, .58, .13), 7.0),
        xadrez1=S.pano("xadrez1", (.52, .49, .38), (.68, .64, .50)),
        xadrez2=S.pano("xadrez2", (.23, .195, .15), (.33, .285, .22)),
        fumo=S.pedra("fumo", (.11, .115, .115), (.34, .35, .34), grao=.25, forca=.7),
        louca=S.liso("louca", (.78, .78, .74), .25, varia=.15),
        fruta=S.liso("fruta", (.60, .035, .03), .3, varia=.3),
        vime=S.madeira("vime", (.16, .085, .03), (.42, .25, .10)),
        pao=S.liso("pao", (.50, .27, .09), .7),
        lona=S.pano("lona", (.34, .25, .15), (.50, .38, .24)),
        livro1=S.liso("livro1", (.24, .035, .03), .6),
        livro2=S.liso("livro2", (.05, .07, .13), .6),
        livro3=S.liso("livro3", (.14, .11, .05), .6),
    )


# ---- a casa
def piso(*pts):
    """Assoalho de tábuas largas e gastas, recortado pela planta."""
    S.chao("fundo", *pts, h=-3)
    xs, ds = [p[0] for p in pts], [p[1] for p in pts]
    n = len(pts)

    def trechos(d):
        c = sorted(pts[i][0] + (d - pts[i][1]) * (pts[(i + 1) % n][0] - pts[i][0]) / (pts[(i + 1) % n][1] - pts[i][1])
                   for i in range(n) if (pts[i][1] <= d) != (pts[(i + 1) % n][1] <= d))
        return list(zip(c[::2], c[1::2]))
    for d in range(int(min(ds)), int(max(ds)), 8):
        cima, baixo = trechos(d + .01), trechos(d + 7.99)
        for i, (a, b) in enumerate(trechos(d + 4)):
            (a0, b0), (a1, b1) = (cima[i], baixo[i]) if len(cima) == len(baixo) == len(trechos(d + 4)) else ((a, b), (a, b))

            def F(x, e, h):                                                   # (a ponta da tábua acompanha o canto cortado)
                k = (e - d) / 8
                la, lb = a0 + (a1 - a0) * k, b0 + (b1 - b0) * k
                return mapa(x + (la - a) * max(0, 1 - (x - a) / 24) + (lb - b) * max(0, 1 - (b - x) / 24), e, h)
            u = a
            while u < b - .5:
                l = min(RND.uniform(26, 62), b - u)
                if b - u - l < 10:
                    l = b - u
                bloco(M["tabua"], F, u + .15, u + l - .15, d + .12, d + 7.88, -2, RND.uniform(-.25, .1), .35, RND.random())
                for x in (u + 2, u + l - 2):
                    for e in (2, 6):
                        volta(M["ferro"], lambda q, p, h: F(q, d + e + p / R2, h), x, 0, [(-.1, .45), (.2, .35), (.25, .05)], 6)
                u += l


def soleira(x0, x1, d):
    bloco(M["tabua"], mapa, x0, x1, d - 1, d + 5, -2, .5, 1.2, .95)


def esteira(x0, d0, x1, d1):
    S.chao("esteira", *ret(x0, d0, x1, d1), h=.5)


def xadrez(x0, d0, x1, d1):
    S.chao("roxo", *ret(x0, d0, x1, d1), h=.5)
    S.chao("linho", *ret(x0 + 1, d0 + 1, x1 - 1, d1 - 1), h=.56)
    S.chao("roxo", *ret(x0 + 1.8, d0 + 1.8, x1 - 1.8, d1 - 1.8), h=.62)
    b = 7
    nx, nd = round((x1 - x0 - 2 * b) / 7), round((d1 - d0 - 2 * b) / 7)
    px, pd = (x1 - x0 - 2 * b) / nx, (d1 - d0 - 2 * b) / nd
    for i in range(nx):
        for j in range(nd):
            S.chao("xadrez%d" % ((i + j) % 2 + 1), *ret(x0 + b + i * px, d0 + b + j * pd, x0 + b + i * px + px, d0 + b + j * pd + pd), h=.7)


def parede(x0, d0, x1, d1, alto=48, pilares=()):
    """Pedra bruta entre vigas de madeira."""
    F = Parede(x0, d0, x1, d1)
    L = F.larg
    fora = -6 if d0 == d1 else -2.5
    bloco(M["reboco"], F, 0, L, fora, -2.2, 0, alto, 0)
    S.pedras(M["muro"], F, 2, L - 2, 4, alto - 4, -1.2 if fora < -3 else 0, fiada=6.5)
    bloco(M["viga"], F, 0, L, fora, 1.5, alto - 5, alto, .7, .7, .1)
    bloco(M["viga"], F, 0, L, fora, 1.6, 0, 4.6, .7, .4, .1)
    g = 2.6 if L > 20 else 1.3                                                # (num trecho estreito a viga é fina)
    for u in (g, L - g, *[p - x0 for p in pilares]):
        bloco(M["viga"], F, u - g, u + g, fora, 2.4, 0, alto, .8, .5, .15)
    return F


def janela(x, d, h=32):
    """Janelinha acesa pelo dia, com a cruzeta."""
    F = lambda u, p, e: mapa(x + u, d + p / R2, h + e)
    bloco(M["dia"], F, -5.4, 5.4, -1, .3, -5, 5, 0)
    for a in (-6.6, 5.2):
        bloco(M["viga"], F, a, a + 1.4, -1, 2, -6, 6, .3, .8)
    for a in (-6.6, 5.2):
        bloco(M["viga"], F, -6.6, 6.6, -1, 2.2, a, a + 1.4, .3, .8)
    bloco(M["viga"], F, -.5, .5, 0, 1, -5, 5, .2)
    bloco(M["viga"], F, -5, 5, 0, .9, -.5, .5, .2)
    S.LUZES.append((F(0, 11, -2), (1.0, .93, .76), 11000))


def louca(x, y, d, F=None):
    """Prato pendurado: (x, y) onde ele aparece no mapa, d = a linha da parede."""
    h = d - y
    n, G = 20, F or (lambda u, p, e: mapa(x + u, d + p / R2, e))
    for r0, r1, p0, p1, m in ((0, 3.2, 1.2, 1.2, "louca"), (3.2, 4.8, 1.2, 2.2, "louca"), (4.8, 5.2, 2.2, .2, "carvalho")):
        v = [G(math.cos(i * 2 * math.pi / n) * r, p, h + math.sin(i * 2 * math.pi / n) * r * 1.1) for r, p in ((r0, p0), (r1, p1)) for i in range(n)]
        S.em(M[m]).junta(v, [[i, (i + 1) % n, n + (i + 1) % n, n + i] for i in range(n)], .7)


def louca_lado(F, h):
    G = lambda u, p, e: F(F.larg / 2 + u, p, e)
    louca(0, -h, 0, G)


def chama(x, d, h, s=1.0):
    for i, (u, alto, r) in enumerate(((-3, 6.5, 1.5), (-1.3, 11, 2.0), (1.4, 9, 1.9), (3, 5.5, 1.4), (-.6, 6, 1.5), (1, 4.6, 1.3))):
        f = i * 1.9 + x
        q = [(k / 9, u * (1 - .35 * k / 9) + math.sin(f + k * .62) * 1.1 * k / 9) for k in range(10)]
        tubo(M["fogo" if i < 4 else "fogo2"], [mapa(x + a * s, d + (.6 if i > 3 else 0) + i % 2 * .5, h + k * alto * s) for k, a in q],
             [max(.06, r * s * math.sin(math.pi * min(1, .22 + k * .78)) ** .8) for k, a in q], 10)


def vela(x, y, h):
    """Lamparina de copo; (x, y) = onde o pé dela aparece no mapa, h = a altura do tampo."""
    d = y + h
    volta(M["louca"], lambda u, p, e: mapa(x + u, d + p / R2, h + e), 0, 0, [(0, 3), (3, 3.6), (4, 3.4)], 14)
    chama(x, d, h + 4, .8)
    S.LUZES.append((mapa(x, d + 6, h + 14), (1.0, .55, .18), 5200))


def lareira(x, d):
    """Forno de pedra em forma de sino com a chaminé; d = a linha da frente."""
    F = lambda u, p, h: mapa(x + u, d - 8 + p / R2, h)
    larg = lambda h: 15.5 if h < 24 else 7.5 + 8 * math.cos(min(1, (h - 24) / 17) * math.pi / 2) ** 1.3
    h = 0
    while h < 78:
        a, r = RND.uniform(3.8, 5.4), larg(h)
        n = max(5, round(r * 1.5))
        for i in range(n):
            t0, t1 = math.pi * (i + .03) / n, math.pi * (i + .97) / n
            m = math.cos((t0 + t1) / 2) * r
            if h < 19 and abs(m) < 8.6 * math.sqrt(max(0, 1 - (max(h - 8, 0) / 12) ** 2)):
                continue
            q = []
            for e, k in ((h + .2, r), (min(h + a, 79) - .2, larg(h + a))):
                for t in (t0, t1):
                    for g in (k * RND.uniform(.97, 1.05), k * .7):
                        q.append(F(math.cos(t) * g, math.sin(t) * g * .95, e))
            S.em(M["fumo" if h < 58 else "escura" if h < 68 else "topo"]).junta(q, [[0, 2, 6, 4], [4, 6, 7, 5], [0, 4, 5, 1], [2, 3, 7, 6], [1, 3, 2, 0]], .25 + .75 * RND.random() * max(.05, 1 - max(0, h - 58) / 18))
        h += a
    volta(M["topo"], F, 0, 0, [(77.5, 7), (77.6, .1)], 16)
    bloco(M["fundo"], F, -11, 11, 1.5, 2, 0, 24, 0)
    bloco(M["fundo"], F, -11, 11, 1.5, 13, -.5, 1, 0)
    for i, (a, b) in enumerate(((-8, 7), (-6, 8), (-7, 5))):
        tubo(M["mogno"], [F(a, 12 - i * 3, 3 + i * 1.8), F(b, 11 - i * 2.4, 3.4 + i * 1.8)], 1.9, 9)
    for i in range(9):
        volta(M["brasa"], F, -7 + i * 1.75, 10 + i % 3, [(.8, 1.2), (2, 1.3), (3, .3)], 7)
    chama(x, d - 1, 5, 1.25)
    for l in (-1, 1):
        tubo(M["ferro"], [F(l * 9.5, 15, 0), F(l * 9.5, 15, 8), F(l * 11, 16, 10)], .7, 7)
    S.LUZES.append((mapa(x, d + 9, 11), (1.0, .40, .10), 16000))


def cama(x, topo):
    """Cama de madeira com a colcha de linho; topo = onde a cabeceira começa no mapa."""
    troca = M["moldura"], M["roxo"], M["ouro"]
    M["moldura"], M["roxo"], M["ouro"] = M["carvalho"], M["linho"], M["xadrez2"]
    S.cama(x, topo + 55, 40)
    M["moldura"], M["roxo"], M["ouro"] = troca


def mesa(x0, y0, x1, y1, *coisas):
    S.mesa(x0, y0, x1, y1, 14, "carvalho")
    sobre(14, *coisas)


def sobre(h, *coisas):
    for q, x, y in coisas:
        if q == "vela":
            vela(x, y, h)
        elif q == "prato":
            fruteira(x, y + h, h)
        elif q == "tigela":
            F = lambda u, p, e: mapa(x + u, y + h + p / R2, h + e)
            volta(M["barro"], F, 0, 0, [(0, 3), (2, 5), (6, 6.2), (6.6, 5.9), (3, 4.4), (2, .1)], 18, tampa=False)
            tubo(M["barro"], [F(6, 0, 5), F(8.3, 0, 4.4), F(7.6, 0, 2.2), F(5, 0, 1.6)], .7, 6)
        elif q == "pao":
            volta(M["pao"], lambda u, p, e: mapa(x + u, y + h + p / R2, h + e), 0, 0, [(0, 5.5), (1.6, 6.6), (3.6, 5.6), (5, 2.6), (5.3, .1)], 16)
            bloco(M["carvalho"], mapa, x - 7.5, x + 7.5, y + h - 5, y + h + 5, h, h + .8, .3)
        elif q == "louca":
            volta(M["louca"], lambda u, p, e: mapa(x + u, y + h + p / R2, h + e), 0, 0, [(0, 3), (1.2, 5), (1.3, 4.4), (.6, .1)], 18, tampa=False)
        elif q == "cesta":
            cesto(x, y + h + 2, True, h, .75)


def fruteira(x, d, h):
    F = lambda u, p, e: mapa(x + u, d + p / R2, h + e)
    volta(M["louca"], F, 0, 0, [(0, 3.5), (1, 6), (1.2, 5.4), (.6, 3.4)], 18)
    for i in range(6):
        a, r = i * 1.257, 0 if i == 5 else 2.8
        volta(M["fruta"], F, math.cos(a) * r, math.sin(a) * r, [(.6 + (i == 5), .6), (1.6 + (i == 5), 1.5), (2.8 + (i == 5), 1.2), (3.3 + (i == 5), .1)], 9)


def cadeira(x, d, q):
    S.cadeira(x, d, q)


def cesto(x, d, fruta=False, h0=0, s=1.0):
    """Saco de boca dobrada cheio de frutas, ou pote de vime vazio; d = a linha da frente."""
    F = lambda u, p, e: mapa(x + u * s, d + (p - 7) * s / R2, h0 + e * s)
    if fruta:
        volta(M["lona"], F, 0, 0, [(0, 5.5), (3, 7), (7, 6.6), (9, 7.4), (10, 7.2), (9, 6)], 18, tampa=False)
        for i in range(14):
            a, r = i * 2.4, .8 + 1.35 * math.sqrt(i)
            volta(M["fruta"], F, math.cos(a) * r, math.sin(a) * r, [(8, .8), (9.5 + (14 - i) * .15, 1.9), (11.3 + (14 - i) * .15, 1.3), (11.9 + (14 - i) * .15, .1)], 9)
        return
    for k in range(7):
        a, b = k * 2, k * 2 + 2
        r = lambda e: 5.2 + 2.0 * math.sin(min(1, e / 12) * 2.2)
        volta(M["vime"], F, 0, 0, [(a + .1, r(a)), (a + 1, r(a + 1) + .55), (b - .1, r(b))], 18, .3 + .5 * RND.random(), tampa=False)
    tubo(M["vime"], [F(math.cos(t * math.pi / 10) * 6.3, math.sin(t * math.pi / 10) * 6.3, 14) for t in range(21)], .8, 7, .9)
    volta(M["fundo"], F, 0, 0, [(11.4, 6), (11.5, .1)], 18)


def espadas(x, d):
    cesto(x, d)
    for i in range(4):
        a = (i - 1.5) * 2.2
        q = [mapa(x + a * .6, d - 5 + i % 2, 8), mapa(x + a * 1.5, d - 6 + i % 2, 24 + i % 3 * 2)]
        tubo(M["carvalho"], q, [.9, .7], 7)
        volta(M["aco"], lambda u, p, e: mapa(x + a * 1.5 + u, d - 6 + i % 2 + p / R2, 23 + i % 3 * 2 + e), 0, 0, [(0, 1.3), (2, 1.1), (5, .1)], 7)


def lenha(x, d):
    """Feixe de lenha amarrado, em pé; d = a linha da frente."""
    for i in range(17):
        a, r = i * 2.4, 1.55 * math.sqrt(i)
        u, p, t = math.cos(a) * r, math.sin(a) * r, 13 + RND.uniform(0, 4)
        tubo(M["vime" if i % 3 else "tabua"], [mapa(x + u, d - 5 + p / R2, 0), mapa(x + u * 1.15, d - 5 + p * 1.1 / R2, t)], 1.45, 8, RND.uniform(.3, 1))
    for h in (4, 10):
        tubo(M["lona"], [mapa(x + math.cos(k * math.pi / 9) * 7.8, d - 5 + math.sin(k * math.pi / 9) * 7.8 / R2, h) for k in range(19)], .7, 6)


def gaveteiro(x0, x1, d, h=15, n=None, prof=16):
    """Móvel baixo com gavetas; no mapa o tampo ocupa (d - prof - h) a (d - h)."""
    w = M["carvalho"]
    bloco(w, mapa, x0 + .6, x1 - .6, d - prof + 1, d - .8, 0, h - 1.5, .4, .35)
    bloco(w, mapa, x0, x1, d - prof, d, h - 1.8, h, .6, .8)
    n = n or max(1, round((x1 - x0) / 16))
    for i in range(n):
        a = x0 + 1.6 + i * (x1 - x0 - 3.2) / n
        b = a + (x1 - x0 - 3.2) / n
        bloco(w, mapa, a + .7, b - .7, d - 1, d - .1, 2.5, h - 3, .5, .65)
        volta(M["ferro"], lambda u, p, e: mapa((a + b) / 2 + u, d + .4 + p / R2, h / 2 - .4 + e), 0, 0, [(-1, .5), (0, 1.1), (1, .5)], 8)


def balcao(x0, x1, d, esq=None, dir=None, h=16, prof=14):
    """Balcão de tábuas; esq e dir = onde começam no mapa os braços que vão para o fundo."""
    w = M["carvalho"]
    for a, b, t in ((x0, x0 + 16, esq), (x1 - 16, x1, dir)):
        if t is not None:
            bloco(M["tabua"], mapa, a + 1, b - 1, t + h, d - 2, 0, h - 2, .4, .4)
            for i in range(2):
                bloco(w, mapa, a + 8 * i + .1, a + 8 * i + 7.9, t + h, d - prof - .1, h - 2, h, .5, RND.uniform(.5, .9))
    bloco(M["tabua"], mapa, x0 + 1, x1 - 1, d - prof + 1, d - 1.4, 0, h - 2, .4, .5)
    for i in range(2):
        bloco(w, mapa, x0, x1, d - prof + i * prof / 2 + .1, d - prof + (i + 1) * prof / 2 - .1, h - 2, h, .5, .6 + .25 * i)
    for e, g in ((0, 2.6), (7, 8.6), (12.6, 14)):
        bloco(w, mapa, x0 + .4, x1 - .4, d - 1.6, d - .3, e, g, .4, .4)
    for i in range(max(2, round((x1 - x0) / 22)) + 1):
        u = x0 + 1 + i * (x1 - x0 - 4) / max(2, round((x1 - x0) / 22))
        bloco(w, mapa, u, u + 2, d - 1.8, d, 0, h - 2, .4, .5)


def estante(x0, x1, d, h0, h1, cheia):
    """Prateleiras embutidas: cheia = 'loja' (potes e frutas) ou 'livros'."""
    bloco(M["fundo"], mapa, x0, x1, d - 6, d - 5, h0, h1, 0)
    for a in (x0, x1 - 1.8):
        bloco(M["tabua"], mapa, a, a + 1.8, d - 6, d + .6, h0, h1, .4)
    n = round((h1 - h0) / 10)
    p = (h1 - h0 - 1.6) / n
    for i in range(n + 1):
        bloco(M["tabua"], mapa, x0, x1, d - 6, d + .6, h0 + i * p, h0 + i * p + 1.6, .3, .9)
    for i in range(n):
        e, x = h0 + i * p + 1.6, x0 + 3
        while x < x1 - 4:
            if cheia == "livros":
                l = RND.uniform(1.6, 3)
                bloco(M["livro%d" % RND.randint(1, 3)], mapa, x, x + l - .15, d - 4, d - 1, e, e + RND.uniform(5.2, 7.4), .25)
                x += l
                continue
            q = RND.choice("fffpplv")
            F = lambda u, r, g: mapa(x + 2.5 + u, d - 2.5 + r / R2, e + g)
            if q == "f":
                volta(M["fruta"], F, 0, 0, [(0, 1), (1.5, 2.2), (3, 1.8), (3.8, .2)], 10)
            elif q == "p":
                volta(M["aco"], F, 0, 0, [(0, 2.4), (5, 2.5), (5.4, 2), (6.5, 1.2), (6.6, .1)], 12)
            elif q == "l":
                volta(M["barro"], F, 0, 0, [(0, 1.6), (2.5, 3), (4.5, 2), (6, 2.2), (6.1, .1)], 12)
            x += 5.4


def porta(x, d):
    """Porta de tábuas num arco de pedra clara."""
    F = Parede(x - 16, d, x + 16, d)
    S.arco(M["moldura"], F, 16, 11, 24, -2, 3.4, 4.5, 9)
    for a in (.5, 27):
        for h in range(0, 24, 8):
            bloco(M["moldura"], F, a, a + 4.5, -2, 3.4, h + .1, h + 7.9, .7)
    for i in range(6):
        a = 5.2 + i * 3.6
        alt = 24 + math.sqrt(max(0, 11 ** 2 - (a + 1.8 - 16) ** 2))
        bloco(M["porta"], F, a + .1, a + 3.5, -1, 1.2, 0, alt, .4)
    for h in (7, 24):
        bloco(M["ferro"], F, 6, 24, 1, 1.9, h, h + 2, .3)
    volta(M["ouro"], lambda u, p, e: F(u, 2.4 + p, e), 23, 0, [(14.5, .6), (15.5, 1.3), (16.5, .6)], 8)


def sobe(x0, d, n=8):
    """A escada que sobe para a direita, encostada na parede; d = a linha da parede."""
    for i in range(n):
        x, t = x0 + i * 8, 6 + i * 6.2
        bloco(M["carvalho"], mapa, x, x + 8.6, d + 12, d + 30, t - 2, t, .5, .55 + .4 * RND.random())
        bloco(M["tabua"], mapa, x + 6.6, x + 8, d + 12, d + 29, t - 1, t + 5, .3, .3)
    for dd in (d + 11, d + 30):
        v = [mapa(x0 + u, dd + p, h) for p in (0, 2) for u, h in ((0, 0), (5, 0), (n * 8, n * 6.2 - 4), (n * 8, n * 6.2 + 5), (0, 8))]
        S.em(M["viga"]).junta(v, [[4, 3, 2, 1, 0], [5, 6, 7, 8, 9], [3, 4, 9, 8], [0, 1, 6, 5], [1, 2, 7, 6], [2, 3, 8, 7], [4, 0, 5, 9]], .8)


def desce(x0, d, fim):
    """A boca da escada que desce para a esquerda: 48 de largura; d = a beira de trás, fim = onde ela some no mapa."""
    global CORTE
    velho, CORTE = CORTE, fim
    F = lambda u, p, h: mapa(x0 + u, d + p / R2, h - 46)
    S.pedras(M["muro"], F, 0, 48, 0, 44, 0, fiada=6.5)
    bloco(M["viga"], F, 0, 48, -2, 1.6, 43, 46, .6)
    for i in range(6):
        x = x0 + 40 - i * 8
        bloco(M["carvalho"], mapa, x, x + 8.4, d + 5, d + 40, -i * 6.5 - 3, -i * 6.5 - 1, .5, .55 + .4 * RND.random())
        bloco(M["tabua"], mapa, x, x + 1.4, d + 5, d + 40, -i * 6.5 - 8, -i * 6.5 - 2, .3, .35)
    CORTE = velho


def corta(lim, f, *a):
    global CORTE
    CORTE = lim
    f(*a)
    CORTE = None


# ---- os cômodos
def casa_a():
    piso((32, 104), (48, 96), (224, 96), (224, 112), (128, 112), (128, 192), (224, 192), (224, 208), (112, 208), (96, 200), (96, 144), (48, 144), (32, 136))
    soleira(176, 208, 208)
    esteira(48, 97, 128, 144)
    esteira(96, 144, 128, 160)
    parede(32, 104, 48, 96)
    parede(48, 96, 224, 96)
    parede(128, 192, 224, 192)
    for x in (88, 152, 184):
        janela(x, 96)
    louca(119, 55, 96)
    mesa(65, 80, 95, 112, ("tigela", 73, 88), ("prato", 87, 103))
    cadeira(119, 107, 3)
    corta(112, cama, 200, 89)


def casa_b():
    piso((272, 96), (464, 96), (480, 104), (480, 208), (368, 208), (368, 160), (272, 160))
    soleira(272, 304, 160)
    esteira(336, 97, 448, 144)
    esteira(368, 160, 480, 208)
    parede(272, 96, 464, 96, pilares=(317, 339))
    louca_lado(parede(464, 96, 480, 104), 30)
    lareira(296, 113)
    for x in (392, 408):
        janela(x, 96)
    louca(423, 55, 96)
    mesa(417, 80, 447, 127, ("tigela", 424, 87), ("prato", 440, 103))
    cadeira(391, 107, 1)
    cadeira(472, 139, 3)
    for x in (392, 456):
        corta(208, cama, x, 169)


def casa_c():
    piso((544, 104), (560, 96), (720, 96), (736, 104), (736, 152), (720, 160), (688, 160), (688, 200), (672, 208), (656, 208), (656, 176), (608, 176), (608, 160), (560, 160), (544, 152))
    xadrez(560, 97, 720, 144)
    parede(544, 104, 560, 96)
    parede(560, 96, 720, 96)
    louca_lado(parede(720, 96, 736, 104), 30)
    for x in (600, 632, 648, 680):
        janela(x, 96)
    louca(663, 71, 96)
    gaveteiro(560, 576, 111)
    for x in (600, 648, 696):
        cama(x, 89)
    desce(608, 176, 208)


def loja_d():
    piso((816, 104), (832, 96), (960, 96), (976, 104), (976, 184), (960, 192), (832, 192), (816, 184))
    soleira(880, 912, 192)
    xadrez(832, 144, 960, 192)
    parede(816, 104, 832, 96)
    parede(832, 96, 960, 96, pilares=(876, 916))
    louca_lado(parede(960, 96, 976, 104), 30)
    estante(840, 873, 97, 6, 46, "loja")
    estante(919, 953, 97, 6, 46, "loja")
    porta(896, 97)
    espadas(855, 112)
    S.bau(928, 112)
    balcao(832, 960, 143, 80, 80)
    sobre(16, ("louca", 840, 87), ("vela", 840, 118))
    S.bau(816, 126)
    espadas(823, 158)
    cesto(856, 160)
    cesto(967, 126)
    cesto(967, 142)
    lenha(967, 163)


def estalagem():
    piso((64, 360), (80, 352), (144, 352), (144, 400), (208, 400), (208, 360), (224, 352), (304, 352), (304, 336), (352, 336), (352, 352), (448, 352), (464, 360), (464, 464), (112, 464), (96, 456), (96, 416), (80, 416), (64, 408))
    soleira(208, 240, 464)
    xadrez(240, 368, 288, 416)
    xadrez(288, 416, 448, 464)
    parede(64, 360, 80, 352)
    parede(80, 352, 144, 352)
    janela(104, 352)
    sobe(80, 352)
    cesto(119, 384, True)
    lenha(135, 378)
    cesto(135, 399)
    parede(144, 400, 208, 400)
    louca(167, 359, 400)
    louca(183, 375, 400)
    balcao(144, 208, 447, 384, 384)
    sobre(16, ("vela", 152, 404))
    parede(208, 360, 224, 352)
    parede(224, 352, 304, 352)
    lareira(264, 368)
    lenha(231, 363)
    parede(304, 336, 352, 336)
    S.fogao(312, 367)
    parede(352, 352, 448, 352, pilares=(412,))
    estante(357, 409, 353, 6, 46, "loja")
    louca_lado(parede(448, 352, 464, 360), 30)
    louca(423, 311, 352)
    cesto(359, 368)
    cesto(375, 368, True)
    cesto(407, 368, True)
    S.tonel(431, 364)
    balcao(288, 464, 415, 336, 368)
    sobre(16, ("vela", 296, 387), ("pao", 359, 392), ("prato", 391, 392), ("cesta", 440, 392), ("tigela", 455, 376))
    for x in (312, 360, 392, 440):
        cadeira(x, 441, 2)


def casa_f():
    piso((544, 352), (608, 352), (608, 384), (640, 384), (640, 352), (736, 352), (736, 464), (640, 464), (640, 416), (608, 416), (608, 456), (592, 464), (560, 464), (544, 456))
    soleira(560, 592, 464)
    esteira(544, 353, 608, 416)
    esteira(640, 400, 736, 464)
    parede(544, 352, 608, 352)
    parede(608, 384, 640, 384)
    parede(640, 352, 736, 352)
    for x in (568, 584):
        janela(x, 352)
    louca(711, 311, 352)
    lareira(680, 368)
    mesa(545, 337, 575, 384, ("prato", 568, 343), ("vela", 552, 361), ("tigela", 552, 376), ("prato", 568, 376))
    cadeira(600, 363, 3)
    gaveteiro(640, 656, 367)
    lenha(727, 363)
    cesto(727, 415, True)
    for x in (664, 712):
        corta(464, cama, x, 425)


def loja_g():
    piso((832, 352), (976, 352), (976, 384), (928, 384), (928, 456), (912, 464), (880, 464), (864, 456), (864, 384), (832, 384))
    soleira(880, 912, 464)
    xadrez(864, 353, 928, 448)
    parede(832, 352, 976, 352, pilares=(868, 942))
    porta(848, 353)
    estante(873, 938, 353, 6, 46, "loja")
    gaveteiro(864, 880, 367)
    balcao(864, 928, 415)
    sobre(16, ("vela", 871, 389))
    lenha(951, 363)
    cesto(951, 383, True)
    S.bau(960, 367)
    S.bau(960, 383)


def casa_h():
    piso((32, 624), (96, 624), (96, 672), (128, 672), (128, 624), (224, 624), (224, 728), (208, 736), (144, 736), (128, 728), (128, 704), (32, 704))
    soleira(160, 192, 736)
    esteira(128, 625, 176, 688)
    parede(32, 624, 96, 624)
    louca(55, 583, 624)
    louca(39, 599, 624)
    sobe(32, 624)
    lenha(87, 642)
    cesto(72, 655)
    parede(96, 672, 128, 672)
    parede(128, 624, 224, 624)
    janela(168, 624)
    lareira(200, 641)
    mesa(145, 608, 175, 656, ("vela", 168, 621), ("prato", 152, 631), ("tigela", 167, 631))
    cadeira(136, 643, 1)


def quarto_i():
    piso((352, 608), (464, 608), (464, 640), (400, 640), (400, 720), (304, 720), (304, 652), (352, 652))
    esteira(304, 656, 400, 720)
    parede(304, 608, 464, 608)
    for x in (344, 360, 408, 424):
        janela(x, 608)
    louca(375, 567, 608)
    desce(304, 608, 652)
    gaveteiro(432, 464, 623, 16)
    estante(432, 464, 614, 16, 46, "livros")
    gaveteiro(304, 351, 671)
    sobre(15, ("vela", 312, 649), ("tigela", 343, 648))
    for x in (328, 376):
        corta(720, cama, x, 682)


def casa_j():
    piso((576, 656), (656, 656), (656, 688), (688, 688), (688, 616), (704, 608), (832, 608), (832, 688), (848, 688), (848, 656), (928, 656), (928, 704), (720, 704), (720, 720), (576, 720))
    soleira(656, 688, 720)
    esteira(752, 609, 832, 704)
    parede(576, 656, 656, 656)
    sobe(592, 656)
    lenha(647, 674)
    parede(656, 688, 688, 688)
    parede(688, 616, 704, 608)
    parede(704, 608, 832, 608)
    lareira(728, 625)
    for x in (760, 792):
        janela(x, 608)
    cadeira(776, 619, 0)
    lenha(759, 625)
    mesa(754, 624, 798, 671, ("prato", 776, 632), ("vela", 760, 643), ("pao", 776, 647), ("prato", 791, 647))
    espadas(695, 646)
    cesto(695, 664)
    cesto(823, 624)
    cadeira(824, 645, 3)
    parede(832, 688, 848, 688)
    parede(848, 656, 928, 656)
    for x in (872, 904):
        janela(x, 656)
    gaveteiro(848, 880, 671)
    sobre(15, ("louca", 856, 647), ("tigela", 871, 648))
    cama(904, 649)


def casa_l():
    piso((64, 872), (80, 864), (256, 864), (272, 872), (272, 912), (288, 912), (288, 872), (304, 864), (416, 864), (432, 872), (432, 936), (416, 944), (272, 944), (272, 968), (256, 976), (224, 976), (208, 968), (208, 912), (192, 912), (192, 968), (176, 976), (64, 976))
    soleira(224, 256, 976)
    esteira(80, 896, 176, 960)
    esteira(304, 865, 416, 928)
    parede(64, 872, 80, 864)
    parede(80, 864, 256, 864)
    parede(256, 864, 272, 872)
    parede(272, 912, 288, 912)
    parede(288, 872, 304, 864)
    parede(304, 864, 416, 864)
    louca_lado(parede(416, 864, 432, 872), 30)
    for x in (120, 152, 168, 200, 328, 344, 376, 392):
        janela(x, 864)
    louca(183, 838, 864)
    louca(279, 871, 912)
    lareira(104, 881)
    lenha(135, 883)
    S.roca(167, 877)
    gaveteiro(192, 256, 879)
    sobre(15, ("louca", 200, 855), ("tigela", 216, 854))
    estante(224, 256, 870, 15, 46, "livros")
    for x in (136, 168):
        cadeira(x, 921, 0)
    cadeira(88, 953, 1)
    corta(976, mesa, 114, 929, 175, 972, ("prato", 136, 935), ("prato", 167, 935), ("prato", 120, 951), ("pao", 151, 949), ("tigela", 168, 949), ("vela", 136, 963))
    cesto(185, 942, True)
    cesto(185, 959)
    for x in (328, 392):
        cama(x, 857)
    gaveteiro(352, 368, 879)
    sobre(15, ("vela", 360, 855))
    espadas(424, 902)
    cesto(424, 919)


def quarto_m():
    piso((624, 864), (688, 864), (688, 976), (576, 976), (576, 908), (624, 908))
    parede(576, 864, 688, 864)
    janela(632, 864)
    desce(576, 864, 908)
    gaveteiro(576, 624, 927)
    sobre(15, ("tigela", 600, 904))
    corta(976, cama, 600, 937)


def casa_n():
    piso((800, 872), (816, 864), (992, 864), (992, 976), (880, 976), (880, 912), (864, 912), (864, 968), (848, 976), (816, 976), (800, 968))
    soleira(816, 848, 976)
    esteira(880, 865, 992, 912)
    esteira(880, 944, 992, 976)
    parede(800, 872, 816, 864)
    parede(816, 864, 992, 864)
    for x in (872, 904, 936):
        janela(x, 864)
    louca(967, 823, 864)
    louca(951, 839, 864)
    lareira(840, 881)
    lenha(871, 875)
    cadeira(888, 884, 1)
    cesto(903, 879, True)
    mesa(914, 849, 958, 896, ("vela", 936, 871), ("tigela", 935, 887))
    cadeira(984, 884, 3)
    S.bau(800, 895)
    S.bau(800, 911)
    gaveteiro(800, 832, 943)
    sobre(15, ("tigela", 824, 920))
    for x in (904, 968):
        corta(976, cama, x, 937)


# área = x, y, largura, altura no mapa; saidas = a beira do chão por onde se sai
PLANTAS = {
    "casa_a": dict(area=(16, 32, 224, 192), monta=casa_a, saida="192,213"),
    "casa_b": dict(area=(256, 24, 240, 200), monta=casa_b, saida="288,165"),
    "casa_c": dict(area=(528, 32, 224, 192), monta=casa_c),
    "loja_d": dict(area=(800, 32, 192, 176), monta=loja_d, saida="896,197"),
    "estalagem": dict(area=(48, 272, 432, 208), monta=estalagem, saida="224,469"),
    "casa_f": dict(area=(528, 280, 224, 200), monta=casa_f, saida="576,469"),
    "loja_g": dict(area=(816, 288, 176, 192), monta=loja_g, saida="896,469"),
    "casa_h": dict(area=(16, 552, 224, 200), monta=casa_h, saida="176,741"),
    "quarto_i": dict(area=(288, 544, 192, 192), monta=quarto_i),
    "casa_j": dict(area=(560, 536, 384, 200), monta=casa_j, saida="672,725"),
    "casa_l": dict(area=(48, 792, 400, 200), monta=casa_l, saida="240,981"),
    "quarto_m": dict(area=(560, 800, 144, 192), monta=quarto_m),
    "casa_n": dict(area=(784, 792, 224, 200), monta=casa_n, saida="832,981"),
}


def grava(foto, pasta, *quais):
    import subprocess
    for n in quais or PLANTAS:
        x, y, w, h = PLANTAS[n]["area"]
        l = S.lado_da(w, h)
        q = []
        if "saida" in PLANTAS[n]:
            a, b = map(int, PLANTAS[n]["saida"].split(","))
            q = ["saida=%d,%d" % (a - x, b - y)]
        subprocess.run([sys.executable, "-B", os.path.join(os.path.dirname(os.path.abspath(__file__)), "instala.py"), "exr/%s.exr" % n, foto, pasta, "114", "vila600_" + n]
                       + ["%g" % k for k in (x + w / 2, y + h / 2, S.DIST, S.K, l[0], l[1])] + ["1.06,1,.94,1.16,1", "area=%d,%d,%d,%d" % (x, y, w, h), "igual=115,116,117,118,136,137,139,152,153,154,157,158,185,186,187,190"] + q, check=True)


def principal(a):
    if a[0] == "grava":
        return grava(*a[1:])
    p = PLANTAS[a[0]]
    RND.seed(a[0])
    S.RND.seed(a[0])
    materiais()
    p["monta"]()
    S.fecha()
    C.luz(forca=1.1, claro=.40, sol=(1.0, .90, .74), ceu=(.62, .56, .52), altura=58, lado=-24, macio=14)
    bpy.context.scene.world.cycles_visibility.camera = False
    for i, (o, cor, w) in enumerate(S.LUZES):
        l = bpy.data.lights.new("luz%d" % i, "POINT")
        l.energy, l.color, l.shadow_soft_size = w, cor, 5
        q = bpy.data.objects.new(l.name, l)
        q.location = o
        bpy.context.scene.collection.objects.link(q)
    x, y, w, h = p["area"]
    print("medidas", *C.camera(x + w / 2, y + h / 2, S.DIST, S.K, *S.lado_da(w, h)), flush=True)
    C.grava(a[1], int(a[2]) if len(a) > 2 else 48)


if __name__ == "__main__":
    principal(sys.argv[1:])
