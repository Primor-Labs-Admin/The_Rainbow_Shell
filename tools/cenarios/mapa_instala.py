"""Monta o mapa do mundo no formato do motor (motor/src/mapa_25d.h):

    mapa_instala.py PARTES ROM PASTA_MAPA [--depois PARTES2 ESTADO] [--nuvens NUVENS.png HASH] [--epoca 600 PARTES ONDE.npz [--epoca-depois 600 PARTES2 ESTADO]]

--depois: um lugar que a história muda (mapa_estado.py), desenhado à parte; o motor escolhe bloco a bloco a versão que o jogo tem. Sai também
o mundo a um quarto do tamanho, para o minimapa. NUVENS.png vem de mapa_vivos.py; HASH é o que o motor diz com CT_NUVENS_ESTADO.

--epoca: os pedaços do mapa de outro ano (mapa.py com ANO=600), que entram na mesma pasta e só valem naquele mapa.
--epoca-depois: o que a história muda nesse outro ano (a ponte Zenan consertada).

PARTES: o que mapa.py desenhou, em pedaços de 256 x 256. Da ROM de quem faz só ficam os códigos de conferência de cada bloco (não
se volta deles ao desenho) e as cores do mar, que o motor compara para a água se mexer. Cada pedaço vai em WebP: terreno, objetos
e água. Pedaço sem objetos leva uma folha vazia, que o motor não guarda na memória.
"""
import os
import re
import sys
from concurrent.futures import ThreadPoolExecutor

import numpy as np
from PIL import Image

sys.dont_write_bytecode = True
A = os.path.dirname(os.path.abspath(__file__))
sys.path[:0] = [A, os.path.join(A, "..", "..", "motor", "assets")]
from scipy import ndimage  # noqa: E402
import mapa_chao as C  # noqa: E402

K, B, Q = 4, 8, 95                                    # B: a borda que mapa.py desenha a mais; Q: a qualidade da cor


EPOCAS = {"600": 1}                                   # o número do mapa no jogo


def chips(rom, mundo=0):
    """As palavras de 8 x 8 das duas camadas do mapa, como o jogo as tem na memória: [camada][linha][coluna]."""
    import overworld as o
    r = o.decode_overworld(rom, mundo)
    l1, l2, pal = np.frombuffer(bytes(r[1]), np.uint8), np.frombuffer(bytes(r[2]), np.uint8), r[3]
    s = np.zeros((2, 128, 192), np.uint32)
    for bg, (r0, base) in enumerate(((0, 0), (64, 256))):
        b = l2[r0 * 96:(r0 + 64) * 96].reshape(64, 96).astype(int) + base
        for q in range(4):
            s[bg, q >> 1::2, q & 1::2] = l1[b * 8 + q * 2].astype(np.uint32) | l1[b * 8 + q * 2 + 1].astype(np.uint32) << 8
    return s, [o.snes15_to_rgb(pal[i * 2] | pal[i * 2 + 1] << 8) for i in range(48)]


def marcas(s):
    v = np.full((64, 96), 2166136261, np.uint64)
    for bg in range(2):
        for j in range(4):
            v = (v ^ s[bg, j >> 1::2, j & 1::2]) * 16777619 & 0xFFFFFFFF
    return v


def pedaco(T, partes, x, y):
    n = os.path.join(partes, "%d_%d_" % (x, y))
    f = np.s_[B * K:-B * K, B * K:-B * K]
    cor = {k: np.asarray(Image.open(n + k + ".png").convert("RGB"))[f] for k in ("tudo", "chao")}
    z = np.load(n + "alturas.npz")
    ht, hc = z["tudo"][f], z["chao"][f]
    h, w = hc.shape
    tem = ht - hc > .12
    # o chão debaixo das coisas ficou no escuro, e a perspectiva mostra a beira dele: vale o que se vê em volta
    visto = ~tem | (cor["chao"].max(2) > 75)
    d, i = ndimage.distance_transform_edt(~visto, return_indices=True)
    fundo = np.where(tem[..., None], cor["chao"], cor["tudo"])[i[0], i[1]]
    fundo = np.where(d[..., None] > 1, ndimage.uniform_filter(fundo, (9, 9, 1)), fundo)
    ter = np.dstack([fundo, np.clip(np.rint(hc * 8), 0, 255).astype(np.uint8)])
    obj = np.dstack([cor["tudo"], np.clip(np.rint(ht * 8) + 1, 1, 255).astype(np.uint8)]) * tem[..., None].astype(np.uint8)
    # a água: cada ponto segue uma das quatro cores que o jogo gira, em faixas que acompanham as ondas
    q = (x, y, w // K, h // K)
    n1, n2 = T.ruido(11.0, 1, *q), T.ruido(4.3, 2, *q)
    funda, longe = T.amplia(T.fundura, *q), T.amplia(T.dmar, *q)
    yy, xx = np.meshgrid((np.arange(h) + .5) / K + y, (np.arange(w) + .5) / K + x, indexing="ij")
    fase = ((yy * 1.1 + xx * .25) * 1.5 + 2.4 * n1 + .9 * n2) / (2 * np.pi)
    ag = np.where(funda > .5, 160, 128) + (np.floor(fase * 32).astype(int) & 31)      # (entre as quatro cores, sem degrau)
    ag = np.where((hc < .05) & (longe > 4), ag, 0).astype(np.uint8)
    return ter, obj, ag


def mini(partes, base=None):
    """O mundo inteiro a um quarto do tamanho, da mesma arte."""
    m = np.zeros((256, 384, 3), np.float32) if base is None else base.copy()
    for x, y in lugares(partes):
        c = np.asarray(Image.open(os.path.join(partes, "%d_%d_tudo.png" % (x, y))).convert("RGB"), np.float32)[B * K:-B * K, B * K:-B * K]
        h, w = c.shape[0] // 16, c.shape[1] // 16
        m[y // 4:y // 4 + h, x // 4:x // 4 + w] = c.reshape(h, 16, w, 16, 3).mean((1, 3))
    return m


def lugares(partes):
    p = [re.match(r"(\d+)_(\d+)_alturas", f) for f in os.listdir(partes)]
    return sorted(((int(q[1]), int(q[2])) for q in p if q), key=lambda q: q[::-1])


def principal(partes, rom, saida, *mais):
    depois, nuvens, epoca, eradepois = None, None, None, None
    while mais:
        if mais[0] == "--depois":
            depois = mais[1:3]
        elif mais[0] == "--nuvens":
            nuvens = mais[1:3]
        elif mais[0] == "--epoca":
            epoca = mais[1:4]
            mais = mais[1:]
        elif mais[0] == "--epoca-depois":
            eradepois = mais[1:4]
            mais = mais[1:]
        else:
            raise SystemExit("não conheço " + mais[0])
        mais = mais[3:]
    s, pal = chips(open(rom, "rb").read())
    os.makedirs(saida, exist_ok=True)
    for f in os.listdir(saida):                      # (só o que este programa gera)
        if re.fullmatch(r"([me]\d+_\d+|[df]\d+)_(terreno|objetos|agua)\.(webp|png)|([me]\d+_\d+|[df]\d+)_marcas\.txt|mini\d?\.webp|nuvens\.webp|mapa\.txt", f):
            os.remove(os.path.join(saida, f))
    linhas = ["# Dobra Viva: o mapa do mundo, ano 1000, desenhado no Blender (tools/cenarios/mapa.py)"]
    base = None
    onde = os.path.join(partes, "..", "onde.npz")
    levas = [("F0", "m%d_%d_", partes, s, onde)]
    if depois:
        levas.append(("F0", "d", depois[0], np.fromfile(depois[1], "<u2").reshape(2, 128, 192).astype(np.uint32), os.path.join(depois[0], "..", "onde.npz")))
    if epoca:
        levas.append(("F%d" % EPOCAS[epoca[0]], "e%d_%d_", epoca[1], chips(open(rom, "rb").read(), EPOCAS[epoca[0]])[0], epoca[2]))
    if eradepois:
        levas.append(("F%d" % EPOCAS[eradepois[0]], "f", eradepois[1], np.fromfile(eradepois[2], "<u2").reshape(2, 128, 192).astype(np.uint32), epoca[2]))
    for vez, (loc, letra, pasta, palavras, onde) in enumerate(levas):
        T = C.Mundo(onde)
        C.E = K                                      # (uma vez só: os pedaços são montados ao mesmo tempo)
        m = marcas(palavras)
        # o minimapa de outro ano começa vazio: fora do que foi desenhado vale o do jogo
        base = mini(pasta, None if letra[0] == "e" else base)
        Image.fromarray(np.clip(np.rint((base - 90) * 1.18 + 100), 0, 255).astype(np.uint8), "RGB").save(os.path.join(saida, "mini%s.webp" % (vez or "")), quality=92, method=6)
        linhas.append("mini mini%s.png" % (vez or ""))

        def um(p):
            i, (x, y) = p
            n = "%s%d_" % (letra, i) if letra in "df" else letra % (x // 256, y // 256)
            ter, obj, ag = pedaco(T, pasta, x, y)
            Image.fromarray(ter, "RGBA").save(os.path.join(saida, n + "terreno.webp"), quality=Q, method=6, exact=True)
            if obj.any():
                Image.fromarray(obj, "RGBA").save(os.path.join(saida, n + "objetos.webp"), quality=Q, method=6, exact=False)
            else:
                Image.fromarray(obj, "RGBA").save(os.path.join(saida, n + "objetos.webp"), lossless=True)
            Image.fromarray(np.dstack([ag] * 3), "RGB").save(os.path.join(saida, n + "agua.webp"), lossless=True, method=4)
            for q in ("objetos", "agua"):                # (o lançador recusa imagem de até 64 bytes: a vazia e pequena vai em PNG)
                c = os.path.join(saida, n + q + ".webp")
                if os.path.getsize(c) <= 64:
                    Image.open(c).save(c[:-4] + "png")
                    os.remove(c)
            w, h = ter.shape[1] // (16 * K), ter.shape[0] // (16 * K)
            with open(os.path.join(saida, n + "marcas.txt"), "w") as f:
                f.write("marcas %d %d\n" % (w, h) + "\n".join(" ".join("%08x" % v for v in l) for l in m[y // 16:y // 16 + h, x // 16:x // 16 + w]) + "\n")
            return "regiao %s %d %d %sterreno.png %sobjetos.png %smarcas.txt %sagua.png" % (loc, x, y, n, n, n, n)
        with ThreadPoolExecutor(4) as e:
            linhas += e.map(um, enumerate(lugares(pasta)))
    if nuvens:
        Image.open(nuvens[0]).convert("RGBA").save(os.path.join(saida, "nuvens.webp"), quality=Q, method=6)
        linhas.append("nuvens nuvens.png " + nuvens[1])
    for b in (36, 40):                               # a arte foi pintada na cor média: a onda fica sempre do mesmo tamanho
        c = np.rint(np.mean(pal[b:b + 4], axis=0)).astype(int)
        linhas += ["cor %d %d %d %d" % (b + i, *c) for i in range(4)]
    with open(os.path.join(saida, "mapa.txt"), "w") as f:
        f.write("\n".join(linhas) + "\n")
    t = sum(os.path.getsize(os.path.join(saida, f)) for f in os.listdir(saida))
    print(len(linhas), "linhas;", round(t / 1e6, 1), "MB")


if __name__ == "__main__":
    principal(*sys.argv[1:])
