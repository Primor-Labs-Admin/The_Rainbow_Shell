"""A floresta entre Truce e o castelo (cenas 19 e 119) e a clareira dela (cena 20), toda em 3D.

    python floresta.py CENA FOTO SAIDA [amostras] [x0 y0 x1 y1 em partes de 0 a 1]

FOTO: o nome dado a CT_CEN_FOTO (FOTO_1.ppm a FOTO_4.ppm, as camadas do mapa tiradas na máquina de quem faz; não vão para o
Git). Delas só se lê ONDE fica cada coisa: troncos, copas, arbustos, pedras, trilhas e capim alto. A arte é toda daqui.
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
from PIL import Image
from scipy import ndimage as N

import comum as C
from comum import R2, Nos, bpy, malha, onde, poe

K = 4
# por cena: de onde a câmera olha, a distância dela e o que a imagem mostra a partir daí; as placas (x, pé, para onde apontam);
# por onde se sai para os lados (y de, y até): ali a mata fechada de fora do mapa se abre
CENAS = {
    "19": dict(cam=(384, 385), dist=5000, lado=(-470, -430, 470, 430), placas=[(263, 71, -1), (712, 87, 1), (361, 743, -1)], leste=(36, 112)),
    "20": dict(cam=(128, 129), dist=1600, lado=(-280, -175, 280, 175), placas=[], leste=None),
}


def le(foto):
    L = [np.asarray(Image.open("%s_%d.ppm" % (foto, i))).astype(int) for i in (1, 2, 3, 4)]
    vazio = [(a[..., 0] == 255) & (a[..., 1] == 0) & (a[..., 2] == 255) for a in L]
    chao, r, g, b = L[0], *(L[0][..., i] for i in range(3))
    o = {}
    copa = ~vazio[2] | ~vazio[3]
    q, n = N.label(copa)
    tam = N.sum(copa, q, range(1, n + 1))
    o["copa"] = np.isin(q, 1 + np.nonzero(tam > 900)[0])
    casca = (r > 95) & (abs(r - g) < 32) & (b > r * .55) & (r + g + b > 300) & (g <= r + 4) & ~vazio[0]
    q, n = N.label(N.binary_closing(casca, np.ones((3, 3))), np.ones((3, 3)))
    T = []
    for i, s in enumerate(N.find_objects(q), 1):
        y0, y1, x0, x1 = s[0].start, s[0].stop, s[1].start, s[1].stop
        if (q[s] == i).sum() < 70 or y1 - y0 < 16:
            continue
        pe = np.nonzero((q[y1 - 6:y1, x0:x1] == i).any(0))[0]
        T.append([x0 + pe.mean(), y1 + 3, x0, x1])
    J = []
    for t in sorted(T):                                      # (um tronco partido em dois pela sombra é um só)
        if J and t[2] - J[-1][3] < 3 and abs(t[1] - J[-1][1]) < 8:
            J[-1] = [(J[-1][0] + t[0]) / 2, max(t[1], J[-1][1]), J[-1][2], t[3]]
        else:
            J.append(t)
    o["troncos"] = [(t[0], t[1]) for t in J]
    o["escuro"] = (r < 58) & (r > g) & (r > b + 8) & (g < 34) & ~vazio[0]
    o["terra"] = (r > g + 6) & (g >= 30) & (b < 40) & (r < 130) & ~vazio[0]
    o["capim"] = (g > 150) & (r > 125) & (g > r) & (b < 130) & ~vazio[0]
    o["flor"] = (r > 140) & (g < 110) & (b > 90) & ~vazio[0]
    o["terra"] &= ~N.binary_dilation(o["escuro"], iterations=5)
    perto = N.binary_dilation(o["flor"] | o["capim"], iterations=5)
    lilas = lambda a, v: (a[..., 2] >= a[..., 0] * .93) & (a[..., 0] > 105) & ~v
    P = []
    for a, v in ((L[0], vazio[0]), (L[1], vazio[1])):
        q, n = N.label(N.binary_dilation(lilas(a, v)))
        for i, s in enumerate(N.find_objects(q), 1):
            A = (q[s] == i).sum()
            if A > 8 and not (v is vazio[0] and A < 45 and perto[s][q[s] == i].mean() > .5):
                P.append(((s[1].start + s[1].stop) / 2, s[0].stop - 1, A))
    o["pedras"] = P
    q, n = N.label(~vazio[1], np.ones((3, 3)))
    o["arbustos"] = []
    for s in N.find_objects(q):
        w, h = s[1].stop - s[1].start, s[0].stop - s[0].start
        if w >= 26 and h >= 26:
            for i in range(round(w / 32)):
                o["arbustos"].append((s[1].start + 16 + 32 * i, s[0].stop - 3))
    return o


def materiais():
    M = {}
    n = Nos("casca")
    p = n.objeto()
    e = n("ShaderNodeMapping", Vector=p, Scale=(1, 1, .16)).outputs[0]
    a, b = n.ruido(.9, 8, e, .65), n.ruido(.12, 3, p)
    cor = n.rampa(a, (.30, (.075, .052, .036)), (.5, (.29, .225, .155)), (.72, (.56, .47, .35)))
    cor = n.mistura(n.rampa(b, (.5, (0, 0, 0)), (.75, (.55, .55, .55))), cor, (.10, .15, .045))      # (musgo)
    M["casca"] = n.fim(cor, .9, a, .9, 2.2)
    for nome, esc, med, cla in (("folha", (.040, .060, .012), (.105, .145, .024), (.25, .29, .045)),
                                ("folha2", (.055, .060, .010), (.145, .145, .022), (.33, .31, .05)),
                                ("arbusto", (.018, .055, .016), (.06, .16, .035), (.20, .33, .07))):
        n = Nos(nome)
        v = n.ruido(.05 if nome != "arbusto" else .2, 2, n.mundo())
        i = n("ShaderNodeNewGeometry").outputs["Random Per Island"]
        cor = n.mistura(i, n.rampa(v, (.3, esc), (.65, med)), n.rampa(v, (.3, med), (.7, cla)))
        M[nome] = n.fim(cor, .55, atravessa=.3, brilho=.3)
    n = Nos("miolo")
    M["miolo"] = n.fim(n.rampa(n.ruido(.3, 2, n.mundo()), (.3, (.006, .014, .004)), (.7, (.016, .035, .008))), 1, brilho=0)
    for nome, pe, pt in (("grama", (.045, .090, .014), (.20, .33, .05)), ("capim", (.09, .15, .02), (.80, .84, .14))):
        n = Nos(nome)
        z = n("ShaderNodeSeparateXYZ", Vector=n.objeto()).outputs[2]
        h = n("ShaderNodeMapRange", Value=z, From_Max=6.0 if nome == "grama" else 11.0).outputs[0]
        cor = n.rampa(h, (0, pe), (1, pt))
        cor = n.mistura(n.rampa(n.ruido(.02, 3, n.mundo()), (.35, (0, 0, 0)), (.7, (.5, .5, .5))), cor, (.20, .22, .035))
        M[nome] = n.fim(cor, .7, atravessa=.35)
    n = Nos("petala")
    M["petala"] = n.fim(n.rampa(n.acaso(), (0, (.62, .05, .30)), (.5, (.80, .12, .42)), (1, (.85, .30, .60))), .6, atravessa=.3)
    n = Nos("pedra")
    p = n.objeto()
    M["pedra"] = n.fim(n.rampa(n.ruido(2.2, 8, p, .7), (.3, (.11, .105, .11)), (.7, (.33, .315, .33))), .85, n.ruido(4, 8, p), .5, .15)
    n = Nos("tabua")
    e = n("ShaderNodeMapping", Vector=n.objeto(), Scale=(.25, 1.6, 1.6)).outputs[0]
    a = n.ruido(1.4, 6, e)
    M["tabua"] = n.fim(n.rampa(a, (.3, (.10, .05, .022)), (.7, (.36, .21, .095))), .8, a, .6, .4)
    return M


def chao(o, M, rnd):
    """O chão, com a terra das trilhas um pouco funda, e as cores por ponto (terra, mata, grama)."""
    F = 240                                                  # (o que há em volta do mapa repete a borda)
    larg = lambda m: np.pad(N.gaussian_filter(m.astype(float), 2.2), F, mode="edge")
    terra, mata = larg(N.binary_closing(o["terra"], np.ones((5, 5)), iterations=1)), larg(N.binary_dilation(o["escuro"], iterations=3))
    passo = 3
    ys, xs = np.arange(0, terra.shape[0], passo), np.arange(0, terra.shape[1], passo)
    t, m = terra[np.ix_(ys, xs)], mata[np.ix_(ys, xs)]
    onda = N.gaussian_filter(rnd.normal(size=t.shape), 9) * 22 + N.gaussian_filter(rnd.normal(size=t.shape), 1.5) * .8
    X, Y = np.meshgrid(xs - F, ys - F)
    z = onda * .35 - np.clip(t, 0, 1) * 1.6
    v = np.stack([X.ravel(), -Y.ravel() * R2, z.ravel()], 1)
    h, w = t.shape
    i = (np.arange(h - 1)[:, None] * w + np.arange(w - 1)).ravel()
    n = Nos("chao")
    c1 = n("ShaderNodeAttribute", prop={"attribute_name": "zona"}).outputs["Color"]
    s = n("ShaderNodeSeparateColor", Color=c1)
    p = n.mundo()
    fino, medio, largo = n.ruido(.55, 8, p, .7), n.ruido(.11, 5, p), n.ruido(.018, 3, p)
    grama = n.mistura(largo, n.rampa(fino, (.3, (.040, .075, .014)), (.7, (.120, .195, .036))), n.rampa(fino, (.3, (.060, .085, .018)), (.7, (.19, .23, .045))))
    barro = n.mistura(medio, n.rampa(fino, (.3, (.060, .034, .016)), (.7, (.19, .115, .055))), n.rampa(fino, (.3, (.09, .055, .027)), (.72, (.26, .17, .09))))
    sombra = n.rampa(fino, (.3, (.016, .013, .007)), (.7, (.060, .048, .022)))
    def limite(e, k):
        q = n("ShaderNodeMath", prop={"operation": "ADD"})
        n.t.links.new(e, q.inputs[0])
        r = n("ShaderNodeMath", prop={"operation": "MULTIPLY"})
        n.t.links.new(n.ruido(.25, 6, p), r.inputs[0])
        r.inputs[1].default_value = k
        n.t.links.new(r.outputs[0], q.inputs[1])
        return n("ShaderNodeMapRange", Value=q.outputs[0], From_Min=.42 + k * .5 - .12, From_Max=.42 + k * .5 + .12).outputs[0]
    cor = n.mistura(limite(s.outputs[1], .5), grama, sombra)
    cor = n.mistura(limite(s.outputs[0], .55), cor, barro)
    mat = n.fim(cor, .95, fino, .5, 1.0, brilho=.1)
    g = malha("chao", v, np.stack([i, i + w, i + w + 1, i + 1], 1), mat, liso=True)
    a = g.color_attributes.new("zona", "FLOAT_COLOR", "POINT")
    a.data.foreach_set("color", np.stack([t, m, 0 * t, 0 * t + 1], 2).astype(np.float32).ravel())
    poe(g)
    alto = lambda x, y: z[np.clip(((y + F) / passo).round().astype(int), 0, h - 1), np.clip(((x + F) / passo).round().astype(int), 0, w - 1)]
    val = lambda q, x, y: q[np.clip((y + F).astype(int), 0, q.shape[0] - 1), np.clip((x + F).astype(int), 0, q.shape[1] - 1)]
    return alto, lambda x, y: val(terra, x, y), lambda x, y: val(mata, x, y)


def manto(o, F, leste):
    """A mancha das copas, com mata fechada em volta do mapa (a tela larga mostra uns 70 pixels para lá da borda)."""
    m = np.pad(N.binary_closing(np.pad(o["copa"], 8, mode="edge"), np.ones((3, 3)), iterations=2)[8:-8, 8:-8], F, mode="edge")
    m[:, :F - 4] = m[:, -F + 4:] = True
    if leste:
        m[F + leste[0]:F + leste[1], -F - 20:] = False
    return m


def copas(o, rnd, leste):
    """Cobre a mancha das copas com bolas: (x, y na figura, raio)."""
    F = 170
    m = manto(o, F, leste)
    livre, L = m.copy(), []
    Y, X = np.mgrid[:m.shape[0], :m.shape[1]]
    borda = N.distance_transform_edt(np.pad(m, 1))[1:-1, 1:-1]
    for _ in range(1500):
        d = N.distance_transform_edt(livre) * .6 + np.minimum(borda, 40) * .4 * livre
        k = np.unravel_index(np.argmax(d), d.shape)
        r = min(borda[k] * 1.06, 41)
        if d[k] < 5.5:
            break
        r = max(r, 13)
        L.append((k[1] - F, k[0] - F, r * rnd.uniform(.97, 1.05)))
        livre &= (X - k[1]) ** 2 + (Y - k[0]) ** 2 > (r * .80) ** 2
    return L


def monta(foto, placas, leste):
    rnd = np.random.default_rng(1000)
    C.limpa()
    o, M = le(foto), materiais()
    AL, LA = o["copa"].shape
    cem = AL * LA / 768 ** 2
    alto, terra, mata = chao(o, M, rnd)
    P = lambda x, d: (x, -d * R2, float(alto(np.array([x]), np.array([d]))[0]))

    # troncos: os da figura e, no escuro atrás deles, mais alguns
    tr = [C.tronco("tronco%d" % i, M["casca"], i, 108, 7.9 + .6 * (i % 3), 5 + i % 3) for i in range(7)]
    F = 96
    mancha = manto(o, F, leste)

    def ate(x, d):
        """Que altura o tronco precisa ter para acabar dentro da copa que a figura mostra por cima dele (0: não há copa)."""
        a, b = int(np.clip(x + F, 0, mancha.shape[1] - 1)), int(np.clip(d + F, 0, mancha.shape[0] - 1))
        for h in range(16, 90):
            if b - h < 0 or mancha[b - h, a]:
                return h + 11
        return 0
    fix = [t for t in o["troncos"] if ate(*t)]
    esc = np.pad(o["escuro"], F, mode="edge")
    atras = []
    for y in range(F, esc.shape[0] - 4, 13):
        for x in range(10, esc.shape[1] - 4, 15):
            a, b = x + rnd.uniform(-5, 5), y + rnd.uniform(-4, 4)
            if -25 < a - F < LA + 22 and b - F > 20 and esc[int(b) - 3:int(b) + 4, int(a) - 3:int(a) + 4].mean() > .5 and ate(a - F, b - F) and all(abs(a - F - u) > 12 or abs(b - F - w) > 9 for u, w in fix + atras):
                atras.append((a - F, b - F))
    for i, (x, d) in enumerate(fix + atras):
        s = rnd.uniform(.92, 1.08) if i < len(fix) else rnd.uniform(.6, .85)
        poe(tr[rnd.integers(len(tr))], P(x, d), (0, 0, rnd.uniform(0, 6.28)), (s, s, ate(x, d) * R2 / 108))

    # copas
    V = []
    for i in range(7):
        m, c, r = C.copa("copa%d" % i, M["folha2" if i % 3 else "folha"], 50 + i, 5600, .088, 21)
        V.append((m, C.miolo("miolo%d" % i, c, r, M["miolo"])))
    bolas = []
    for x, y, r in copas(o, rnd, leste):
        h = r + 44 + rnd.uniform(-3, 5)                      # (o tronco aparece uns 44 pixels por baixo da copa)
        for u, w in fix + atras:                             # (e a ponta dele fica sempre dentro dela)
            if (u - x) ** 2 + (w - ate(u, w) - y) ** 2 < (r * 1.05) ** 2:
                h = max(h, w + 5 - y)
        onde_, g, s = onde(x, y + h, h), (rnd.normal() * .15, rnd.normal() * .15, rnd.uniform(0, 6.28)), r * 1.0
        bolas.append((x, y + h, h, r))
        for m in V[rnd.integers(len(V))]:
            poe(m, onde_, g, s)
    for x, d in fix + atras:                                 # (uma ponta que ficou de fora ganha a sua copa)
        h = ate(x, d)
        if not any((x - a) ** 2 + 2 * (d - b) ** 2 + 2 * (h - c) ** 2 < (q * .8) ** 2 for a, b, c, q in bolas):
            for m in V[rnd.integers(len(V))]:
                poe(m, onde(x, d, h), (0, 0, rnd.uniform(0, 6.28)), 15 + rnd.uniform(0, 4))

    # arbustos
    A = []
    for i in range(3):
        m, c, r = C.copa("arb%d" % i, M["arbusto"], 80 + i, 420, .30, 9, .8)
        A.append((m, C.miolo("arbm%d" % i, c, r, M["miolo"])))
    for x, d in o["arbustos"]:
        for m in A[rnd.integers(3)]:
            poe(m, onde(x, d - 8, 7), (0, 0, rnd.uniform(0, 6.28)), (15, 14, 12))
    # pedras
    R = [C.pedra("pedra%d" % i, M["pedra"], i) for i in range(5)]
    for x, d, a in o["pedras"]:
        s = np.clip(np.sqrt(a) * .52, 1.5, 5.8)
        px, py, pz = P(x, d - s * .5)
        poe(R[rnd.integers(5)], (px, py, pz + s * .35), (0, 0, rnd.uniform(0, 6.28)), s)
    n = int(900 * cem)
    x, d = rnd.uniform(-90, LA + 90, n), rnd.uniform(-60, AL + 72, n)
    k = terra(x, d) > .5
    C.semeia("seixo", R[:3], np.stack([x, -d * R2, alto(x, d) + .1], 1)[k], rnd, (.35, 1.0))
    # placas
    for x, d, lado in placas:
        px, py, pz = P(x, d)
        bpy.ops.mesh.primitive_cylinder_add(radius=1.5, depth=24, location=(px, py, pz + 11), vertices=14)
        bpy.context.object.data.materials.append(M["tabua"])
        for z, t, l in ((19, .10, lado), (12.5, -.13, -lado)):
            v = [(-7, 0, -2.6), (6, 0, -2.6), (9.5, 0, 0), (6, 0, 2.6), (-7, 0, 2.6)]
            v = [(l * a, y, b) for y in (-.7, .7) for a, _, b in v]
            f = [(0, 1, 2, 3, 4), (9, 8, 7, 6, 5)] + [(i, (i + 1) % 5, (i + 1) % 5 + 5, i + 5) for i in range(5)]
            q = poe(malha("tabua", v, f, M["tabua"]), (px, py - 1.9, pz + z), (0, t, .12 * l))
            b = q.modifiers.new("b", "BEVEL")
            b.width = .35

    # grama, capim alto e flores
    g = [C.moita("grama%d" % i, M["grama"], i, 20, 4.2, 3.2, .20) for i in range(5)]
    x0, x1, y0, y1 = -190, LA + 190, -150, AL + 110
    n = int(.164 * (x1 - x0) * (y1 - y0))
    x, d = rnd.uniform(x0, x1, n), rnd.uniform(y0, y1, n)
    k = rnd.uniform(size=n) < np.clip(1 - 1.5 * terra(x, d), 0.02, 1) * np.clip(1.05 - 1.25 * mata(x, d), .05, 1)
    C.semeia("g", g, np.stack([x, -d * R2, alto(x, d) - .2], 1)[k], rnd, (.55, 1.25))
    c = [C.moita("capim%d" % i, M["capim"], 20 + i, 20, 11.5, 2.4, .46) for i in range(4)]
    q = np.pad(N.uniform_filter((o["capim"] | o["flor"]).astype(float), 7), 96, mode="edge")
    x0, x1, y0, y1 = -90, LA + 90, -60, AL + 72
    n = int(.2 * (x1 - x0) * (y1 - y0))
    x, d = rnd.uniform(x0, x1, n), rnd.uniform(y0, y1, n)
    k = rnd.uniform(size=n) < np.clip(q[(d + 96).astype(int), (x + 96).astype(int)] * 2.6 - .05, 0, 1)
    C.semeia("c", c, np.stack([x, -(d + 3) * R2, alto(x, d) - .2], 1)[k], rnd, (.6, 1.1))
    v, f = [], []                                            # (uma flor: cinco pétalas num talo)
    for i in range(5):
        a = i * 1.2566
        b = len(v)
        v += [(0, 0, 8.6), (np.cos(a - .5) * 1.0, np.sin(a - .5) * 1.0, 9.1), (np.cos(a) * 1.75, np.sin(a) * 1.75, 9.0), (np.cos(a + .5) * 1.0, np.sin(a + .5) * 1.0, 9.1)]
        f.append((b, b + 1, b + 2, b + 3))
    fl = malha("flor", v, f, M["petala"])
    Q = np.argwhere(np.pad(o["flor"], 96, mode="edge")) - 96.0
    Q = Q[rnd.permutation(len(Q))]+ rnd.uniform(-2, 2, (len(Q), 2))
    C.semeia("f", [fl], np.stack([Q[:, 1], -(Q[:, 0] + 8) * R2, alto(Q[:, 1], Q[:, 0])], 1), rnd, (.75, 1.2))
    C.luz(forca=5.8, claro=1.25, sol=(1.0, .92, .74))


if __name__ == "__main__":
    cena, a = CENAS[sys.argv[1]], sys.argv[2:]
    monta(a[0], cena["placas"], cena["leste"])
    with open(a[1] + ".pes", "w") as f:                      # (instala.py: quem encosta no tronco passa na frente dele)
        f.writelines("%.1f %.1f\n" % t for t in le(a[0])["troncos"])
    print("medidas", *C.camera(*cena["cam"], cena["dist"], K, *cena["lado"]), flush=True)
    C.grava(a[1], int(a[2]) if len(a) > 2 else 48, tuple(map(float, a[3:7])) if len(a) > 6 else None)
