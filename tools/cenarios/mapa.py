"""O mapa do mundo (ano 1000) no Blender, entregue como imagem: cor e altura (motor/src/mapa_25d.h).

    blender -b --factory-startup -P tools/cenarios/mapa.py -- ONDE.npz PASTA X Y L A [amostras]      (ANO=600 para o mapa do ano 600)

ONDE.npz sai de mapa_le.py. X Y L A: o pedaço, em pixels do mapa. Grava em PASTA: X_Y_tudo.png e X_Y_chao.png (cor) e X_Y_alturas.npz.
Medidas em pixels do mapa (x, fundo, altura): a câmera olha de 45 graus e o ponto cai em (x, fundo - altura) do mapa original.
"""
import math
import os
import random
import sys

import bmesh
import bpy
import mathutils
import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
sys.dont_write_bytecode = True
import mapa_chao as C  # noqa: E402

A = sys.argv[sys.argv.index("--") + 1:]
ONDE, PASTA = A[0], A[1]
X0, Y0, LA, AL = map(int, A[2:6])
AM = int(A[6]) if len(A) > 6 else 48
ANO = os.environ.get("ANO", "1000")
K, R2, BORDA = 4, math.sqrt(2), 8                     # BORDA: desenhada a mais em volta e cortada, para os pedaços combinarem
for o in list(bpy.data.objects):
    bpy.data.objects.remove(o)
S = bpy.context.scene
T = C.Mundo(ONDE)
G0 = 5.1                                              # a altura da terra firme


def perto(x, y, folga=44):
    return X0 - folga < x < X0 + LA + folga and Y0 - folga < y < Y0 + AL + folga + 34


def lin(c):
    return tuple((v / 255 / 12.92 if v / 255 <= .04045 else ((v / 255 + .055) / 1.055) ** 2.4) for v in c)


# ---------- materiais
def base(nome, rug=.8):
    m = bpy.data.materials.new(nome)
    m.use_nodes = True
    b = m.node_tree.nodes["Principled BSDF"]
    b.inputs["Roughness"].default_value = rug
    b.inputs["Specular IOR Level"].default_value = .25
    return m, m.node_tree, b


def rampa(t, fac, c1, c2, a=.35, b=.65):
    r = t.nodes.new("ShaderNodeValToRGB")
    q = r.color_ramp.elements
    q[0].position, q[1].position = a, b
    q[0].color, q[1].color = (*lin(c2), 1), (*lin(c1), 1)
    t.links.new(fac, r.inputs[0])
    return r.outputs[0]


def mistura(t, fac, a, b, modo="MIX"):
    x = t.nodes.new("ShaderNodeMix")
    x.data_type, x.blend_type = "RGBA", modo
    for e, v in ((0, fac), (6, a), (7, b)):
        if hasattr(v, "is_output"):
            t.links.new(v, x.inputs[e])
        else:
            x.inputs[e].default_value = v
    return x.outputs[2]


def ruido(t, esc, det=5):
    n, g = t.nodes.new("ShaderNodeTexNoise"), t.nodes.new("ShaderNodeNewGeometry")
    n.inputs["Scale"].default_value, n.inputs["Detail"].default_value = esc, det
    t.links.new(g.outputs["Position"], n.inputs["Vector"])
    return n.outputs[0]


def mat(nome, c1, c2, tijolo=None, rug=.85, esc=.9, rel=.25):
    """Duas cores misturadas pelo ruído; tijolo = (largura, altura da fiada, escuro da junta)."""
    m, t, b = base(nome, rug)
    N, L = t.nodes.new, t.links.new
    cor = rampa(t, ruido(t, esc), c1, c2)
    if tijolo:
        uv, k = N("ShaderNodeUVMap"), N("ShaderNodeTexBrick")
        uv.uv_map = "UV"
        for n, v in (("Scale", 1), ("Brick Width", tijolo[0]), ("Row Height", tijolo[1]), ("Mortar Size", .07 * tijolo[1]), ("Mortar Smooth", .6), ("Color1", (1.12, 1.12, 1.12, 1)), ("Color2", (.8, .8, .8, 1)),
                     ("Mortar", (tijolo[2],) * 3 + (1,))):
            k.inputs[n].default_value = v
        L(uv.outputs[0], k.inputs["Vector"])
        cor = mistura(t, 1, cor, k.outputs[0], "MULTIPLY")
        bu = N("ShaderNodeBump")
        bu.inputs["Strength"].default_value, bu.inputs["Distance"].default_value, bu.invert = rel, .3, True
        L(k.outputs[1], bu.inputs["Height"])
        L(bu.outputs[0], b.inputs["Normal"])
    ao = N("ShaderNodeAmbientOcclusion")
    ao.inputs["Distance"].default_value, ao.samples = 3, 8
    L(cor, ao.inputs["Color"])
    L(ao.outputs[0], b.inputs["Base Color"])
    return m


TELHA = (.9, .72, .50)
MA = {"parede": mat("parede", (226, 192, 142), (200, 160, 110), (1.5, .62, .80), rel=.12), "pedra": mat("pedra", (192, 154, 108), (158, 120, 80), (1.7, .8, .60)), "piso": mat("piso", (206, 170, 122), (180, 142, 96), (1.5, 1.5, .76), rel=.12),
      "azul": mat("azul", (84, 112, 176), (54, 78, 140), TELHA, .6), "verde": mat("verde", (66, 164, 112), (36, 124, 82), TELHA, .6), "mad": mat("mad", (172, 116, 66), (128, 80, 42), (9, 1.0, .45)), "mad2": mat("mad2", (134, 86, 48), (98, 60, 32)),
      "vidro": mat("vidro", (58, 46, 48), (40, 32, 38), None, .3), "agua": mat("agua", (70, 140, 150), (40, 100, 124), None, .2), "fibra": mat("fibra", (150, 104, 60), (112, 72, 38)),
      "uva": mat("uva", (190, 70, 150), (140, 42, 108), TELHA, .6), "ferrugem": mat("ferrugem", (226, 128, 56), (186, 88, 36), TELHA, .6), "ceu": mat("ceu", (112, 142, 206), (74, 102, 170), TELHA, .6),
      "velha": mat("velha", (140, 112, 88), (100, 76, 60), (1.7, .8, .55)), "real": mat("real", (200, 168, 124), (164, 130, 92), (1.5, .7, .62)), "lage": mat("lage", (168, 166, 160), (126, 124, 122)),
      "relva": mat("relva", (112, 156, 66), (70, 124, 52), esc=.5), "hera": mat("hera", (78, 124, 58), (40, 84, 44), esc=2.2), "pano": mat("pano", (186, 60, 176), (150, 40, 140)), "barro": mat("barro", (150, 112, 82), (92, 66, 50), esc=.7), "barro2": mat("barro2", (122, 92, 72), (76, 56, 46), esc=.7)}
for n, c in (("t_rosa", (222, 58, 140)), ("t_laranja", (240, 124, 36)), ("t_verde", (52, 176, 96)), ("t_azul", (66, 122, 206))):
    MA[n] = mat(n, c, tuple(int(v * .82) for v in c), None, .7)


def cristal():
    m, t, b = base("cristal", .12)
    b.inputs["Base Color"].default_value = (*lin((52, 92, 214)), 1)
    b.inputs["Emission Color"].default_value = (*lin((60, 120, 255)), 1)
    b.inputs["Emission Strength"].default_value = .25
    return m


MA["cristal"] = cristal()
MA["anil"] = mat("anil", (92, 96, 186), (58, 60, 136), TELHA, .55)          # os telhados do castelo de Guardia
MA["espigao"] = mat("espigao", (164, 128, 92), (92, 66, 48), esc=.7)
MA["espigao2"] = mat("espigao2", (134, 102, 74), (74, 54, 42), esc=.7)
MA["agulha"] = mat("agulha", (106, 158, 222), (74, 120, 196), TELHA, .5)
# o ano 600: a vila de barro e vinho, o castelo de telhado vermelho
MA["telha6"] = mat("telha6", (206, 126, 84), (160, 84, 56), TELHA, .7)
MA["vinho"] = mat("vinho", (184, 46, 92), (128, 24, 62), TELHA, .7)
MA["malva"] = mat("malva", (138, 104, 124), (94, 68, 88), TELHA, .7)
MA["negro"] = mat("negro", (9, 12, 17), (5, 7, 11))
MA["carmim"] = mat("carmim", (186, 66, 62), (126, 36, 44), TELHA, .55)
MA["agulha6"] = mat("agulha6", (214, 86, 70), (156, 48, 46), TELHA, .5)
# ---------- peças: cada uma é escrita no lugar da primeira (vila de Truce) e copiada com LUGAR e TROCA
GR, LUGAR, TROCA = ["obj"], [0.0, 0.0], {}
Q = {(g, k): ([], [], []) for g in ("obj", "chao") for k in MA}


def face(m, p):
    v, f, u = Q[GR[0], TROCA.get(m, m)]
    b = len(v)
    a = np.array([(q[0] + LUGAR[0], -(q[1] + LUGAR[1]), q[2]) for q in p], float)
    n = np.zeros(3)
    for i in range(len(a)):
        n += np.cross(a[i] - a[0], a[(i + 1) % len(a)] - a[0])
    n /= np.linalg.norm(n) + 1e-9
    t = np.cross((0, 0, 1.), n)
    t = np.array((1., 0, 0)) if np.linalg.norm(t) < .05 else t / np.linalg.norm(t)
    w = np.cross(n, t)
    v += [tuple(q) for q in a]
    f.append(tuple(range(b, b + len(a))))
    u += [(float(q @ t), float(q @ w)) for q in a]


def solido(m, baixo, cima, topo=None):
    """Dois contornos com o mesmo número de pontos: as paredes entre eles e a tampa de cima."""
    ar = sum(baixo[i][0] * baixo[(i + 1) % len(baixo)][1] - baixo[(i + 1) % len(baixo)][0] * baixo[i][1] for i in range(len(baixo)))
    if ar > 0:
        baixo, cima = baixo[::-1], cima[::-1]
    n = len(baixo)
    for i in range(n):
        j = (i + 1) % n
        face(m, [baixo[i], baixo[j], cima[j], cima[i]])
    face(topo or m, cima)


def giro(cx, cy, a):
    c, s = math.cos(math.radians(a)), math.sin(math.radians(a))
    return lambda u, v: (cx + u * c - v * s, cy + u * s + v * c)


def reto(u, v):
    return u, v


def caixa(m, g, u0, u1, v0, v1, h0, h1):
    b = [(u0, v0), (u1, v0), (u1, v1), (u0, v1)]
    solido(m, [(*g(*q), h0) for q in b], [(*g(*q), h1) for q in b])


def janela(g, u, v, h, eixo, l=.95, a=1.25, porta=False):
    """eixo 'v': na parede de comprido; 'u': na empena."""
    s = 1 if (v if eixo == "v" else u) > 0 else -1

    def cx(m, l, a0, a1, p0, p1):
        if eixo == "v":
            caixa(m, g, u - l / 2, u + l / 2, min(v + s * p0, v + s * p1), max(v + s * p0, v + s * p1), a0, a1)
        else:
            caixa(m, g, min(u + s * p0, u + s * p1), max(u + s * p0, u + s * p1), v - l / 2, v + l / 2, a0, a1)
    if porta:
        cx("mad2", l + .5, h, h + a + .25, -.1, .14)
        cx("mad", l, h, h + a, -.1, .24)
    else:
        cx("mad2", l + .45, h - .22, h + a + .22, -.1, .12)
        cx("vidro", l, h, h + a, -.1, .17)
        cx("mad2", .13, h, h + a, -.1, .21)
        cx("parede", l + .7, h - .4, h - .18, -.1, .32)


def casa(rx, ry, comp, ang, larg, hw, hr, cor, hb, cham=True, par="parede", pe=3):
    """Casa de duas águas dada pelo meio da cumeeira; medidas em sextos de pixel do mapa."""
    rx, ry, comp, larg, hw, hr = (q / 6 for q in (rx, ry, comp, larg, hw, hr))
    cy = ry + hw + hr + hb
    g = giro(rx, cy, ang)
    L, l = comp / 2, larg / 2
    t = hb + hw
    a, b = L - .45, l - .45
    ht = t + hr - .25
    p = [(-a, -b), (a, -b), (a, b), (-a, b)]
    solido(par, [(*g(*q), hb - pe) for q in p], [(*g(*q), t + .1) for q in p])
    for s in (-1, 1):
        tri = [(*g(s * a, -b), t), (*g(s * a, b), t), (*g(s * a, 0), ht)]
        face(par, tri if s < 0 else tri[::-1])
    q, da = .45, hr * (.45 / l)
    for s in (-1, 1):
        c = [(-L - .2, s * (l + q)), (L + .2, s * (l + q)), (L + .2, 0), (-L - .2, 0)]
        hh = [t - da, t - da, t + hr, t + hr]
        solido(cor, [(*g(*z), h - .05) for z, h in zip(c, hh)], [(*g(*z), h + .42) for z, h in zip(c, hh)])
    caixa(cor, g, -L - .3, L + .3, -.35, .35, t + hr + .15, t + hr + .66)
    co, se, por = math.cos(math.radians(ang)), math.sin(math.radians(ang)), False
    for eixo, s, n, ext in (("v", 1, co, a), ("v", -1, -co, a), ("u", 1, se, b), ("u", -1, -se, b)):
        if n < .25:
            continue
        k = max(1, int((2 * ext - .6) / 2.5))
        andares = 2 if hw > 4.6 else 1
        for j in range(k):
            z = (j + 1) * 2 * ext / (k + 1) - ext
            u, v = (z, s * b) if eixo == "v" else (s * a, z)
            if not por and n > .6 and j == k // 2:
                janela(g, u, v, hb, eixo, 1.15, 2.2, True)
                por = True
            else:
                janela(g, u, v, hb + hw * (.42 if andares == 1 else .15), eixo)
            if andares == 2:
                janela(g, u, v, hb + hw * .62, eixo, .9, 1.1)
        if eixo == "u" and larg > 5:
            janela(g, s * a, 0, t - .1, eixo, .8, .9)
    if cham:
        u = L * (.55 if int(rx * 7 + ry * 3) % 2 else -.55)
        caixa("pedra", g, u - .55, u + .55, -1.5, -.5, t, t + hr + 1.3)
        caixa("piso", g, u - .7, u + .7, -1.65, -.35, t + hr + 1.2, t + hr + 1.6)


def anel(cx, cd, r, n=24, f=0.0, achata=1.0):
    return [(cx + r * math.cos(2 * math.pi * (k + f) / n), cd + r * achata * math.sin(2 * math.pi * (k + f) / n)) for k in range(n)]


def torre(cx, by, r, hw, hr, cor, hb, n=20, f=0.0, par="pedra", beira="piso"):
    """Torre redonda de telhado em cone; by = a beira de baixo no desenho; em sextos de pixel."""
    cx, by, r, hw, hr = (q / 6 for q in (cx, by, r, hw, hr))
    cd = by - r + hb

    def w(R, h):
        return [(*q, h) for q in anel(cx, cd, R, n, f)]
    solido(par, w(r, hb - 3), w(r, hb + hw))
    solido(beira, w(r + .35, hb + hw - .5), w(r + .35, hb + hw))
    solido(cor, w(r + .9, hb + hw - .1), w(r + .9, hb + hw + .3))
    solido(cor, w(r + .9, hb + hw + .3), w(.08, hb + hw + hr))
    g, z = giro(cx, cd, 0), r * (.7071 if n == 4 else 1)
    janela(g, 0, z, hb + hw * .6, "v", .8, 1.3)
    janela(g, 0, z, hb + hw * .08, "v", 1, 1.9, n == 4)


def plat(pts, alt, fundo, m="pedra", topo="piso", mureta=True):
    """Pátio de pedra: o contorno do topo, em sextos de pixel, como aparece no desenho."""
    era, GR[0] = GR[0], "chao"
    p = [(x / 6, y / 6 + alt) for x, y in pts]
    solido(m, [(*q, fundo) for q in p], [(*q, alt) for q in p], topo)
    if mureta:
        for i in range(len(p)):
            a, b = np.array(p[i]), np.array(p[(i + 1) % len(p)])
            v = b - a
            n = np.linalg.norm(v)
            if n < .5:
                continue
            z, ang = .03 * (i % 5), math.degrees(math.atan2(v[1], v[0]))
            g = giro(*((a + b) / 2), ang)
            caixa(m, g, -n / 2 - .25, n / 2 + .25, -.3 - z / 3, .3 + z / 3, alt - .4, alt + .75)
            caixa(topo, g, -n / 2 - .32, n / 2 + .32, -.4 - z / 3, .4 + z / 3, alt + .7, alt + .95 + z)
    GR[0] = era


def escada(x0, x1, y0, y1, h0, h1, n):
    era, GR[0] = GR[0], "chao"
    x0, x1, y0, y1 = (q / 6 for q in (x0, x1, y0, y1))
    for k in range(n):
        h = h0 + (h1 - h0) * k / max(1, n - 1)
        a, b = y0 + (y1 - y0) * k / n, y0 + (y1 - y0) * (k + 1) / n
        caixa("piso", reto, x0, x1, a + h, b + h + .35, -1, h)
    GR[0] = era


def rosca(cx, cd, R0, R1, h0, h1, n=28, m="pedra", topo="piso", vao=None):
    e, i = anel(cx, cd, R1, n), anel(cx, cd, R0, n)
    for k in range(n):
        j = (k + 1) % n
        if vao and vao(*e[k]):
            continue
        solido(m, [(*e[k], h0), (*e[j], h0), (*i[j], h0), (*i[k], h0)], [(*e[k], h1), (*e[j], h1), (*i[j], h1), (*i[k], h1)], topo)


# ---------- as vilas (as medidas são as do desenho da vila de Truce, seis por pixel do mapa, a partir de 288, 176)
def arco(meio=False):
    if meio:
        plat([(302, 536), (330, 560), (440, 560), (468, 542), (545, 520), (588, 512), (614, 486), (608, 448), (586, 432), (462, 428), (380, 436), (342, 462), (312, 500)], G0 + 1.4, 3)
    else:
        plat([(290, 606), (290, 716), (320, 740), (404, 745), (430, 718), (430, 592), (468, 556), (545, 520), (588, 512), (614, 486), (608, 448), (586, 432), (462, 428), (380, 436), (342, 478), (340, 520), (312, 536)], G0 + 1.4, 3)
    for c in ((412, 428, 66, 22, 34, 28, 12, "azul"), (370, 460, 54, 22, 34, 30, 12, "azul"), (481, 402, 34, 90, 38, 28, 20, "azul"), (523, 396, 34, 90, 38, 28, 20, "azul"), (565, 403, 36, 90, 38, 28, 20, "azul"),
              (518, 460, 80, -18, 32, 26, 11, "verde"), (441, 494, 80, -38, 36, 32, 13, "azul")):
        casa(*c, G0 + 1.4)
    if not meio:
        for c in ((374, 556, 92, 32, 44, 28, 14, "azul"), (342, 594, 84, 0, 38, 26, 13, "azul"), (382, 627, 58, 0, 30, 28, 10, "verde"), (324, 650, 40, 90, 40, 24, 16, "azul"), (366, 680, 74, 0, 30, 24, 10, "verde")):
            casa(*c, G0 + 1.4)


def duas():
    plat([(774, 452), (774, 482), (796, 500), (850, 504), (868, 520), (868, 552), (886, 564), (944, 564), (958, 548), (958, 478), (938, 452), (850, 418), (804, 424)], G0 + 1.4, 3)
    for c in ((816, 424, 58, -38, 34, 32, 13, "verde"), (858, 440, 56, -38, 30, 32, 12, "verde"), (913, 466, 84, 0, 38, 42, 14, "verde")):
        casa(*c, G0 + 1.4)
    casa(910, 502, 36, 90, 34, 24, 14, "verde", G0 + 1.4, False)


def sozinha():
    """A casa de um morador só (ano 600): patamar oval e telhado de quatro águas. Meio do patamar: (600, 612)."""
    plat([(600 + 80 * math.cos(i * math.pi / 9), 612 + 34 * math.sin(i * math.pi / 9)) for i in range(18)], G0 + 1.4, 3)
    casa(590, 566, 84, 4, 42, 32, 17, "verde", G0 + 1.4)
    casa(634, 582, 40, 90, 34, 28, 13, "verde", G0 + 1.4)


def fosso():
    """O chão escuro no meio do pinhal."""
    GR[0] = "chao"
    h = G0 + .3
    for y in range(T.p["fosso"].shape[0]):
        l = np.flatnonzero(np.diff(np.pad(T.p["fosso"][y].astype(int), 1)))
        for a, b in zip(l[::2], l[1::2]):
            if perto(a, y, 260) or perto(b, y, 260):
                solido("negro", [(u, v, G0 - 1) for u, v in ((a, y + h), (b, y + h), (b, y + 1.02 + h), (a, y + 1.02 + h))], [(u, v, h) for u, v in ((a, y + h), (b, y + h), (b, y + 1.02 + h), (a, y + 1.02 + h))])
    GR[0] = "obj"


def porto(cais=None):
    plat([(724, 722), (726, 776), (780, 806), (850, 812), (926, 812), (928, 762), (896, 735), (850, 702), (770, 692)], G0 + 3.9, 0)
    for c in ((768, 692, 32, 90, 42, 32, 24, "verde"), (824, 706, 54, -36, 34, 24, 14, "azul"), (862, 722, 54, 30, 32, 24, 12, "azul"), (787, 754, 88, 22, 36, 24, 12, "verde"), (887, 768, 72, 0, 36, 32, 10, "azul")):
        casa(*c, G0 + 3.9)
    b = 7.6
    # Truce: o jogo anda por trás destas casas (a camada de cima do original cobre o personagem); mais alto e mais ao sul na mesma medida,
    # o desenho não sai do lugar na tela e as casas passam a ficar na frente de quem anda na fileira de baixo.
    sul = 8 if cais == "truce" and ANO == "1000" else 0
    plat([(486, 902), (486, 966), (550, 1006), (600, 1034), (640, 1034), (740, 1011), (820, 970), (850, 943), (902, 932), (926, 892), (926, 850), (780, 834), (700, 828), (612, 862), (545, 876), (505, 884)], b, -1)
    escada(784, 832, 812, 852, G0 + 3.8, b + .12, 5)
    escada(844, 922, 818, 856, G0 + 3.8, b + .12, 5)
    caixa("pedra", reto, 831.5 / 6, 844.5 / 6, 806 / 6 + 8, 866 / 6 + 8, -1, G0 + 3.7)
    for c in ((658, 850, 40, 90, 46, 24, 18, "azul"), (728, 844, 92, 25, 38, 24, 12, "azul"), (820, 876, 74, 0, 28, 22, 9, "azul"), (878, 868, 34, 90, 42, 24, 18, "azul"), (531, 887, 64, 35, 36, 26, 13, "verde"),
              (555, 916, 50, 90, 40, 26, 14, "verde"), (683, 892, 76, 0, 30, 24, 10, "azul"), (768, 907, 94, -42, 38, 26, 12, "azul"), (630, 918, 66, 90, 42, 24, 15, "azul"), (696, 942, 74, 0, 32, 26, 10, "azul")):
        casa(*c, b + sul, pe=0 if sul else 3)
    plat([(640, 1008), (740, 986), (816, 948), (816, 954), (740, 994), (640, 1016)], b + .7, 7, mureta=False)
    torre(573, 1086, 22, 70, 42, "azul", .9 if cais else 4.2)
    if not cais:
        return
    GR[0] = "chao"
    pf = 3.2

    def deck(x0, x1, y0, y1, h=pf, deitado=True):
        x0, x1, y0, y1 = (q / 6 for q in (x0, x1, y0, y1))
        a, fim, k = (x0, x1, 0) if deitado else (y0, y1, 0)
        while a < fim - .1:
            e = min(a + 1.15, fim)
            m, z = "mad" if (k * 7) % 5 else "fibra", .05 * math.sin(k * 2.4)
            if deitado:
                caixa(m, reto, a + .04, e - .04, y0 + h, y1 + h, h - .5, h + z)
            else:
                caixa(m, reto, x0, x1, a + h + .04, e + h - .04, h - .5, h + z)
            a += 1.15
            k += 1
        caixa("mad2", reto, x0, x1, y1 + h - .1, y1 + h + .3, h - 1.1, h + .05)

    def estacas(xs, ys):
        for x in xs:
            for y in ys:
                solido("mad2", [(*q, -1.5) for q in anel(x / 6, y / 6 + pf, .6, 12)], [(*q, pf + 1.5) for q in anel(x / 6, y / 6 + pf, .52, 12)])
    for k in range(5):
        caixa("piso", reto, (902 + k * 13) / 6, (916 + k * 13) / 6, 864 / 6 + pf, 914 / 6 + pf, -1, 7.4 - (7.4 - pf) * (k + .6) / 5)
    fim = 1362 if cais == "truce" else 1250
    deck(960, fim, 866, 910)
    estacas(range(984, fim - 4, 72), (868, 908))
    if cais == "truce":
        deck(1226, 1362, 822, 868)
        estacas((1230, 1294, 1356), (826,))
        GR[0] = "obj"
        casa(1272, 802, 50, 0, 32, 28, 10, "verde", pf, False)
        torre(1312, 858, 27, 46, 32, "verde", pf, 4, .5)
    else:                                             # Porre: os cais de baixo, com a escada larga da muralha
        escada(566, 764, 1000, 1086, b - .6, pf, 8)
        deck(516, 582, 1086, 1316, deitado=False)
        deck(660, 726, 1086, 1330, deitado=False)
        deck(726, 1018, 1142, 1196)
        estacas((520, 578), (1130, 1200, 1270, 1312))
        estacas((664, 722), (1130, 1230, 1280, 1326))
        estacas((800, 872, 944, 1014), (1146, 1194))
        GR[0] = "obj"
        casa(498, 1216, 46, 90, 34, 30, 14, "verde", pf, False)
    GR[0] = "obj"


def ponte(x0, x1, y0, y1, hp=5.3):
    GR[0] = "chao"
    y, k = y0, 0
    while y < y1:
        caixa("mad" if (k * 3) % 4 else "fibra", reto, x0, x1, y + hp + .05, y + hp + 1.5, hp - .45, hp + .05 * math.sin(k * 2.1))
        y += 1.6
        k += 1
    for x in (x0 - .2, x1 + .2):
        caixa("mad2", reto, x - .45, x + .45, y0 + hp, y1 + hp, hp - .9, hp + .55)
        y = y0
        while y < y1 + 1:
            caixa("mad2", reto, x - .65, x + .65, y + hp - .65, y + hp + .65, -2, hp + 1.7)
            y += 8
    GR[0] = "obj"


def poco():
    cx, cd = 578 / 6, 713 / 6 + G0 + 1
    rosca(cx, cd, 4.4, 6.2, G0 - 1, G0 + 1.9)
    solido("agua", [(*q, G0 - 1) for q in anel(cx, cd, 4.6)], [(*q, G0 + .6) for q in anel(cx, cd, 4.6)])
    rosca(cx, cd, .9, 2.3, G0, G0 + 1.5)
    solido("pedra", [(*q, G0) for q in anel(cx, cd, .9, 12)], [(*q, G0 + 3) for q in anel(cx, cd, .6, 12)])


def tanque():
    """O tanque redondo de Choras: anel de pedra com degraus, água no meio e uma bica."""
    cx, cd = 952, 378 + G0
    GR[0] = "chao"
    solido("piso", [(*q, G0 - 2) for q in anel(cx, cd, 15, 40)], [(*q, G0 + .5) for q in anel(cx, cd, 15, 40)])
    solido("piso", [(*q, G0) for q in anel(cx, cd, 12.6, 40)], [(*q, G0 + 1.0) for q in anel(cx, cd, 12.6, 40)])
    for k in range(4):
        caixa("piso", reto, cx - 4.4, cx + 4.4, cd + 11 + k * 1.3, cd + 12.6 + k * 1.3, G0 - 1, G0 + 1.1 - .25 * k)
    GR[0] = "obj"
    rosca(cx, cd, 7.6, 9.2, G0 + .9, G0 + 2.5, 36)
    solido("agua", [(*q, G0) for q in anel(cx, cd, 7.8, 36)], [(*q, G0 + 1.7) for q in anel(cx, cd, 7.8, 36)])
    caixa("pedra", reto, cx - 2.2, cx + 2.2, cd - 9.6, cd - 7.2, G0 + 1, G0 + 5.2)
    caixa("piso", reto, cx - 2.7, cx + 2.7, cd - 10, cd - 6.9, G0 + 5.2, G0 + 5.9)
    caixa("lage", reto, cx - .7, cx + .7, cd - 7.3, cd - 5.4, G0 + 3.2, G0 + 3.9)
    for k in range(12):
        a = 2 * math.pi * (k + .5) / 12
        if abs(math.cos(a)) * 14 < 5 and math.sin(a) > 0:
            continue
        x, y = cx + 14 * math.cos(a), cd + 14 * math.sin(a)
        solido("pedra", [(*q, G0) for q in anel(x, y, .7, 8)], [(*q, G0 + 2.4) for q in anel(x, y, .55, 8)])


def disco():
    """A casa sozinha em cima de dois degraus redondos (a da Lucca e as iguais a ela). Meio do pátio: 342, 422."""
    cx, cd = 342.5, 423 + G0 + 1
    GR[0] = "chao"
    solido("pedra", [(*q, G0 - 2) for q in anel(cx, cd, 13.4, 36, 0, .62)], [(*q, G0 + 1.2) for q in anel(cx, cd, 13.4, 36, 0, .62)], "piso")
    solido("pedra", [(*q, G0) for q in anel(cx, cd - .5, 11.6, 36, 0, .58)], [(*q, G0 + 2.4) for q in anel(cx, cd - .5, 11.6, 36, 0, .58)], "piso")
    for k in range(3):
        caixa("piso", reto, cx - 2.4, cx + 2.4, cd + 5.6 + k * 1.1, cd + 7.2 + k * 1.1, G0 - 1, G0 + 2.3 - .7 * k)
    GR[0] = "obj"
    b = G0 + 2.4
    casa((cx + .5) * 6, 410.6 * 6, 88, 0, 46, 28, 20, "verde", b)
    casa((cx + 3.2) * 6, 409 * 6, 50, 90, 38, 32, 24, "verde", b, False)
    torre((cx - 8.6) * 6, 421.4 * 6, 15, 34, 4, "piso", b, 14)


def feira():
    g0 = G0

    def tenda(x, y, c):
        x, cd, n = x / 6, (y + 12) / 6 + g0, 12

        def w(R, h):
            return [(*q, h) for q in anel(x, cd, R, n)]

        def cl(R, h, k):
            return x + R * math.cos(2 * math.pi * k / n), cd + R * math.sin(2 * math.pi * k / n), h
        solido("t_" + c, w(2.35, g0 - .5), w(2.45, g0 + 2.2))
        solido("t_" + c, w(3.0, g0 + 1.9), w(3.0, g0 + 2.25))
        solido("t_" + c, w(3.0, g0 + 2.25), w(1.3, g0 + 3.75))
        solido("t_" + c, w(1.3, g0 + 3.75), w(.1, g0 + 5.3))
        solido("piso", w(.14, g0 + 5.2), w(.14, g0 + 6.0))
        for k in range(0, n, 2):
            face("parede", [cl(2.47, g0 + .1, k + .35), cl(2.47, g0 + .1, k + .65), cl(2.5, g0 + 2, k + .65), cl(2.5, g0 + 2, k + .35)][::-1])
    for x, y, c in ((797, 137, "rosa"), (760, 150, "laranja"), (778, 160, "rosa"), (850, 160, "verde"), (875, 143, "azul"), (881, 173, "azul"), (768, 213, "azul"), (742, 234, "azul"), (774, 244, "verde"), (869, 227, "rosa"),
                    (838, 250, "rosa"), (893, 250, "laranja"), (868, 265, "laranja")):
        tenda(x, y, c)
    el = [(819 / 6 + 16.2 * math.cos(t), 210 / 6 + 13 * math.sin(t)) for t in np.linspace(0, 2 * math.pi, 57)]
    for (xa, ya), (xb, yb) in zip(el, el[1:]):
        if 131.5 < (xa + xb) / 2 < 140.5 and ya > 36:
            continue
        a, b = (xa, ya + g0), (xb, yb + g0)
        n = math.dist(a, b)
        gg = giro((a[0] + b[0]) / 2, (a[1] + b[1]) / 2, math.degrees(math.atan2(b[1] - a[1], b[0] - a[0])))
        for h in (.8, 2.0):
            caixa("mad", gg, -n / 2, n / 2, -.18, .18, g0 + h, g0 + h + .55)
        caixa("mad2", gg, -n / 2 - .35, -n / 2 + .35, -.35, .35, g0 - 1, g0 + 3.1)
    for x, y in ((802, 222), (843, 222), (820, 196), (800, 190), (840, 196)):
        caixa("mad", reto, x / 6 - 1.3, x / 6 + 1.3, y / 6 + g0 - .5, y / 6 + g0 + .5, g0 + .55, g0 + .9)
        for s in (-.9, .9):
            caixa("mad2", reto, x / 6 + s - .2, x / 6 + s + .2, y / 6 + g0 - .4, y / 6 + g0 + .4, g0 - .5, g0 + .6)


def muralha(pts, h0, h1, m, topo, grossa=1.1, fecha=True):
    """Muro com ameias pelos pontos (x, fundo)."""
    for i in range(len(pts) - (not fecha)):
        a, b = np.array(pts[i], float), np.array(pts[(i + 1) % len(pts)], float)
        v, n = b - a, math.dist(a, b)
        g = giro(*((a + b) / 2), math.degrees(math.atan2(v[1], v[0])))
        caixa(m, g, -n / 2 - .4, n / 2 + .4, -grossa, grossa, h0, h1)
        caixa(topo, g, -n / 2 - .5, n / 2 + .5, -grossa - .25, grossa + .25, h1 - .1, h1 + .25)
        k = max(2, int(n / 1.7))
        for j in range(k):
            u = -n / 2 + (j + .5) * n / k
            for s in (-1, 1):
                caixa(topo, g, u - .45, u + .45, s * (grossa - .05) - .28, s * (grossa - .05) + .28, h1 + .2, h1 + 1.05)


def bandeira(x, d, h):
    caixa("mad2", reto, x - .1, x + .1, d - .1, d + .1, h - .5, h + 2.2)
    face("pano", [(x, d + .05, h + 2.1), (x, d + .05, h + 1.1), (x + 2.6, d + .35, h + 1.35), (x + 2.6, d + .35, h + 1.9)])


def torreao(x, y, r, h0, h1, ponta, b, pano=False):
    """Torreão fino de telhado em agulha; y: onde o pé aparece no mapa; alturas contadas do alto do morro."""
    d = y + b
    w = lambda R, h, f=.5: [(*q, b + h) for q in anel(x, d, R, 8, f)]
    solido("real", w(r, h0), w(r, h1 - 1.3))
    solido("real", w(r, h1 - 1.3), w(r + .55, h1 - .7))
    solido("piso", w(r + .55, h1 - .7), w(r + .55, h1))
    solido("agulha", w(r + .6, h1), w(r * .55, h1 + ponta * .5))      # (a agulha afina em dois tempos)
    solido("agulha", w(r * .55, h1 + ponta * .5), w(.05, h1 + ponta))
    for a in (-38, 38):
        g = giro(x, d, a)
        caixa("vidro", g, -.32, .32, r * .8, r * .96 + .08, b + h1 - 4.2, b + h1 - 2.2)
    if pano:
        t = b + h1 + ponta
        caixa("mad2", reto, x - .09, x + .09, d - .09, d + .09, t - .6, t + 1.5)
        for k in range(3):
            z = [.25 * math.sin(q * 1.7) for q in (k, k + 1)]
            face("pano", [(x + k * 1.35, d, t + 1.45 + z[0]), (x + k * 1.35, d, t + .35 + z[0]), (x + (k + 1) * 1.35, d, t + .4 + z[1]), (x + (k + 1) * 1.35, d, t + 1.4 + z[1])])


def pano_muro(a, c, h0, h1, b, fr, grossa=.9):
    """Um lanço de muro entre dois pés (x, y no mapa), com ameias e uma fila de frestas; fr: as alturas das frestas."""
    p, q = (a[0], a[1] + b), (c[0], c[1] + b)
    muralha([p, q], b + h0, b + h1, "real", "piso", grossa, False)
    n = math.dist(p, q)
    g = giro((p[0] + q[0]) / 2, (p[1] + q[1]) / 2, math.degrees(math.atan2(q[1] - p[1], q[0] - p[0])))
    caixa("real", g, -n / 2, n / 2, grossa, grossa + .35, b + h0, b + h0 + 1.6)
    for h in fr:
        k = max(2, int(n / 2.3))
        for j in range(k):
            u = -n / 2 + (j + .5) * n / k
            caixa("vidro", g, u - .38, u + .38, grossa - .2, grossa + .07, b + h, b + h + 2.5)


def corpo(q, h0, h1, b, andares, l=.42, a=1.8, passo=2.6):
    """Um corpo do castelo: q são os pés (esquerda, frente, direita, fundo); frestas nas duas faces que se veem."""
    p = [(x, y + b) for x, y in q]
    solido("real", [(*z, b + h0) for z in p], [(*z, b + h1) for z in p], "piso")
    for (m, n) in ((p[0], p[1]), (p[1], p[2])):
        t = math.dist(m, n)
        g = giro((m[0] + n[0]) / 2, (m[1] + n[1]) / 2, math.degrees(math.atan2(n[1] - m[1], n[0] - m[0])))
        caixa("piso", g, -t / 2 - .2, t / 2 + .2, -.3, .32, b + h1 - .55, b + h1 + .15)
        k = max(2, int((t - 1) / passo))
        for h in andares:
            for j in range(k):
                u = -t / 2 + (j + .5) * t / k
                caixa("piso", g, u - l - .22, u + l + .22, -.1, .12, b + h - .3, b + h + a + .25)
                caixa("vidro", g, u - l, u + l, -.1, .18, b + h, b + h + a)


def encolhe(q, f):
    c = np.mean(q, 0)
    return [tuple(c + (np.array(z) - c) * f) for z in q]


def telhado(baixo, cima, h0, h1, b, cor="anil"):
    solido(cor, [(x, y + b, b + h0) for x, y in baixo], [(x, y + b, b + h1) for x, y in cima])


def guardia():
    """O castelo de Guardia no alto do morro de pedra, pelas medidas do desenho do jogo: o muro em ponta com o portão no meio, o paço e a
    torre de menagem de quatro andares. Os pontos são (x, onde o pé aparece no mapa); a altura passa do que o mapa guarda (mapa_instala.py
    corta em 31,9), e só a profundidade do alto da torre fica nesse limite."""
    b = 11.5
    q = np.random.default_rng(4)
    GR[0] = "chao"
    fora = [(247, 178), (249, 189), (255, 199), (264, 205), (275, 208), (286, 208), (297, 205), (307, 198), (313, 187), (314, 174), (303, 166), (260, 167)]
    p = [(x, y + b) for x, y in fora]
    c = np.mean(p, 0)
    abre = lambda z, f: (c[0] + (z[0] - c[0]) * f, c[1] + (z[1] - c[1]) * f)
    solido("relva", [(*abre(z, 1.17), G0 - 1) for z in p], [(*z, b) for z in p], "relva")
    ang = np.linspace(-24, 204, 46)                   # os espigões de pedra que descem do morro, da direita para a esquerda pela frente
    for i, a in enumerate(ang):
        a += q.uniform(-2.5, 2.5)
        co, se = math.cos(math.radians(a)), math.sin(math.radians(a))
        r = min(((z[0] - c[0]) * (w[1] - c[1]) - (z[1] - c[1]) * (w[0] - c[0])) / (co * (w[1] - z[1]) - se * (w[0] - z[0]) + 1e-9)
                for z, w in zip(p, p[1:] + p[:1]) if (co * (z[1] - c[1]) - se * (z[0] - c[0])) * (co * (w[1] - c[1]) - se * (w[0] - c[0])) <= 0
                and co * (z[0] + w[0] - 2 * c[0]) + se * (z[1] + w[1] - 2 * c[1]) > 0)
        x, y = c[0] + co * r, c[1] + se * r
        if abs(x - 280.5) < 6.5 and se > 0:
            continue
        g = giro(x, y, a)                             # (u para fora do morro, v de lado)
        l, f = q.uniform(1.5, 2.7), q.uniform(4, 6.5) + (3.5 if i % 3 == 0 else 0)
        m = "espigao" if i % 3 else "espigao2"
        for u0, u1, h0, h1, l0, l1 in ((-1.8, f * .4, b + q.uniform(.1, 1.1), b - q.uniform(.6, 1.6), .42, .34), (f * .4, f, b - 2.0, G0 + .3, .36, .2)):
            solido(m, [(*g(u0, -l), G0 - 1), (*g(u1 + .8, -l * .9), G0 - 1), (*g(u1 + .8, l * .9), G0 - 1), (*g(u0, l), G0 - 1)],
                   [(*g(u0, -l * l0), h0), (*g(u1, -l * l1), h1), (*g(u1, l * l1), h1), (*g(u0, l * l0), h0)])
        for k in range(2):
            u, v, t = q.uniform(f * .3, f + 1.5), q.choice((-1, 1)) * l * q.uniform(.9, 1.3), q.uniform(.5, 1.1)
            z = g(u, v)
            solido("espigao", [(*w, G0 - 1) for w in anel(*z, t * 1.3, 6, q.uniform(0, 1))], [(*w, G0 + t * 1.5) for w in anel(*z, t * .6, 6, q.uniform(0, 1))])
    for lanco in ([(264.5, 190), (265.2, 199.5), (268, 202), (276.6, 202)], [(284.4, 202), (294, 202), (299.3, 198.5), (300.5, 190)]):
        for j, (m, n) in enumerate(zip(lanco, lanco[1:])):      # a mureta do jardim de fora
            t = math.dist(m, n)
            g = giro((m[0] + n[0]) / 2, (m[1] + n[1]) / 2 + b, math.degrees(math.atan2(n[1] - m[1], n[0] - m[0])))
            caixa("real", g, -t / 2 - .3, t / 2 + .3, -.42, .42, b - 1, b + 1.1)
            caixa("piso", g, -t / 2 - .4, t / 2 + .4, -.55, .55, b + 1 + .07 * j, b + 1.35 + .09 * j)
    y0, ya, y1 = 197.5 + b, 206.5 + b, 221.5 + G0     # a escadaria: quase plana até a beira do morro, depois desce até a estrada
    desce = lambda d: b + .75 - .5 * min(1, (d - y0) / (ya - y0)) - max(0, d - ya) / (y1 - ya) * (b + .1 - G0)
    d = np.concatenate([np.linspace(y0 - 1, ya, 9), np.linspace(ya, y1, 11)[1:]])
    for d0, d1 in zip(d, d[1:]):
        caixa("piso", reto, 277.5, 283.5, d0, d1, G0 - 1, desce(d0))
        caixa("real", reto, 277.5, 283.5, d1 - .22, d1 + .03, G0 - 1, desce(d0) + .04)
    d = np.linspace(y0 - 1, y1 - .6, 8)
    for k, (d0, d1) in enumerate(zip(d, d[1:])):
        for s in (277, 284):
            h = desce(d0) + 1.1
            caixa("real", reto, s - .55, s + .55, d0, d1, G0 - 1, h)
            caixa("piso", reto, s - .72, s + .72, d0 - .1, d1 + .1, h - .05, h + .3)
    for k, (x, y) in enumerate((x, y) for y in range(7) for x in range(-6, 7)):      # o calçamento em leque ao pé dela
        x, z = (x + .5 * (y % 2)) * 1.35 + q.uniform(-.2, .2), y * 1.3 + q.uniform(-.2, .2)
        if math.hypot(x, z * .95) > 8.4 - q.uniform(0, 1.4) or abs(x) > 3.5 + z * 1.6:
            continue
        g, t, h = q.uniform(0, 1), q.uniform(.56, .68), G0 + q.uniform(.16, .34)
        solido("piso" if k % 3 else "real", [(*w, G0 - .6) for w in anel(280.5 + x, y1 + z, t, 7, g)], [(*w, h) for w in anel(280.5 + x, y1 + z, t * .84, 7, g)])
    GR[0] = "obj"
    O, NO, FE, FD, L, NE = (252.5, 187), (261.5, 176), (270.5, 197), (289, 197), (307, 180), (296, 175)
    pano_muro(O, FE, -1, 8, b, (3.6,))
    pano_muro(FD, L, -1, 8, b, (3.6,))
    pano_muro(NO, O, -1, 8, b, ())
    pano_muro(L, NE, -1, 7.5, b, ())
    pano_muro(NE, NO, -1, 7.5, b, ())
    pano_muro(FE, FD, -1, 8.4, b, ())
    for s in (275.3, 285.7):                          # o portão entre dois pilares, com o brasão
        caixa("real", reto, s - .9, s + .9, 197.6 + b, 199 + b, b - 1, b + 7.6)
        caixa("vidro", reto, s - .3, s + .3, 198.8 + b, 199.1 + b, b + 3, b + 5.6)
    a = [(277.9 + 0, 0), (283.1, 0), (283.1, 3.6), (282.2, 5), (280.5, 5.7), (278.8, 5), (277.9, 3.6)]
    face("piso", [(x + (x - 280.5) * .22, 198.05 + b, b + h * 1.1) for x, h in a])
    face("vidro", [(x, 198.15 + b, b + h) for x, h in a])
    caixa("anil", reto, 279.4, 281.6, 197.8 + b, 198.3 + b, b + 6.9, b + 8)
    for z, h, pa in ((O, 13, True), (NO, 11, False), (FE, 11, False), (FD, 11, False), (L, 12, True), (NE, 9, False)):
        torreao(*z, 2.25, -2, h, 8.5, b, pa)
    paco = [(264.5, 177), (279.5, 184), (297, 176.5), (282, 169.5)]
    corpo(paco, -1, 7.6, b, (2.6,), .5, 2.3, 3.0)
    menagem = [(264.8, 174.6), (274, 178.8), (286.4, 173), (277.2, 168.8)]
    telhado(encolhe(paco, 1.03), [(266, 174.6), (274.3, 178.4), (290, 172.2), (280, 169)], 7.7, 10.6, b)
    corpo(menagem, 7, 26.6, b, (12.2, 17, 21.8), .4, 1.9, 2.5)
    telhado(encolhe(menagem, 1.08), encolhe(menagem, .55), 26.7, 30, b)
    alto = encolhe(menagem, .56)
    corpo(alto, 26, 33, b, (30.6,), .4, 1.3, 2.6)
    telhado(encolhe(alto, 1.12), encolhe(alto, .2), 33.1, 37.2, b)
    torreao(279, 184.2, 2.0, -1, 10, 8.5, b)
    torreao(274.2, 178.9, 1.75, 7, 27.2, 9, b)
    torreao(285.8, 173.4, 1.75, 7, 26.2, 9, b, True)
    torreao(277.9, 174.3, 1.7, 26, 34.6, 8.6, b, True)


def magus():
    """O castelo do Magus (ano 600): portão com duas agulhas, salão de empena, muro dos fundos e o canto direito desmoronado."""
    b = G0 + .3
    p = lambda *q: [(x, y + b) for x, y in q]                # (pontos dados pelo pé do muro no mapa)
    muralha(p((1221, 671), (1231, 665), (1248.4, 665), (1259, 671)), b - 2, b + 9.5, "velha", "velha", 1.0, False)
    muralha(p((1221, 671), (1221.4, 682)), b - 2, b + 7.5, "velha", "velha", 1.0, False)
    muralha(p((1221.4, 682.4), (1230.3, 685.2)), b - 2, b + 8, "velha", "velha", 1.1, False)
    muralha(p((1230.3, 685.4), (1248.6, 685.4)), b - 2, b + 8.6, "velha", "velha", 1.3, False)
    for x, y, r, hw, hr in ((1231, 666.5, 1.9, 12.6, 5.5), (1248.4, 666.5, 1.9, 12.4, 5.5), (1220.9, 673, 2.2, 12.4, 6.4), (1259, 673, 2.2, 12.6, 8.4), (1221.4, 684.2, 2.2, 10.6, 8.6), (1230.3, 687, 2.0, 10.8, 8.2), (1248.6, 687, 2.0, 10.8, 8.2)):
        torre(x * 6, y * 6, r * 6, hw * 6, hr * 6, "ceu", b, 14, 0, "velha", "velha")
    d = 685.4 + b + 1.3
    for k, (l, a) in enumerate(((2.9, 5.6), (2.1, 4.6))):       # o portão
        solido("velha" if not k else "negro", [(1239.6 + l * math.cos(q), d, b + a * math.sin(q)) for q in np.linspace(0, math.pi, 13)], [(1239.6 + l * math.cos(q), d + .5 + .15 * k, b + a * math.sin(q)) for q in np.linspace(0, math.pi, 13)])
    casa(1235.2 * 6, 652.3 * 6, 46, 90, 72, 60, 38, "ceu", b, False, "velha")
    casa(1245 * 6, 659.6 * 6, 30, 90, 34, 54, 26, "ceu", b, False, "velha")
    muralha(p((1250.4, 685), (1253.6, 682.8)), b - 2, b + 5.6, "velha", "velha", 1.0, False)
    muralha(p((1253.6, 682.8), (1256.4, 680.6)), b - 2, b + 2.8, "velha", "velha", 1.0, False)
    muralha(p((1259.6, 673.5), (1260.6, 677)), b - 2, b + 4.2, "velha", "velha", 1.0, False)
    q = np.random.default_rng(7)
    for _ in range(38):                                      # o entulho do canto caído
        e, l = q.uniform(0, 1), q.uniform(.35, 1.0)
        x, y = 1253 + 8 * e + q.normal() * 1.1, 683 - 6.5 * e + q.normal() * 1.3
        caixa("velha", giro(x, y + b, q.uniform(0, 90)), -l, l, -l * .7, l * .7, b - .8, b + l * q.uniform(.7, 1.5))
    for _ in range(26):
        x, y = q.uniform(1223, 1258), q.uniform(674, 682)
        solido("hera", [(*k, b - .6) for k in anel(x, y + b, q.uniform(.8, 1.8), 7)], [(*k, b + q.uniform(.5, 1.1)) for k in anel(x, y + b, .5, 7)])


def medina():
    """O castelo em ruínas de Medina: quatro muros, torres nos cantos, o salão no meio e hera por cima."""
    b, cx = G0 + .3, 1240.0
    d0, d1 = 661 + b, 685 + b
    muro = [(1221, d1), (1260, d1), (1260, d0), (1221, d0)]
    muralha(muro, b - 2, b + 6.2, "velha", "velha")
    for x, d in muro:
        torre(x * 6, (d - b + 3) * 6, 17, 58, 34, "ceu", b, 14, 0, "velha", "velha")
    for x in (1234.5, 1246):
        torre(x * 6, (d1 - b + 2.6) * 6, 13, 50, 8, "velha", b, 12, 0, "velha", "velha")
    caixa("vidro", reto, cx - 2.2, cx + 2.2, d1 + .9, d1 + 1.3, b, b + 4)
    casa(cx * 6, 652.5 * 6, 150, 90, 100, 60, 34, "ceu", b, False, "velha")
    casa((cx - 11) * 6, 664 * 6, 62, 90, 46, 34, 20, "ceu", b, False, "velha")
    casa((cx + 11) * 6, 664 * 6, 62, 90, 46, 34, 20, "ceu", b, False, "velha")
    q = np.random.default_rng(3)
    for _ in range(46):
        x, d = q.uniform(1222, 1259), q.uniform(d1 - 7, d1 + .6)
        h = b + (6.3 if d > d1 - 1 else .2)
        solido("hera", [(*p, h - 1) for p in anel(x, d, q.uniform(.8, 1.7), 7)], [(*p, h + q.uniform(.4, 1.0)) for p in anel(x, d, .5, 7)])


def piramide():
    x, d, b = 1000, 250.5 + G0, G0 + .4
    GR[0] = "chao"
    solido("lage", [(x + u * 8.6, d + v * 6.4, G0 - 1) for u, v in ((-1, 0), (0, 1), (1, 0), (0, -1))], [(x + u * 8.2, d + v * 6.0, b) for u, v in ((-1, 0), (0, 1), (1, 0), (0, -1))])
    GR[0] = "obj"
    p = [(x + u * 6.8, d + v * 4.9) for u, v in ((-1, 0), (0, 1), (1, 0), (0, -1))]
    solido("cristal", [(*q, b) for q in p], [(x + (q[0] - x) * .02, d + (q[1] - d) * .02, b + 7.4) for q in p])


def lapide():
    x, d = 1031.5, 731.5 + G0
    GR[0] = "chao"
    solido("barro", [(*q, G0 - 1) for q in anel(x, d, 6.2, 20, 0, .6)], [(*q, G0 + .7) for q in anel(x, d, 5.4, 20, 0, .6)], "piso")
    GR[0] = "obj"
    p = [(-3, 0), (3, 0), (3, 4), (2.4, 5.4), (1.2, 6.2), (-1.2, 6.2), (-2.4, 5.4), (-3, 4)]
    face("lage", [(x + u, d + .8, G0 + .6 + h) for u, h in p][::-1])
    for i in range(len(p)):
        (u0, h0), (u1, h1) = p[i], p[(i + 1) % len(p)]
        face("lage", [(x + u0, d + .8, G0 + .6 + h0), (x + u1, d + .8, G0 + .6 + h1), (x + u1, d - .8, G0 + .6 + h1), (x + u0, d - .8, G0 + .6 + h0)])


def ermida():
    """A ermida da Fiona, que só existe depois que a mata volta: plataforma redonda, nave, duas alas e uma torre."""
    x, d, b = 360.0, 663 + G0, G0 + 2.2
    GR[0] = "chao"
    solido("barro", [(*q, G0 - 1) for q in anel(x, d, 16.2, 28, 0, .62)], [(*q, b) for q in anel(x, d, 15.4, 28, 0, .62)], "piso")
    GR[0] = "obj"
    casa(x * 6, (d - 1.5) * 6, 84, 90, 60, 46, 30, "ceu", b, False, "pedra")
    for u in (-1, 1):
        casa((x + u * 9) * 6, (d - 2) * 6, 56, 90, 44, 34, 20, "ceu", b, False, "pedra")
        torre((x + u * 13) * 6, (d + 3) * 6, 11, 44, 20, "ceu", b, 12, 0, "pedra", "pedra")
    torre(x * 6, (d - 6) * 6, 20, 78, 34, "ceu", b, 14, 0, "pedra", "pedra")
    caixa("vidro", reto, x - 1.3, x + 1.3, d + 5.6, d + 5.9, b, b + 3.4)


def catedral():
    """A catedral de Manolia (ano 600): pátio de pedra, nave com a empena para a frente, duas alas e três torres. Meio: 200; a frente: 271."""
    x, b = 200.0, G0 + 1.6
    d = 271 + b                                              # (a linha da frente do pátio)
    GR[0] = "chao"
    p = [(x + 15.6 * u, d - v) for u, v in ((-.62, 0), (.62, 0), (.92, 2.2), (1, 6), (1, 15), (.8, 19), (-.8, 19), (-1, 15), (-1, 6), (-.92, 2.2))]
    solido("pedra", [(*q, 3) for q in p], [(*q, b) for q in p], "piso")
    for i in range(len(p)):
        u, v = np.array(p[i]), np.array(p[(i + 1) % len(p)])
        if i == 0:
            continue                                         # (a entrada)
        n, g = np.linalg.norm(v - u), giro(*((u + v) / 2), math.degrees(math.atan2(*(v - u)[::-1])))
        caixa("pedra", g, -n / 2 - .2, n / 2 + .2, -.35, .35, b - .3, b + 1.1)
    for s in (-1, 1):
        caixa("pedra", reto, x + s * 6 - 3.7, x + s * 6 + 3.7, d - .35, d + .35, b - .3, b + 1.1)
        caixa("piso", reto, x + s * 2.3 - .5, x + s * 2.3 + .5, d - .6, d + .5, b - .3, b + 1.9)
    for k in range(3):
        caixa("piso", reto, x - 1.9, x + 1.9, d + k * .9, d + 1 + k * .9, 3, b - .5 * (k + 1))
    GR[0] = "obj"
    casa(x * 6, (d - 11 - b - 9.5) * 6, 27 * 6, 0, 54, 44, 32, "azul", b, False, "pedra")          # a nave atravessada, com as duas alas
    casa(x * 6, (d - 7.5 - b - 11.0) * 6, 11.5 * 6, 90, 52, 42, 38, "azul", b, False, "pedra")     # a nave da frente, de empena
    for s in (-1, 1):
        for v in (0, 2.9):
            caixa("pedra", reto, x + s * (4.6 + v * 3) - .55, x + s * (4.6 + v * 3) + .55, d - 6.6 + v, d - 1.2 - v * .55, b, b + 5.2 - v * .5)     # (os contrafortes)
        t = x + s * 12.6
        caixa("pedra", reto, t - 1.5, t + 1.5, d - 11.5, d - 8.5, b, b + 13)
        caixa("piso", reto, t - 1.8, t + 1.8, d - 11.8, d - 8.2, b + 12.6, b + 13.3)
        solido("piso", [(t - 1.1, d - 11.1, b + 13.3), (t + 1.1, d - 11.1, b + 13.3), (t + 1.1, d - 8.9, b + 13.3), (t - 1.1, d - 8.9, b + 13.3)], [(t + u * .1, d - 10 + v * .1, b + 17) for u, v in ((-1, -1), (1, -1), (1, 1), (-1, 1))])
    u0, u1, v0, v1 = x - 4.6, x + 4.6, d - 18.2, d - 11.2    # a torre do meio, mais alta, com o telhado entre quatro cantos
    caixa("pedra", reto, u0, u1, v0, v1, b, b + 15.5)
    caixa("piso", reto, u0 - .35, u1 + .35, v0 - .35, v1 + .35, b + 15.0, b + 15.7)
    solido("azul", [(u0 + .3, v0 + .3, b + 15.7), (u1 - .3, v0 + .3, b + 15.7), (u1 - .3, v1 - .3, b + 15.7), (u0 + .3, v1 - .3, b + 15.7)],
           [(x - 1.6, v0 + 3, b + 19.3), (x + 1.6, v0 + 3, b + 19.3), (x + 1.6, v1 - 3, b + 19.3), (x - 1.6, v1 - 3, b + 19.3)])
    for u in (u0, u1):
        for v in (v0, v1):
            caixa("pedra", reto, u - .6, u + .6, v - .6, v + .6, b + 9, b + 18.2)
    g = giro(x, (v0 + v1) / 2, 0)
    for u in (-2.3, 2.3):
        janela(g, u, 3.5, b + 11.4, "v", 1.1, 2.4)
    g = giro(x, d - 7.5, 0)
    janela(g, 0, 5.3, b, "v", 2.2, 4.2, True)
    for u in (-2.9, 2.9):
        janela(g, u, 5.3, b + 2.0, "v", 1.0, 3.0)
    janela(g, 0, 5.3, b + 6.6, "v", 1.7, 1.9)


def quebrada():
    """As duas pontas da ponte Zenan no ano 600: as tábuas acabam partidas."""
    for y0, y1, fora in ((447, 461, 1), (499, 511, -1)):
        q = random.Random(y0)
        n = int((y1 - y0) / 1.6)
        GR[0] = "chao"
        for k in range(n):
            resto = (n - 1 - k) if fora > 0 else k           # (quantas faltam para a ponta partida)
            y = y0 + k * 1.6
            pa = [(242.3, 254.8)] if resto > 2 else [(242.3, 242.3 + q.uniform(2, 5)), (254.8 - q.uniform(2, 5), 254.8)]
            for a, b in pa:
                cai = 0 if resto > 2 else .5 * (3 - resto)
                caixa("mad" if (k * 3) % 4 else "fibra", reto, a, b, y + 5.35, y + 6.8, 4.85 - cai, 5.3 - cai)
        for x in (242.1, 255.0):
            a, b = (y0, y1 - 1.5) if fora > 0 else (y0 + 1.5, y1)
            caixa("mad2", reto, x - .45, x + .45, a + 5.3, b + 5.3, 4.4, 5.85)
            for y in (a, b):
                caixa("mad2", reto, x - .65, x + .65, y + 4.65, y + 5.95, -2, 7)
        for k in range(7):                                   # (pedaços de tábua na areia)
            x, y = q.uniform(240, 257), (y1 + q.uniform(1, 6)) if fora > 0 else (y0 - q.uniform(0, 4))
            caixa("fibra", giro(x, y + 1.3, q.uniform(0, 180)), -1.8, 1.8, -.4, .4, .7, 1.5)
        GR[0] = "obj"


def copia(f, dx, dy, troca=None, *a, **k):
    LUGAR[:] = dx, dy
    TROCA.clear()
    TROCA.update(troca or {})
    f(*a, **k)
    LUGAR[:] = 0, 0
    TROCA.clear()


CHORAS = {"azul": "uva", "verde": "ferrugem"}
VX, VY = 288, 176
LISTA = ([(364, 270, arco, (VX, VY)), (924, 350, arco, (VX + 560, VY + 80, CHORAS)), (327, 845, arco, (VX - 40, VY + 592, None, True)), (432, 257, duas, (VX, VY)), (416, 817, duas, (VX - 16, VY + 560)),
          (414, 325, porto, (VX, VY, None, "truce")), (446, 885, porto, (VX + 32, VY + 560, None, "porre")), (990, 405, porto, (VX + 576, VY + 80, CHORAS)), (1182, 853, porto, (VX + 768, VY + 528)), (384, 294, poco, (VX, VY)),
          (1152, 822, poco, (VX + 768, VY + 528)), (425, 210, feira, (VX, VY)), (342, 420, disco, (0, 0)), (694, 500, disco, (352, 80)), (1174, 788, disco, (832, 368)), (952, 378, tanque, (0, 0)), (1000, 246, piramide, (0, 0)),
          (1031, 728, lapide, (0, 0)), (280, 180, guardia, (0, 0)), (1240, 668, medina, (0, 0))])
if ANO == "600":
    TRUCE6 = {"azul": "telha6", "verde": "vinho"}
    DORINO6 = {"azul": "malva", "verde": "vinho"}
    MAGUS6 = {"anil": "carmim", "azul": "carmim", "agulha": "agulha6", "ceu": "carmim", "uva": "vinho"}
    LISTA = [(364, 270, arco, (VX, VY, TRUCE6)), (414, 325, porto, (VX, VY, TRUCE6)), (280, 180, guardia, (0, 0, {"anil": "carmim", "agulha": "agulha6"})), (200, 257, catedral, (0, 0, TRUCE6)),
             (284, 542, arco, (VX - 80, VY + 272, DORINO6)), (334, 581, porto, (VX - 80, VY + 256, DORINO6)), (327, 845, arco, (VX - 40, VY + 592, TRUCE6, True)), (446, 885, porto, (VX + 32, VY + 560, TRUCE6)),
             (416, 817, duas, (VX - 16, VY + 560, TRUCE6)), (1168, 785, duas, (VX + 736, VY + 528, TRUCE6)), (1182, 853, porto, (VX + 768, VY + 528, TRUCE6)), (1137, 822, poco, (VX + 753, VY + 528)),
             (407, 657, sozinha, (307, 556, TRUCE6)), (1110, 787, sozinha, (1010, 686, TRUCE6)), (1032, 246, piramide, (32, 0)), (1240, 668, magus, (0, 0, MAGUS6))]
for x, y, f, a in LISTA:
    if perto(x, y, 110):
        copia(f, *a)
if ANO == "1000" and perto(360, 660, 110) and not T.p["deserto"][600:700, 300:400].any():
    copia(ermida, 0, 0)
if ANO == "1000" and perto(344, 360):
    ponte(338, 350.3, 336, 383)
if "fosso" in T.p and T.p["fosso"].any():
    fosso()
if perto(248, 480, 70):
    if ANO == "600" and not os.environ.get("PONTE"):                          # (PONTE=1: já consertada)
        quebrada()
    else:
        ponte(242.3, 254.8, 447, 512)


# ---------- vira malha
def objeto(nome, v, f, m, liso=False, liga=True):
    me = bpy.data.meshes.new(nome)
    me.from_pydata([(x, y * R2, z * R2) for x, y, z in v], [], f)
    me.materials.append(m)
    me.update()
    if liso:
        me.polygons.foreach_set("use_smooth", [True] * len(me.polygons))
    o = bpy.data.objects.new(nome, me)
    if liga:
        S.collection.objects.link(o)
    return o


for k, (v, f, u) in Q.items():
    if v:
        o = objeto(k[0] + "_" + k[1], v, f, MA[k[1]])
        o.data.uv_layers.new(name="UV").data.foreach_set("uv", [c for q in u for c in q])


# ---------- terra e mar
def imagem(nome, a):
    g = bpy.data.images.new(nome, a.shape[1], a.shape[0], alpha=False)
    q = np.ones(a.shape[:2] + (4,), np.float32)
    q[..., :3] = a[::-1] / 255.0
    g.pixels.foreach_set(q.ravel())
    g.pack()
    return g


def pintado(nome, a, rug, esc, forca):
    m, t, b = base(nome, rug)
    i = t.nodes.new("ShaderNodeTexImage")
    i.image, i.extension = imagem(nome, a), "EXTEND"
    t.links.new(i.outputs[0], b.inputs["Base Color"])
    bu = t.nodes.new("ShaderNodeBump")
    bu.inputs["Strength"].default_value, bu.inputs["Distance"].default_value = forca, .5
    t.links.new(ruido(t, esc), bu.inputs["Height"])
    t.links.new(bu.outputs[0], b.inputs["Normal"])
    return m


FX, FY = X0 - C.M, Y0 - C.M
FL, FA = LA + 2 * C.M, AL + 2 * C.M


def grade(nome, h, m, passo):
    """A superfície z = h(x, y do desenho), de `passo` em `passo` pixels."""
    ny, nx = h.shape
    ys, xs = np.mgrid[0:ny, 0:nx]
    x, y = xs * passo + FX + .5, ys * passo + FY + .5
    i = (ys[:-1, :-1] * nx + xs[:-1, :-1]).ravel()
    o = objeto(nome, np.stack([x, -(y + h), h], -1).reshape(-1, 3).tolist(), np.stack([i, i + nx, i + nx + 1, i + 1], -1).tolist(), m, True)
    uv = np.stack([(x - FX) / FL, 1 - (y - FY) / FA], -1).reshape(-1, 2)
    lp = np.empty(len(o.data.loops), int)
    o.data.loops.foreach_get("vertex_index", lp)
    o.data.uv_layers.new(name="UV").data.foreach_set("uv", uv[lp].ravel())
    return o


def dobra(z):
    a = np.empty((z.shape[0] * 2 - 1, z.shape[1]))
    a[::2], a[1::2] = z, (z[1:] + z[:-1]) / 2
    b = np.empty((a.shape[0], z.shape[1] * 2 - 1))
    b[:, ::2], b[:, 1::2] = a, (a[:, 1:] + a[:, :-1]) / 2
    return b


hm = T.corta(T.h, FX, FY, FL, FA)
terra, mar = T.pinta(FX, FY, FL, FA)
if hm.max() > 0:
    grade("terreno", dobra(hm), pintado("terreno", terra, .95, 1.3, .35), .5)
grade("mar", np.zeros((FA // 8 + 1, FL // 8 + 1)), pintado("mar", mar, .32, .35, .22), 8)
if T.corta(T.p["lago"], FX, FY, FL, FA).any():        # os lagos ficam um pouco abaixo da grama
    l = T.corta(T.p["lago"], FX, FY, FL, FA)
    r, n = C.N.label(C.N.binary_dilation(l, iterations=3))
    for k in range(1, n + 1):
        y, x = np.nonzero(r == k)
        z = G0 - .55
        a = [(x.min() + FX, y.min() + FY + z), (x.max() + FX, y.min() + FY + z), (x.max() + FX, y.max() + FY + z), (x.min() + FX, y.max() + FY + z)]
        objeto("lago%d" % k, [(p[0], -p[1], z) for p in a], [(3, 2, 1, 0)], mat("lago%d" % k, (64, 146, 158), (40, 108, 132), None, .12, .25))


# ---------- montanhas
def rocha():
    m, t, b = base("serra", .9)
    N, L = t.nodes.new, t.links.new
    n = ruido(t, .42, 7)
    cor = rampa(t, n, (178, 118, 78), (112, 68, 46), .3, .72)
    a = N("ShaderNodeAttribute")
    a.attribute_name = "sulco"
    cor = mistura(t, a.outputs["Fac"], cor, (*lin((82, 52, 42)), 1))
    v = N("ShaderNodeAttribute")
    v.attribute_name = "verde"
    cor = mistura(t, v.outputs["Fac"], cor, rampa(t, ruido(t, .8), (98, 138, 60), (62, 104, 50)))
    e = N("ShaderNodeAttribute")
    e.attribute_name = "neve"
    cor = mistura(t, e.outputs["Fac"], cor, (*lin((226, 212, 204)), 1))
    bu = N("ShaderNodeBump")
    bu.inputs["Strength"].default_value, bu.inputs["Distance"].default_value = .9, 1.0
    L(ruido(t, 1.5, 9), bu.inputs["Height"])
    L(bu.outputs[0], b.inputs["Normal"])
    ao = N("ShaderNodeAmbientOcclusion")
    ao.inputs["Distance"].default_value, ao.samples = 5, 8
    L(cor, ao.inputs["Color"])
    L(ao.outputs[0], b.inputs["Base Color"])
    return m


def fbm(x, y, sem, oit=4, crista=False):
    q = np.random.default_rng(sem)
    r, s, a = np.zeros_like(x), 0.0, 1.0
    for k in range(oit):
        g = q.normal(size=(64, 64))
        z = C.N.map_coordinates(g, [(y * 2 ** k + 7.3 * k) % 64, (x * 2 ** k + 3.1 * k) % 64], order=3, mode="grid-wrap") / .7
        r += a * ((1 - 2 * np.abs(np.clip(z, -1.4, 1.4)) / 1.4) if crista else z)
        s += a
        a *= .5
    return r / s


SERRA = None
GRUTAS = ((535, 669, 51), (711, 528, 52)) if ANO == "600" else ()


def montanha(xp, yp, esq, dir_, yb, sem):
    """Uma montanha dada pelo que aparece no mapa: o pico (xp, yp), os dois pés e a linha da base yb."""
    global SERRA
    SERRA = SERRA or rocha()
    P = .4
    hm = min(31.3 - G0 + 1.2, .66 * (yb - yp))        # (a altura cabe na folha: até 31,8 pixels)
    d0, b = yp + hm + G0 - 1, G0 - 1.2
    xs, ds = np.arange(esq - 2, dir_ + 2, P), np.arange(d0 - 16, yb + G0 + 3, P)
    x, d = np.meshgrid(xs, ds)
    u = np.where(x < xp, (xp - x) / (xp - esq), (x - xp) / (dir_ - xp))
    crista = 1 - np.clip(u, 0, 1) ** .88
    crista = crista + .13 * fbm(x[:1] / 9, x[:1] * 0 + sem, sem, 4) * np.clip(u * 5, 0, 1) * np.clip((1 - u) * 4, 0, 1)
    dr = d0 + (yb + G0 - 9 - d0) * np.clip(u, 0, 1) ** 1.15
    df = yb + G0 + 2 - 5 * np.clip(u, 0, 1) ** 2 + 2.2 * fbm(x[:1] / 7, x[:1] * 0 + 9, sem + 1, 3)
    t = np.where(d > dr, (d - dr) / np.maximum(df - dr, 3), (dr - d) / 9)
    cai = np.clip(1 - t, 0, 1)
    s = (x - xp) * (1 + .25 * t) / 11 + 20
    esp = fbm(s + .35 * fbm(x / 14, d / 14, sem + 6, 2), t * .45 + sem, sem + 2, 3, True)     # esporões que descem do pico
    h = hm * np.clip(crista, 0, 1.05) * (cai ** .92) * (1 + .26 * esp * np.clip(t * 3, 0, 1) * (d > dr))
    h += (.7 * fbm(x / 3.4, d / 3.4, sem + 3, 3) + 1.1 * fbm(x / 5, d / 8, sem + 7, 4, True)) * np.clip(h / 6, 0, 1)
    h = np.clip(h, 0, hm + .6)
    h[(cai <= 0) | (u >= 1)] = 0
    for gx, gy, _ in GRUTAS:                              # (o lugar da boca da caverna e do túnel)
        h[(np.abs(x - gx) < 7.5) & (d > gy + G0 - 10)] = 0
        h[(np.abs(x - gx) < 16) & (d > gy + G0 - 1)] = 0
    ny, nx = h.shape
    ys, xi = np.mgrid[0:ny - 1, 0:nx - 1]
    i = (ys * nx + xi).ravel()
    vivo = (np.maximum.reduce([h[:-1, :-1], h[1:, :-1], h[:-1, 1:], h[1:, 1:]]) > .5).ravel()
    i = i[vivo]
    o = objeto("obj_serra", np.stack([x, -d, b + h], -1).reshape(-1, 3).tolist(), np.stack([i, i + nx, i + nx + 1, i + 1], -1).tolist(), SERRA, True)
    lap = C.N.gaussian_filter(h, 2.5) - h
    at = lambda n, v: o.data.attributes.new(n, "FLOAT", "POINT").data.foreach_set("value", np.clip(v, 0, 1).astype(np.float32).ravel())
    at("sulco", lap * .55 - .12)
    at("verde", (3.4 - h + 1.8 * fbm(x / 4, d / 4, sem + 4, 3)) / 2.2)
    at("neve", (fbm(x / 5, d / 2.6, sem + 5, 4) - .78) * 2.2 * np.clip((h - 9) / 6, 0, 1))


SERRAS = [(285, 84, 233, 333, 160, 11), (222, 121, 183, 249, 167, 12), (381, 138, 342, 406, 181, 13), (895, 130, 840, 946, 209, 14), (943, 186, 899, 969, 232, 15), (686, 371, 632, 734, 452, 16), (350, 483, 298, 392, 562, 17),
          (318, 537, 273, 347, 584, 18), (414, 521, 370, 440, 568, 19), (541, 618, 498, 570, 664, 20), (254, 627, 200, 303, 704, 21), (286, 681, 247, 315, 728, 22), (1261, 68, 1208, 1310, 149, 23), (1198, 554, 1155, 1227, 601, 24),
          (1277, 563, 1223, 1326, 643, 25)]
if ANO == "600":
    SERRAS = SERRAS[:3] + [(445, 130, 398, 493, 212, 31), (381, 490, 342, 420, 533, 32), (430, 498, 379, 478, 580, 33), (286, 610, 231, 334, 691, 34), (541, 618, 498, 570, 664, 20), (717, 474, 676, 746, 530, 35),
                           (925, 131, 871, 974, 211, 14), (967, 186, 928, 997, 227, 15), (957, 515, 903, 1006, 595, 36)] + [q for q in SERRAS if q[5] in (23, 24, 25)]
for q in SERRAS:
    if perto((q[2] + q[3]) / 2, (q[1] + q[4]) / 2, 100):
        montanha(*q)


def gruta(x, y, sem, tapada):
    """A boca da caverna no pé da montanha (ano 600): um arco de rocha com o túnel escuro; x é o meio e y a soleira no mapa. Tapada: um pedregulho na entrada."""
    b, f = G0 - .6, y + G0
    na, ns = 41, 23
    a, t = np.meshgrid(np.linspace(0, math.pi, na), np.linspace(0, 1, ns))
    # do fundo do túnel à beirada da boca, e dela por fora até sumir dentro da montanha
    dentro = np.clip(t / .35, 0, 1)
    fora = np.clip((t - .35) / .65, 0, 1)
    gordo = np.sin(np.clip(fora * 1.6, 0, 1) * math.pi / 2)
    ru, rh = 4.9 + 5.6 * gordo, 7.2 + 4.4 * gordo
    d = f - 9 * (1 - dentro) - 15 * fora ** 1.5 + .8 * np.sin(np.clip(fora * 4, 0, 1) * math.pi)
    nz = .9 * fbm(a * 2.2 + sem, t * 5, sem, 4, True) * np.clip(fora * 4, .15, 1)
    X, Hh = x + np.cos(a) * (ru + nz), np.sin(a) ** .8 * (rh + nz)
    i = (np.mgrid[0:ns - 1, 0:na - 1][0] * na + np.mgrid[0:ns - 1, 0:na - 1][1]).ravel()
    o = objeto("obj_gruta", np.stack([X, -(d + .5 * nz), b + Hh], -1).reshape(-1, 3).tolist(), np.stack([i, i + 1, i + na + 1, i + na], -1).tolist(), SERRA, True)
    o.data.attributes.new("sulco", "FLOAT", "POINT").data.foreach_set("value", np.clip(1 - dentro * 1.2, 0, 1).astype(np.float32).ravel())
    o.data.attributes.new("verde", "FLOAT", "POINT").data.foreach_set("value", np.clip((1.6 - Hh) / 2 * (fora > .15), 0, 1).astype(np.float32).ravel())
    p = [(x + 5.6 * math.cos(q), f - 5, b + 8 * math.sin(q)) for q in np.linspace(0, math.pi, 15)]
    objeto("obj_breu", [(u, -v, w) for u, v, w in p], [tuple(range(15))], MA["negro"])
    q = [(x - 4.8, f - 5, G0 + .15), (x + 4.8, f - 5, G0 + .15), (x + 4.4, f - 1.2, G0 + .15), (x - 4.4, f - 1.2, G0 + .15)]
    objeto("obj_soleira", [(u, -v, w) for u, v, w in q], [(0, 1, 2, 3)], MA["negro"])
    if tapada:
        for k, (u, v, w, r) in enumerate(((0, .6, 3.6, 5.0), (-4.2, 1.6, 1.3, 2.0), (4.0, 1.8, 1.1, 1.7))):
            me = pedra(40 + k)
            me.materials.clear()
            me.materials.append(SERRA)
            o = bpy.data.objects.new("obj_tampa%d" % k, me)
            o.location, o.scale = (x + u, -(f + v) * R2, (G0 + w - .4) * R2), (r, r * .8, r * 1.05)
            S.collection.objects.link(o)


# ---------- árvores, pedras e capim: o lugar de cada um é sorteado no mapa inteiro, para os pedaços combinarem
def folha(nome, c1, c2):
    m, t, b = base(nome, .7)
    N, L = t.nodes.new, t.links.new
    i, a = N("ShaderNodeObjectInfo"), N("ShaderNodeAttribute")
    a.attribute_name = "tom"
    hs, r = N("ShaderNodeHueSaturation"), N("ShaderNodeMapRange")
    r.inputs["To Min"].default_value, r.inputs["To Max"].default_value = .80, 1.18
    L(i.outputs["Random"], r.inputs[0])
    L(r.outputs[0], hs.inputs["Value"])
    L(mistura(t, a.outputs["Fac"], (*lin(c2), 1), (*lin(c1), 1)), hs.inputs["Color"])
    L(hs.outputs[0], b.inputs["Base Color"])
    return m


FOL, PIN, GRA = folha("folhas", (96, 152, 66), (16, 62, 44)), folha("pinho", (66, 134, 74), (16, 62, 46)), folha("capim", (160, 194, 92), (86, 136, 58))


def planta_malha(nome, sem, pinho=False):
    q = np.random.default_rng(sem)
    v, f, no, tom = [], [], [], []
    if pinho:
        bl = [(0, 0, 2.0 + k * 1.45, 2.5 * (1 - k / 6.3)) for k in range(6)]
    else:
        bl = [(0, 0, 4.6, 2.7)] + [(1.9 * math.cos(a) * e, 1.9 * math.sin(a) * e / R2, 4.2 + z, q.uniform(1.35, 1.9)) for a, e, z in zip(q.uniform(0, 6.28, 2)[0] + np.arange(9) * .698, q.uniform(.8, 1.25, 9), q.uniform(-.7, 1.7, 9))]
        bl += [(q.uniform(-.8, .8), q.uniform(-.6, .6), 6.4, 1.6)]
    for x, y, z, r in bl:
        for _ in range(int((150 if pinho else 120) * r)):
            d = q.normal(size=3)
            d /= np.linalg.norm(d)
            if d[2] < -.45:
                continue
            e = np.array((1, 1 / R2 * 1.15, .82))
            if pinho:
                d[2], e = abs(d[2]) * .5, np.array((1, 1, .55))
            c = np.array((x, y, z)) + d * r * e * q.uniform(.80, 1.04)
            g = (.34 if pinho else .42) * q.uniform(.7, 1.3)
            a = np.cross(d, q.normal(size=3))
            a /= np.linalg.norm(a) + 1e-6
            b = np.cross(d, a)
            i = len(v)
            v += [c - a * g, c + b * g * .6 + d * .06, c + a * g - d * .1, c - b * g * .6 + d * .06]
            f.append((i + 3, i + 2, i + 1, i))
            w = d * .75 + np.array((x, y, (z - 4) if not pinho else 1)) * .16
            no += [w / np.linalg.norm(w)] * 4
            tom += [float(np.clip(.34 + .42 * d[2] + (z - 4.2) * .10 + q.normal() * .16, 0, 1))] * 4
        k, s = len(v), 8                              # o miolo escuro
        for a in range(5):
            for b in range(s):
                t1, t2 = math.pi * (a + .5) / 5, 2 * math.pi * b / s
                p = np.array((math.sin(t1) * math.cos(t2), math.sin(t1) * math.sin(t2), math.cos(t1)))
                v.append(np.array((x, y, z)) + p * r * .80 * np.array((1, .8, .75)))
                no.append(p)
                tom.append(.02)
        f += [(k + a * s + b, k + (a + 1) * s + b, k + (a + 1) * s + (b + 1) % s, k + a * s + (b + 1) % s) for a in range(4) for b in range(s)]
    return com_tom(nome, v, f, PIN if pinho else FOL, tom, no)


def com_tom(nome, v, f, m, tom, no):
    me = objeto(nome, [tuple(p) for p in v], f, m, True, False).data
    me.attributes.new("tom", "FLOAT", "POINT").data.foreach_set("value", tom)
    me.normals_split_custom_set_from_vertices([tuple(n) for n in no])
    return me


def tronco():
    v = []
    for h, r in ((-1, .62), (3.2, .42)):
        v += [(r * math.cos(k * math.pi / 4), r * math.sin(k * math.pi / 4) / R2, h) for k in range(8)]
    return objeto("tronco", v, [(k, (k + 1) % 8, (k + 1) % 8 + 8, k + 8) for k in range(8)], mat("casca", (112, 76, 46), (74, 48, 30)), True, False).data


def pedra(sem):
    bm = bmesh.new()
    bmesh.ops.create_icosphere(bm, subdivisions=2, radius=1)
    q = np.random.default_rng(sem)
    pl = [(d / np.linalg.norm(d), q.uniform(.62, .92)) for d in q.normal(size=(9, 3))]
    for v in bm.verts:
        for d, k in pl:
            e = float(np.dot(v.co, d))
            if e > k:
                v.co -= mathutils.Vector(d) * (e - k)
    me = bpy.data.meshes.new("pedra")
    bm.to_mesh(me)
    bm.free()
    me.materials.append(MA["barro" if sem % 3 else "barro2"])
    return me


def tufo(sem):
    q = np.random.default_rng(sem)
    v, f, tom = [], [], []
    for _ in range(16):
        a = q.uniform(0, 6.28)
        d = np.array((math.cos(a), math.sin(a), 0))
        l = np.array((-d[1], d[0], 0))
        c = d * q.uniform(0, .5)
        i, g = len(v), q.uniform(.5, 1.0)
        v += [c - l * .1, c + l * .1, c + d * .4 * g + np.array((0, 0, g))]
        f.append((i, i + 1, i + 2) if d[1] < 0 else (i + 1, i, i + 2))
        tom += [.45, .45, .95]
    return com_tom("tufo", v, f, GRA, tom, [(0, 0, 1)] * len(v))


def sorteio(mascara, raio, sem, achata=1.0, quantos=None):
    """Pontos soltos na máscara, nenhum a menos de `raio` do outro; sempre os mesmos."""
    q = np.random.default_rng(sem)
    ys, xs = np.nonzero(mascara)
    od = q.permutation(len(ys))
    p = np.stack([xs[od] + q.random(len(ys)), ys[od] + q.random(len(ys))], 1)
    if quantos:
        return p[:int(quantos * len(p))]
    cel, fica = {}, []
    for x, y in p:
        a, b = int(x / raio), int(y * achata / raio)
        if all((x - c) ** 2 + ((y - d) * achata) ** 2 >= raio * raio for i in range(a - 1, a + 2) for j in range(b - 1, b + 2) for c, d in cel.get((i, j), ())):
            cel.setdefault((a, b), []).append((x, y))
            fica.append((x, y))
    return np.array(fica)


def solto(nome, me, x, y, h, esc, rz=0.0, rx=0.0, ry=0.0):
    o = bpy.data.objects.new(nome, me)
    o.location, o.scale, o.rotation_euler = (x, -(y + h) * R2, h * R2), esc, (rx, ry, rz)
    S.collection.objects.link(o)


def sorte(nome, k, n):
    return np.random.default_rng([sum(map(ord, nome)), k]).random(n)


p = T.p
livre = np.ones(p["mar"].shape, bool)                 # onde há peça, não nasce nada
for x, y, f, a in LISTA:
    w, h = {"arco": (34, 40), "porto": (48, 50), "duas": (20, 18), "feira": (20, 17), "disco": (17, 14), "tanque": (18, 17), "poco": (9, 8), "guardia": (42, 48), "medina": (26, 24), "magus": (24, 23), "piramide": (11, 9), "lapide": (8, 8), "catedral": (18, 18), "sozinha": (16, 13)}[f.__name__]
    livre[max(0, y - h):y + h, max(0, x - w):x + w] = False
miolo_mata = C.N.distance_transform_edt(p["mata"]) >= 2.2
PINHAL = p.get("pinhal", np.zeros_like(livre))
trs = sorteio(miolo_mata & ~PINHAL, 4.15, 5, 1.12)
AR, PI, TR = [planta_malha("arv%d" % k, k) for k in range(6)], [planta_malha("pin%d" % k, 30 + k, True) for k in range(3)], tronco()
n = 0
for k, (x, y) in enumerate(trs):
    if perto(x, y, 30):
        r = sorte("mata", k, 3)
        h = T.altura(x, y + 4.3)
        e = .88 + .32 * r[0]
        for me in (AR[int(r[1] * 6)], TR):
            solto("planta_%d%s" % (k, me.name[:2]), me, x, y + 4.3, h, (e, e, e), r[2] * 6.28)
        n += 1
if PINHAL.any():
    for k, (x, y) in enumerate(sorteio(PINHAL & ~C.N.binary_dilation(p["fosso"], iterations=1), 3.5, 8, 1.12)):
        if perto(x, y, 30):
            r = sorte("pinhal", k, 2)
            h = T.altura(x, y + 3)
            for me in (PI[k % 3], TR):
                solto("planta_h%d%s" % (k, me.name[:2]), me, x, y + 3, h, (.82 + .24 * r[0],) * 3, r[1] * 6.28)
for k, (x, y) in enumerate(p["pinho"]):
    casinha = not livre[int(y) - 3, int(x)]
    if perto(x, y, 30) and not (casinha and any(f.__name__ in ("arco", "porto", "duas", "disco", "guardia") and abs(x - a) < {"arco": 30, "porto": 40, "duas": 18, "disco": 14, "guardia": 36}[f.__name__] and abs(y - b) < {"arco": 34, "porto": 34, "duas": 15, "disco": 11, "guardia": 48}[f.__name__]
                                                 for a, b, f, _ in LISTA)):
        h = T.altura(x, y)
        for me in (PI[k % 3], TR):
            solto("planta_p%d%s" % (k, me.name[:2]), me, x, y, h, (.86,) * 3)
PE = [pedra(k) for k in range(9)]
for x, y, k in GRUTAS:                                 # (GRUTA=0: a do sul ainda tapada, no começo da história)
    if perto(x, y, 60):
        gruta(x, y, k, k == 51 and os.environ.get("GRUTA") == "0")
for k, (x, y) in enumerate(sorteio(p["penha"] & (T.gr > .06), 1.3, 6)):
    if perto(x, y, 12):
        r = sorte("pedra", k, 7)
        h, e = T.altura(x, y), .8 + .65 * r[0]
        solto("pedra%d" % k, PE[int(r[1] * 9)], x, y, h - .5 * e, (e * (.8 + .3 * r[2]), e * R2 * .8, e * R2 * (.9 + .6 * r[3])), r[4] * 6.28, r[5] * .5 - .25, r[6] * .5 - .25)
for k, (x, y) in enumerate(sorteio(p["praia"], 0, 8, quantos=.016)):
    if perto(x, y, 6):
        r = sorte("seixo", k, 3)
        e = .16 + .26 * r[0]
        solto("seixo%d" % k, PE[int(r[1] * 9)], x, y, T.altura(x, y), (e, e * 1.2, e), r[2] * 6.28)
TU = [tufo(k) for k in range(4)]
chao = p["alto"] & livre & ~p["mata"] & ~p["trilha"] & ~p["lago"] & ~p["serra"]
for nome, onde, q in (("tufo", chao & ~p["deserto"], .030), ("seco", chao & p["deserto"], .004)):
    for k, (x, y) in enumerate(sorteio(onde, 0, 9, quantos=q)):
        if perto(x, y, 6):
            r = sorte(nome, k, 3)
            e = .55 + .45 * r[0]
            solto("%s%d" % (nome, k), TU[int(r[1] * 4)], x, y, T.altura(x, y), (e, e, e * .8), r[2] * 6.28)
print("arvores", n, "objetos", len(S.objects))

# ---------- luz da manhã e câmera
l = bpy.data.lights.new("sol", "SUN")
l.energy, l.color, l.angle = 4.0, (1, .91, .77), math.radians(2.5)
o = bpy.data.objects.new("sol", l)
o.rotation_euler = (math.radians(50), 0, math.radians(-62))
S.collection.objects.link(o)
w = bpy.data.worlds.new("w")
S.world = w
w.use_nodes = True
w.node_tree.nodes["Background"].inputs[0].default_value = (.62, .76, 1, 1)
w.node_tree.nodes["Background"].inputs[1].default_value = .75
c = bpy.data.cameras.new("c")
LW, LH = LA + 2 * BORDA, AL + 2 * BORDA
c.type, c.sensor_fit, c.ortho_scale, c.clip_end = "ORTHO", "HORIZONTAL", LW, 2000
o = bpy.data.objects.new("c", c)
S.collection.objects.link(o)
S.camera = o
o.rotation_euler = (math.radians(45), 0, 0)
o.location = (X0 + LA / 2, -(Y0 + AL / 2) * R2 - 300, 300)
S.render.resolution_x, S.render.resolution_y, S.render.resolution_percentage = LW * K, LH * K, 100
S.render.engine, S.cycles.max_bounces = "CYCLES", 4
S.view_settings.view_transform = "Standard"
try:
    q = bpy.context.preferences.addons["cycles"].preferences
    for tipo in ("OPTIX", "CUDA", "HIP", "ONEAPI"):
        q.compute_device_type = tipo
        q.get_devices()
        if any(d.type == tipo for d in q.devices):
            for d in q.devices:
                d.use = d.type == tipo
            S.cycles.device = "GPU"
            break
except Exception as x:
    print("sem placa:", x)
alto = [o for o in S.objects if o.name.startswith(("obj_", "planta"))]
m = bpy.data.materials.new("altura")
m.use_nodes = True
t = m.node_tree
t.nodes.clear()
g, x, k, e = (t.nodes.new("ShaderNode" + n) for n in ("NewGeometry", "SeparateXYZ", "Math", "Emission"))
t.links.new(g.outputs["Position"], x.inputs[0])
k.operation = "MULTIPLY_ADD"
k.inputs[1].default_value, k.inputs[2].default_value = 1 / (64 * R2), .1
t.links.new(x.outputs[2], k.inputs[0])
t.links.new(k.outputs[0], e.inputs[0])
t.links.new(e.outputs[0], t.nodes.new("ShaderNodeOutputMaterial").inputs[0])
os.makedirs(PASTA, exist_ok=True)
nome = os.path.join(os.path.abspath(PASTA), "%d_%d_" % (X0, Y0))
alturas = {}
for parte in ("tudo", "chao"):
    for o in alto:
        o.visible_camera = parte == "tudo"
    S.cycles.samples, S.cycles.use_denoising, S.cycles.filter_width = AM, True, 1.2
    bpy.context.view_layer.material_override = None
    S.render.image_settings.file_format, S.render.image_settings.color_mode = "PNG", "RGB"
    S.render.filepath = nome + parte + ".png"
    bpy.ops.render.render(write_still=True)
    S.cycles.samples, S.cycles.use_denoising, S.cycles.filter_width = 1, False, .01
    bpy.context.view_layer.material_override = m
    S.render.image_settings.file_format, S.render.image_settings.color_depth = "OPEN_EXR", "32"
    S.render.filepath = nome + "h.exr"
    bpy.ops.render.render(write_still=True)
    q = bpy.data.images.load(nome + "h.exr", check_existing=False)
    q.colorspace_settings.name = "Non-Color"
    z = np.empty(len(q.pixels), np.float32)
    q.pixels.foreach_get(z)
    alturas[parte] = ((z.reshape(q.size[1], q.size[0], -1)[::-1, :, 0] - .1) * 64).astype(np.float32)
    bpy.data.images.remove(q)
    os.remove(nome + "h.exr")
np.savez_compressed(nome + "alturas.npz", **alturas)
print("pronto", nome, {k: (round(float(v.min()), 1), round(float(v.max()), 1)) for k, v in alturas.items()})
