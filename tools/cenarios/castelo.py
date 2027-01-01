"""O castelo de Guardia (docs/CENARIOS_NO_BLENDER.md): peças de pedra montadas por uma planta escrita à mão.

    python castelo.py PLANTA SAIDA.exr [amostras] [x0 y0 x1 y1]
    python castelo.py PLANTA SAIDA_aberta.exr amostras porta        só o vão da porta de madeira, com ela aberta

Tudo está em pixels do mapa. O chão é todo plano (H = 0): parede em pé com o pé na linha D que o mapa mostra, escada em
dentes de serra. Visto pela câmera do motor é igual ao mapa; quem cobre quem vem do jogo (instala.py).
"""
import math
import os
import random
import sys

import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bpy
import comum as C
from comum import Nos, R2

K = 4
RND = random.Random(7)


# ---- materiais
def pedra(nome, a, b, aspero=.85, grao=.16, forca=.5, musgo=None):
    """Pedra talhada: cada bloco tem o seu tom (atributo 'tom')."""
    n = Nos(nome)
    o = n.objeto()
    t = n("ShaderNodeAttribute", prop={"attribute_name": "tom"}).outputs["Fac"]
    f = n.ruido(grao, 7, o, .66)
    cor = n.mistura(n.rampa(f, (.3, (0, 0, 0)), (.72, (1, 1, 1))), a, b)
    if musgo:
        cor = n.mistura(n.rampa(n.ruido(.045, 4, o), (.44, (0, 0, 0)), (.62, (1, 1, 1))), cor, musgo)
    cor = n.mistura(1.0, cor, n.rampa(t, (0, (.55, .55, .56)), (1, (1.25, 1.22, 1.16))), "MULTIPLY")
    return n.fim(cor, aspero, n.ruido(.5, 8, o, .7), forca, 1.2)


def chao_laje(nome, a, b):
    n = Nos(nome)
    v = n("ShaderNodeVectorMath", liga={0: n.mundo()}, prop={"operation": "MULTIPLY"})
    v.inputs[1].default_value = (1, 1 / R2, 1)
    q = n("ShaderNodeTexBrick", liga={"Vector": v.outputs[0]}, prop={"offset": 0.0}, Scale=1.0, Mortar_Size=.55, Mortar_Smooth=.6,
          Brick_Width=16.0, Row_Height=16.0, Bias=0.0, Color1=(.62, .62, .62), Color2=(1.2, 1.2, 1.2), Mortar=(.2, .19, .19))
    f = n.ruido(.11, 8, n.mundo(), .68)
    cor = n.mistura(n.rampa(f, (.32, (0, 0, 0)), (.7, (1, 1, 1))), a, b)
    cor = n.mistura(1.0, cor, q.outputs["Color"], "MULTIPLY")
    alt = n("ShaderNodeMath", liga={0: q.outputs["Fac"], 1: -1.0}, prop={"operation": "MULTIPLY"}).outputs[0]
    alt = n("ShaderNodeMath", liga={0: alt, 1: f}, prop={"operation": "ADD"}).outputs[0]
    return n.fim(cor, .55, alt, .55, 1.6, brilho=.35)


def chao_tijolo(nome, a, b):
    n = Nos(nome)
    v = n("ShaderNodeVectorMath", liga={0: n.mundo()}, prop={"operation": "MULTIPLY"})
    v.inputs[1].default_value = (1, 1 / R2, 1)
    q = n("ShaderNodeTexBrick", liga={"Vector": v.outputs[0]}, Scale=1.0, Mortar_Size=.5, Mortar_Smooth=.5, Brick_Width=19.0, Row_Height=8.0,
          Color1=(.7, .7, .7), Color2=(1.25, 1.25, 1.25), Mortar=(.22, .2, .2))
    f = n.ruido(.25, 6, n.mundo(), .65)
    cor = n.mistura(1.0, n.mistura(f, a, b), q.outputs["Color"], "MULTIPLY")
    alt = n("ShaderNodeMath", liga={0: f, 1: q.outputs["Fac"]}, prop={"operation": "SUBTRACT"}).outputs[0]
    return n.fim(cor, .6, alt, .6, 1.4)


def chao_pedrinha(nome, a, b):
    n = Nos(nome)
    v = n("ShaderNodeVectorMath", liga={0: n.mundo()}, prop={"operation": "MULTIPLY"})
    v.inputs[1].default_value = (1, 1 / R2, 1)
    c = n("ShaderNodeTexVoronoi", liga={"Vector": v.outputs[0]}, prop={"feature": "DISTANCE_TO_EDGE"}, Scale=.34)
    t = n("ShaderNodeTexVoronoi", liga={"Vector": v.outputs[0]}, Scale=.34)
    junta = n.rampa(c.outputs["Distance"], (.02, (.34, .32, .32)), (.12, (1, 1, 1)))
    cor = n.mistura(n("ShaderNodeSeparateColor", Color=t.outputs["Color"]).outputs[0], a, b)
    cor = n.mistura(.45, cor, n.rampa(n.ruido(.35, 6, n.mundo()), (.3, (.3, .3, .3)), (.7, (1.3, 1.3, 1.3))), "MULTIPLY")
    alt = n.rampa(c.outputs["Distance"], (0, (0, 0, 0)), (.3, (1, 1, 1)))
    return n.fim(n.mistura(1.0, cor, junta, "MULTIPLY"), .75, alt, .6, 1.4)


def liso(nome, cor, aspero=.5, metal=0.0, grao=.5, varia=.35, forca=.15):
    n = Nos(nome)
    f = n.ruido(grao, 5, n.objeto())
    c = n.mistura(varia, cor, n.rampa(f, (.3, (.35, .35, .35)), (.7, (1.3, 1.3, 1.3))), "MULTIPLY")
    return n.fim(c, aspero, f, forca, .6, Metallic=metal)


def madeira(nome, a, b):
    n = Nos(nome)
    v = n("ShaderNodeVectorMath", liga={0: n.objeto()}, prop={"operation": "MULTIPLY"})
    v.inputs[1].default_value = (.8, .8, .07)
    f = n.ruido(1.0, 6, v.outputs[0], .7)
    t = n("ShaderNodeAttribute", prop={"attribute_name": "tom"}).outputs["Fac"]
    c = n.mistura(1.0, n.rampa(f, (.3, a), (.7, b)), n.rampa(t, (0, (.6, .6, .6)), (1, (1.25, 1.25, 1.25))), "MULTIPLY")
    return n.fim(c, .55, f, .4, .8)


def pano(nome, a, b):
    n = Nos(nome)
    f = n.ruido(.9, 5, n.objeto(), .7)
    return n.fim(n.mistura(f, a, b), .92, f, .35, .6, **{"Sheen Weight": .25})


def tapecaria(nome, a, b):
    """Pano grosso com um losango discreto no tecido."""
    n = Nos(nome)
    v = n("ShaderNodeVectorMath", liga={0: n.objeto()}, prop={"operation": "MULTIPLY"})
    v.inputs[1].default_value = (1, 1 / R2, 1 / R2)
    g = n("ShaderNodeVectorRotate", liga={"Vector": v.outputs[0]}, prop={"rotation_type": "Z_AXIS"}, Angle=math.pi / 4)
    c = n("ShaderNodeTexChecker", liga={"Vector": g.outputs[0]}, Scale=.14, Color1=(.84, .84, .84), Color2=(1.14, 1.14, 1.14))
    f = n.ruido(.9, 6, n.objeto(), .75)
    cor = n.mistura(1.0, n.mistura(n.rampa(f, (.3, (0, 0, 0)), (.7, (1, 1, 1))), a, b), c.outputs["Color"], "MULTIPLY")
    return n.fim(cor, .9, f, .5, .7, **{"Sheen Weight": .12})


def franja(nome):
    """A barra dourada do tapete, xadrez de ouro e vermelho escuro."""
    n = Nos(nome)
    v = n("ShaderNodeVectorMath", liga={0: n.mundo()}, prop={"operation": "MULTIPLY"})
    v.inputs[1].default_value = (1, 1 / R2, 0)
    c = n("ShaderNodeTexChecker", liga={"Vector": v.outputs[0]}, Scale=.5, Color1=(.80, .50, .07), Color2=(.30, .07, .03))
    return n.fim(c.outputs["Color"], .6, c.outputs["Fac"], .3, .5)


def brasa(nome, cor, forca):
    n = Nos(nome)
    e = n("ShaderNodeEmission", Color=cor, Strength=forca)
    n.t.links.new(e.outputs[0], n("ShaderNodeOutputMaterial").inputs[0])
    return n.mat


def brasao_figura(lado=512):
    """O brasão: partido de vermelho e ouro, com um dragão escuro de asas abertas. Desenho próprio."""
    from PIL import Image, ImageDraw
    w, h = lado, int(lado * 1.2)
    m = Image.new("RGB", (w, h), (150, 22, 34))
    d = ImageDraw.Draw(m)
    d.rectangle((w // 2, 0, w, h), fill=(205, 128, 30))
    d.polygon([(0, 0), (w // 2, 0), (0, h // 3)], fill=(92, 34, 120))
    e = (26, 20, 34)
    p = lambda *q: [(x * w, y * h) for x, y in q]
    d.polygon(p((.47, .36), (.30, .15), (.10, .14), (.17, .27), (.12, .44), (.21, .39), (.22, .55), (.30, .45), (.36, .58), (.45, .52)), fill=e)
    d.polygon(p((.55, .36), (.70, .15), (.90, .14), (.83, .27), (.88, .44), (.79, .39), (.78, .55), (.70, .45), (.64, .58), (.55, .52)), fill=e)
    d.polygon(p((.44, .34), (.47, .22), (.40, .17), (.47, .09), (.58, .12), (.62, .19), (.54, .21), (.57, .36), (.58, .58), (.52, .70), (.60, .78), (.66, .72), (.64, .84), (.52, .86), (.42, .74), (.47, .60)), fill=e)
    d.ellipse((.50 * w, .125 * h, .53 * w, .15 * h), fill=(240, 200, 60))
    return m


def figura(nome, pil):
    n = Nos(nome)
    a = np.asarray(pil.convert("RGBA"))[::-1].astype(np.float32) / 255
    g = bpy.data.images.new(nome, a.shape[1], a.shape[0])
    g.pixels.foreach_set(a.ravel())
    g.pack()
    return n.fim(n("ShaderNodeTexImage", prop={"image": g}).outputs["Color"], .35, brilho=.5)


# ---- malhas juntadas por material
class Monte:
    todos = {}

    def __init__(self, mat):
        self.mat, self.v, self.f, self.t, self.u = mat, [], [], [], {}

    def junta(self, v, f, tom=None, uv=None):
        b = len(self.v)
        self.v += v
        tom = RND.random() if tom is None else tom
        for i, q in enumerate(f):
            if uv:
                self.u[len(self.f)] = uv[i]
            self.f.append([b + j for j in q])
            self.t.append(tom)


def em(mat):
    return Monte.todos.setdefault(mat.name, Monte(mat))


def fecha():
    for nome, m in Monte.todos.items():
        g = C.malha(nome, m.v, m.f, m.mat)
        a = g.attributes.new("tom", "FLOAT", "FACE")
        a.data.foreach_set("value", m.t)
        if m.u:
            l = g.uv_layers.new(name="uv")
            i = 0
            for k, q in enumerate(m.f):
                for j in range(len(q)):
                    l.data[i].uv = m.u.get(k, [(0, 0)] * len(q))[j]
                    i += 1
        C.poe(g)


class Parede:
    """Medidas próprias de um trecho de parede: u ao longo, p para fora (para quem olha), h para cima."""

    def __init__(self, x0, d0, x1, d1):
        self.larg = math.hypot(x1 - x0, (d1 - d0) * R2)
        self.x0, self.d0 = x0, d0
        self.ex, self.ed = (x1 - x0) / self.larg, (d1 - d0) / self.larg
        self.nx, self.nd = -self.ed * R2, self.ex / R2

    def __call__(self, u, p, h):
        return C.onde(self.x0 + self.ex * u + self.nx * p, self.d0 + self.ed * u + self.nd * p, h)


CHAO = Parede(0, 0, 1, 0)                                                     # u = X; p / raiz de 2 = D


def mapa(x, d, h):
    return C.onde(x, d, h)


def bloco(mat, F, u0, u1, p0, p1, h0, h1, chanfro=.8, tom=None, treme=0.0):
    """Caixa de cantos chanfrados."""
    c = min(chanfro, (u1 - u0) * .45, abs(p1 - p0) * .45, (h1 - h0) * .45)
    v, ix = [], {}
    for i, a in enumerate((u0, u1)):
        for j, b in enumerate((p0, p1)):
            for k, e in enumerate((h0, h1)):
                si, sj, sk = (1, -1)[i], (1, -1)[j], (1, -1)[k]
                t = [RND.uniform(-treme, treme) for _ in range(3)]
                for eixo in range(3):
                    q = [a + si * c * (eixo != 0) + t[0], b + sj * c * (eixo != 1) + t[1], e + sk * c * (eixo != 2) + t[2]]
                    ix[i, j, k, eixo] = len(v)
                    v.append(F(*q))
    f = []
    for e in range(3):
        o = [q for q in range(3) if q != e]
        for s in (0, 1):
            q = []
            for a, b in ((0, 0), (1, 0), (1, 1), (0, 1)):
                t = [0, 0, 0]
                t[e], t[o[0]], t[o[1]] = s, a, b
                q.append(ix[(*t, e)])
            f.append(q if (s == 1) == (e != 1) else q[::-1])
        for a in (0, 1):                                                      # as arestas
            for b in (0, 1):
                t0, t1 = [0, 0, 0], [0, 0, 0]
                t0[o[0]], t0[o[1]], t0[e] = a, b, 0
                t1[o[0]], t1[o[1]], t1[e] = a, b, 1
                f.append([ix[(*t0, o[0])], ix[(*t1, o[0])], ix[(*t1, o[1])], ix[(*t0, o[1])]])
    for i in (0, 1):
        for j in (0, 1):
            for k in (0, 1):
                f.append([ix[i, j, k, 0], ix[i, j, k, 1], ix[i, j, k, 2]])
    em(mat).junta(v, f, tom)


def volta(mat, F, u, p, perfil, n=12, tom=None, achata=1.0, tampa=True):
    """Peça torneada em pé: perfil = [(h, raio)]."""
    v, f = [], []
    for h, r in perfil:
        for i in range(n):
            a = i * 2 * math.pi / n
            v.append(F(u + math.cos(a) * r, p + math.sin(a) * r * achata, h))
    for j in range(len(perfil) - 1):
        for i in range(n):
            k = (i + 1) % n
            f.append([j * n + i, j * n + k, j * n + n + k, j * n + n + i])
    if tampa:
        f.append(list(range((len(perfil) - 1) * n, len(perfil) * n)))
    em(mat).junta(v, f, tom)


def tubo(mat, pontos, r, n=8, tom=None):
    """Barra redonda por pontos já no espaço do Blender."""
    from mathutils import Vector
    q = [Vector(p) for p in pontos]
    v, f = [], []
    for i, p in enumerate(q):
        t = (q[min(i + 1, len(q) - 1)] - q[max(i - 1, 0)]).normalized()
        a = t.orthogonal().normalized()
        b = t.cross(a)
        rr = r[i] if isinstance(r, (list, tuple)) else r
        v += [tuple(p + (a * math.cos(k * 2 * math.pi / n) + b * math.sin(k * 2 * math.pi / n)) * rr) for k in range(n)]
    for j in range(len(q) - 1):
        for i in range(n):
            k = (i + 1) % n
            f.append([j * n + i, j * n + k, j * n + n + k, j * n + n + i])
    em(mat).junta(v, f + [list(range(n))[::-1], list(range(len(q) * n - n, len(q) * n))], tom)


# ---- a caixa de peças (M = materiais)
M = {}
ABERTA = False
ANO600 = False


def materiais():
    C.limpa()
    M.update(
        parede=pedra("parede", (.17, .15, .13), (.44, .41, .36)),
        verde=pedra("verde", (.10, .13, .115), (.29, .36, .32), musgo=(.15, .22, .18)),
        escura=pedra("escura", (.10, .088, .08), (.30, .27, .235), grao=.2, forca=.7),
        moldura=pedra("moldura", (.27, .25, .23), (.55, .52, .47), aspero=.7, forca=.25),
        clara=pedra("clara", (.50, .47, .44), (.82, .78, .74), aspero=.55, forca=.12),
        topo=pedra("topo", (.018, .016, .018), (.055, .048, .045)),
        laje=chao_laje("laje", (.13, .11, .105), (.33, .285, .25)),
        pedrinha=chao_pedrinha("pedrinha", (.19, .165, .155), (.36, .315, .29)),
        fundo=liso("fundo", (.03, .028, .035), .9),
        roxo=tapecaria("roxo", (.075, .002, .032), (.145, .006, .062)),
        vermelho=pano("vermelho", (.38, .012, .014), (.62, .03, .025)),
        franja=franja("franja"),
        porta=madeira("porta", (.15, .065, .018), (.42, .215, .06)),
        mogno=madeira("mogno", (.055, .02, .012), (.17, .065, .03)),
        ferro=liso("ferro", (.05, .05, .055), .45, .8),
        aco=liso("aco", (.50, .54, .55), .32, .9, varia=.25),
        ouro=liso("ouro", (.80, .47, .12), .3, .9, varia=.25),
        brasao=figura("brasao", brasao_figura()),
        chama=brasa("chama", (1.0, .30, .04), 9.0),
        miolo=brasa("miolo", (1.0, .78, .30), 22.0),
        linho=pano("linho", (.62, .62, .60), (.86, .85, .82)),
        barro=liso("barro", (.24, .115, .045), .4),
        couro=liso("couro", (.55, .27, .12), .5),
        tijolo=pedra("tijolo", (.20, .11, .07), (.42, .25, .17), grao=.25),
        sopa=liso("sopa", (.75, .06, .02), .25),
        brasa=brasa("brasa", (1.0, .20, .03), 2.6),
        ladrilho=chao_tijolo("ladrilho", (.17, .085, .055), (.34, .19, .125)),
        terra=pedra("terra", (.05, .028, .018), (.17, .085, .05), grao=.5),
        fria=pedra("fria", (.085, .095, .10), (.25, .27, .27), grao=.22, forca=.7, musgo=(.13, .16, .15)),
        ferrugem=liso("ferrugem", (.17, .10, .07), .42, .7, grao=.25, varia=.7, forca=.3),
        dia=brasa("dia", (1.0, .97, .86), 3.2),
    )


def pedras(mat, F, u0, u1, h0, h1, p, topo=None, fiada=9.0):
    """Fiadas de pedras irregulares; topo(u) = até onde sobe (o arco)."""
    h = h0
    while h < h1 - 1:
        a = min(fiada * RND.uniform(.75, 1.25), h1 - h)
        if h1 - h - a < 3:
            a = h1 - h
        u = u0
        while u < u1 - .5:
            l = min(RND.uniform(5.5, 13), u1 - u)
            if u1 - u - l < 4:
                l = u1 - u
            m = (u + l / 2)
            cima = h + a if topo is None else min(h + a, topo(m) + 1)
            if cima - h > 1.2:
                bloco(mat, F, u + .25, u + l - .25, p - 5, p + RND.uniform(-.6, 1.0), h + .25, cima - .25, 1.3, treme=.3)
            u += l
        h += a


def arco(mat, F, c, r, h, p0, p1, esp, n=11, a0=0.0, a1=math.pi, tom=None):
    """Arco de aduelas de raio r a r + esp, com o centro em (c, h)."""
    for i in range(n):
        q0, q1 = a0 + (a1 - a0) * (i + .06) / n, a0 + (a1 - a0) * (i + .94) / n
        v = []
        for p in (p0, p1):
            for q, s in ((q0, r), (q1, r), (q1, r + esp), (q0, r + esp)):
                v.append(F(c + math.cos(q) * s, p, h + math.sin(q) * s))
        em(mat).junta(v, [[3, 2, 1, 0], [4, 5, 6, 7], [0, 1, 5, 4], [1, 2, 6, 5], [2, 3, 7, 6], [3, 0, 4, 7]], tom)


def timpano(mat, F, c, r, h, u0, u1, alto, p):
    """A parede lisa entre o arco e o alto."""
    n = 16
    q = [(c + math.cos(math.pi * i / n) * r, h + math.sin(math.pi * i / n) * r) for i in range(n + 1)]
    q = [(u1, h)] + q + [(u0, h)]
    v, f = [], []
    for u, a in q:
        v += [F(min(max(u, u0), u1), p, a), F(min(max(u, u0), u1), p, alto)]
    f = [[2 * i, 2 * i + 1, 2 * i + 3, 2 * i + 2] for i in range(n + 2)]
    em(mat).junta(v, f, .25)


def painel(F, alto, mat="parede", u0=0.0, u1=None, brasao=False, vao=None, grade=False, corta=16.0):
    """Trecho de parede com nicho em arco. alto = até a beira de cima; corta = quanto é só sombra lá no alto."""
    u1 = F.larg if u1 is None else u1
    w, c = u1 - u0, (u0 + u1) / 2
    cima = alto - corta
    r = w / 2 - 3
    nasce = cima - r - 1
    bloco(M["fundo"], F, u0, u1, -9, -6, 0, alto, 0)
    dentro = lambda u: nasce + math.sqrt(max(0, (r - 1) ** 2 - (u - c) ** 2))
    if vao == "janela":                                                       # janela alta com a luz do dia
        bloco(M["dia"], F, c - 4.5, c + 4.5, -5.8, -5.5, 30, nasce + 2, 0, 1)
        pedras(M[mat], F, u0 + 3, c - 5, 8, cima, -1.5, dentro)
        pedras(M[mat], F, c + 5, u1 - 3, 8, cima, -1.5, dentro)
        pedras(M[mat], F, c - 5, c + 5, 8, 29, -1.5)
        arco(M["moldura"], F, c, 4.5, nasce + 2, -5, .2, 2.2, 7)
        volta(M["dia"], F, c, -5.6, [(nasce + 1, 4.4), (nasce + 5, 3), (nasce + 6.5, 1)], 12, 1, .05)
    elif vao == "fresta":                                                     # janelinha escura
        pedras(M[mat], F, u0 + 3, c - 5.5, 8, cima, -1.5, dentro)
        pedras(M[mat], F, c + 5.5, u1 - 3, 8, cima, -1.5, dentro)
        pedras(M[mat], F, c - 5.5, c + 5.5, 8, 30, -1.5)
        bloco(M[mat], F, c - 7, c + 7, -6, -1.6, 50, cima - 1, 1)
        arco(M["moldura"], F, c, 5, 44, -4, .4, 3, 7)
    else:
        pedras(M[mat], F, u0 + 3, u1 - 3, 8, cima, -1.5, dentro)
    if grade:
        bloco(M["fundo"], F, c - 9, c + 9, -4, .2, 1, 9, 0)
        arco(M["moldura"], F, c, 9, 6, -3, 1.2, 3, 9)
        for i in range(5):
            tubo(M["ferro"], [F(c - 7.2 + 3.6 * i, .9, 0), F(c - 7.2 + 3.6 * i, .9, 12)], .55)
    pm = "moldura" if mat != "verde" else "verde"
    timpano(M["topo"], F, c, r + 1.5, nasce, u0, u1, alto, 0)
    for k, (dr, p) in enumerate(((0, .6), (2.3, 1.6))):
        arco(M[pm], F, c, r - 1 + dr, nasce, -3, p, 1.9, 13 + 2 * k)
    for u in (u0, u1 - 2.6):                                                  # colunas finas
        bloco(M[pm], F, u, u + 2.6, -3, 2.2, 6, nasce, .9)
    for u in (u0 - .2, u1 - 4.4):
        bloco(M[pm], F, u, u + 4.6, -3, 3, 0, 8.5, .9)
        bloco(M[pm], F, u, u + 4.6, -3, 3, nasce - 2, nasce + 1.5, .8)
    if not grade:
        bloco(M[pm], F, u0 + 4, u1 - 4, -3, 2.2, 5, 8, .7)
        bloco(M["escura"], F, u0 + 4, u1 - 4, -3, 1.2, 0, 5, .6)
    if brasao:
        escudo(F, c, brasao if brasao is not True else nasce - 4)
    beira(F, u0, u1, alto)


def beira(F, u0, u1, alto):
    """O alto da parede, visto de cima: um friso de pedra gasta."""
    u = u0
    while u < u1 - .1:
        l = min(RND.uniform(3, 7), u1 - u)
        if u1 - u - l < 2:
            l = u1 - u
        bloco(M["escura"], F, u + .1, u + l - .1, -3.4 - RND.random() * 2, .6, alto - 1.5, alto + RND.uniform(0, .7), .5)
        u += l


def escudo(F, c, h, w=23.0):
    """Brasão pendurado; h = altura do meio."""
    a = w * 1.22
    fora = [(-.5, .5), (0, .44), (.5, .5), (.5, .06), (.42, -.16), (.26, -.36), (0, -.5), (-.26, -.36), (-.42, -.16), (-.5, .06)]
    v, uv = [F(c, 5.2, h + .05 * a)], [(.5, .55)]
    for s, p in ((.9, 4.0), (1.0, 2.6), (1.0, 1.0)):
        v += [F(c + x * w * s, p, h + y * a * s) for x, y in fora]
    for x, y in fora:
        uv.append((.5 + x * .96, .5 + y * .96))
    n = len(fora)
    em(M["brasao"]).junta(v[:n + 1], [[0, 1 + (i + 1) % n, 1 + i] for i in range(n)], 1, [[uv[0], uv[1 + (i + 1) % n], uv[1 + i]] for i in range(n)])
    em(M["ouro"]).junta(v[1:], [[k * n + i, k * n + (i + 1) % n, k * n + n + (i + 1) % n, k * n + n + i] for k in (0, 1) for i in range(n)], .8)


LUZES = []


def tocha(F, u, p, h, forca=1.0):
    """h = altura da chama."""
    tubo(M["mogno"], [F(u, p + .4, h - 27), F(u, p + 2.4, h - 18), F(u, p + 3.4, h - 8)], [1.6, 3.4, 2.6], 10, .6)
    tubo(M["ferro"], [F(u, p + 3, h - 9), F(u, p + 3.4, h - 5)], [3.5, 4.0], 10)
    from mathutils import noise, Vector
    for mat, r, a, pp in (("chama", 4.3, 15, 3.4), ("miolo", 2.7, 9, 5.6)):
        v, f, n, m = [], [], 12, 9
        for j in range(m + 1):
            t = j / m
            raio = r * (math.sin(math.pi * min(1, t * .9 + .18)) ** .8) * (1 - t * .55)
            torto = math.sin(t * 5 + u) * 1.3 * t
            for i in range(n):
                q = i * 2 * math.pi / n
                x = raio * (1 + .28 * noise.noise(Vector((math.cos(q) * 1.4 + u, math.sin(q) * 1.4, t * 3))))
                v.append(F(u + math.cos(q) * x + torto, p + pp + math.sin(q) * x * .6, h - 6 + t * a * 1.15))
        f = [[j * n + i, j * n + (i + 1) % n, j * n + n + (i + 1) % n, j * n + n + i] for j in range(m) for i in range(n)]
        em(M[mat]).junta(v, f, 1)
    LUZES.append((F(u, p + 13, h + 3), (1.0, .50, .17), 60000 * forca))


def pilastra(F, alto, chama=None, u0=0.0, mat="escura", larg=16.0, frente=8.0, corta=16.0):
    """Pilar de blocos grandes, à frente da parede."""
    p = frente * R2
    bloco(M["fundo"], F, u0, u0 + larg, -9, p - 6, 0, alto, 0)
    h = 8.0
    while h < alto - 2:
        a = min(16.0, alto - 2 - h)
        bloco(M[mat if h < alto - corta else "topo"], F, u0 + 1.6, u0 + larg - 1.6, 0, p - 2 + RND.uniform(-.4, .5), h, h + a - .5, 1.8, treme=.35)
        h += a
    bloco(M["moldura" if mat != "verde" else "verde"], F, u0 + .2, u0 + larg - .2, 0, p, 2.5, 7.5, 1.3)
    bloco(M["escura"], F, u0, u0 + larg, 0, p + .6, 0, 3, .6)
    if chama:
        tocha(F, u0 + larg / 2, p - 2, chama)
    beira(lambda u, q, e: F(u, q + p - 2, e), u0, u0 + larg, alto)


def portal(F, alto, u0=0.0, larg=48.0, porta=None, corta=24.0):
    """Arco de entrada. porta: 'madeira', 'corredor' (escada que sobe no escuro) ou None (passagem)."""
    c, r = u0 + larg / 2, larg / 2 - 7.5
    nasce = alto - corta - larg / 2 + 1
    timpano(M["topo"], F, c, r + 6.5, nasce, u0, u0 + larg, alto, 0)
    arco(M["moldura"], F, c, r + 3.2, nasce, -4, 3.2, 4.2, 15)
    arco(M["moldura"], F, c, r, nasce, -6, 1.6, 3.0, 13)
    for u in (u0 + .4, u0 + larg - 7.4):
        h = 0.0
        while h < nasce - .5:
            a = min(RND.uniform(6, 11), nasce - h)
            bloco(M["moldura"], F, u, u + 7, -6, 2.4 + RND.uniform(-.4, .4), h, h + a - .4, 1.1)
            h += a
    beira(F, u0, u0 + larg, alto)
    e, d = u0 + 7.5, u0 + larg - 7.5
    if porta == "madeira" and ABERTA:
        bloco(M["fundo"], F, e - 4, d + 4, -60, -56, 0, 120, 0)
        bloco(M["pedrinha"], F, e, d, -56, 0, -.5, 16, 0)
        pedras(M["verde"], F, e, d, 16, 80, -44)
        for a, b in ((e, e + 2), (d - 2, d)):                                # as folhas, encostadas nos lados
            bloco(M["porta"], F, a, b, -18, -3.5, 16.5, nasce + 4, .5, .5)
            for h in (26, 46, 62):
                bloco(M["ferro"], F, a - .3, b + .3, -17, -4, h, h + 1.8, .3)
    elif porta == "madeira":
        bloco(M["laje"], F, e, d, -12, 0, -.5, 16, 0)
        for lado in (-1, 1):
            n = 5
            for i in range(n):
                a, b = r * i / n, r * (i + 1) / n
                uu = sorted((c + lado * a, c + lado * b))
                cima = nasce + math.sqrt(max(0, r * r - ((a + b) / 2) ** 2)) - 3
                bloco(M["porta"], F, uu[0] + .15, uu[1] - .15, -6, -3.6 + .3 * (i % 2), 17, cima, .5)
            for h in (26, 46, 62):
                bloco(M["ferro"], F, *sorted((c + lado * 1.2, c + lado * (r - 2.5))), -4, -2.6, h, h + 1.8, .4)
                for i in range(4):
                    bloco(M["ferro"], F, c + lado * (3 + i * 3.4) - .6, c + lado * (3 + i * 3.4) + .6, -3, -2.0, h + .3, h + 1.5, .4)
            tubo(M["ferro"], [F(c + lado * 3.2 + math.cos(t) * 2, -1.8, 37 + math.sin(t) * 2.4) for t in np.linspace(0, 6.28, 13)], .5, 6)
        bloco(M["fundo"], F, c - .5, c + .5, -5, -3.2, 17, nasce + r - 3, 0)
    else:
        v = [(e, d, 0, 90)]
        bloco(M["fundo"], F, e - 4, d + 4, -60, -56, 0, 120, 0)
        bloco(M["verde"], F, e - 3, e + 1, -56, -4, 0, nasce + r, .3, .1)
        bloco(M["verde"], F, d - 1, d + 3, -56, -4, 0, nasce + r, .3, .2)
        if porta == "corredor":
            for i in range(3):                                                # soleira em degraus
                bloco(M["moldura"], F, e - 1, d + 1, -14 - 6 * i, 1 - 6 * i, 0, 4 + 4 * i, .9, .7)
            bloco(M["pedrinha"], F, e, d, -56, -18, 0, 11, 0)
            bloco(M["moldura"], F, d - 9, d - 4, -40, -22, 11, 46, 1)
            pedras(M["verde"], F, e, d, 30, 80, -50)
        else:
            bloco(M["pedrinha"], F, e, d, -56, 1, -1, .2, 0)


def chao(mat, *pts, h=0.0):
    em(M[mat]).junta([mapa(x, d, h) for x, d in pts], [list(range(len(pts)))[::-1]], .6)


def ret(x0, d0, x1, d1):
    return (x0, d0), (x1, d0), (x1, d1), (x0, d1)


def tapete(x0, d0, x1, d1, barra="NSLO", h=.9):
    chao("roxo", *ret(x0, d0, x1, d1), h=h)
    b = 5.5
    for lado, q in (("N", (x0, d0, x1, d0 + b)), ("S", (x0, d1 - b, x1, d1)), ("O", (x0, d0, x0 + b, d1)), ("L", (x1 - b, d0, x1, d1))):
        if lado in barra:
            chao("franja", *ret(*q), h=h + (.35 if lado in "NS" else .42))
            e = 1.0
            fio = {"N": (x0, d0, x1, d0 + e), "S": (x0, d1 - e, x1, d1), "O": (x0, d0, x0 + e, d1), "L": (x1 - e, d0, x1, d1)}[lado]
            chao("ouro", *ret(*fio), h=h + (.5 if lado in "NS" else .56))
    for x in (x0, x1):
        em(M["roxo"]).junta([mapa(x, d0, 0), mapa(x, d1, 0), mapa(x, d1, h), mapa(x, d0, h)], [[0, 1, 2, 3]], .3)


def escada(x0, d0, x1, d1, passo=8.0, mat="clara", espelho="escura", h0=1.0, alto=.5):
    """Degraus em dentes de serra: o espelho embaixo, o piso atrás (o mapa mostra metade de cada)."""
    for i in range(round((d1 - d0) / passo)):
        d = d0 + (i + 1) * passo
        r = passo * alto
        for m, q in ((espelho, ((d, 0), (d, r - 1.0 + h0))), (mat, ((d + .9, r - 1.0 + h0), (d + .9, r - .2 + h0), (d + .2, r + h0), (d - passo + .2, .2 + h0)))):
            v = [mapa(x, y, h) for x in (x0, x1) for y, h in q]
            k = len(q)
            em(M[m]).junta(v, [[j, k + j, k + j + 1, j + 1] for j in range(k - 1)], .35 + .3 * RND.random())


def meiofio(x0, d0, x1, d1, h=3.0, mat="clara"):
    """Beirada de pedra clara entre dois níveis."""
    nx = x1 - x0 > d1 - d0
    a, b = (x0, x1) if nx else (d0, d1)
    while a < b - .1:
        l = min(RND.uniform(13, 19), b - a)
        if b - a - l < 6:
            l = b - a
        F = lambda u, p, e: mapa(u, p, e)
        if nx:
            bloco(M[mat], F, a + .1, a + l - .1, d0 + h, d1 + h * .0 + h, 0, h, .7)
        else:
            bloco(M[mat], F, x0, x1, a + h + .1, a + l + h - .1, 0, h, .7)
        a += l


def poste(x, d, h=16.0, bola=True, r=3.8):
    """Pilarete de canto: x, d = o centro do pé."""
    F = mapa
    bloco(M["clara"], F, x - r, x + r, d - 2 * r, d, 0, h, .7)
    bloco(M["moldura"], F, x - r + 2, x + r - 2, d, d + .35, 3, h - 3, .3)
    bloco(M["clara"], F, x - r - .5, x + r + .5, d - 2 * r - .5, d + .5, h, h + 1.3, .5)
    if bola:
        volta(M["clara"], lambda u, p, e: F(u, d - r + p / R2, e), x, 0, [(h + 1, 1.6), (h + 2, 1.5)] + [(h + 4.6 - 3 * math.cos(t), 3.1 * math.sin(t) + .05) for t in np.linspace(.3, math.pi, 9)], 14)


def balaustrada(x0, x1, d, postes="EO", h=16.0):
    """Grade de pedra de frente para quem olha; d = a linha do pé."""
    F = mapa
    bloco(M["escura"], F, x0, x1, d - 5, d, 0, 2, .4)
    bloco(M["clara"], F, x0, x1, d - 6, d + .4, h - 2.6, h, .8)
    x = x0 + 8
    while x < x1 - 3:
        volta(M["clara"], lambda u, p, e: F(u, d - 2.6 + p / R2, e), x, 0, [(1.5, 1.7), (3, 1.9), (4, 1.1), (6.5, 1.9), (9, 1.2), (12, .9), (13.6, 1.7)], 10)
        x += 8
    bloco(M["fundo"], F, x0, x1, d - 7, d - 6, 0, h - 2, 0)
    if "O" in postes:
        poste(x0 + 4, d, h)
    if "E" in postes:
        poste(x1 - 4, d, h)


def corrimao(x, d0, d1, h=16.0, ponta=True):
    """Guarda da escada, de pé: x = o meio; d1 = a frente."""
    F = mapa
    bloco(M["escura"], F, x - 2.6, x + 2.6, d0 + h, d1 - 1, 0, h - 2, .4)
    bloco(M["clara"], F, x - 3.6, x + 3.6, d0 + h, d1 + .2, h - 2.5, h, 1.1)
    poste(x, d1, h, ponta)
    if ponta:
        poste(x, d0 + h + 8, h, True)


def armadura(x, d, escala=1.0):
    """Armadura de guarda num pedestal: x, d = o meio do pé."""
    s = escala
    F = lambda u, p, e: mapa(x + u * s, d - 6 + p * s / R2, e * s)
    a = M["aco"]
    bloco(M["moldura"], F, -8, 8, -7, 7, 0, 4, 1)
    for l in (-1, 1):
        volta(a, F, l * 3, 0, [(4, 2.8), (6, 1.9), (11, 2.2), (12, 2.6), (16, 2.5), (18, 2.0)], 10)
        volta(a, F, l * 7.4, 0, [(20, 1.5), (23, 1.9), (27, 2.2), (28.5, 3.5), (31, 2.9), (32.5, .8)], 10)
        volta(M["ouro"], F, l * 7.4, .3, [(27.6, 3.6), (28.4, 3.7)], 10)
    volta(a, F, 0, 0, [(16, 4.2), (18, 4.6), (20, 3.9), (25, 5.3), (29, 5.0), (31, 2.4)], 14, None, .75)
    volta(M["roxo"], F, 0, 0, [(13.5, 5.0), (18, 4.4)], 14, None, .8)
    volta(a, F, 0, .6, [(31, 2.1), (32.5, 2.9), (35.5, 3.0), (38, 2.0), (39.2, .6)], 12)
    bloco(M["fundo"], F, -2.1, 2.1, 2.6, 3.9, 34, 35, .2)
    bloco(M["ouro"], F, -.4, .4, -2.2, 3.4, 38, 42, .3)
    bloco(M["ouro"], F, 7.4, 12.4, 2, 3.4, 18.5, 20, .4)
    bloco(a, F, 9.0, 10.8, 2.2, 3.2, 20, 45, .5)
    tubo(M["mogno"], [F(9.9, 2.7, 13), F(9.9, 2.7, 19)], 1.0)
    for r, m, p in ((6.2, "ouro", 5.2), (5.1, "roxo", 6.0), (1.5, "ouro", 7.2)):
        v = [F(-8 + math.cos(t) * r, p, 15 + math.sin(t) * r) for t in np.linspace(0, 2 * math.pi, 20, endpoint=False)]
        v += [F(-8 + math.cos(t) * r, p - 1.6, 15 + math.sin(t) * r) for t in np.linspace(0, 2 * math.pi, 20, endpoint=False)]
        em(M[m]).junta(v, [list(range(20))[::-1]] + [[i, (i + 1) % 20, 20 + (i + 1) % 20, 20 + i] for i in range(20)], .8)


def trono(x, d, n=5):
    """Trono de espaldar alto (n almofadas); d = a linha da frente."""
    alto = n * 9.2 + 16
    F = mapa
    w, r = M["mogno"], M["vermelho"]
    bloco(w, F, x - 9.5, x + 9.5, d - 17, d, 0, 5, 1)
    bloco(w, F, x - 8, x + 8, d - 17, d - 2, 5, 11, 1)
    bloco(r, F, x - 6.4, x + 6.4, d - 13, d - 2.6, 10.5, 13.5, 1.5)
    bloco(w, F, x - 7.5, x + 7.5, d - 18, d - 14.5, 5, alto, 1)
    for i in range(n):
        bloco(r, F, x - 5.6, x + 5.6, d - 15, d - 13.6, 15 + i * 9.2, 23.6 + i * 9.2, 1.4)
        volta(M["ouro"], lambda u, p, e: F(u, d - 13.5 + p / R2, e), x, 0, [(18.6 + i * 9.2, .2), (19.4 + i * 9.2, .9), (20.2 + i * 9.2, .2)], 8)
    em(w).junta([F(x + a, d + b, h) for b in (-18, -14.4) for a, h in ((-7.5, alto - 1), (0, alto + 6), (7.5, alto - 1))], [[3, 5, 4], [0, 1, 2], [0, 3, 4, 1], [1, 4, 5, 2]], .8)
    for l in (-1, 1):
        volta(M["ouro"], lambda u, p, e: F(u, d - 15.5 + p / R2, e), x + l * 6.6, 0, [(alto - 1, 1.3), (alto + 1, 1.7), (alto + 3, .4)], 8)
        bloco(w, F, *sorted((x + l * 8, x + l * 12)), d - 16, d - 1, 5, 18, 1)
        bloco(M["ouro"], F, *sorted((x + l * 8, x + l * 14)), d - 16.5, d, 17, 20, 1.3)
        volta(M["ouro"], lambda u, p, e: F(u, d - 2 + p / R2, e), x + l * 13, 0, [(5, 2.4), (8, 1.7), (14, 2.0), (18, 2.8), (21, 1.8), (22, .3)], 10)


def mesa(x0, d0, x1, d1, h=14.0, mat="porta"):
    """Mesa de tábuas: o tampo ocupa no mapa (x0, d0) a (x1, d1)."""
    F = mapa
    n = max(3, round((d1 - d0) / 7))
    for i in range(n):
        a, b = d0 + h + (d1 - d0) * i / n, d0 + h + (d1 - d0) * (i + 1) / n
        bloco(M[mat], F, x0 + 1, x1 - 1, a + .1, b - .1, h - 2, h, .4)
    for x in (x0, x1 - 2.2):
        bloco(M[mat], F, x, x + 2.2, d0 + h - .4, d1 + h + .4, h - 3, h + .3, .6)
    bloco(M["mogno"], F, x0 + 3, x1 - 3, d1 + h - 3, d1 + h - 1, h - 5, h - 2, .4)
    for x in (x0 + 2, x1 - 5):
        for d in (d0 + h + 2, d1 + h - 1):
            bloco(M["mogno"], F, x, x + 3, d - 3, d, 0, h - 2, .5)


def gira(x, d, q):
    """Medidas de um móvel virado: q = 0 de frente, 1 para a direita, 2 de costas, 3 para a esquerda."""
    c, s = [(1, 0), (0, 1), (-1, 0), (0, -1)][q]
    return lambda u, p, h: mapa(x + u * c + p * s, d + (p * c - u * s) / R2, h)


def cadeira(x, d, q=0):
    """x, d = o meio do assento no chão."""
    F = gira(x, d, q)
    w = M["porta"]
    for u in (-5.5, 3.5):
        bloco(w, F, u, u + 2, -6, -4, 0, 24, .5)
        bloco(w, F, u, u + 2, 4, 6, 0, 9, .5)
    bloco(w, F, -6.2, 6.2, -6, 6.5, 9, 11, .8)
    bloco(w, F, -6, 6, -6.3, -4.3, 20, 25, .9)
    for i in range(4):
        bloco(w, F, -3.9 + i * 2.1, -2.5 + i * 2.1, -5.7, -4.6, 11, 20, .3)


def tonel(x, d, r=12.0):
    """Barril grande deitado, de frente."""
    F = lambda u, p, h: mapa(x + u, d + p / R2, h)
    n = 18
    for i in range(n):
        a, b = 2 * math.pi * (i + .04) / n, 2 * math.pi * (i + .96) / n
        v = []
        for p, e in ((-20, .84), (-12, 1.0), (-7, 1.0), (0, .88)):
            v += [F(math.cos(t) * r * e, p, r + 2 + math.sin(t) * r * e) for t in (a, b)]
        em(M["porta"]).junta(v, [[2 * j, 2 * j + 2, 2 * j + 3, 2 * j + 1] for j in range(3)])
    for i in range(7):
        u = -r * .84 + i * r * 1.68 / 7
        m = math.sqrt(max(1, (r * .84) ** 2 - (u + r * .12) ** 2))
        bloco(M["porta"], F, u + .1, u + r * .24 - .1, -3, -1.2, r + 2 - m, r + 2 + m, .3)
    for p, e in ((-1.5, .9), (-8, 1.02)):
        tubo(M["ferro"], [F(math.cos(t) * r * e, p, r + 2 + math.sin(t) * r * e) for t in np.linspace(0, 2 * math.pi, 25)], .6, 6)
    bloco(M["mogno"], F, -r - 1, r + 1, -4, 1, 0, 3, .6)
    bloco(M["mogno"], F, -1.4, 1.4, -1.5, 3, 5, 8, .5)


def barril(x, d, r=7.0, h=17.0):
    F = lambda u, p, e: mapa(x + u, d - r / R2 + p / R2, e)
    n = 14
    for i in range(n):
        a, b = 2 * math.pi * (i + .05) / n, 2 * math.pi * (i + .95) / n
        v = []
        for e, k in ((0, .84), (h * .3, .98), (h * .6, 1.0), (h, .86)):
            v += [F(math.cos(t) * r * k, math.sin(t) * r * k, e) for t in (a, b)]
        em(M["porta"]).junta(v, [[2 * j, 2 * j + 1, 2 * j + 3, 2 * j + 2] for j in range(3)] + [])
    volta(M["mogno"], F, 0, 0, [(h - 3.2, r * .84), (h - 3, .1)], 14)
    for e, k in ((h * .2, .97), (h * .78, .97), (h, .88)):
        tubo(M["ferro"], [F(math.cos(t) * r * k, math.sin(t) * r * k, e) for t in np.linspace(0, 2 * math.pi, 19)], .55, 6)


def lancas(x0, x1, d, n=5, alto=29.0):
    """Cavalete com lanças."""
    F = mapa
    bloco(M["mogno"], F, x0, x1, d - 4, d - 2.5, 14, 16, .4)
    for x in (x0, x1 - 2):
        bloco(M["mogno"], F, x, x + 2, d - 5, d - 2, 0, 16, .4)
    for i in range(n):
        x = x0 + 3 + (x1 - x0 - 6) * i / (n - 1)
        tubo(M["mogno"], [F(x, d, 0), F(x, d - 3, alto - 9)], .7, 6)
        em(M["aco"]).junta([F(x - 2.4, d - 3, alto - 6), F(x, d - 2.2, alto - 9), F(x + 2.4, d - 3, alto - 6), F(x, d - 3.6, alto + 1), F(x, d - 2.0, alto - 5)],
                           [[0, 1, 4], [1, 2, 4], [2, 3, 4], [3, 0, 4]], .9)


def cama(x, d, comp=48.0):
    """Cama de dossel baixo; x = meio, d = a linha do pé da cama."""
    F = mapa
    m = M["moldura"]
    c0 = d - comp + 6
    for l in (-1, 1):
        for dd, h in ((c0, 21), (d, 15)):
            volta(m, lambda u, p, e: F(u, dd - 2 + p / R2, e), x + l * 14, 0, [(0, 1.9), (h - 3, 1.7), (h - 2, 2.5), (h, 2.6), (h + 1.5, 1.6), (h + 2.2, .3)], 10)
    for dd, h in ((c0, 17), (d, 9)):
        v, n = [], 12
        for p in (-3, -.6):
            for i in range(n + 1):
                u = -12.5 + 25 * i / n
                v += [F(x + u, dd + p, 1), F(x + u, dd + p, h + 4 * math.cos(u / 12.5 * 1.4))]
        k = 2 * (n + 1)
        f = [[k + 2 * i, k + 2 * i + 2, k + 2 * i + 3, k + 2 * i + 1] for i in range(n)] + [[2 * i + 1, k + 2 * i + 1, k + 2 * i + 3, 2 * i + 3] for i in range(n)]
        em(m).junta(v, f, .3)
        arco(M["moldura"], lambda u, p, e: F(x + u, dd + p / R2, e), 0, 4, h - 6, -1, .8, 1.6, 9, tom=.9)
    bloco(M["mogno"], F, x - 13, x + 13, c0, d - 2, 2, 6, .5)
    v, n, q = [], 12, 14                                                      # a colcha, com dobras
    for j in range(q + 1):
        dd = c0 + 11 + (d - 3 - c0 - 11) * j / q
        for i in range(n + 1):
            u = -15 + 30 * i / n
            cai = max(0, abs(u) - 11.5)
            h = 11.5 - cai * 1.5 + .5 * math.sin(i * 2.1 + j * .7) * (.4 + .6 * (abs(u) < 11)) + (.8 if j == 0 else 0)
            v.append(F(x + u, dd, max(.5, h)))
    em(M["roxo"]).junta(v, [[j * (n + 1) + i, (j + 1) * (n + 1) + i, (j + 1) * (n + 1) + i + 1, j * (n + 1) + i + 1] for j in range(q) for i in range(n)], .6)
    tubo(M["ouro"], [F(x - 14 + 28 * i / 12, c0 + 11, max(1, 12.6 - max(0, abs(-14 + 28 * i / 12) - 11.5) * 1.5)) for i in range(13)], .7, 6)
    bloco(M["linho"], F, x - 11, x + 11, c0 + .5, c0 + 11, 7, 12, 2)
    bloco(M["linho"], F, x - 8.5, x + 8.5, c0 + 1, c0 + 8, 12, 15.5, 2.2)


def jarra(x, d, h=0.0, s=1.0, mat="barro"):
    """x, d = o pé no chão de baixo; h = a altura do tampo."""
    F = lambda u, p, e: mapa(x + u * s, d + p * s / R2, h + e * s)
    volta(M[mat], F, 0, 0, [(0, 3), (2, 4.6), (5, 5.3), (8, 4.6), (10, 3.2), (11.5, 3.0), (13, 4.2), (13.4, 3.6), (11, 3.3)], 16, tampa=False)
    volta(M["fundo"], F, 0, 0, [(12.6, 3.3), (12.7, .1)], 16)
    tubo(M[mat], [F(3.4, 0, 12), F(7.2, 0, 11), F(7.4, 0, 7), F(4.9, 0, 5)], .9, 6)


def prato(x, d, h, comida=True):
    F = lambda u, p, e: mapa(x + u, d + p / R2, h + e)
    volta(M["linho"], F, 0, 0, [(0, 4), (1.2, 6.6), (1.3, 6.0), (.7, 4)], 18)
    if comida:
        for i in range(7):
            a, r = i * 2.4, (0 if i == 0 else 2.6)
            volta(M[("vermelho", "roxo", "ouro")[i % 3]], F, math.cos(a) * r, math.sin(a) * r, [(.6, 1.5), (2, 1.5), (3, .4)], 8)


def caldeirao(x, d, h):
    F = lambda u, p, e: mapa(x + u, d + p / R2, h + e)
    volta(M["ferro"], F, 0, 0, [(0, 5), (3, 8), (7, 8.6), (11, 7.4), (12, 8.0), (13, 8.0), (13, 7), (11, 6.9)], 18, tampa=False)
    volta(M["sopa"], F, 0, 0, [(11.6, 7.2), (11.9, .1)], 18)


def fogao(x0, d1):
    """Fogão de pedra de 32 de largura com o caldeirão; d1 = a linha da frente."""
    F = mapa
    for a, b in ((x0 + 1, x0 + 9), (x0 + 23, x0 + 31)):
        bloco(M["tijolo"], F, a, b, d1 - 17, d1, 0, 9, .8)
    bloco(M["tijolo"], F, x0, x0 + 32, d1 - 18, d1 + .5, 9, 13, .9)
    bloco(M["fundo"], F, x0 + 8, x0 + 24, d1 - 17, d1 - 12, 0, 9, 0)
    for i in range(5):
        volta(M["chama"], lambda u, p, e: F(u, d1 - 6 + p / R2, e), x0 + 10 + i * 3, 0, [(0, 1.8), (2.5, 1.9), (6 + i % 2 * 2, .2)], 8, 1)
    for i in range(3):
        tubo(M["mogno"], [F(x0 + 9, d1 - 4 - i * 2, 1.2), F(x0 + 23, d1 - 5 - i, 1.6)], 1.1, 6)
    bloco(M["fundo"], F, x0 + 6, x0 + 26, d1 - 6, d1 - 1, 12.5, 13.3, .1)
    for i in range(16):
        volta(M["brasa" if i % 3 else "mogno"], lambda u, p, e: F(u, d1 - 3.4 + p / R2 + (i * 7 % 5 - 2) * .7, e), x0 + 7.5 + i * 1.13, 0, [(13, 1.1), (14.2, 1.2), (15, .3)], 7)
    caldeirao(x0 + 16, d1 - 8, 13)
    LUZES.append((F(x0 + 16, d1 + 9, 8), (1.0, .36, .09), 9000))


def toalha(x0, d0, x1, d1, h=13.0):
    """Mesa com toalha branca: o tampo no mapa vai de d0 a d1."""
    F = mapa
    bloco(M["linho"], F, x0, x1, d0 + h, d1 + h, h - 1, h, .8, .9)
    n = 26
    v = []
    for i in range(n + 1):
        x = x0 + (x1 - x0) * i / n
        o = math.sin(i * 1.45) * .9
        v += [F(x, d1 + h, h - .6), F(x, d1 + h + .5 + o * .4, h * .5), F(x, d1 + h + 1 + o, 1.2)]
    em(M["linho"]).junta(v, [[3 * i + j, 3 * i + j + 1, 3 * i + j + 4, 3 * i + j + 3] for i in range(n) for j in (0, 1)], .7)


def roca(x, d, h0=0):
    """Roca de fiar: x, d = o meio da roda no chão."""
    w, F = M["porta"], lambda a, b, h: mapa(a, b, h + h0)
    for p in (-.8, .8):
        tubo(w, [F(x + math.cos(t) * 12.5, d + p, 16 + math.sin(t) * 12.5) for t in np.linspace(0, 2 * math.pi, 33)], .9, 8, .9)
    for i in range(8):
        t = i * math.pi / 4
        tubo(w, [F(x, d, 16), F(x + math.cos(t) * 12, d, 16 + math.sin(t) * 12)], .6, 6)
    volta(w, lambda u, p, e: F(u, d + p / R2, e), x, 0, [(14, 1.6), (18, 1.6)], 10)
    bloco(w, F, x - 7, x + 23, d - 3, d + 3, 5, 7.5, .7)
    for u in (-5, 20):
        for p in (-2, 2):
            tubo(w, [F(x + u, d + p, 0), F(x + u, d + p * .5, 6)], .9, 6)
    for u, h in ((15, 20), (20, 24)):
        tubo(w, [F(x + u, d, 7), F(x + u, d, h)], .9, 8)
    volta(M["linho"], lambda u, p, e: F(u, d + p / R2, e), x + 20, 0, [(16, .8), (18, 2.4), (21, 2.2), (24, .4)], 10)


def poltrona(x, d, q=1):
    F = gira(x, d, q)
    bloco(M["porta"], F, -7, 7, -6, 7, 3, 9, 1)
    bloco(M["couro"], F, -5.5, 5.5, -4, 6.5, 8.5, 11, 1.2)
    bloco(M["porta"], F, -7, 7, -8, -5, 0, 27, 1)
    bloco(M["couro"], F, -5.4, 5.4, -5.3, -4.2, 12, 25, .8)
    for u in (-6.6, 5):
        bloco(M["porta"], F, u, u + 1.6, 5, 7, 0, 5, .4)


def caixa(x0, d1, h0=0, lado=16):
    """Caixote de ripas: d1 = a linha da frente."""
    F = lambda u, p, h: mapa(x0 + u, d1 + p, h0 + h)
    w, e, t = M["porta"], lado, lado
    bloco(M["mogno"], F, 1, e - 1, -t + 1, -1, 0, e - 1, .3)
    for i in range(4):
        a = 1.4 + i * (e - 2.8) / 4
        bloco(w, F, a + .15, a + (e - 2.8) / 4 - .15, -1.1, -.5, 1, e - 1, .25)
        bloco(w, F, 1.4, e - 1.4, -t + a - .2, -t + a + (e - 2.8) / 4 - .5, e - 1.1, e - .5, .25)
    for a, b in ((0, 2.6), (e - 2.6, e)):
        bloco(w, F, a, b, -1.2, 0, 0, e, .4, .9)
        bloco(w, F, a, b, -t, 0, e - .9, e + .1, .4, .9)
    for a, b in ((0, 2.4), (e - 2.4, e)):
        bloco(w, F, 2.4, e - 2.4, -1.1, -.1, a, b, .4, .95)
    for a, b in ((-t, -t + 2.2), (-2.2, 0)):
        bloco(w, F, 2.4, e - 2.4, a, b, e - .8, e, .4, .95)


def pilha(x0, y):
    """Caixotes empilhados: três embaixo (em duas fileiras) e dois em cima; y = onde acaba a frente dos de cima no mapa."""
    for i in range(3):
        for f in (y + 8, y + 24):
            caixa(x0 + 16 * i, f)
    for i in range(2):
        caixa(x0 + 8 + 16 * i, y + 16, 16)


def potes(x0, d, n=2):
    """Latas de mantimento, de 8 em 8."""
    for i in range(n):
        F = lambda u, p, h: mapa(x0 + 4 + 8 * i + u, d - 2.8 + p / R2, h)
        volta(M["couro"], F, 0, 0, [(0, 3.4), (3, 3.7), (11, 3.7), (12, 3.2)], 14)
        for h in (1.5, 10):
            volta(M["mogno"], F, 0, 0, [(h, 3.9), (h + 1.2, 3.9)], 14)


# ---- trechos que se repetem
def frente(x0, d, alto, *pecas):
    """Parede de frente a partir de x0: 'P' painel, 'B' painel com brasão, 'T' pilastra com tocha, 'I' pilastra, 'G'.. ver abaixo."""
    x = x0
    for q in pecas:
        q = (q,) if isinstance(q, str) else q
        t, op = q[0], dict(q[1]) if len(q) > 1 else {}
        w = {"P": 32, "T": 16, "I": 16, "A": 48}[t]
        w = op.pop("w", w)
        F = Parede(x, d, x + w, d)
        if t == "P":
            painel(F, alto, **op)
        elif t == "A":
            portal(F, alto, larg=w, **op)
        else:
            pilastra(F, alto, op.pop("chama", 64) if t == "T" else None, larg=w, **op)
        x += w


def lado(x0, d0, x1, d1, alto, n=1, mat="verde"):
    """Parede em diagonal, n painéis."""
    for i in range(n):
        a, b = i / n, (i + 1) / n
        F = Parede(x0 + (x1 - x0) * a, d0 + (d1 - d0) * a, x0 + (x1 - x0) * b, d0 + (d1 - d0) * b)
        painel(F, alto, mat)


# ---- as plantas: nome -> (câmera T D, lado x0 y0 x1 y1, função)
def entrada():
    """Cena 21: a sala do trono, as duas subidas, o salão de entrada e as duas alas."""
    chao("pedrinha", *ret(112, 40, 896, 900), h=-.05)
    trono_sala()
    chao("laje", *ret(368, 660, 640, 745))
    frente(384, 672, 96, ("I", {"mat": "verde"}), "P", ("P", {"brasao": 50}), "T", ("A", {"porta": "madeira", "corta": 17}), "T", ("P", {"brasao": 50}), "P", ("I", {"mat": "verde"}))
    lado(368, 684, 384, 668, 96)
    lado(624, 668, 640, 684, 96)
    tapete(464, 688, 544, 736)
    tapete(384, 800, 624, 872, "NLO")
    balaustrada(368, 440, 720)
    balaustrada(568, 640, 720)
    balaustrada(432, 472, 736, "O")
    balaustrada(536, 576, 736, "E")
    for x in (436, 572):
        corrimao(x, 704, 734, ponta=False)
    frente(368, 784, 64, ("P", {"vao": "fresta", "corta": 0}), ("P", {"vao": "fresta", "corta": 0, "grade": True}))
    frente(576, 784, 64, ("P", {"vao": "fresta", "corta": 0, "grade": True}), ("P", {"vao": "fresta", "corta": 0}))
    frente(432, 800, 64, ("P", {"corta": 0}))
    frente(544, 800, 64, ("P", {"corta": 0}))
    escada(472, 744, 536, 816)
    for x in (468, 540):
        corrimao(x, 712, 816)
    for s in (0, 1):                                                          # as alas: a da direita fica 32 acima
        X = (lambda x: x) if not s else (lambda x: 1008 - x)
        dy = -32 * s
        q = lambda a, b: (min(X(a), X(b)), max(X(a), X(b)))
        frente(q(176, 256)[0], 624 + dy, 96, ("T", {"chama": 56}), ("A", {"porta": "corredor", "corta": 15}), ("T", {"chama": 56}))
        frente(q(128, 160)[0], 608 + dy, 96, ("P", {"mat": "verde", "brasao": 52 if s else False}))
        frente(q(272, 304)[0], 608 + dy, 96, ("P", {"mat": "verde", "brasao": False if s else 52}))
        for a, da, b, db in ((160, 604, 176, 620), (256, 620, 272, 604)):
            (a, da, b, db) = (a, da, b, db) if not s else (X(b), db, X(a), da)
            lado(a, da + dy, b, db + dy, 100)
        armadura(X(144), 624 + dy)
        armadura(X(288), 624 + dy)
        escada(q(192, 240)[0], 736 + dy, q(192, 240)[1], 784 + dy)
        frente(q(256, 320)[0], 832, 96, ("T", {"chama": 60}), "P", ("T", {"chama": 60}))
        for a, da, b, db, n, m in ((240, 808, 256, 826, 1, "parede"), (320, 828, 368, 780, 3, "verde")):
            (a, da, b, db) = (a, da, b, db) if not s else (X(b), db, X(a), da)
            lado(a, da, b, db, 92, n, m)


def nicho(x, d, janela=True, verde=False):
    """O canto com armadura: painel de frente entre duas paredes em diagonal; x = o meio, d = a linha do pé."""
    m = "verde" if verde else "parede"
    lado(x - 32, d - 6, x - 16, d - 20, 92, 1, m)
    lado(x + 16, d - 20, x + 32, d - 6, 92, 1, m)
    frente(x - 16, d - 16, 96, ("P", {"mat": m, "vao": "janela" if janela else None}))
    armadura(x, d)


def alcova(x0, d, alto=96, chama=60):
    """Tocha, porta do corredor, tocha: 80 de largura a partir de x0."""
    frente(x0, d, alto, ("T", {"chama": chama}), ("A", {"porta": "corredor", "corta": 16}), ("T", {"chama": chama}))


def trono_sala():
    """Cena 21: a sala do trono e as duas subidas."""
    for s in (0, 1):
        X = lambda x: x if not s else 1008 - x
        q = lambda a, b: (min(X(a), X(b)), max(X(a), X(b)))
        alcova(q(368, 448)[0], 176)
        for a, da, b, db in ((352, 138, 368, 154), (448, 154, 464, 138)):
            (a, da, b, db) = (a, da, b, db) if not s else (X(b), db, X(a), da)
            lado(a, da, b, db, 84)
        x0, x1 = q(368, 448)
        tapete(x0, 176, x1, 256, "NSLO")
        x0, x1 = q(368, 432)
        chao("laje", *ret(x0, 304, x1, 490))
        escada(x0 + 7, 320, x1 - 7, 384)
        for x in (x0 + 4, x1 - 4):
            corrimao(x, 296, 384)
        for a, da, b, db, n, m in ((336, 444, 352, 428, 1, "verde"), (352, 428, 368, 412, 1, "parede")):
            (a, da, b, db) = (a, da, b, db) if not s else (X(b), db, X(a), da)
            lado(a, da, b, db, 130, n, m)
        for a, b, d0, d1 in ((368, 375, 384, 486), (432, 439, 400, 470), (336, 343, 446, 502)):
            meiofio(*(lambda t: (t[0], d0, t[1], d1))(q(a, b)))
        meiofio(q(432, 448)[0], 468, q(432, 448)[1], 472)
        for a, b, d in ((368, 448, 484), (368, 448, 492), (336, 448, 500)):
            x0, x1 = q(a, b)
            escada(x0, d, x1, d + 8)
    chao("laje", *ret(336, 512, 672, 550))
    frente(432, 400, 144, ("T", {"chama": 92, "frente": 0.5}), "I", ("P", {"brasao": 102}), "I", ("P", {"brasao": 102}), "I", ("T", {"chama": 92, "frente": 0.5}))
    tapete(448, 400, 560, 560, "NLO")
    for i in range(5):
        d = 480 + i * 8
        em(M["roxo"]).junta([mapa(x, y, h) for x in (448, 560) for y, h in ((d, .8), (d, 3.4), (d - 7, 1.2))], [[0, 3, 4, 1], [1, 4, 5, 2]], .5)
        for x in (448, 554.5):
            em(M["franja"]).junta([mapa(a, y, h) for a in (x, x + 5.5) for y, h in ((d + .2, .8), (d + .2, 3.6), (d - 7, 1.7))], [[0, 3, 4, 1], [1, 4, 5, 2]], .5)
    if ANO600:
        trono(472, 438)
        trono(536, 438, 3)
    else:
        trono(504, 438)


def jantar():
    """Cenas 22, 23 e 25: a sala de jantar e a cozinha."""
    chao("pedrinha", *ret(24, 130, 312, 500), h=-.05)
    frente(64, 144, 96, "T", ("A", {"porta": "corredor", "corta": 16}), "T", "P", "T", ("P", {"brasao": 50}), "T", "P")
    lado(32, 172, 64, 140, 96, 2)
    lado(272, 142, 304, 172, 96, 2)
    for x in (128, 224):
        chao("laje", *ret(x, 152, x + 16, 288))
    for x0, x1 in ((96, 176), (192, 272)):
        mesa(x0, 193, x1, 240)
        for a in (24, 56):
            cadeira(x0 + a, 184, 0)
            cadeira(x0 + a, 266, 2)
    jarra(152, 234, 14, .95)
    jarra(216, 234, 14, .95)
    jarra(232, 250, 14, .95)
    caldeirao(215, 222, 10)
    prato(215, 246, 14)
    prato(247, 246, 14)
    lancas(145, 175, 158)
    tonel(208, 158)
    tonel(256, 158)
    chao("laje", *ret(32, 400, 80, 416))
    chao("laje", *ret(80, 432, 96, 480))
    chao("terra", *ret(96, 408, 246, 484))
    chao("ladrilho", *ret(96, 436, 208, 484), h=.1)
    frente(80, 416, 96, ("T", {"chama": 60, "frente": .5}), "P", "P", "P", ("P", {"mat": "verde"}))
    lado(224, 410, 240, 428, 92)
    fogao(104, 448)
    fogao(152, 448)
    tonel(208, 428)
    for x in (80, 88.5):
        bloco(M["couro"], mapa, x + .3, x + 7.3, 424, 430, 0, 13, .8)
        bloco(M["mogno"], mapa, x + .3, x + 7.3, 424, 430.4, 2, 4, .4)
    for x in (200, 216):
        barril(x, 486, 5.5, 12)


def dormitorio():
    """Cenas 22, 23 e 25: o dormitório dos guardas."""
    chao("laje", *ret(360, 128, 700, 440))
    frente(464, 160, 96, ("T", {"chama": 60, "frente": 4}), ("A", {"porta": "corredor", "corta": 16}), ("T", {"chama": 60, "frente": 4}))
    for x in (400, 560):
        frente(x, 144, 96, *((("I", {"mat": "verde", "frente": 4}), ("P", {"mat": "verde", "brasao": 52})) if x == 400 else (("P", {"mat": "verde", "brasao": 52}), ("I", {"mat": "verde", "frente": 4}))))
    lado(448, 138, 464, 154, 86)
    lado(544, 154, 560, 138, 86)
    meiofio(416, 141, 423, 184)
    meiofio(584, 141, 591, 184)
    escada(416, 184, 592, 192)
    escada(480, 192, 528, 208)
    armadura(448, 207)
    armadura(560, 207)
    balaustrada(400, 512, 240, "O")
    balaustrada(560, 608, 240, "E")
    frente(400, 304, 64, ("P", {"mat": "verde", "corta": 0}), ("P", {"corta": 0}), ("P", {"corta": 0}), ("T", {"chama": 56, "frente": .5, "corta": 0}))
    frente(560, 304, 64, ("T", {"chama": 56, "frente": 4, "corta": 0}), ("P", {"corta": 0}))
    escada(519, 240, 553, 320)
    for x in (516, 556):
        corrimao(x, 216, 320)
    lado(368, 330, 400, 298, 152, 2)
    lado(608, 298, 624, 314, 136)
    frente(624, 312, 152, ("I", {"mat": "verde", "frente": 12}), ("P", {"mat": "verde"}))
    lado(672, 314, 688, 330, 136)
    for x, d in ((424, 350), (472, 350), (408, 446), (456, 446)):
        cama(x, d, 46)
    tonel(656, 334)
    barril(680, 367)
    barril(680, 399)
    mesa(560, 370, 608, 438)
    cadeira(584, 361, 0)
    for d in (395, 427):
        cadeira(538, d, 1)
        cadeira(630, d, 3)


def patamar(dx):
    chao("pedrinha", *ret(24 + dx, 700, 248 + dx, 812), h=-.05)
    alcova(96 + dx, 768)
    nicho(64 + dx, 768)
    nicho(208 + dx, 768)


def quarto(dx, rei):
    chao("pedrinha", *ret(264 + dx, 740, 472 + dx, 810), h=-.05)
    chao("laje", *ret(264 + dx, 640, 472 + dx, 745))
    frente(304 + dx, 672, 96, "I", ("P", {"vao": "janela"}), "P", ("P", {"vao": "janela"}), "I")
    lado(272 + dx, 696, 304 + dx, 664, 96, 2)
    lado(432 + dx, 664, 464 + dx, 696, 96, 2)
    tapete(336 + dx, 688, 448 + dx, 736)
    cama(392 + dx, 719, 46)
    toalha(320 + dx, 688, 352 + dx, 720)
    poltrona(296 + dx, 712, 1)
    if rei:
        jarra(343 + dx, 731, 13, .95)
        armadura(448 + dx, 734)
    else:
        jarra(328 + dx, 714, 13, .95)
        roca(440 + dx - 2, 731)
    for a, b, d in ((272, 306, 735), (306, 430, 743), (430, 464, 735)):
        escada(a + dx, d, b + dx, d + 10, 10)
    escada(352 + dx, 752, 384 + dx, 768)
    tapete(320 + dx, 784, 416 + dx, 812, "NLO")


def corredor(x0, porta):
    """porta = o lado da porta fechada: 'E'squerda ou 'D'ireita."""
    chao("pedrinha", *ret(x0 - 8, 900, x0 + 328, 985), h=-.05)
    A, B = ("A", {"porta": "madeira", "corta": 16}), ("A", {"corta": 16})
    a, b = (A, B) if porta == "E" else (B, A)
    frente(x0 + 32, 928, 96, "T", a, "T", ("P", {"brasao": 60}), ("I", {"mat": "verde"}), ("I", {"mat": "verde"}), ("P", {"brasao": 60}), "T", b, "T")
    lado(x0, 956, x0 + 16, 940, 92)
    lado(x0 + 16, 940, x0 + 32, 924, 92, 1, "parede")
    lado(x0 + 288, 924, x0 + 304, 940, 92, 1, "parede")
    lado(x0 + 304, 940, x0 + 320, 956, 92)


def deposito_a():
    chao("pedrinha", *ret(40, 120, 232, 212), h=-.05)
    frente(64, 144, 96, "P", "T", ("A", {"porta": "corredor", "corta": 16}), "T", "P")
    lado(48, 156, 64, 140, 92)
    lado(208, 140, 224, 156, 92)
    lancas(65, 95, 148)
    caixa(176, 160)
    pilha(80, 200)
    roca(168, 220)


def deposito_b():
    chao("pedrinha", *ret(24, 400, 248, 484), h=-.05)
    frente(64, 432, 96, "P", "T", ("A", {"porta": "corredor", "corta": 16}), "T", "P")
    frente(32, 416, 96, ("I", {"mat": "verde", "frente": 4}))
    frente(224, 416, 96, ("I", {"mat": "verde", "frente": 4}))
    lado(48, 414, 64, 430, 92)
    lado(208, 430, 224, 414, 92)
    lancas(177, 207, 436)
    pilha(64, 488)
    caixa(112, 496)
    caixa(128, 496)
    caixa(224, 448)
    caixa(224, 464)
    potes(208, 464)
    armadura(160, 493)
    armadura(192, 493)


def deposito_c():
    chao("pedrinha", *ret(56, 650, 216, 772), h=-.05)
    frente(96, 672, 96, "T", ("A", {"porta": "corredor", "corta": 16}), "T")
    lado(64, 698, 96, 666, 96, 2, "parede")
    lado(176, 666, 208, 698, 96, 2, "parede")
    pilha(64, 744)
    pilha(144, 776)
    potes(64, 768)
    armadura(97, 779)
    armadura(128, 782)


def passagem(x0, d, fim):
    """Corredor comprido: arco no alto, lajes nos dois lados."""
    chao("pedrinha", *ret(x0 - 8, d - 20, x0 + 88, fim + 8), h=-.05)
    for x in (x0, x0 + 64):
        chao("laje", *ret(x, d + 8, x + 16, fim - 16))
    frente(x0, d, 96, "T", ("A", {"corta": 16}), "T")


def deposito_rei():
    chao("laje", *ret(712, 96, 968, 312))
    frente(800, 112, 96, ("P", {"brasao": 52}), "T", ("P", {"brasao": 52}))
    lado(784, 206, 800, 190, 104, 1, "parede")
    lado(880, 190, 896, 206, 104, 1, "parede")
    for x in (752, 896):
        frente(x, 208, 112, ("P", {"mat": "verde", "brasao": 68}))
    lado(720, 236, 752, 204, 108, 2)
    lado(928, 204, 960, 236, 108, 2)
    tapete(800, 128, 880, 176)
    escada(800, 176, 880, 200)
    tapete(816, 224, 864, 287)
    tonel(768, 222)
    jarra(792, 222, 0, 1.2)
    caixa(800, 240)
    potes(752, 240, 6)
    pilha(752, 264)
    roca(775, 287, 16)
    barril(744, 256)
    for d in (224, 240):
        potes(864, d)
    pilha(880, 216)
    lancas(881, 911, 257)
    jarra(920, 254, 0, 1.2)
    jarra(938, 254, 0, 1.2)
    potes(896, 272)
    barril(920, 281)


def escadaria():
    chao("pedrinha", *ret(792, 410, 888, 632), h=-.05)
    for x in (800, 864):
        chao("laje", *ret(x, 440, x + 16, 464))
    frente(800, 432, 96, "T", ("A", {"porta": "madeira", "corta": 16}), "T")
    escada(807, 472, 873, 528)
    for x in (804, 876):
        corrimao(x, 448, 528)


def despensa():
    chao("pedrinha", *ret(376, 530, 600, 648), h=-.05)
    frente(416, 576, 96, "T", "P", "T", "P", "T")
    frente(544, 544, 96, ("A", {"corta": 16}))
    lado(384, 602, 416, 570, 96, 2, "parede")
    lado(528, 572, 544, 556, 92, 1, "parede")
    pilha(416, 600)
    potes(464, 592)
    potes(464, 608, 4)
    potes(416, 640, 4)
    tonel(496, 592)
    barril(408, 624)
    lancas(448, 463, 639, 3)
    jarra(472, 622, 0, 1.2)


def patio():
    chao("pedrinha", *ret(344, 740, 648, 968), h=-.05)
    chao("laje", *ret(352, 856, 464, 888))
    frente(368, 864, 96, "T", ("A", {"porta": "corredor", "corta": 16}), "T")
    lado(352, 878, 368, 862, 92)
    lado(448, 862, 464, 878, 92)
    escada(352, 888, 464, 896)
    escada(384, 896, 432, 912)
    lado(464, 908, 480, 924, 92, 1, "parede")
    frente(480, 928, 96, "T")
    lado(496, 924, 512, 908, 92, 1, "parede")
    frente(528, 768, 96, ("A", {"porta": "madeira", "corta": 16}))
    lado(512, 796, 528, 780, 108, 1, "parede")
    lado(576, 780, 592, 796, 108, 1, "parede")
    lado(592, 912, 608, 928, 96, 1, "parede")
    frente(608, 928, 96, "P")


def guarita():
    """Cena 29."""
    chao("pedrinha", *ret(8, 100, 248, 204), h=-.05)
    frente(32, 128, 96, ("P", {"brasao": 52}), "T", ("A", {"porta": "corredor", "corta": 16}), "T", ("P", {"brasao": 52}), "T", "P")
    lado(16, 140, 32, 124, 92)
    lado(224, 124, 240, 140, 92)
    mesa(160, 112, 192, 160, 25)
    cadeira(216, 152, 3)
    lancas(192, 208, 127, 3)


def galeria():
    """Cena 441."""
    chao("pedrinha", *ret(24, 110, 424, 212), h=-.05)
    frente(64, 144, 96, ("I", {"mat": "verde"}), ("P", {"brasao": 52}), ("T", {"chama": 64}), ("A", {"porta": "corredor", "corta": 16}), ("T", {"chama": 64}))
    frente(256, 144, 96, ("T", {"chama": 64}), ("A", {"porta": "madeira", "corta": 16}), ("T", {"chama": 64}), ("P", {"brasao": 52}), ("I", {"mat": "verde"}))
    lado(32, 172, 64, 140, 92, 2)
    lado(384, 140, 416, 172, 92, 2)
    lado(192, 138, 208, 122, 96)
    lado(240, 122, 256, 138, 96)
    frente(208, 126, 108, ("P", {"mat": "verde", "brasao": 50}))
    armadura(224, 142)
    tapete(96, 160, 352, 207)


def bau(x0, d1, w=16.0):
    """Baú de madeira com cintas de ferro; aberto quando a planta é desenhada com a "porta" aberta."""
    F = lambda u, p, h: mapa(x0 + u, d1 - 1 + p / R2, h)
    f = 11.0
    bloco(M["mogno"], F, .8, w - .8, -f, 0, 0, 2 if ABERTA else 7.5, .4)
    if ABERTA:
        bloco(M["fundo"], F, 2, w - 2, -f + 1.2, -1.2, 2, 3, 0)
        for p0, p1 in ((-f, -f + 1.2), (-1.2, 0)):
            bloco(M["porta"], F, .8, w - .8, p0, p1, 2, 7.5, .3)
        for u in (.8, w - 2):
            bloco(M["porta"], F, u, u + 1.2, -f, 0, 2, 7.5, .3)
    c = (-f, 7.5) if ABERTA else (-f / 2, 7.5)
    n, v, q = 9, [], []
    for i in range(n + 1):                                                    # a tampa em meia-volta (aberta: virada para trás)
        a = math.pi * i / n
        p, h = -math.cos(a) * f / 2, math.sin(a) * 5
        if ABERTA:
            p, h = -h - .5, p + f / 2
        v += [F(u, c[0] + p, c[1] + h) for u in (.6, w - .6)]
    for i in range(n):
        q.append([2 * i, 2 * i + 1, 2 * i + 3, 2 * i + 2])
    em(M["porta"]).junta(v, q + [list(range(0, 2 * n + 2, 2)), list(range(1, 2 * n + 2, 2))], 1.0)
    for u in (1.6, w / 2 - 1, w - 3.6):                                       # as cintas
        bloco(M["ouro"], F, u, u + 2, -.2, .5, 0, 7.5, .2)
        if not ABERTA:
            tubo(M["ouro"], [F(u + 1, c[0] - math.cos(math.pi * i / n) * (f / 2 + .2), c[1] + math.sin(math.pi * i / n) * 5.2) for i in range(n + 1)], .8)
    if not ABERTA:
        bloco(M["ouro"], F, w / 2 - 1.8, w / 2 + 1.8, .2, 1.2, 5, 9, .4)


def grilhoes(x, d, x1, d1):
    """Bola de ferro com a corrente e as duas argolas."""
    F = lambda u, p, h: mapa(x + u, d + p / R2, h)
    volta(M["ferrugem"], F, 0, 0, [(5 - 5.0 * math.cos(math.pi * i / 12), max(.05, 6.8 * math.sin(math.pi * i / 12))) for i in range(13)], 24, 1.0)
    for (a, b) in ((x1, d1 - 12), (x1 - 3, d1)):
        for i in range(8):                                                    # elos, um deitado e um de pé
            t = (i + .5) / 8
            px, pd = x + 6 + (a - x - 9) * t, d + (b - d) * t + math.sin(t * 6) * 1.2
            tubo(M["aco"], [mapa(px + math.cos(k * math.pi / 5) * 1.5, pd + (0 if i % 2 else math.sin(k * math.pi / 5) * .9), .9 + (math.sin(k * math.pi / 5) * .9 if i % 2 else 0)) for k in range(11)], .38, 6)
        tubo(M["aco"], [mapa(a + math.cos(k * math.pi / 9) * 3.1, b + math.sin(k * math.pi / 9) * 2.5, 1.1) for k in range(19)], .8, 7)


def rachadura(F, u, h, s=1.0):
    """Reboco caído: o escuro por trás das pedras."""
    for a, b, c, e in ((-2, 2.5, 3, 8), (0, 3, -1, 3), (-3.5, -1, 6, 9), (1, 3.4, -5, -2), (2, 4, 1, 4.5)):
        bloco(M["fundo"], F, u + a * s, u + b * s, 0, 1.5, h + c * s, h + e * s, .9, treme=.5)


def cela():
    """Cena 30: a cela da torre (parede de pedra bruta, bola de ferro, corda e baú)."""
    chao("fundo", *ret(62, 90, 194, 190), h=-1.5)
    for d in range(92, 188, 8):                                               # lajes brutas, desencontradas
        u, fim = (62, 194) if d < 180 else (86, 122)
        if d % 16:
            bloco(M["fria"], CHAO, u, u + 7.6, (d + .25) * R2, (d + 7.75) * R2, -2, 0, .7, treme=.25)
            u += 8
        while u < fim - 1:
            l = min(RND.choice((8, 16, 16, 16)), fim - u)
            bloco(M["fria"], CHAO, u + .2, u + l - .2, (d + .25) * R2, (d + 7.75) * R2, -2, 0, .7, treme=.25)
            u += l
    F = Parede(63, 94, 193, 94)
    bloco(M["fundo"], F, 0, F.larg, -8, -5, 0, 56, 0)
    pedras(M["fria"], F, 0, F.larg, 7, 49, -1, fiada=7.5)
    bloco(M["topo"], F, 0, F.larg, -7, 1, 49, 56, .6)
    u = 0
    while u < F.larg - 1:                                                     # rodapé e beira de cima
        l = min(RND.uniform(12, 20), F.larg - u)
        bloco(M["fria"], F, u + .2, u + l - .2, -4, 3.2, 0, 4.2, .9)
        bloco(M["fria"], F, u + .2, u + l - .2, -4, 1.6, 4.2, 7.5, .7)
        bloco(M["fria"], F, u + .2, u + l - .2, -5, 1.8, 46.5, 50, .8)
        u += l
    rachadura(F, 61, 37)
    rachadura(F, 123, 34, .7)
    tubo(M["ferro"], [F(104.5, -1, 38), F(104.5, 2.5, 38.6)], .9)             # a corda no prego
    for k, (rx, rh) in enumerate(((6.3, 9.0), (5.0, 7.6), (6.0, 8.2))):
        tubo(M["couro"], [F(104.5 + math.sin(a * math.pi / 12) * rx, 1.6 + k * .5, 38 - rh + math.cos(a * math.pi / 12) * rh) for a in range(25)], .85, 7)
    tubo(M["couro"], [F(99, 2.4, 27), F(98, 2.4, 22), F(98.6, 2.4, 17.5)], .85, 7)
    bloco(M["ferro"], F, 107, 109.6, 1.4, 2.8, 16, 23, .5)
    grilhoes(88, 108, 105, 117)
    bau(176, 112)


PLANTAS = {
    "cela": dict(porta=(184, 112), ver=(180, 108), cena=30, area=(40, 24, 176, 176), frio=True, monta=cela),
    "salao": dict(porta=(504, 672), cena=21, igual="38,79", ano600=(120, "206"), area=(112, 32, 784, 864), monta=entrada),
    "jantar": dict(cena=22, igual="23,25", ano600=(121, "122,123,124"), area=(16, 32, 304, 464), monta=jantar),
    "dormitorio": dict(cena=22, igual="23,25", ano600=(121, "122,123,124"), area=(352, 32, 352, 416), monta=dormitorio),
    "patamar_o": dict(cena=22, igual="23,25", ano600=(121, "122,123,124"), area=(16, 640, 240, 176), monta=lambda: patamar(0)),
    "patamar_l": dict(cena=22, igual="23,25", ano600=(121, "122,123,124"), area=(768, 640, 240, 176), monta=lambda: patamar(752)),
    "quarto_rei": dict(cena=22, igual="23,25", ano600=(121, "122,123,124"), area=(256, 560, 224, 256), monta=lambda: quarto(0, True)),
    "quarto_rainha": dict(cena=22, igual="23,25", ano600=(121, "122,123,124"), area=(544, 560, 224, 256), monta=lambda: quarto(288, False)),
    "deposito_a": dict(cena=26, igual="440,486,487,488,489", ano600=(468, "480"), area=(32, 32, 208, 184), monta=deposito_a),
    "deposito_b": dict(cena=26, igual="440,486,487,488,489", ano600=(468, "480"), area=(16, 304, 240, 184), monta=deposito_b),
    "deposito_c": dict(cena=26, igual="440,486,487,488,489", ano600=(468, "480"), area=(48, 560, 176, 216), monta=deposito_c),
    "passagem_a": dict(cena=26, igual="440,486,487,488,489", ano600=(468, "480"), area=(512, 0, 112, 424), monta=lambda: passagem(528, 112, 416)),
    "passagem_b": dict(cena=26, igual="440,486,487,488,489", ano600=(468, "480"), area=(784, 640, 112, 360), monta=lambda: passagem(800, 752, 992)),
    "deposito_rei": dict(cena=26, igual="440,486,487,488,489", ano600=(468, "480"), area=(712, 0, 256, 320), monta=deposito_rei),
    "escadaria": dict(porta=(840, 432), cena=26, igual="440,486,487,488,489", ano600=(468, "480"), area=(784, 320, 112, 312), monta=escadaria),
    "despensa": dict(cena=26, igual="440,486,487,488,489", ano600=(468, "480"), area=(376, 440, 232, 208), monta=despensa),
    "patio": dict(porta=(552, 768), cena=26, igual="440,486,487,488,489", ano600=(468, "480"), area=(344, 664, 304, 304), monta=patio),
    "galeria": dict(porta=(296, 144), cena=441, area=(24, 8, 400, 208), monta=galeria),
    "guarita": dict(cena=29, area=(8, 16, 240, 192), monta=guarita),
    "corredor_o": dict(porta=(344, 928), cena=22, igual="23,25", ano600=(121, "122,123,124"), area=(80, 816, 352, 176), monta=lambda: (corredor(96, "D"), tapete(160, 944, 368, 984, "NLO"))),
    "corredor_l": dict(porta=(680, 928), cena=22, igual="23,25", ano600=(121, "122,123,124"), area=(592, 816, 352, 176), monta=lambda: (corredor(608, "E"), tapete(656, 944, 880, 984, "NLO"))),
}
# a beira do chão por onde se sai (no mapa do jogo ela avança 8 pontos ali): o motor põe a seta dourada
SAIDAS = {"salao": [(504, 869), (504, 548)], "patamar_o": [(168, 805)], "patamar_l": [(856, 805)], "quarto_rei": [(344, 805)], "quarto_rainha": [(680, 805)],
          "passagem_a": [(568, 417)], "passagem_b": [(840, 993)], "deposito_rei": [(840, 308)], "escadaria": [(840, 625)], "guarita": [(88, 197)], "cela": [(104, 184)]}
DIST = 5000


def lado_da(w, h):
    """O que a imagem mostra em volta do meio da sala: embaixo está mais perto da câmera e ocupa mais."""
    a = DIST / (DIST - h / 2)
    m = lambda q: math.ceil(q / 4) * 4
    return -m(w / 2 * a + 4), -m(h / 2), m(w / 2 * a + 4), m(h / 2 * a + 4)


def tronos():
    """O pedaço do salão (pontos da imagem) onde ficam os tronos: no ano 600 são dois."""
    x, y, w, h = PLANTAS["salao"]["area"]
    l = lado_da(w, h)
    return [round((a - b) * K) for a, b in ((440 - x - w / 2, l[0]), (324 - y - h / 2, l[1]), (568 - x - w / 2, l[0]), (452 - y - h / 2, l[1]))]


def vao(nome):
    """O pedaço da imagem (de 0 a 1) onde fica a porta de madeira da sala, em pontos inteiros."""
    x, y, w, h = PLANTAS[nome]["area"]
    l = lado_da(w, h)
    px, pd = PLANTAS[nome]["porta"]
    W, H = (l[2] - l[0]) * K, (l[3] - l[1]) * K
    a = [math.floor((px - 34 - x - w / 2 - l[0]) * K), math.floor((pd - 96 - y - h / 2 - l[1]) * K)]
    return [max(0, a[0]), max(0, a[1]), min(W, a[0] + 68 * K), min(H, a[1] + 116 * K)], W, H


def principal(a):
    global ABERTA, ANO600
    p = PLANTAS[a[0]]
    parte = tuple(map(float, a[3:7])) if len(a) > 6 else None
    if a[3:] == ["porta"]:
        ABERTA = True
        q, W, H = vao(a[0])
        parte = (q[0] / W, q[1] / H, q[2] / W, q[3] / H)
    if a[3:] == ["600"]:
        ANO600 = True
        _, W, H = vao(a[0])
        q = tronos()
        parte = (q[0] / W, q[1] / H, q[2] / W, q[3] / H)
    materiais()
    p["monta"]()
    fecha()
    C.luz(forca=1.25, claro=.46, sol=(.86, .90, 1.0), ceu=(.60, .62, .72), altura=58, lado=-24, macio=14)
    bpy.context.scene.world.cycles_visibility.camera = False
    for i, (o, cor, w) in enumerate(LUZES):
        l = bpy.data.lights.new("fogo%d" % i, "POINT")
        l.energy, l.color, l.shadow_soft_size = w, cor, 5
        q = bpy.data.objects.new(l.name, l)
        q.location = o
        bpy.context.scene.collection.objects.link(q)
    x, y, w, h = p["area"]
    print("medidas", *C.camera(x + w / 2, y + h / 2, DIST, K, *lado_da(w, h)), flush=True)
    C.grava(a[1], int(a[2]) if len(a) > 2 else 48, parte)


if __name__ == "__main__":
    principal(sys.argv[1:])
