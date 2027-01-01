"""O chão do mapa do mundo: do que mapa_le.py achou faz o relevo (em pixels do mapa) e a pintura da terra e do mar, com arte própria.

Tudo sai da posição no mapa inteiro: dois pedaços vizinhos, desenhados em separado, combinam na beira.
"""
import numpy as np
from scipy import ndimage as N

W, H, M, E = 1536, 1024, 48, 6                        # M: a sobra em volta de cada pedaço; E: pontos da pintura por pixel do mapa
MAR = -1.2


def sua(m, s):
    return N.gaussian_filter(m.astype(np.float32), s)


class Mundo:
    def __init__(self, onde):
        self.p = {k: v for k, v in np.load(onde).items()}
        p = self.p
        rng = np.random.default_rng(7)
        mar, alto, penha = p["mar"], p["alto"], p["penha"]
        ru = N.gaussian_filter(rng.normal(size=mar.shape), 1.1)
        ru /= ru.std()
        ds, da = N.distance_transform_edt(alto | penha), N.distance_transform_edt(~alto)
        gr = sua(np.where(alto, 1, np.where(penha, ds / (ds + da + 1e-9), 0)), .9)
        dm = N.distance_transform_edt(~mar)
        h = 5 * np.clip((gr - .18) / .64, 0, 1) + np.clip(dm / 7, 0, 1) * 1.1 * (1 - gr) + .35 * ru * np.exp(-((gr - .5) / .28) ** 2)
        h += .48 * N.gaussian_filter(rng.normal(size=mar.shape), 4) * gr
        h = np.where(mar, MAR * np.clip(N.distance_transform_edt(mar) / 3, 0, 1), h)
        h -= 1.1 * np.clip(sua(p["lago"], 1.0) * 1.6 - .5, 0, 1)
        h -= .35 * np.clip(sua(p["deserto"], 2.5), 0, 1)
        h = N.gaussian_filter(h, .45)
        for y in range(1, H):                         # nada se dobra visto de 45 graus
            h[y] = np.maximum(h[y], h[y - 1] - .93)
        self.h, self.dm, self.dmar, self.gr = h.astype(np.float32), dm, N.distance_transform_edt(mar), gr
        self.fundura = sua(~p["raso"] & mar, 5.0)
        self.beira_mata = sua(N.binary_dilation(p["mata"]), 1.6)
        self.redes = {}

    def altura(self, x, y):
        return float(self.h[min(max(int(y), 0), H - 1), min(max(int(x), 0), W - 1)])

    def ruido(self, esc, sem, x0, y0, w, h):
        """Ruído macio de passo `esc` (pixels do mapa), preso ao mapa."""
        if (esc, sem) not in self.redes:
            self.redes[esc, sem] = np.random.default_rng(sem).normal(size=(int(H / esc) + 9, int(W / esc) + 9)).astype(np.float32)
        r = self.redes[esc, sem]
        y = ((np.arange(h * E) + .5) / E + y0) / esc + 3
        x = ((np.arange(w * E) + .5) / E + x0) / esc + 3
        a, b = int(y[0]) - 2, int(x[0]) - 2
        r = np.pad(r, 60, mode="reflect")[a + 60:int(y[-1]) + 64, b + 60:int(x[-1]) + 64]
        z = N.map_coordinates(r, np.meshgrid(y - a, x - b, indexing="ij"), order=3)
        return z / .62

    def corta(self, a, x0, y0, w, h):
        y, x = np.clip(np.arange(y0, y0 + h), 0, H - 1), np.clip(np.arange(x0, x0 + w), 0, W - 1)
        return a[np.ix_(y, x)]

    def amplia(self, a, x0, y0, w, h, s=0.0):
        a = self.corta(sua(a, s) if s else a.astype(np.float32), x0 - 1, y0 - 1, w + 2, h + 2)
        y, x = (np.arange(h * E) + .5) / E + .5, (np.arange(w * E) + .5) / E + .5
        return N.map_coordinates(a, np.meshgrid(y, x, indexing="ij"), order=1)

    def pinta(self, x0, y0, w, h):
        """A terra e o mar do pedaço, em cor de 0 a 255 (E pontos por pixel)."""
        q = (x0, y0, w, h)
        n1, n2, n3, n4 = (self.ruido(e, s, *q) for e, s in ((11.0, 1), (4.3, 2), (1.4, 3), (.45, 4)))
        n0 = self.ruido(46.0, 5, *q)
        z = lambda n, s: self.amplia(self.p[n], *q, s)

        def cor(*c):
            return np.broadcast_to(np.array(c, np.float32), n1.shape + (3,))

        def mix(a, b, k):
            k = np.clip(k, 0, 1)[..., None]
            return a * (1 - k) + b * k

        gra = mix(mix(cor(86, 136, 56), cor(118, 158, 64), .46 + .30 * n1 + .16 * n0), cor(62, 112, 48), .26 + .28 * n2) * (1 + .05 * n3 + .05 * n4)[..., None]
        are = mix(cor(222, 196, 148), cor(200, 168, 118), .35 + .3 * n2) * (1 + .03 * n3 + .035 * n4)[..., None]
        ter = mix(cor(190, 152, 104), cor(160, 120, 78), .4 + .35 * n3) * (1 + .05 * n4)[..., None]
        roc = mix(cor(134, 100, 74), cor(84, 60, 46), .5 + .5 * n3 + .2 * n2) * (1 + .09 * n4)[..., None]
        # o deserto: dunas compridas que o vento fez
        yy, xx = np.meshgrid((np.arange(h * E) + .5) / E + y0, (np.arange(w * E) + .5) / E + x0, indexing="ij")
        on = np.sin((yy * .95 + xx * .28) * .62 + 1.5 * n1 + .35 * n2)
        des = mix(mix(cor(206, 164, 110), cor(226, 188, 130), .5 + .5 * on), cor(182, 138, 92), .22 + .22 * n0 + .16 * n2) * (1 + .03 * n4)[..., None]
        za, zc, zd = z("alto", .9), z("trilha", .95), z("deserto", 1.3)
        zr = self.amplia(self.p["alto"] | self.p["penha"], *q, .8) + .05 * n3 + .03 * n4
        v = za + .05 * n3 + .03 * n4
        t = mix(mix(are, roc, (zr - .42) / .14), gra, (v - .44) / .10)
        mol = np.clip(1 - self.amplia(self.dm, *q) / 3.2, 0, 1) * (self.amplia(self.p["mar"], *q) < .5) + .06 * n3
        t = mix(t, t * np.array((.78, .76, .74)), (mol - .12) / .35)
        t = mix(t, ter, (zc + .07 * n3 + .05 * n4 - .30) / .16)
        zd = zd + .07 * n2 + .05 * n3
        t = mix(t, cor(150, 140, 78), (zd - .30) / .12)
        t = mix(t, des, (zd - .44) / .12)
        t = mix(t, t * np.array((.52, .58, .55)), (self.amplia(self.beira_mata, *q) - .25) / .6)
        lag = z("lago", .9) + .04 * n3
        t = mix(t, cor(104, 92, 62), (lag - .22) / .14)
        # o mar: claro na beira, azul no raso, escuro no fundo; espuma em três linhas
        dist = self.amplia(N.gaussian_filter(self.dmar, .8), *q)
        k = dist + .30 * n2 + .16 * n3
        f = self.amplia(self.fundura, *q) + .05 * n1 + .025 * n2
        a = mix(cor(92, 158, 152), cor(38, 108, 134), (k - 1) / 5)
        a = mix(a, cor(20, 72, 114), (k - 4) / 9)
        a = mix(a, cor(23, 37, 66), (f - .25) / .5)
        ond = np.sin((yy * 1.1 + xx * .25) * 1.5 + 2.4 * n1 + .9 * n2)
        a = a * (1 + .045 * n2 + .05 * ond * np.clip(k / 8, 0, 1) + .02 * n4)[..., None]
        for o, l, c in ((.35, .50, .85), (2.6, .26, .28), (5.4, .2, .12)):
            a = mix(a, cor(240, 246, 244), np.exp(-((k - o) / l) ** 2) * c * np.clip(.75 + .35 * n3 + .3 * n2, 0, 1))
        return np.clip(t, 0, 255).astype(np.uint8), np.clip(a, 0, 255).astype(np.uint8)
