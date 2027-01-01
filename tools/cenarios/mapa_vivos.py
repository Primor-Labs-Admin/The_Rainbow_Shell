"""O que se mexe sobre o mapa do mundo, modelado em 3D e entregue como imagem: as nuvens, a gaivota e a Epoch.

    blender -b --factory-startup -P tools/cenarios/mapa_vivos.py -- nuvens NUVENS.bin SAIDA.png [amostras]
    blender -b --factory-startup -P tools/cenarios/mapa_vivos.py -- gaivota SAIDA.png [amostras]
    blender -b --factory-startup -P tools/cenarios/mapa_vivos.py -- epoch SAIDA.png [amostras]
    blender -b --factory-startup -P tools/cenarios/mapa_vivos.py -- redemoinho SAIDA.png [amostras]

NUVENS.bin é o que o motor grava com CT_NUVENS_ESTADO: 512 x 256 pontos, só para saber ONDE fica cada nuvem; o desenho é nosso. A luz e a
câmera são as de mapa.py. Folhas de quadros: 4 pontos por pixel do jogo, da esquerda para a direita, de cima para baixo.
"""
import math
import os
import sys

import bpy
import numpy as np

A = sys.argv[sys.argv.index("--") + 1:]
K, R2 = 4, math.sqrt(2)
for o in list(bpy.data.objects):
    bpy.data.objects.remove(o)
S = bpy.context.scene


def cena(larg, alt, pontos_w, pontos_h, amostras):
    """Sol e céu de mapa.py; câmera a 45 graus sobre a origem, com `larg` unidades na horizontal."""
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
    c.type, c.sensor_fit, c.ortho_scale, c.clip_end = "ORTHO", "HORIZONTAL", larg, 4000
    o = bpy.data.objects.new("c", c)
    S.collection.objects.link(o)
    S.camera = o
    o.rotation_euler = (math.radians(45), 0, 0)
    o.location = (0, -900, 900)
    r = S.render
    r.resolution_x, r.resolution_y, r.resolution_percentage, r.film_transparent = pontos_w, pontos_h, 100, True
    r.image_settings.file_format, r.image_settings.color_mode, r.image_settings.color_depth = "PNG", "RGBA", "8"
    r.engine, S.cycles.max_bounces, S.cycles.volume_bounces = "CYCLES", 8, 6
    S.cycles.samples, S.cycles.use_denoising, S.cycles.filter_width = amostras, True, 1.2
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


def foto():
    """Desenha e devolve RGBA 0-1, de cima para baixo, sem a cor multiplicada pela transparência."""
    p = os.path.join(bpy.app.tempdir, "q.png")
    S.render.filepath = p
    bpy.ops.render.render(write_still=True)
    im = bpy.data.images.load(p)
    im.alpha_mode = "STRAIGHT"
    a = np.array(im.pixels[:], np.float32).reshape(im.size[1], im.size[0], 4)[::-1].copy()
    bpy.data.images.remove(im)
    return a


def grava(a, saida):
    h, w = a.shape[:2]
    a = a.copy()
    a[a[..., 3] < .004] = 0
    im = bpy.data.images.new("s", w, h, alpha=True)
    im.alpha_mode = "STRAIGHT"
    im.pixels = a[::-1].astype(np.float32).ravel()
    im.filepath_raw, im.file_format = os.path.abspath(saida), "PNG"
    im.save()
    print("pronto", saida, w, h)


def borra(a, s):
    r = int(s * 3)
    k = np.exp(-np.arange(-r, r + 1) ** 2 / (2 * s * s))
    k /= k.sum()
    for e in (0, 1):
        a = np.apply_along_axis(lambda v: np.convolve(np.pad(v, r, mode="wrap"), k, "valid"), e, a)
    return a


def mat(nome, cor, rug=.5, metal=0.0, emite=None, verniz=0.0):
    m = bpy.data.materials.new(nome)
    m.use_nodes = True
    b = m.node_tree.nodes["Principled BSDF"]
    b.inputs["Base Color"].default_value = (*[(v / 255) ** 2.2 for v in cor], 1)
    b.inputs["Roughness"].default_value, b.inputs["Metallic"].default_value = rug, metal
    b.inputs["Coat Weight"].default_value = verniz
    if emite:
        b.inputs["Emission Color"].default_value = (*[(v / 255) ** 2.2 for v in cor], 1)
        b.inputs["Emission Strength"].default_value = emite
    return m


def malha(nome, v, f, m, liso=True, pai=None):
    me = bpy.data.meshes.new(nome)
    me.from_pydata([tuple(map(float, q)) for q in v], [], f)
    me.materials.append(m)
    for p in me.polygons:
        p.use_smooth = liso
    o = bpy.data.objects.new(nome, me)
    o.parent = pai
    S.collection.objects.link(o)
    return o


def casca(fn, nu, nv, fecha_u=True):
    """Superfície fn(u, v) -> (x, y, z), u e v de 0 a 1."""
    v = [fn(i / nu, j / (nv - 1)) for j in range(nv) for i in range(nu)]
    f = [(j * nu + i, j * nu + (i + 1) % nu, (j + 1) * nu + (i + 1) % nu, (j + 1) * nu + i) for j in range(nv - 1) for i in range(nu if fecha_u else nu - 1)]
    return v, f


# ---------- as nuvens: montes de bolas cheias de névoa, com ruído comendo a borda
def nuvens(arq, saida, am):
    from scipy import ndimage as N
    m = np.fromfile(arq, np.uint8).reshape(256, 512) > 0
    cena(512, 256, 512 * K, 256 * K, am)
    t = bpy.data.materials.new("nevoa")
    t.use_nodes = True
    n, L = t.node_tree.nodes, t.node_tree.links
    n.clear()
    s, vol, g = n.new("ShaderNodeOutputMaterial"), n.new("ShaderNodeVolumePrincipled"), n.new("ShaderNodeNewGeometry")
    r1, r2 = n.new("ShaderNodeTexNoise"), n.new("ShaderNodeMapRange")
    r1.inputs["Scale"].default_value, r1.inputs["Detail"].default_value, r1.inputs["Roughness"].default_value = .13, 4, .55
    r2.inputs["From Min"].default_value, r2.inputs["From Max"].default_value, r2.inputs["To Max"].default_value = .36, .66, .42
    vol.inputs["Color"].default_value, vol.inputs["Anisotropy"].default_value = (1, 1, 1, 1), .15
    vol.inputs["Emission Color"].default_value, vol.inputs["Emission Strength"].default_value = (.80, .88, 1, 1), .012
    L.new(g.outputs["Position"], r1.inputs["Vector"])
    L.new(r1.outputs[0], r2.inputs[0])
    L.new(r2.outputs[0], vol.inputs["Density"])
    L.new(vol.outputs[0], s.inputs["Volume"])
    rot, k = N.label(N.binary_closing(N.binary_opening(m, iterations=2), iterations=2))
    for i in range(1, k + 1):
        y, x = np.nonzero(rot == i)
        if len(x) < 150:
            continue
        d = N.distance_transform_edt(rot == i)
        q = np.random.default_rng(100 + i)
        mb = bpy.data.metaballs.new("n%d" % i)
        mb.resolution = mb.render_resolution = 1.1
        ob = bpy.data.objects.new("n%d" % i, mb)
        S.collection.objects.link(ob)
        mb.materials.append(t)
        alvo = q.choice(len(x), 46, False)
        for e in alvo:
            r = max(2.2, d[y[e], x[e]] * .95) * q.uniform(.8, 1.15)
            b = mb.elements.new(type="BALL")
            sx, sy = x[e] - 256 + .5, 128 - y[e] - .5      # o lugar na imagem; a profundidade só dá volume
            fundo = q.uniform(-.5, .5) * r
            b.co = (sx, sy / R2 * 1.0 - fundo, sy / R2 + fundo)
            b.radius = r * 1.55
    a = foto()
    al = a[..., 3]
    som = np.roll(np.roll(borra(al, 9), 9 * K, 0), 5 * K, 1) * .30             # a sombra que a nuvem deixa no chão, já na mesma folha
    rot, k = N.label(al > .15)                                                 # (sem pingos soltos)
    al = al * np.isin(rot, 1 + np.flatnonzero(np.bincount(rot.ravel())[1:] > 2500)) if k else al
    al = np.minimum(al, borra(al, 1.1 * K / 2) * 1.25)
    al = np.clip(al, 0, 1) ** .9 * .80                                         # o mapa continua legível por baixo, como no jogo
    fim = al + som * (1 - al)
    rgb = np.where(fim[..., None] > 1e-4, (a[..., :3] * al[..., None] + np.array([.03, .06, .13]) * (som * (1 - al))[..., None]) / np.maximum(fim, 1e-4)[..., None], 0)
    grava(np.dstack([rgb, fim]), saida)


def folha(quadros, colunas, w, h, am, unidade=1.0):
    """Cada quadro liga os seus objetos e é fotografado numa célula de w x h pixels do jogo."""
    cena(w / unidade, h, w * K, h * K, am)
    todos = [o for o in S.objects if o.type == "MESH"]
    lin = -(-len(quadros) // colunas)
    f = np.zeros((lin * h * K, colunas * w * K, 4), np.float32)
    for i, arruma in enumerate(quadros):
        for o in todos:
            o.hide_render = False
        arruma()
        y, x = i // colunas * h * K, i % colunas * w * K
        f[y:y + h * K, x:x + w * K] = foto()
    return f


def contorno(f, w, h, cor=(.07, .07, .10), forca=.75):
    """Um fio escuro em volta da figura, para ela se destacar do chão como os personagens."""
    a = f[..., 3]
    v = a.copy()
    for dy, dx in ((0, 1), (1, 0), (0, -1), (-1, 0)):
        v = np.maximum(v, np.roll(np.roll(a, dy, 0), dx, 1))
    b = (v - a) * forca
    t = a + b
    g = f.copy()
    g[..., :3] = np.where(t[..., None] > 1e-4, (f[..., :3] * a[..., None] + np.array(cor) * b[..., None]) / np.maximum(t, 1e-4)[..., None], 0)
    g[..., 3] = t
    return g


# ---------- a gaivota: corpo de gota, asas em dois ossos, pontas escuras
def gaivota(saida, am):
    branco, ponta, bico = mat("branco", (250, 250, 252), .8), mat("ponta", (70, 78, 96), .8), mat("bico", (240, 170, 60), .5)
    pai = bpy.data.objects.new("g", None)
    S.collection.objects.link(pai)

    def corpo(u, v):
        t, a = v, 2 * math.pi * u
        r = 1.0 * math.sin(math.pi * min(1, t * .9 + .06)) ** .7
        return r * math.cos(a), (t - .5) * 7.2, r * .85 * math.sin(a)
    malha("corpo", *casca(corpo, 20, 16), branco, pai=pai)
    malha("bico", [(-.35, 3.3, 0), (.35, 3.3, 0), (0, 3.3, .4), (0, 4.5, -.05)], [(0, 1, 3), (1, 2, 3), (2, 0, 3)], bico, pai=pai)
    malha("cauda", [(-.4, -2.8, .1), (.4, -2.8, .1), (1.3, -4.6, .1), (-1.3, -4.6, .1)], [(0, 1, 2, 3)], branco, pai=pai)
    poses = []
    for a1, a2 in ((8, -10), (38, 12), (-16, -34)):                            # meio, asas no alto, asas embaixo
        ps = []
        for s in (-1, 1):
            p0 = np.array([.5, 0, .25])
            p1 = p0 + 3.9 * np.array([math.cos(math.radians(a1)), .12, math.sin(math.radians(a1))])
            p2 = p1 + 4.4 * np.array([math.cos(math.radians(a2)), -.28, math.sin(math.radians(a2))])
            p3 = p1 + (p2 - p1) * .68
            e = [(p0, 1.5, -1.3), (p1, 1.55, -.75), (p3, .95, -.55), (p2, .1, -.15)]
            v = [(s * p[0], p[1] + y, p[2] + z) for p, f, t in e for y, z in ((f, 0), ((f + t) / 2, .16), (t, 0))]
            fa = [(i * 3 + j, i * 3 + j + 1, i * 3 + j + 4, i * 3 + j + 3) for i in range(3) for j in range(2)]
            o = malha("asa", v, fa, branco, pai=pai)
            o.data.materials.append(ponta)
            for pol in o.data.polygons:
                pol.material_index = int(pol.index >= 4)
            ps.append(o)
        poses.append(ps)
    pai.rotation_euler = (0, 0, math.radians(-24))                             # o rumo do bando: para cima e um pouco à direita
    pai.scale = (1.06,) * 3

    def pose(k):
        def f():
            for i, ps in enumerate(poses):
                for o in ps:
                    o.hide_render = i != k
        return f
    f = folha([pose(k) for k in range(3)], 3, 24, 24, am)
    grava(contorno(f, 24, 24, (.16, .20, .30), .55), saida)


# ---------- a Epoch: casco de ovo prateado, aro dourado, cúpula de vidro, asas de foice e dois motores
def epoch(saida, am):
    prata, escuro, ouro = mat("prata", (196, 190, 170), .34, .45, verniz=.5), mat("escuro", (44, 46, 54), .5, .4), mat("ouro", (236, 176, 58), .28, .85)
    vidro, brilho, junta = mat("vidro", (244, 240, 216), .06, .1, verniz=1.0), mat("fogo", (255, 226, 150), .5, 0, 1.6), mat("junta", (116, 111, 96), .5, .5)
    pai = bpy.data.objects.new("e", None)
    S.collection.objects.link(pai)

    def ovo(esc, z0=0.0):                                                     # y: o nariz para -y
        def f(u, v):
            a, t = 2 * math.pi * u, math.pi * v
            larg = 7.3 * (1 - .20 * math.cos(t))
            return esc * larg * math.sin(t) * math.cos(a), esc * 9.6 * -math.cos(t) * -1, z0 + esc * 5.0 * math.sin(t) * math.sin(a)
        return f
    casco = malha("casco", *casca(ovo(1.0), 48, 32), prata, pai=pai)
    casco.data.materials.append(junta)
    for p in casco.data.polygons:                                             # as chapas: frisos finos no casco
        j, i = divmod(p.index, 48)
        p.material_index = int(j in (9, 21) or (i in (5, 18) and 9 < j < 29))

    def aro(u, v):                                                            # o para-choque dourado, abraçando o nariz
        b, f = 2 * math.pi * u, (v * 2 - 1) * 1.05
        t, r = math.pi - abs(f), .85 * math.cos(f * 1.35) ** .5 if abs(f) < 1.05 else .3
        x, y = math.copysign(7.3 * (1 - .20 * math.cos(t)) * math.sin(t), f), 9.6 * math.cos(t)
        return x * (1 + .07 * math.cos(b)), y - .2 + r * math.cos(b) * .8, .1 + r * 1.25 * math.sin(b)
    malha("aro", *casca(aro, 14, 40), ouro, pai=pai)

    def cup(u, v):
        a, t = 2 * math.pi * u, math.pi / 2 * v
        return 2.9 * math.cos(t) * math.cos(a), -1.6 + 4.3 * math.cos(t) * math.sin(a), 4.1 + 2.5 * math.sin(t)
    malha("cupula", *casca(cup, 36, 10), vidro, pai=pai)

    def base(u, v):
        a, b = 2 * math.pi * u, 2 * math.pi * v
        return (3.1 + .42 * math.cos(b)) * math.cos(a), -1.6 + (4.5 + .42 * math.cos(b)) * math.sin(a), 4.15 + .42 * math.sin(b)
    malha("base", *casca(base, 40, 10), escuro, pai=pai)
    malha("quilha", [(-.28, 1.2, 5.6), (.28, 1.2, 5.6), (.28, 6.2, 4.4), (-.28, 6.2, 4.4), (0, 5.4, 8.4), (0, 7.0, 8.0)], [(0, 1, 4), (1, 2, 5, 4), (2, 3, 5), (3, 0, 4, 5)], ouro, False, pai)
    motores, fogos = [], [[], []]
    for s in (-1, 1):
        def tubo(u, v, s=s):
            a = 2 * math.pi * u
            r = [0, 1.15, 1.75, 1.9, 1.75, 1.55, 1.1, 0][min(7, int(round(v * 7)))]
            y = [6.2, 6.2, 7.0, 8.6, 10.2, 10.6, 10.5, 9.8][min(7, int(round(v * 7)))]
            return s * 4.1 + r * math.cos(a), y, 1.6 + r * math.sin(a)
        o = malha("motor", *casca(tubo, 24, 8), prata, pai=pai)
        o.data.materials.append(escuro)
        for p in o.data.polygons:
            p.material_index = int(p.index // 24 in (4, 5, 6))
        motores.append(o)
        for k, tam in ((0, 1.0), (1, .72)):
            def jato(u, v, s=s, tam=tam):
                a = 2 * math.pi * u
                return s * 4.1 + 1.25 * tam * math.sin(math.pi * v) ** .8 * math.cos(a), 10.7 + 6.4 * tam * v ** 1.2, 1.6 + 1.25 * tam * math.sin(math.pi * v) ** .8 * math.sin(a)
            fogos[k].append(malha("fogo", *casca(jato, 18, 12), brilho, pai=pai))
    asas = []
    for s in (-1, 1):
        v, f = [], []
        N_ = 14
        for i in range(N_ + 1):                                               # foice: sai do lado do casco e a ponta volta para trás
            t = i / N_
            x = 5.6 + 11.2 * math.sin(t * 1.45) / math.sin(1.45)
            fr, tr = -2.6 + 9.6 * t ** 2.1, 3.9 + 3.4 * t ** 1.3
            z = .6 + 1.1 * math.sin(t * math.pi * .6)
            v += [(s * x, fr, z), (s * x, fr + .9 * (1 - .4 * t), z + .25), (s * x, tr, z)]
            if i:
                b = (i - 1) * 3
                f += [(b, b + 3, b + 4, b + 1), (b + 1, b + 4, b + 5, b + 2)]
        o = malha("asa", v, f, ouro, True, pai)
        o.data.materials.append(escuro)
        o.data.materials.append(junta)
        for p in o.data.polygons:
            p.material_index = 0 if p.index % 2 == 0 else (2 if (p.index // 2) % 3 == 2 else 1)
        m = o.modifiers.new("g", "SOLIDIFY")
        m.thickness, m.offset = .5, 0
        asas.append(o)
    mundo = bpy.data.objects.new("m", None)                                   # a profundidade e a altura esticadas como em mapa.py
    S.collection.objects.link(mundo)
    pai.parent, mundo.scale, mundo.location = mundo, (1, R2, R2), (0, -11.3, -11.3)   # (16 px abaixo do centro da célula: os pés)
    chao = malha("sombra", [(-90, -90, -18.4), (90, -90, -18.4), (90, 90, -18.4), (-90, 90, -18.4)], [(0, 1, 2, 3)], escuro, False)
    chao.is_shadow_catcher = True
    centro = (0, 0)

    def pose(gira, abre, fogo, pousada=False, inclina=0):
        def f():
            pai.rotation_euler = (math.radians(inclina), 0, math.radians(gira))
            mundo.scale = (1.12, 1.08, 1.3) if gira in (90, -90) else (1, R2, R2)   # (de lado, sem engordar)
            for o in asas:
                o.hide_render = abre <= 0
                o.scale = (max(.05, .5 + .5 * abre), 1, 1)
            for k in (0, 1):
                for o in fogos[k]:
                    o.hide_render = fogo != k
            for o in motores:
                o.hide_render = abre <= 0
            chao.hide_render = not pousada
        return f
    q = [pose(0, 0, None, True), pose(0, .15, None, True), pose(0, .6, None), pose(0, 1, 0), pose(0, 1, 0), pose(0, 1, 1), pose(180, 1, 0), pose(180, 1, 1), pose(-90, 1, 0), pose(-90, 1, 1), pose(90, 1, 0), pose(90, 1, 1)]
    f = folha(q, 4, 48, 64, am, .84)
    y, x = np.meshgrid(np.arange(64 * K), np.arange(48 * K), indexing="ij")   # (a sombra some antes da beira da célula)
    f[:64 * K, :96 * K, 3] *= np.tile(np.clip(np.minimum(np.minimum(x, 48 * K - 1 - x), 64 * K - 1 - y) / 26, 0, 1), (1, 2))
    grava(contorno(f, 48, 64), saida)


# ---------- o redemoinho: um funil com dois braços de espuma, meia volta em 16 quadros; a última célula é vazia (a outra metade do jogo)
def redemoinho(saida, am):
    RAIO, NR, NA_ = 20.0, 90, 220
    m = mat("agua", (255, 255, 255), .22)
    c = m.node_tree.nodes.new("ShaderNodeVertexColor")
    c.layer_name = "cor"
    m.node_tree.links.new(c.outputs[0], m.node_tree.nodes["Principled BSDF"].inputs["Base Color"])
    lin = lambda q: (np.array(q) / 255) ** 2.2
    funda, media, clara, espuma = lin((14, 40, 92)), lin((30, 84, 142)), lin((52, 142, 178)), lin((214, 240, 240))
    r, a = np.meshgrid(np.linspace(.15, 1, NR), np.linspace(0, 2 * np.pi, NA_, False), indexing="ij")
    grao = np.random.default_rng(7).normal(size=(NR, NA_))
    from scipy import ndimage as N
    grao = N.gaussian_filter(grao, (1.2, 2.2), mode=("nearest", "wrap"))
    grao /= grao.std()
    objs = []
    for k in range(16):
        f = 2 * a - 2 * np.pi * k / 16 + 5.2 * np.log(r)                       # dois braços: meia volta fecha o ciclo
        onda = .5 + .5 * np.cos(f)
        g = np.stack([np.roll(grao[i], int(round(NA_ * k / 32))) for i in range(NR)])   # a espuma gira junto
        z = -7.5 * np.exp(-(r / .30) ** 2) - 2.2 * (1 - r) ** 1.5 + (1.5 * onda ** 2 + .12 * g) * np.clip((1 - r) * 3, 0, 1) * np.clip(r * 3, 0, 1)
        e = np.clip((onda - .80 + .05 * g) / .16, 0, 1) * np.clip((1.02 - r) * 2.2, 0, 1) * np.clip(r * 5 - .4, 0, 1)
        t = np.clip(r * 1.25 - .12 + .30 * (onda - .5), 0, 1)[..., None]
        cor = funda * (1 - t) + media * t
        cor = cor + (clara - cor) * (onda ** 3 * .55)[..., None]
        cor = cor + (espuma - cor) * (e * .85)[..., None]
        v = np.stack([r * RAIO * np.cos(a), r * RAIO * np.sin(a) * 1.1, z], -1).reshape(-1, 3)
        fs = [(i * NA_ + j, i * NA_ + (j + 1) % NA_, (i + 1) * NA_ + (j + 1) % NA_, (i + 1) * NA_ + j) for i in range(NR - 1) for j in range(NA_)]
        fs.append(tuple(range(NA_))[::-1])
        o = malha("r%d" % k, v, fs, m)
        q = o.data.color_attributes.new("cor", "FLOAT_COLOR", "POINT")
        q.data.foreach_set("color", np.dstack([cor, np.ones(r.shape)]).reshape(-1).astype(np.float32))
        objs.append(o)

    def pose(k):
        def f():
            for i, o in enumerate(objs):
                o.hide_render = i != k
        return f
    f = folha([pose(k) for k in range(18)], 6, 48, 40, am)
    y, x = np.meshgrid((np.arange(40 * K) + .5) / K - 20, (np.arange(48 * K) + .5) / K - 24, indexing="ij")
    f[..., 3] *= np.tile(np.clip((1 - np.hypot(x / RAIO, y / (RAIO * 1.1 / R2))) * 3.4, 0, 1) ** .8, (3, 6))   # (a borda se perde no mar)
    grava(f, saida)


modo = A[0]
if modo == "nuvens":
    nuvens(A[1], A[2], int(A[3]) if len(A) > 3 else 96)
else:
    {"gaivota": gaivota, "epoch": epoch, "redemoinho": redemoinho}[modo](A[1], int(A[2]) if len(A) > 2 else 64)
