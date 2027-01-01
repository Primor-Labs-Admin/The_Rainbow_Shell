"""O cânion de Truce no ano 600: a clareira onde o portal se abre (cena 113) e a descida até o mapa (cena 112), em 3D.

    python canion.py CENA LEITURA.npz SAIDA [amostras] [x0 y0 x1 y1 em partes de 0 a 1]

LEITURA: o que relevo_le.py tirou da foto do mapa (onde há chão, paredão, água e folhas, e a altura de cada ponto). O terreno é uma malha só,
com um ponto por pixel da figura: (x, y) fica em (x, y + altura, altura), e por isso cai sempre onde o jogo espera. A arte é toda daqui.
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
from scipy import ndimage as N
from scipy.spatial import cKDTree

import comum as C
from comum import R2, Nos, bpy, malha, poe

K = 4
F = 150                                                      # quanto do mapa se repete em volta (a tela larga mostra um pouco mais)
CENAS = {
    "113": dict(cam=(128, 129), dist=1600, lado=(-280, -175, 280, 175)),
    # ponte: (x de, x até, y da beira de trás, y da beira da frente); escadas: (x, y de cima, y de baixo); baus: (x, y do meio da base)
    "112": dict(cam=(256, 257), dist=5000, lado=(-342, -302, 342, 302), ponte=(308, 389, 53, 85), escadas=[(456, 138, 215), (136, 42 + 256, 119 + 256)],
                baus=[(104, 92), (280, 252)], pedras=[(377, 215, 6), (400, 381, 14), (498, 226, 16)]),
}


def materiais():
    M = {}
    for nome, cs in (("bordo", ((.17, .016, .009), (.36, .038, .012), (.56, .095, .016))),
                     ("bordo2", ((.34, .05, .010), (.58, .15, .015), (.78, .36, .03))),
                     ("bordo3", ((.085, .010, .008), (.21, .020, .011), (.38, .042, .014)))):
        n = Nos(nome)
        i = n("ShaderNodeNewGeometry").outputs["Random Per Island"]
        cor = n.rampa(i, (.05, cs[0]), (.5, cs[1]), (.95, cs[2]))
        cor = n.mistura(n.rampa(n.ruido(.035, 2, n.mundo()), (.5, (0, 0, 0)), (.68, (.5, .5, .5))), cor, (.60, .27, .022))
        M[nome] = n.fim(cor, .6, atravessa=.4, brilho=.25)
    n = Nos("casca")
    p = n.objeto()
    a = n.ruido(1.1, 8, n("ShaderNodeMapping", Vector=p, Scale=(1, 1, .16)).outputs[0], .65)
    M["casca"] = n.fim(n.rampa(a, (.3, (.035, .023, .016)), (.55, (.13, .088, .060)), (.75, (.29, .215, .15))), .9, a, .9, 2.0)
    for nome, pe, pt, h in (("grama", (.060, .085, .014), (.27, .31, .055), 5.0), ("haste", (.03, .11, .02), (.10, .30, .05), 7.0)):
        n = Nos(nome)
        z = n("ShaderNodeSeparateXYZ", Vector=n.objeto()).outputs[2]
        cor = n.rampa(n("ShaderNodeMapRange", Value=z, From_Max=h).outputs[0], (0, pe), (1, pt))
        cor = n.mistura(n.rampa(n.ruido(.03, 3, n.mundo()), (.35, (0, 0, 0)), (.7, (.6, .6, .6))), cor, (.15, .20, .03))
        M[nome] = n.fim(cor, .7, atravessa=.35)
    for nome, c in (("petala", (.90, .62, .03)), ("botao", (.55, .22, .01))):
        M[nome] = Nos(nome).fim(c, .6, atravessa=.3 if nome == "petala" else 0)
    n = Nos("agua")
    p = n.mundo()
    onda = n.ruido(.16, 7, n("ShaderNodeMapping", Vector=p, Scale=(1, .55, 1)).outputs[0], .68)
    M["agua"] = n.fim(n.mistura(n.ruido(.02, 3, p), (.006, .024, .018), (.016, .050, .034)), .32, onda, .9, 3.5, brilho=.35)
    n = Nos("tabua")
    e = n("ShaderNodeMapping", Vector=n.objeto(), Scale=(1.5, .22, 1.5)).outputs[0]
    a = n.ruido(1.3, 7, e, .65)
    M["tabua"] = n.fim(n.mistura(n.acaso(), n.rampa(a, (.3, (.085, .040, .018)), (.7, (.33, .18, .080))), n.rampa(a, (.3, (.12, .065, .032)), (.7, (.42, .26, .13)))), .85, a, .7, .5)
    n = Nos("corda")
    M["corda"] = n.fim(n.rampa(n.ruido(3, 4, n.mundo()), (.3, (.20, .13, .06)), (.7, (.50, .36, .18))), .95)
    M["breu"] = Nos("breu").fim((.010, .007, .005), .95)
    for nome, c, r, m in (("ferro", (.20, .17, .14), .45, .85), ("latao", (.62, .42, .13), .35, .9)):
        M[nome] = Nos(nome).fim(c, r, brilho=.5, Metallic=m)
    n = Nos("pedra")
    p = n.objeto()
    M["pedra"] = n.fim(n.rampa(n.ruido(2.2, 8, p, .7), (.3, (.17, .145, .105)), (.7, (.50, .44, .33))), .85, n.ruido(4, 8, p), .6, .15)
    return M


def lasca(x, y, lx, ly, a, inclina, rnd):
    """Pedra lascada: cada pedaço é um plano, com a sua altura e a sua inclinação, e quina viva no encontro com o vizinho."""
    u, v = x / lx, y / ly
    n = int((np.ptp(u) + 2) * (np.ptp(v) + 2))
    p = np.stack([rnd.uniform(u.min() - 1, u.max() + 1, n), rnd.uniform(v.min() - 1, v.max() + 1, n)], 1)
    _, k = cKDTree(p).query(np.stack([u.ravel(), v.ravel()], 1), workers=4)
    k = k.reshape(x.shape)
    g = rnd.normal(size=(n, 2)) * inclina
    return rnd.uniform(-a, a, n)[k] + ((u - p[k, 0]) * g[k, 0] * lx + (v - p[k, 1]) * (g[k, 1] + inclina * .6) * ly) * .6


def terreno(z, rnd, M):
    """A malha do chão e dos paredões. Devolve alto(x, y) e um leitor das manchas, os dois em pontos da figura."""
    L, H = z["classe"], z["altura"].astype(float)
    borda = lambda q: np.pad(q, F, mode="edge")
    c = z["chao"].astype(float)
    par = (L == 1).astype(float)
    claro = N.gaussian_filter(c.mean(-1) * par, 2.5) / (N.gaussian_filter(par, 2.5) + 1e-3)
    escuro = ((c[..., 0] < 92) & (c[..., 1] > c[..., 0] * 1.02) & (L == 0)).astype(float)
    H, par, claro, escuro = borda(H), borda(par), borda(claro), borda(N.gaussian_filter(N.median_filter(escuro, 7), 2))
    k = 2                                                    # (dois pontos de malha por pixel: o paredão pede relevo fino)
    h, w = H.shape
    ys, xs = np.mgrid[0:h - 1:1 / k, 0:w - 1:1 / k]
    le = lambda q, o=1: N.map_coordinates(q, (ys, xs), order=o)
    Hf, P = le(H), N.gaussian_filter(le(par), 2)
    # o relevo anda na direção da câmera: muda a forma e a sombra, não muda onde o ponto cai na figura
    r = lambda sy, sx, a: (lambda q: q / q.std() * a)(N.gaussian_filter(rnd.normal(size=Hf.shape), (sy * k, sx * k)))
    lascas = lambda lx, ly, a, inclina: lasca(xs, ys + r(9, 5, 1.6), lx, ly, a, inclina, rnd)
    rocha = lascas(13, 30, 2.6, .30) + lascas(5.5, 10, 1.2, .30) + lascas(2.4, 2.6, .45, .22)
    andar = (ys + r(7, 16, 2.4)) / 6.5                       # (as camadas: cada uma avança um pouco embaixo e quebra seco)
    rocha += (andar % 1) ** 2 * 1.5 * np.clip(.6 + r(8, 10, .5), 0, 1.4)
    empurra = P * (np.clip((le(claro) - 45) / 90, 0, 1) * 8 + rocha - 3) + (1 - P) * (r(14, 14, .9) + r(2, 2, .2))
    empurra = np.clip(empurra, -9, 11)
    agua = le(borda((L == 2).astype(float)))
    A = N.gaussian_filter(agua, 1.5)
    empurra = empurra * (1 - A) - 7 * np.clip(A * 2 - 1, 0, 1)
    Z = Hf + empurra
    X, D = xs - F, ys - F + Z
    v = np.stack([X.ravel(), -D.ravel() * R2, Z.ravel() * R2], 1)
    a, b = Hf.shape
    i = (np.arange(a - 1)[:, None] * b + np.arange(b - 1)).ravel()
    n = Nos("terreno")
    s = n("ShaderNodeSeparateColor", Color=n("ShaderNodeAttribute", prop={"attribute_name": "zona"}).outputs["Color"])
    p = n.mundo()
    fino, medio, largo = n.ruido(.5, 8, p, .7), n.ruido(.12, 5, p), n.ruido(.02, 3, p)
    verde = n.mistura(largo, n.rampa(fino, (.3, (.075, .085, .016)), (.7, (.20, .215, .042))), n.rampa(fino, (.3, (.10, .095, .02)), (.7, (.27, .245, .055))))
    funda = n.rampa(fino, (.3, (.022, .034, .006)), (.7, (.085, .110, .018)))
    def limite(e, forca):
        q = n("ShaderNodeMath", prop={"operation": "MULTIPLY_ADD"})
        for t, u in zip(q.inputs, (n.ruido(.22, 6, p), forca, e)):
            if hasattr(u, "is_output"):
                n.t.links.new(u, t)
            else:
                t.default_value = u
        return n("ShaderNodeMapRange", Value=q.outputs[0], From_Min=.5 + forca * .5 - .12, From_Max=.5 + forca * .5 + .12).outputs[0]
    chao = n.mistura(limite(s.outputs[1], .5), verde, funda)
    faixa = n.ruido(.16, 7, n("ShaderNodeMapping", Vector=p, Scale=(.35, .35, 2.2)).outputs[0], .65)
    rocha = n.mistura(medio, n.rampa(faixa, (.28, (.15, .115, .075)), (.5, (.40, .335, .225)), (.72, (.66, .575, .405))),
                      n.rampa(fino, (.3, (.20, .16, .105)), (.7, (.56, .48, .335))))
    cava = n("ShaderNodeMapRange", Value=s.outputs[2], From_Min=.15, From_Max=.75).outputs[0]
    rocha = n.mistura(cava, n.mistura(.70, rocha, (.060, .036, .050)), rocha)
    cor = n.mistura(limite(s.outputs[0], .35), chao, rocha)
    g = malha("terreno", v, np.stack([i, i + b, i + b + 1, i + 1], 1), n.fim(cor, .95, n.mistura(.5, fino, faixa), .7, 1.4, brilho=.1), liso=True)
    fundo = np.clip((empurra + 5) / 12, 0, 1)
    at = g.color_attributes.new("zona", "FLOAT_COLOR", "POINT")
    at.data.foreach_set("color", np.stack([P, le(escuro), fundo, 0 * P + 1], 2).astype(np.float32).ravel())
    poe(g)
    if (L == 2).any():
        q = N.distance_transform_edt(agua < .5, return_distances=False, return_indices=True)
        a_ = N.gaussian_filter(Hf[q[0], q[1]], 6)
        perto = N.binary_dilation(agua > .5, iterations=8)
        v = np.stack([X.ravel(), -(ys - F + a_).ravel() * R2, a_.ravel() * R2], 1)
        poe(malha("agua", v, np.stack([i, i + b, i + b + 1, i + 1], 1)[perto[:-1, :-1].ravel()], M["agua"], liso=True))
    pega = lambda q, e=1: lambda x, y: q[np.clip(((np.asarray(y) + F) * e).round().astype(int), 0, q.shape[0] - 1), np.clip(((np.asarray(x) + F) * e).round().astype(int), 0, q.shape[1] - 1)]
    return pega(Z, k), pega(np.maximum(par, borda((L == 2).astype(float)))), pega(escuro)


def bloco(mat, lugar, tam, giro=(0, 0, 0), quina=.35):
    bpy.ops.mesh.primitive_cube_add(size=1, location=tuple(map(float, lugar)), rotation=giro)
    o = bpy.context.object
    o.scale = tam
    bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
    o.data.materials.append(mat)
    b = o.modifiers.new("b", "BEVEL")
    b.width, b.segments = quina, 2
    return o


def corda(mat, pontos, r):
    c = bpy.data.curves.new("corda", "CURVE")
    c.dimensions, c.bevel_depth, c.bevel_resolution = "3D", r, 2
    q = c.splines.new("POLY")
    q.points.add(len(pontos) - 1)
    for a, b in zip(q.points, pontos):
        a.co = (*map(float, b), 1)
    c.materials.append(mat)
    o = bpy.data.objects.new("corda", c)
    bpy.context.scene.collection.objects.link(o)


def poste(M, p, alto=11):
    bloco(M["tabua"], (p[0], p[1], p[2] + alto / 2 - 1), (2.6, 2.6, alto + 2))
    bloco(M["latao"], (p[0], p[1], p[2] + alto), (3.5, 3.5, 1.5))


def ponte(M, P, rnd, xa, xb, ya, yb):
    """A ponte de tábuas amarradas, que pende um pouco no meio do vão."""
    e, d = P(xa - 5, (ya + yb) / 2), P(xb + 5, (ya + yb) / 2)
    n = 13
    for lado in (-1, 1):
        L = []
        for t in np.linspace(0, 1, 30):
            q = e * (1 - t) + d * t
            L.append((q[0], q[1] - lado * (yb - ya) * .5 * R2, q[2] - 4 * t * (1 - t) * 9 + 1))
        corda(M["corda"], L, .7)
        corda(M["corda"], [(a, b, c + 9 - 3 * np.sin(np.pi * i / 29)) for i, (a, b, c) in enumerate(L)], .55)
        for q in L[4:-3:5]:
            corda(M["corda"], [q, (q[0], q[1], q[2] + 7)], .35)
        for q in (L[0], L[-1]):
            poste(M, q, 13)
    for i in range(n):
        t = (i + .5) / n
        q = e * (1 - t) + d * t
        bloco(M["tabua"], (q[0], q[1] + rnd.normal() * .6, q[2] - 4 * t * (1 - t) * 9), ((d[0] - e[0]) / n - 1.1, (yb - ya) * R2 + 3 + rnd.normal(), 1.8),
              (rnd.normal() * .01, rnd.normal() * .02 - .1 * (1 - 2 * t), rnd.normal() * .03))


def escada(M, P, rnd, x, ya, yb):
    """A escada de corda encostada no paredão: degraus de madeira entre duas cordas."""
    a, b = P(x, ya), P(x, yb)
    f = np.array([0, -5.5, 2.0])                             # (à frente da pedra)
    n = int((yb - ya) / 4.6)
    for i in range(n + 1):
        t = i / n
        q = a * (1 - t) + b * t + f
        bloco(M["tabua"], q, (13.5, 1.9, 1.5), (0, rnd.normal() * .04, rnd.normal() * .03), .5)
    for s in (-1, 1):
        corda(M["corda"], [tuple(a * (1 - t) + b * t + f + (s * 7 + np.sin(t * 9) * .25, -.3, 0)) for t in np.linspace(-.03, 1.03, 24)], .75)
        poste(M, P(x + s * 10, ya - 5), 9)


def bau(M, p, aberto=False):
    x, y, z = p
    if aberto:                                               # a caixa vazia e a tampa virada para trás
        bloco(M["tabua"], (x, y, z + 4), (14, 11, 8))
        bloco(M["breu"], (x, y - .2, z + 7.9), (11.6, 8.4, .5), quina=.05)
        bloco(M["tabua"], (x, y + 7.2, z + 11.5), (14, 3.6, 10.5), quina=1.2)
        bloco(M["breu"], (x, y + 5.3, z + 11.6), (11.4, .4, 7.8), quina=.05)
        for dx in (-6.2, 0, 6.2):
            bloco(M["ferro"], (x + dx, y, z + 4), (1.5, 11.7, 8.3), quina=.2)
            bloco(M["ferro"], (x + dx, y + 7.2, z + 11.5), (1.5, 4.3, 10.9), quina=.4)
        for a, d in (((0, -5.1), (13.6, .9)), ((0, 4.9), (13.6, .9))):
            bloco(M["ferro"], (x + a[0], y + a[1], z + 8.1), (*d, .7), quina=.1)
        bloco(M["latao"], (x, y - 6.0, z + 6.6), (3.0, .9, 2.4), quina=.25)
        return
    bloco(M["tabua"], (x, y, z + 4), (14, 11, 8))
    bpy.ops.mesh.primitive_cylinder_add(radius=5.5, depth=14, location=(x, y, z + 8), rotation=(0, np.pi / 2, 0), vertices=40)
    o = bpy.context.object
    o.scale = (.75, 1, 1)
    o.data.materials.append(M["tabua"])
    for dx in (-6.2, 0, 6.2):
        bloco(M["ferro"], (x + dx, y, z + 4), (1.5, 11.7, 8.3), quina=.2)
        bpy.ops.mesh.primitive_cylinder_add(radius=5.9, depth=1.5, location=(x + dx, y, z + 8), rotation=(0, np.pi / 2, 0), vertices=40)
        o = bpy.context.object
        o.scale = (.75, 1, 1)
        o.data.materials.append(M["ferro"])
    bloco(M["latao"], (x, y - 6.0, z + 7.6), (3.0, .9, 3.4), quina=.25)


def folha_bordo():
    """Uma folha de bordo: cinco pontas."""
    a = np.radians([90, 62, 38, 12, -18, -90, 198, 168, 142, 118])
    r = np.array([1.0, .46, .88, .40, .58, .30, .58, .40, .88, .46])
    v = np.stack([r * np.cos(a), r * np.sin(a) + .3, -.16 * r * r], 1)
    return np.vstack([[0, .3, .06], v]), [(0, 1 + i, 1 + (i + 1) % 10) for i in range(10)]


def copa_bordo(nome, mats, casca, semente, folhas=2600, tam=.15):
    """Uma copa de raio 1, aberta e irregular: ramos que saem do tronco, cada um com a sua camada de folhas e vãos entre elas."""
    rnd = np.random.default_rng(semente)
    base, faces = folha_bordo()
    ramos, n = [], rnd.integers(10, 14)
    for i in range(n):
        a, t = i * 2.39996 + rnd.uniform(-.5, .5), (i + .5) / n
        q = rnd.uniform(.45, .80) * np.sqrt(1 - (t * .85) ** 2)
        ramos.append((np.array([q * np.cos(a), q * np.sin(a), -.42 + 1.05 * t + rnd.uniform(-.08, .08)]), rnd.uniform(.27, .46), rnd.uniform(.38, .62)))
    V = [[] for _ in mats]
    for c, r, baixo in ramos:
        k = int(folhas * r * r / sum(q[1] ** 2 for q in ramos))
        u = rnd.normal(size=(k, 3))
        u /= np.linalg.norm(u, axis=1, keepdims=True)
        u[:, 2] = np.abs(u[:, 2]) * np.where(rnd.uniform(size=k) < .8, 1, -.6)
        p = c + u * np.array([r, r, r * baixo]) * rnd.uniform(.72, 1.1, k)[:, None]
        p[:, 2] -= ((p[:, :2] - c[:2]) ** 2).sum(1) * .55      # (a ponta do ramo pende)
        fora = u * np.array([1, 1, 1.5]) + np.array([c[0], c[1], .35]) * .5
        m = rnd.choice(len(mats), p=(.56, .22, .22))
        for j in range(k):
            z = fora[j] + rnd.normal(size=3) * .38
            z /= np.linalg.norm(z)
            y = np.array([u[j, 0], u[j, 1], -.55]) + rnd.normal(size=3) * .45
            y -= z * (y @ z)
            y /= np.linalg.norm(y)
            s = tam * rnd.uniform(.6, 1.2)
            V[m if rnd.uniform() < .8 else rnd.integers(len(mats))].append(p[j] + s * (base[:, :1] * np.cross(y, z) + base[:, 1:2] * y + base[:, 2:] * z))
    o = []
    for m, q in zip(mats, V):
        if q:
            f = (np.array(faces)[None] + np.arange(len(q))[:, None, None] * 11).reshape(-1, 3)
            o.append(malha(nome + m.name, np.concatenate(q), f, m))
    v, f = [], []                                            # (os galhos)
    for c, r, _ in ramos:
        a, e = np.array([0, 0, -1.15]), c - np.array([0, 0, r * .25])
        meio = (a + e) / 2 + np.array([0, 0, -.12]) + rnd.normal(size=3) * .06
        b = len(v)
        for t in np.linspace(0, 1, 6):
            q = a * (1 - t) ** 2 + 2 * meio * t * (1 - t) + e * t * t
            for j in range(5):
                v.append(q + np.array([np.cos(j * 1.2566), np.sin(j * 1.2566), 0]) * (.055 * (1 - t) + .012))
        f += [(b + i * 5 + j, b + i * 5 + (j + 1) % 5, b + i * 5 + 5 + (j + 1) % 5, b + i * 5 + 5 + j) for i in range(5) for j in range(5)]
    o.append(malha(nome + "galho", v, f, casca, liso=True))
    return o


def onde_copas(z, rnd):
    """Cobre a mancha das folhas, com mata fechada dos lados do mapa: (x, y na figura, raio)."""
    m = np.pad(N.binary_closing(np.pad(z["folhas"], 8, mode="edge"), np.ones((3, 3)), iterations=3)[8:-8, 8:-8], F, mode="edge")
    m[:, :F - 3] = m[:, -F + 3:] = True
    livre, L = m.copy(), []
    Y, X = np.mgrid[:m.shape[0], :m.shape[1]]
    borda = N.distance_transform_edt(np.pad(m, 1))[1:-1, 1:-1]
    for _ in range(1600):
        d = N.distance_transform_edt(livre) * .7 + np.minimum(borda, 26) * .3 * livre
        k = np.unravel_index(np.argmax(d), d.shape)
        if d[k] < 5:
            break
        r = float(np.clip(borda[k] * 1.1, 13, 30))
        L.append((k[1] - F, k[0] - F, r * rnd.uniform(.95, 1.12)))
        livre &= (X - k[1]) ** 2 + (Y - k[0]) ** 2 > (r * .72) ** 2
    return L


def monta(leitura, cena):
    rnd = np.random.default_rng(600)
    C.limpa()
    z, M = np.load(leitura), materiais()
    AL, LA = z["classe"].shape
    alto, par, escuro = terreno(z, rnd, M)

    def P(x, y, h=0.0):
        """Um ponto do chão visto em (x, y) na figura, e h acima dele."""
        a = alto(x, y)
        return np.stack(np.broadcast_arrays(np.asarray(x, float), -(np.asarray(y) + a) * R2, (a + h) * R2), -1)
    V = [copa_bordo("copa%d" % i, [M["bordo"], M["bordo2"], M["bordo3"]], M["casca"], 60 + i, *((2600, .15) if i < 4 else (5200, .102))) for i in range(8)]
    T = [C.tronco("tronco%d" % i, M["casca"], i, 60, 3.6 + .3 * (i % 3), 5) for i in range(4)]
    for x, y, r in onde_copas(z, rnd):
        for bx, by in cena.get("baus", ()):                  # (a copa chega para o lado e não tapa o baú)
            if abs(y - by + 6) < r * 1.1 + 8 and 0 < bx - x < r * 1.12 + 9:
                x = bx - r * 1.12 - 9
        pe = y + r * 1.15 + rnd.uniform(0, 6)
        for _ in range(12):                                  # (o pé fica no chão, nunca num paredão nem na água)
            if par(x, pe) < .5:
                break
            pe += 5
        h, longe = pe - y, pe - y > r * 1.15 + 16            # (pé longe demais: a árvore é de fora do que se vê, fica só a copa)
        frente = max(0.0, y + float(alto(x, y)) + r * .75 - pe - float(alto(x, pe)))      # (a copa nunca entra na pedra: vem para a frente dela)
        giro = rnd.uniform(0, 6.28)
        q = P(x, pe, h) + (0, -frente * R2, frente * R2)
        for m in V[rnd.integers(4) + (4 if r > 21 else 0)]:
            poe(m, tuple(q), (rnd.normal() * .12, rnd.normal() * .12, giro), (r * 1.12, r * 1.12, r * 1.05))
        if not longe:
            poe(T[rnd.integers(4)], tuple(P(x, pe)), (0, 0, giro), (r / 24, r / 24, max(h - r * .75, 6) * R2 / 60))

    c = z["chao"].astype(int)
    amarelo = (c[..., 0] > 190) & (c[..., 1] > 140) & (c[..., 2] < 110)
    q, n = N.label(N.binary_dilation(amarelo, iterations=4))
    canteiros = [(s[1].start + s[1].stop) / 2 for s in N.find_objects(q)], [(s[0].start + s[0].stop) / 2 for s in N.find_objects(q)]
    hastes = [C.moita("haste%d" % i, M["haste"], 40 + i, 24, 6.0, 4.0, .34, .8) for i in range(3)]
    v, f = [], []
    for i in range(6):
        a, b = i * 1.0472, len(v)
        v += [(0, 0, 6.6), (np.cos(a - .45) * .9, np.sin(a - .45) * .9, 7.0), (np.cos(a) * 1.6, np.sin(a) * 1.6, 6.8), (np.cos(a + .45) * .9, np.sin(a + .45) * .9, 7.0)]
        f.append((b, b + 1, b + 2, b + 3))
    flor = malha("flor", v, f, M["petala"])
    miolo = malha("botao", [(np.cos(i) * .5, np.sin(i) * .5, 7.1) for i in np.arange(6) * 1.0472], [tuple(range(6))], M["botao"])
    S = np.concatenate([np.stack([x + rnd.normal(0, 4.2, 34), y + 4 + rnd.normal(0, 3.4, 34)], 1) for x, y in zip(*canteiros)] or [np.zeros((0, 2))])
    if len(S):
        p = P(S[:, 0], S[:, 1])
        C.semeia("haste", hastes, p[::4], rnd, (.8, 1.1))
        estado = rnd.bit_generator.state                     # (a pétala e o miolo caem no mesmo lugar e no mesmo tamanho)
        C.semeia("flor", [flor], p, rnd, (.7, 1.1))
        rnd.bit_generator.state = estado
        C.semeia("botao", [miolo], p, rnd, (.7, 1.1))

    R = [C.pedra("pedra%d" % i, M["pedra"], i) for i in range(5)]
    for m in R:                                              # (lascadas, como os paredões)
        q = np.array([v.co for v in m.vertices])
        c_ = rnd.normal(size=(60, 3))
        c_ /= np.linalg.norm(c_, axis=1, keepdims=True)
        _, k = cKDTree(c_).query(q / np.linalg.norm(q, axis=1, keepdims=True))
        q *= (1 + rnd.uniform(-.10, .10, 60)[k] + ((q - c_[k]) * rnd.normal(size=(60, 3))[k]).sum(1) * .16)[:, None]
        m.vertices.foreach_set("co", q.astype(np.float32).ravel())
        m.update()
    cinza = (np.ptp(c, axis=-1) < c.max(-1) * .3) & (c.max(-1) > 95) & (z["classe"] == 0)
    q, n = N.label(N.binary_opening(cinza, iterations=1))
    for i, s in enumerate(N.find_objects(q), 1):
        A = (q[s] == i).sum()
        if A > 45:
            s_ = np.sqrt(A) * .56
            x, y = (s[1].start + s[1].stop) / 2, s[0].stop - 1 - s_ * .5
            poe(R[i % 5], tuple(P(x, y, s_ * .2)), (0, 0, rnd.uniform(0, 6.28)), s_)
    b = np.argwhere(np.pad(z["beira"], F, mode="edge")) - float(F)      # (as pedrinhas da beirada)
    b = b[rnd.uniform(size=len(b)) < .30] + rnd.uniform(-.8, .8, (1, 2))
    if len(b):
        C.semeia("seixo", R[:3], P(b[:, 1], b[:, 0], .1), rnd, (.35, 1.25))

    if "ponte" in cena:
        ponte(M, P, rnd, *cena["ponte"])
    for e in cena.get("escadas", ()):
        escada(M, P, rnd, *e)
    for x, y in cena.get("baus", ()):
        bau(M, P(x, y), os.environ.get("BAUS") == "abertos")
    for x, y, r in cena.get("pedras", ()):
        poe(R[r % 5], tuple(P(x, y, 3)), (0, 0, r), r)
    g = [C.moita("grama%d" % i, M["grama"], i, 18, 3.6, 2.8, .17) for i in range(5)]
    n = int(.21 * (LA + 2 * F) * (AL + 2 * F))
    x, y = rnd.uniform(-F + 2, LA + F - 2, n), rnd.uniform(-F + 2, AL + F - 2, n)
    k = (par(x, y) < .5) & (par(x, y + 2) < .5) & (rnd.uniform(size=n) < 1 - .45 * escuro(x, y))
    C.semeia("g", g, P(x, y, -.2)[k], rnd, (.5, 1.15))
    n = int(.012 * (LA + 2 * F) * (AL + 2 * F))              # (folhas caídas, mais perto das árvores)
    x, y = rnd.uniform(-F + 2, LA + F - 2, n), rnd.uniform(-F + 2, AL + F - 2, n)
    perto = np.pad(N.gaussian_filter(z["folhas"].astype(float), 12), F, mode="edge")[(y + F).astype(int), (x + F).astype(int)]
    k = (par(x, y) < .5) & (rnd.uniform(size=n) < .06 + 1.3 * perto)
    bv, bf = folha_bordo()
    C.semeia("caida", [malha("caida%d" % i, bv * 1.5 + (0, 0, .9), bf, M[m]) for i, m in enumerate(("bordo", "bordo2"))], P(x, y, .6)[k], rnd, (.6, 1.1))
    C.luz(forca=5.2, claro=.95, sol=(1.0, .90, .72), altura=48, lado=-52)


if __name__ == "__main__":
    cena, a = CENAS[sys.argv[1]], sys.argv[2:]
    monta(a[0], cena)
    print("medidas", *C.camera(*cena["cam"], cena["dist"], K, *cena["lado"]), flush=True)
    C.grava(a[1], int(a[2]) if len(a) > 2 else 48, tuple(map(float, a[3:7])) if len(a) > 6 else None, int(os.environ.get("NUCLEOS", 4)))
