"""A Catedral de Manoria (cena 131): salas escritas em medidas do mapa, com as peças do castelo.
    blender -b --factory-startup -P catedral.py -- altar|nave|esquerda|direita|corredor SAIDA.exr [amostras]
Os objetos do Hi3D (altar.glb, gargula.glb, orgao.glb) ficam fora do Git, na pasta ref/ de onde se roda (ou em CATEDRAL_REF).
Depois: instala.py SAIDA.exr FOTO SALAS CENA NOME T D DIST K X0 Y0 area=X,Y,L,A
    altar: 131 catedral_altar 352 318 5000 4 -112 -124 area=248,192,208,248
    nave:  129 catedral_nave  128 264 5000 4 -116 -240 area=24,24,208,480
    esquerda: 131 catedral_esquerda 112 332 5000 4 -96 -108 area=24,224,176,216
    direita:  131 catedral_direita  592 332 5000 4 -96 -108 area=504,224,176,216
    corredor: 131 catedral_corredor 352 112 5000 4 -324 -88 area=40,24,624,176"""
import math, os, sys
import bpy
from mathutils import Matrix, Vector
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__))))
import castelo as S
from castelo import M, liso, Parede, bloco, chao, ret, tapete, painel, pilastra, tocha, tubo, volta, mapa, R2


def velas(F, u, h):
    """O par de velas no suporte de ferro."""
    bloco(M["ferro"], F, u - 6, u + 6, 0, 5, h - 9, h - 7.5, .4)
    for a in (-3.6, 3.6):
        tubo(M["linho"], [F(u + a, 3.5, h - 7.5), F(u + a, 3.5, h)], 1.5, 8)
        volta(M["miolo"], F, u + a, 3.5, [(h + .3, .9), (h + 1.8, 1.4), (h + 4.6, .15)], 8, 1.0)
    S.LUZES.append((F(u, 14, h + 4), (1.0, .55, .22), 26000))


def trecho(x0, x1, d, alto, chama=None):
    F = Parede(x0, d, x1, d)
    painel(F, alto, "parede")
    if chama:
        velas(F, F.larg / 2, chama)


def pilar(x, w, d, alto):
    pilastra(Parede(x, d, x + w, d), alto, None, larg=w)


def espinho(x, d):
    F = lambda u, p, h: mapa(x + u, d + p / R2, h)
    volta(M["aco"], F, 0, 0, [(0, 6.0), (2, 5.2), (8, 2.6), (15, .2)], 10, 1.0)


def modelo(nome, x0, x1, d_frente, h=0.0, achata=1.0):
    """Um objeto do Hi3D (ref/NOME.glb), de x0 a x1 no mapa, com o pé da frente na linha d_frente.
    Fundo e altura levam a raiz de 2 do cenário (câmera a 45 graus)."""
    antes = set(bpy.data.objects)
    bpy.ops.import_scene.gltf(filepath=os.path.join(os.environ.get("CATEDRAL_REF", "ref"), nome + ".glb"))
    novos = [o for o in bpy.data.objects if o not in antes]
    malhas = [o for o in novos if o.type == "MESH"]
    bpy.context.view_layer.update()
    pts = [o.matrix_world @ Vector(c) for o in malhas for c in o.bound_box]
    mn = [min(p[i] for p in pts) for i in range(3)]
    mx = [max(p[i] for p in pts) for i in range(3)]
    a, b = Vector(mapa(x0, d_frente, h)), Vector(mapa(x1, d_frente, h))
    s = (b.x - a.x) / (mx[0] - mn[0])
    M4 = (Matrix.Translation(((a.x + b.x) / 2, a.y, a.z)) @ Matrix.Diagonal((s, s * R2 * achata, s * R2 * achata, 1))
          @ Matrix.Translation((-(mn[0] + mx[0]) / 2, -mn[1], -mn[2])))
    for o in malhas:
        mundo = o.matrix_world.copy()
        o.parent = None
        o.data.transform(M4 @ mundo)
        o.matrix_world = Matrix()


def bau_roxo(x, d):
    """Os baús da catedral: roxos com cintas de prata."""
    antes = {k: M[k] for k in ("mogno", "porta", "ferro", "ouro")}
    M.update(mogno=liso("bau_roxo", (.09, .022, .16), .5, varia=.3), porta=liso("bau_tampa", (.17, .045, .28), .45, varia=.3),
             ferro=liso("bau_prata", (.55, .56, .62), .3, .9, varia=.2), ouro=liso("bau_fecho", (.72, .73, .8), .3, .9, varia=.2))
    S.bau(x, d)
    M.update(antes)


def altar():
    cores()
    chao("dourado", *ret(254, 270, 448, 418), h=-.05)
    # as paredes, de fora para o meio
    trecho(255, 290, 300, 66, 36); trecho(415, 448, 300, 66, 36)
    rodape(255, 290, 300); rodape(415, 448, 300)
    pilar(290, 13, 306, 90); pilar(400, 15, 306, 90)
    trecho(303, 321, 286, 72); trecho(383, 400, 286, 72)
    pilar(321, 15, 288, 92); pilar(368, 15, 288, 92)
    trecho(336, 368, 284, 82, 52)
    for x, w, d, alto in ((290, 13, 306, 90), (321, 15, 288, 92), (368, 15, 288, 92), (400, 15, 306, 90)):
        modelo("gargula", x - 1.5, x + w + 1.5, d + 12, alto - 36)
    # o estrado e o altar
    for i, (x0, d0, x1, d1) in enumerate(((305, 288, 399, 348), (310, 290, 394, 343))):
        bloco(M["escura"], lambda u, p, h: mapa(u, p, h), x0, x1, d0, d1, i * 2.0, i * 2.0 + 2, .6)
    tapete(313, 290, 391, 335, h=4.8)
    modelo("altar", 322, 382, 322, 4.0, achata=.68)
    tapete(257, 312, 302, 350); tapete(402, 306, 447, 350)
    tapete(336, 401, 368, 432, "SLO")
    modelo("orgao", 255, 289, 335)
    bau_roxo(417, 318)
    for d, faixas in ((362, ((258, 303), (339, 369), (402, 448))), (377, ((258, 448),)), (392, ((291, 416),))):
        for a, b in faixas:
            for x in range(a, b - 5, 13):
                espinho(x + 5, d)


def cores():
    """Os materiais da catedral, nas cores do jogo: piso dourado-escuro, laje azul, ladrilho verde e rodapé de madeira."""
    M["dourado"] = S.chao_pedrinha("dourado", (.115, .085, .033), (.36, .27, .105))
    M["azul"] = S.chao_laje("azul", (.030, .052, .085), (.105, .165, .240))
    M["jade"] = S.chao_laje("jade", (.008, .070, .055), (.035, .235, .180))
    M["roxo"] = M["vermelho"]


def rodape(x0, x1, d, alto=9.0):
    """A barra de madeira com calços ao pé da parede."""
    F = Parede(x0, d, x1, d)
    bloco(M["mogno"], F, 0, F.larg, 0, 3.4, 0, alto, .6)
    bloco(M["porta"], F, 0, F.larg, 3.4, 4.4, alto - 2.4, alto - .6, .4)
    for u in range(3, int(F.larg) - 3, 10):
        bloco(M["porta"], F, u, u + 3, 3.4, 5.0, 1, alto - 2.4, .5)


def vitral(x0, x1, d, h0, h1):
    """A janela em arco do fundo: vidros coloridos acesos por trás e o chumbo entre eles (desenho próprio)."""
    F = Parede(x0, d, x1, d)
    w = F.larg
    c, r = w / 2, w / 2 - 2
    nasce = h1 - r - 2
    cor = lambda n, rgb, f=1.6: M.setdefault("vidro_" + n, S.brasa("vidro_" + n, rgb, f * .55))
    ceu, luz, ouro = cor("ceu", (.20, .55, .75)), cor("luz", (.95, .93, .80), 2.2), cor("ouro", (.95, .68, .10))
    rosa, verde, azul = cor("rosa", (.80, .16, .30)), cor("verde", (.06, .45, .22)), cor("azul", (.08, .12, .60))

    def vidro(mat, pontos, p=2.0):
        v = [F(u, p, h) for u, h in pontos]
        S.em(mat).junta(v, [list(range(len(v)))], 1.0)
        for (ua, ha), (ub, hb) in zip(pontos, pontos[1:] + pontos[:1]):
            tubo(M["ferro"], [F(ua, p + .5, ha), F(ub, p + .5, hb)], .55, 6)
    roda = lambda uc, hc, ra, n=10: [(uc + math.cos(2 * math.pi * i / n) * ra, hc + math.sin(2 * math.pi * i / n) * ra) for i in range(n)]
    bloco(M["fundo"], F, -2, w + 2, -6, 1.0, h0 - 2, h1 + 2, 0)
    vidro(ceu, [(2, h0), (w - 2, h0), (w - 2, nasce)] + [(c + math.cos(a) * r, nasce + math.sin(a) * r) for a in (math.pi * i / 8 for i in range(1, 8))] + [(2, nasce)], 1.6)
    alt = nasce - h0
    vidro(luz, roda(c, nasce + r * .15, r * .62, 14), 2.0)                                   # o halo
    vidro(ouro, [(c - 7, h0 + alt * .72), (c + 7, h0 + alt * .72), (c + 10, h0 + alt * .18), (c - 10, h0 + alt * .18)], 2.4)  # o manto
    vidro(luz, [(c - 3, h0 + alt * .72), (c + 3, h0 + alt * .72), (c + 4, h0 + alt * .18), (c - 4, h0 + alt * .18)], 2.8)
    vidro(rosa, roda(c, h0 + alt * .84, 4.2), 3.0)                                           # a cabeça
    for s_ in (-1, 1):
        vidro(azul, [(c + s_ * 7, h0 + alt * .70), (c + s_ * 13, h0 + alt * .48), (c + s_ * 9, h0 + alt * .30)], 2.6)
        vidro(rosa, roda(c + s_ * 8, h0 + alt * .11, 3.4, 8), 2.6)
        vidro(verde, [(c + s_ * 3, h0 + 1), (c + s_ * 13, h0 + 1), (c + s_ * 12, h0 + alt * .22)], 2.4)
    for h in range(int(h0) + 10, int(nasce), 11):                                           # as travessas de chumbo
        tubo(M["ferro"], [F(2, 3.4, h), F(w - 2, 3.4, h)], .35, 6)
    tubo(M["ferro"], [F(c, 1.9, nasce + r * .15), F(c, 1.9, h1 - 2)], .35, 6)
    S.arco(M["moldura"], F, c, r + 1.5, nasce, -1, 5, 4.0, n=13)
    for u in (-1.5, w - 2.5):
        bloco(M["moldura"], F, u, u + 4, -1, 5, h0 - 3, nasce + 1, .6)
    bloco(M["moldura"], F, -3, w + 3, -1, 7, h0 - 6, h0 - 1, .8)
    S.LUZES.append((F(c, 34, (h0 + h1) / 2), (.85, .85, 1.0), 30000))


def banco(x0, x1, d):
    """Banco comprido virado para o altar: daqui se vê o encosto de tábuas e as duas pontas. d = a linha do encosto no chão."""
    F = lambda u, p, h: mapa(x0 + u, d + p / R2, h)
    w = x1 - x0
    bloco(M["porta"], F, 2, w - 2, -17, -4, 5.0, 7.0, .5)                     # o assento
    for k in range(3):                                                        # o encosto, em tábuas
        bloco(M["mogno" if k % 2 else "porta"], F, 2, w - 2, -4, -1.4, 3.0 + k * 3.6, 6.2 + k * 3.6, .7)
    for u in (0, w - 3):
        bloco(M["mogno"], F, u, u + 3, -5, 0, 0, 16, .8)
        bloco(M["mogno"], F, u, u + 3, -17, -14, 0, 9, .6)


def nave():
    """A nave (cena 129, sala de cima à esquerda): a primeira sala da catedral."""
    cores()
    chao("azul", *ret(30, 224, 226, 464), h=-.05)
    chao("azul", *ret(64, 464, 192, 480), h=-.05)
    chao("azul", *ret(112, 480, 144, 496), h=-.05)
    chao("dourado", *ret(30, 127, 226, 208), h=-.02)
    for x0, x1 in ((62, 96), (160, 194)):
        chao("jade", *ret(x0, 172, x1, 208))
    # o degrau de pedra de parede a parede, com o tapete por cima
    F = lambda u, p, h: mapa(u, p, h)
    bloco(M["moldura"], F, 30, 226, 208, 219, 0, 3.0, .7)
    bloco(M["escura"], F, 30, 226, 219, 224, 0, 1.4, .4)
    # as paredes, de fora para o meio
    trecho(30, 64, 127, 66); trecho(192, 226, 127, 66)
    rodape(30, 64, 127); rodape(192, 226, 127)
    trecho(79, 97, 111, 78, 46); trecho(159, 177, 111, 78, 46)
    rodape(79, 97, 111); rodape(159, 177, 111)
    trecho(111, 145, 104, 82)
    vitral(113, 143, 105, 14, 78)
    pilar(64, 15, 133, 92); pilar(177, 15, 133, 92); pilar(96, 16, 111, 96); pilar(144, 16, 111, 96)
    for x, w, d, alto in ((64, 15, 133, 92), (177, 15, 133, 92), (96, 16, 111, 96), (144, 16, 111, 96)):
        modelo("gargula", x - 1, x + w + 1, d + 12, alto - 38)
    # o estrado, os degraus e o altar
    for i, (x0, d0, x1, d1) in enumerate(((80, 111, 176, 172), (88, 113, 168, 163))):
        bloco(M["escura"], F, x0, x1, d0, d1, i * 2.0, i * 2.0 + 2, .6)
    tapete(89, 113, 167, 162, h=4.6)
    modelo("altar", 101, 155, 144, 4.0, achata=.68)
    # os tapetes
    tapete(32, 130, 78, 208, "NSLO"); tapete(178, 130, 224, 208, "NSLO")
    tapete(96, 175, 160, 210, "LO", h=.7); tapete(96, 224, 160, 460, "LO")
    tapete(96, 208, 160, 224, "LO", h=3.4)
    tapete(112, 459, 144, 480, "SLO", h=1.1)
    modelo("orgao", 31, 65, 160)
    for x0, x1 in ((25, 30), (226, 231)):                                     # as laterais: mureta de pedra com o friso de madeira
        bloco(M["escura"], F, x0, x1, 127, 464, 0, 9, .8)
        bloco(M["porta"], F, x0 + 1, x1 - 1, 127, 464, 9, 11, .4)
    for d in (318, 366, 414):
        for x0, x1 in ((64, 111), (145, 192)):
            banco(x0, x1, d)


def olho(F, u, h):
    """O enfeite dourado com a pedra vermelha na parede."""
    for r, p0, p1, mat in ((5.0, 0, 5.0, "ouro"), (3.4, 5.0, 6.0, "mogno"), (1.9, 6.0, 7.4, "vermelho")):
        bloco(M[mat], F, u - r, u + r, p0, p1, h - r, h + r, r * .8)
    bloco(M["ouro"], F, u - 1.2, u + 1.2, 0, 4, h - 9, h - 4.5, .6)


def lateral(dx, olho_na_direita):
    """As duas salinhas aos lados da sala do altar (cena 131): iguais, fora o lado do enfeite. dx = 0 na esquerda, 480 na direita."""
    cores()
    chao("azul", *ret(dx + 28, 296, dx + 196, 416), h=-.05)
    chao("azul", *ret(dx + 64, 416, dx + 80, 432), h=-.05)
    chao("azul", *ret(dx + 144, 416, dx + 160, 432), h=-.05)
    chao("azul", *ret(dx + 96, 240, dx + 128, 300), h=-.06)
    # o degrau de parede a parede
    F = lambda u, p, h: mapa(u, p, h)
    bloco(M["moldura"], F, dx + 28, dx + 196, 337, 345, 0, 2.6, .7)
    bloco(M["escura"], F, dx + 28, dx + 196, 345, 350, 0, 1.2, .4)
    # as paredes: de canto, retas, o vão, retas, de canto
    for x0, d0, x1, d1 in ((28, 327, 63, 303), (63, 303, 96, 303), (128, 303, 161, 303), (161, 303, 196, 327)):
        painel(Parede(dx + x0, d0, dx + x1, d1), 66, "parede")
    rodape(dx + 63, dx + 96, 303); rodape(dx + 128, dx + 161, 303)
    olho(Parede(dx + 128, 303, dx + 161, 303) if olho_na_direita else Parede(dx + 63, 303, dx + 96, 303), 24 if olho_na_direita else 9, 34)
    for x0, x1, d1 in ((24, 29, 416), (195, 200, 416)):
        bloco(M["escura"], F, dx + x0, dx + x1, 327, d1, 0, 9, .8)
        bloco(M["porta"], F, dx + x0 + 1, dx + x1 - 1, 327, d1, 9, 11, .4)
    tapete(dx + 96, 303, dx + 128, 337, "LO", h=.9)
    tapete(dx + 96, 337, dx + 128, 350, "LO", h=3.0)
    tapete(dx + 96, 350, dx + 128, 434, "LO", h=.9)


S.PLANTAS["esquerda"] = dict(cena=131, area=(24, 224, 176, 216), monta=lambda: lateral(0, True))
S.PLANTAS["direita"] = dict(cena=131, area=(504, 224, 176, 216), monta=lambda: lateral(480, False))
def corredor():
    """O corredor de cima (cena 131): a parede em degraus, igual dos dois lados do meio (x = 352)."""
    cores()
    chao("azul", *ret(48, 96, 656, 160), h=-.05)
    chao("azul", *ret(64, 160, 640, 176), h=-.05)
    for x0, x1 in ((80, 144), (176, 224), (288, 416), (480, 528), (560, 624)):
        chao("azul", *ret(x0, 176, x1, 192), h=-.05)
    # a metade esquerda da parede, e a direita espelhada
    meia = ((44, 140, 80, 120), (80, 120, 160, 120), (160, 120, 192, 97), (192, 97, 212, 97), (212, 97, 244, 120), (244, 120, 288, 120))
    for x0, d0, x1, d1 in meia:
        for a, b, c, e in ((x0, d0, x1, d1), (704 - x1, d1, 704 - x0, d0)):
            painel(Parede(a, b, c, e), 72, "parede")
            if b == e:
                rodape(a, c, b)
    painel(Parede(304, 118, 400, 118), 84, "parede")
    rodape(304, 400, 118)
    for x in (112, 576):
        pilar(x, 16, 122, 78)
    for x in (288, 400):
        pilar(x, 16, 123, 92)
        modelo("gargula", x - 1, x + 17, 135, 54)
    # o pergaminho na parede
    F = Parede(320, 118, 336, 118)
    bloco(M["linho"], F, 3, 13, 5, 6.2, 44, 58, .3)
    for h in (47, 50, 53):
        bloco(M["ferro"], F, 5, 11, 6.2, 6.5, h, h + .8, .1)
    # o degrau do meio e os tapetes
    bloco(M["moldura"], lambda u, p, h: mapa(u, p, h), 304, 400, 132, 143, 0, 2.6, .7)
    tapete(312, 120, 392, 132, "NLO"); tapete(320, 132, 384, 143, "LO", h=3.0); tapete(320, 143, 384, 176, "SLO")
    tapete(80, 128, 288, 158); tapete(416, 128, 624, 158)
    tapete(97, 158, 127, 176, "SLO", h=1.0); tapete(577, 158, 607, 176, "SLO", h=1.0)
    bau_roxo(258, 125); bau_roxo(274, 125)


S.PLANTAS["corredor"] = dict(cena=131, area=(40, 24, 624, 176), monta=corredor)
S.PLANTAS["nave"] = dict(cena=129, area=(24, 24, 208, 480), monta=nave)
S.PLANTAS["altar"] = dict(cena=131, area=(248, 196, 208, 244), monta=altar)
S.principal(sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else sys.argv[1:])
