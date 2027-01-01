"""Peças comuns dos cenários feitos no Blender (docs/CENARIOS_NO_BLENDER.md): a câmera do motor, a luz, materiais, plantas.

Medida: 1 unidade = 1 pixel do mapa. Um ponto do jogo (X, D, H), que a figura plana mostra em (X, D - H), fica no Blender em
(X, -D * raiz de 2, H * raiz de 2): assim o que é redondo continua redondo visto a 45 graus (motor/src/cenario_25d.h).
"""
import math
import os
import random

import bpy
import numpy as np

R2 = math.sqrt(2)


def onde(x, d, h=0.0):
    return (x, -d * R2, h * R2)


def limpa():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    return bpy.context.scene


def malha(nome, v, f, mat=None, liso=False, uv=None):
    m = bpy.data.meshes.new(nome)
    m.from_pydata([tuple(map(float, p)) for p in v], [], [tuple(map(int, q)) for q in f])
    if uv is not None:
        u = m.uv_layers.new(name="uv")
        u.data.foreach_set("uv", np.asarray(uv, np.float32).ravel())
    if mat:
        m.materials.append(mat)
    if liso:
        m.polygons.foreach_set("use_smooth", [True] * len(m.polygons))
    m.update()
    return m


def poe(m, lugar=(0, 0, 0), giro=(0, 0, 0), escala=1.0, nome=None):
    o = bpy.data.objects.new(nome or m.name, m)
    o.location, o.rotation_euler = lugar, giro
    o.scale = (escala,) * 3 if isinstance(escala, (int, float)) else escala
    bpy.context.scene.collection.objects.link(o)
    return o


class Nos:
    """Um material escrito como conta: n = Nos('nome'); n('ShaderNodeTexNoise', Scale=3) ..."""

    def __init__(self, nome):
        self.mat = bpy.data.materials.new(nome)
        self.mat.use_nodes = True
        self.t = self.mat.node_tree
        self.t.nodes.clear()

    def __call__(self, tipo, liga=None, prop=None, **val):
        n = self.t.nodes.new(tipo)
        for k, v in (prop or {}).items():
            setattr(n, k, v)
        for k, v in val.items():
            self.poe(n, k.replace("_", " "), v)
        for k, v in (liga or {}).items():
            self.poe(n, k, v)
        return n

    def poe(self, n, k, v):
        e = n.inputs[k]
        if hasattr(v, "is_output"):
            self.t.links.new(v, e)
        elif isinstance(v, (tuple, list)) and len(v) == 3 and e.type == "RGBA":
            e.default_value = (*v, 1)
        else:
            e.default_value = v

    def ruido(self, esc, det=4, coord=None, aspero=.55):
        n = self("ShaderNodeTexNoise", Scale=esc, Detail=det, Roughness=aspero)
        if coord:
            self.poe(n, "Vector", coord)
        return n.outputs["Fac"]

    def rampa(self, fac, *paradas):
        n = self("ShaderNodeValToRGB", Fac=fac)
        e = n.color_ramp.elements
        while len(e) < len(paradas):
            e.new(.5)
        for q, (p, c) in zip(e, paradas):
            q.position, q.color = p, (*c, 1)
        return n.outputs["Color"]

    def mistura(self, fac, a, b, modo="MIX"):
        n = self("ShaderNodeMix", prop={"data_type": "RGBA", "blend_type": modo})
        for e, v in ((0, fac), (6, a), (7, b)):
            q = n.inputs[e]
            if hasattr(v, "is_output"):
                self.t.links.new(v, q)
            else:
                q.default_value = (*v, 1) if isinstance(v, tuple) else v
        return n.outputs[2]

    def objeto(self):
        return self("ShaderNodeTexCoord").outputs["Object"]

    def mundo(self):
        return self("ShaderNodeNewGeometry").outputs["Position"]

    def acaso(self):
        return self("ShaderNodeObjectInfo").outputs["Random"]

    def fim(self, cor, aspero=.8, relevo=None, forca=.4, passo=1.0, atravessa=0.0, **mais):
        p = self("ShaderNodeBsdfPrincipled", liga={"Base Color": cor, "Roughness": aspero, "Specular IOR Level": mais.pop("brilho", .2)}, **mais)
        if relevo is not None:
            b = self("ShaderNodeBump", Strength=forca, Distance=passo, Height=relevo)
            self.poe(p, "Normal", b.outputs[0])
        s = p.outputs[0]
        if atravessa:
            t = self("ShaderNodeBsdfTranslucent", Color=cor)
            m = self("ShaderNodeMixShader", Fac=atravessa)
            self.t.links.new(s, m.inputs[1])
            self.t.links.new(t.outputs[0], m.inputs[2])
            s = m.outputs[0]
        self.t.links.new(s, self("ShaderNodeOutputMaterial").inputs[0])
        return self.mat


def folha(c=1.0, larg=.42, dobra=.25):
    """Uma folha dobrada no meio, deitada no eixo Y."""
    p = [(0, 0, 0), (0, .5, 0), (0, 1, -.08), (-larg, .28, dobra * larg), (-larg * .8, .68, dobra * larg), (larg, .28, dobra * larg), (larg * .8, .68, dobra * larg)]
    return np.array(p) * c, [(0, 1, 4, 3), (1, 2, 4), (0, 5, 6, 1), (1, 6, 2)]


def espalha_folhas(nome, pontos, normais, tam, mat, rnd, caida=.5, larg=.42):
    base, faces = folha(1.0, larg)
    n = len(pontos)
    nz = normais / np.linalg.norm(normais, axis=1, keepdims=True)
    ale = rnd.normal(size=(n, 3))
    ale[:, 2] -= caida                                                       # (a ponta pende um pouco)
    y = ale - (ale * nz).sum(1, keepdims=True) * nz * .75
    y /= np.linalg.norm(y, axis=1, keepdims=True)
    x = np.cross(y, nz + rnd.normal(size=(n, 3)) * .35)
    x /= np.linalg.norm(x, axis=1, keepdims=True)
    z = np.cross(x, y)
    s = (tam * rnd.uniform(.65, 1.25, n))[:, None, None]
    v = pontos[:, None, :] + s * (base[None, :, 0:1] * x[:, None] + base[None, :, 1:2] * y[:, None] + base[None, :, 2:3] * z[:, None])
    f = [tuple(i * 7 + k for k in q) for i in range(n) for q in faces]
    return malha(nome, v.reshape(-1, 3), f, mat)


def copa(nome, mat, semente, folhas=3400, tam=.115, tufos=17, achata=.86):
    """Uma copa de raio 1: tufos sobre uma esfera achatada, cobertos de folhas, com um miolo escuro."""
    rnd = np.random.default_rng(semente)
    c = [np.zeros(3)]
    r = [.72]
    for i in range(tufos):                                                   # (tufos bem repartidos)
        z = 1 - 2 * (i + .5) / tufos
        a = i * 2.39996 + rnd.uniform(-.3, .3)
        q = math.sqrt(1 - z * z)
        c.append(np.array([q * math.cos(a), q * math.sin(a), z * achata]) * rnd.uniform(.55, .68))
        r.append(rnd.uniform(.32, .44))
    c, r = np.array(c), np.array(r)
    k = rnd.integers(0, len(c), folhas * 3)
    u = rnd.normal(size=(len(k), 3))
    u /= np.linalg.norm(u, axis=1, keepdims=True)
    p = c[k] + u * r[k, None]
    d = np.linalg.norm(p[:, None] - c[None], axis=2) - r[None]               # (só a casca de fora)
    bom = (d.min(1) > -.05)
    p, u = p[bom][:folhas], u[bom][:folhas]
    m = espalha_folhas(nome, p - u * .03, u, tam, mat, rnd)
    return m, c, r


def miolo(nome, c, r, mat):
    bolas = []
    for p, q in zip(c, r):
        bpy.ops.mesh.primitive_ico_sphere_add(subdivisions=2, radius=q * .86, location=p)
        bolas.append(bpy.context.object)
    bpy.ops.object.select_all(action="DESELECT")
    for o in bolas:
        o.select_set(True)
    bpy.context.view_layer.objects.active = bolas[0]
    bpy.ops.object.transform_apply(location=True)
    bpy.ops.object.join()
    o = bpy.context.object
    m = o.data
    m.name = nome
    m.materials.append(mat)
    bpy.data.objects.remove(o)
    return m


def tronco(nome, mat, semente, alto=100.0, r0=7.0, raizes=6):
    """Tronco grosso e torto, com raízes que se abrem no chão."""
    rnd = np.random.default_rng(semente)
    A, Z = 56, 44
    fase = rnd.uniform(0, 6.28, 4)
    ang = np.sort(np.arange(raizes) * 2 * np.pi / raizes + rnd.uniform(-.3, .3, raizes))
    forca = rnd.uniform(.7, 1.25, raizes)
    v, uv = [], []
    for i in range(Z + 1):
        t = i / Z
        z = alto * t ** 1.7 - 1.0
        cx = math.sin(t * 2.6 + fase[0]) * r0 * .55 * t
        cy = math.cos(t * 2.2 + fase[1]) * r0 * .4 * t
        abre = math.exp(-z / (r0 * .95))
        topo = 1 + .9 * max(0, t - .72) / .28 * .8
        for j in range(A):
            a = j * 2 * np.pi / A
            dd = np.angle(np.exp(1j * (a - ang)))
            raiz = (forca * np.exp(-(dd / .24) ** 2)).sum()
            nerv = .10 * math.cos(raizes * 2 * a + fase[2] + z * .03) + .05 * math.cos(13 * a + fase[3] - z * .05)
            r = r0 * ((.82 - .12 * min(1, t * 2)) * topo + nerv + abre * (.35 + 1.55 * raiz) + .18 * raiz * math.exp(-z / (r0 * 4)))
            v.append((cx + r * math.cos(a), cy + r * math.sin(a), z if i else -3))
    f = [(i * A + j, i * A + (j + 1) % A, (i + 1) * A + (j + 1) % A, (i + 1) * A + j) for i in range(Z) for j in range(A)]
    f.append([Z * A + j for j in range(A)])
    return malha(nome, v, f, mat, liso=True)


def pedra(nome, mat, semente):
    rnd = random.Random(semente)
    bpy.ops.mesh.primitive_ico_sphere_add(subdivisions=4, radius=1)
    o = bpy.context.object
    cortes = [(np.array([rnd.gauss(0, 1) for _ in range(3)]), rnd.uniform(.62, .9)) for _ in range(9)]
    for q in o.data.vertices:
        p = np.array(q.co)
        for n, d in cortes:
            n = n / np.linalg.norm(n)
            k = p @ n
            if k > d:
                p = p - n * (k - d) * .85
        q.co = p * np.array([1.1, 1, .8])
    m = o.data
    m.name = nome
    m.materials.append(mat)
    m.polygons.foreach_set("use_smooth", [True] * len(m.polygons))
    bpy.data.objects.remove(o)
    return m


def moita(nome, mat, semente, folhas=26, alto=5.0, abre=2.2, larg=.16, dobra=.45):
    """Um tufo de capim."""
    rnd = np.random.default_rng(semente)
    v, f = [], []
    for _ in range(folhas):
        a, h = rnd.uniform(0, 6.28), alto * rnd.uniform(.55, 1.1)
        p = rnd.normal(size=2) * abre * .45
        cai = rnd.uniform(.1, .6) * h * dobra
        dx, dy = math.cos(a), math.sin(a)
        b = len(v)
        for t, w in ((0, 1), (.5, .8), (1, .05)):
            cx, cy, z = p[0] + dx * cai * t * t, p[1] + dy * cai * t * t, h * t * (1 - .15 * t)
            v += [(cx - dy * larg * w, cy + dx * larg * w, z), (cx + dy * larg * w, cy - dx * larg * w, z)]
        f += [(b, b + 1, b + 3, b + 2), (b + 2, b + 3, b + 5, b + 4)]
    return malha(nome, v, f, mat)


def semeia(nome, malhas, pontos, rnd, escala=(.8, 1.2), altura=None):
    """Muitas cópias leves (um vértice cada) das malhas dadas, em pontos (x, y, z) do Blender."""
    k = rnd.integers(0, len(malhas), len(pontos))
    for i, m in enumerate(malhas):
        p = pontos[k == i]
        if not len(p):
            continue
        # uma face por cópia: o motor de instâncias usa a posição, a direção e o tamanho dela
        a = rnd.uniform(0, 6.28, len(p))
        s = rnd.uniform(*escala, len(p)) * .5
        cs, sn = np.cos(a) * s, np.sin(a) * s
        q = np.stack([np.stack([-cs + sn, -sn - cs, 0 * s], 1), np.stack([cs + sn, sn - cs, 0 * s], 1),
                      np.stack([cs - sn, sn + cs, 0 * s], 1), np.stack([-cs - sn, -sn + cs, 0 * s], 1)], 1) + p[:, None]
        g = malha(nome + str(i) + "_onde", q.reshape(-1, 3), np.arange(len(p) * 4).reshape(-1, 4))
        pai = poe(g)
        pai.instance_type = "FACES"
        pai.use_instance_faces_scale = True
        pai.show_instancer_for_render = False
        filho = poe(m)
        filho.parent = pai


def luz(sol=(1.0, .93, .78), forca=4.2, ceu=(.46, .58, .72), claro=.75, altura=52, lado=-38, macio=3.0):
    c = bpy.context.scene
    d = bpy.data.lights.new("sol", "SUN")
    d.energy, d.color, d.angle = forca, sol, math.radians(macio)
    o = bpy.data.objects.new("sol", d)
    o.rotation_euler = (math.radians(90 - altura), 0, math.radians(lado))    # (0: a luz vem da frente)
    c.collection.objects.link(o)
    w = bpy.data.worlds.new("ceu")
    c.world = w
    w.use_nodes = True
    w.node_tree.nodes["Background"].inputs[0].default_value = (*ceu, 1)
    w.node_tree.nodes["Background"].inputs[1].default_value = claro


def camera(T, D, dist, K, x0, y0, x1, y1):
    """A câmera do motor: por cima de (T, D), a 45 graus. x0..y1: o que a imagem mostra, em pixels do mapa a partir de (T, D)."""
    c = bpy.context.scene
    W, H = int(round((x1 - x0) * K)), int(round((y1 - y0) * K))
    q = math.sqrt(.5)
    cam = bpy.data.cameras.new("cam")
    o = bpy.data.objects.new("cam", cam)
    o.location = (T, -D * R2 - q * dist, q * dist)
    o.rotation_euler = (math.radians(45), 0, 0)
    c.collection.objects.link(o)
    c.camera = o
    c.render.resolution_x, c.render.resolution_y, c.render.resolution_percentage = W, H, 100
    cam.sensor_fit, cam.sensor_width = "HORIZONTAL", 36
    cam.lens = dist * K / W * 36
    cx, cy = -x0 * K, -y0 * K                                                # o ponto da imagem onde cai (T, D)
    cam.shift_x = (W / 2 - cx) / W
    cam.shift_y = (cy - H / 2) / W
    cam.clip_start, cam.clip_end = dist * .3, dist * 3
    return W, H, int(round(cx)), int(round(cy))


def grava(saida, amostras=48, parte=None, nucleos=4):
    """Desenha e grava SAIDA.exr (cor e distância); parte = (x0, y0, x1, y1) de 0 a 1, para desenhar em pedaços."""
    c = bpy.context.scene
    c.render.engine = "CYCLES"
    y = c.cycles
    y.device, y.samples, y.use_denoising, y.denoiser = "CPU", amostras, True, "OPENIMAGEDENOISE"
    y.use_adaptive_sampling, y.adaptive_threshold = True, .03
    y.max_bounces, y.diffuse_bounces, y.glossy_bounces, y.transmission_bounces, y.transparent_max_bounces = 4, 3, 1, 2, 4
    y.sample_clamp_indirect = 4
    c.render.threads_mode, c.render.threads = "FIXED", nucleos
    c.render.use_persistent_data = False
    c.view_settings.view_transform = "Standard"
    v = c.view_layers[0]
    v.use_pass_z = True
    c.render.image_settings.media_type = "MULTI_LAYER_IMAGE"
    c.render.image_settings.file_format = "OPEN_EXR_MULTILAYER"
    c.render.image_settings.color_depth = "32"
    if parte:
        c.render.use_border = c.render.use_crop_to_border = True
        c.render.border_min_x, c.render.border_max_x = parte[0], parte[2]
        c.render.border_min_y, c.render.border_max_y = 1 - parte[3], 1 - parte[1]
    c.render.filepath = os.path.abspath(saida)
    bpy.ops.render.render(write_still=True)
