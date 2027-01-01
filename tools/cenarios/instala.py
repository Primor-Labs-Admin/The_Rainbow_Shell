"""Põe um cenário desenhado no Blender (comum.grava) na pasta das salas, no formato "imagem" (docs/CENARIOS_NO_BLENDER.md).

    python instala.py CENARIO.exr FOTO PASTA_DAS_SALAS CENA NOME T D DIST K X0 Y0 [tom] [fundo de outro NOME]

T D DIST K X0 Y0: os mesmos números dados a comum.camera. tom: "r,g,b,claro,viva" multiplica a cor; viva 1 = como desenhada, menos = mais cinza (a mesma mata em outra época).
Com o último argumento, a distância não é gravada de novo: usa a do outro cenário (mesma câmera, mesmas peças).
Os blocos do mapa saem de FOTO_0.ppm (CT_CEN_FOTO); deles só ficam os códigos de conferência.
"""
import os
import sys

import numpy as np
import OpenEXR
from PIL import Image
from scipy import ndimage as N

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
from sala_em_imagem import passos, salva


def le(caminho):
    c = {}
    for p in OpenEXR.File(caminho, separate_channels=True).parts:
        c.update({n: v.pixels for n, v in p.channels.items()})
    f = lambda s: next(v for n, v in c.items() if n.endswith(s))
    return np.stack([f("Combined." + k) for k in "RGB"], -1), f("Depth.Z")


def tela(a):
    a = np.clip(a, 0, 1)
    return (np.where(a <= .0031308, a * 12.92, 1.055 * a ** (1 / 2.4) - .055) * 255 + .5).astype(np.uint8)


def marcas(foto):
    """Um código FNV-1a de 64 bits por bloco de 8 x 8 (motor/src/cenario_hd.c, blockOk)."""
    h, w = foto.shape[:2]
    b = foto.reshape(h // 8, 8, w // 8, 8, 3).transpose(0, 2, 1, 3, 4).reshape(h // 8, w // 8, -1).astype(np.uint64)
    m = np.full(b.shape[:2], 0xCBF29CE484222325, np.uint64)
    with np.errstate(over="ignore"):
        for i in range(b.shape[2]):
            m = (m ^ b[..., i]) * np.uint64(0x100000001B3)
    return "marcas %d %d\n" % (w, h) + "".join(" ".join("%016x" % v for v in l) + "\n" for l in m.tolist())


def main(exr, foto, pasta, cena, nome, T, D, dist, K, x0, y0, tom="", fundo=""):
    T, D, dist, K, x0, y0 = float(T), float(D), int(dist), int(K), float(x0), float(y0)
    cor, z = le(exr)
    if tom:
        *c, claro, viva = map(float, tom.split(","))
        cinza = cor.mean(-1, keepdims=True)
        cor = np.clip(cinza * (1 - viva) + cor * viva, 0, None) * np.array(c) * claro
    cor = tela(cor)
    f = np.asarray(Image.open(foto + "_0.ppm").convert("RGB"))
    cx, cy = round(-x0 * K), round(-y0 * K)
    # o capim rente ao chão vira chão liso na distância: os pés não somem nele, e a distância comprime muito melhor
    v = np.arange(z.shape[0])[:, None] - cy
    plano = dist - v * dist / (dist * K + v)
    z = np.where(np.abs(plano - z) < 2 * 4.5, plano, np.round(N.median_filter(z, 3) / 2) * 2)
    # só cobre o personagem o que também cobre no jogo (camadas 3 e 4 da foto): o resto conta como chão, e ninguém some atrás
    # de tronco ou folha que no original fica atrás dele
    cobre = np.zeros(f.shape[:2], bool)
    for i in (3, 4):
        cobre |= (np.asarray(Image.open(foto + "_%d.ppm" % i).convert("RGB")) != (255, 0, 255)).any(-1)
    cobre = N.gaussian_filter(np.pad(cobre, 160, mode="edge").astype(np.float32), 1.5)
    linha = D + v * dist / (dist * K + v)                     # (a linha do mapa plano de cada linha da imagem)
    coluna = T + (np.arange(z.shape[1])[None] - cx) * plano / (dist * K)
    livre = N.map_coordinates(cobre, [np.broadcast_to(linha + 160, z.shape), coluna + 160], order=1, mode="nearest") < .5
    z = np.where(livre, np.maximum(z, plano), z)
    d = np.where((z > 0) & (z < dist * 2.5), 1 / np.maximum(z, 1), 0)
    topo = float(d.max())
    d = np.where(d > 0, np.maximum(1, np.round(d / topo * 65535)), 0).astype(np.uint16)
    p = lambda n: os.path.join(pasta, n)
    kb = 0
    if fundo:
        Image.fromarray(cor).save(p("relevo_%s.webp" % nome), "WEBP", quality=95, method=6)
    else:
        kb = salva(p("relevo_%s.webp" % nome), p("fundo_%s.webp" % nome), cor, d)
    # a figura plana (aparece só enquanto a imagem carrega)
    a, b = round(cx - T * K), round(cy - D * K)
    plana = Image.fromarray(cor[b:b + f.shape[0] * K, a:a + f.shape[1] * K]).resize((f.shape[1], f.shape[0]), Image.LANCZOS)
    plana.convert("RGBA").save(p(nome + ".webp"), "WEBP", quality=90, method=6)
    open(p(nome + ".txt"), "w").write(marcas(f))
    with open(p("relevo_%s.txt" % nome), "w", encoding="utf-8") as o:
        o.write("# pecas (%s) desenhadas no blender: tools/cenarios\natlas relevo_%s.png\nimagem fundo_%s.png %d %d %d %.3f %.3f %d %.17g\nsemluz\n"
                % (nome, nome, fundo or nome, K, cx, cy, T, D, dist, topo))
    c = open(p("cenario.txt"), encoding="utf-8").read()
    for l in ("area %s 0 0 %s.txt %s.png" % (cena, nome, nome), "relevo %s.png relevo_%s.txt" % (nome, nome)):
        if l not in c.splitlines():
            c += l + "\n"
    open(p("cenario.txt"), "w", encoding="utf-8").write(c)
    print(nome, cor.shape, "KB", kb or os.path.getsize(p("relevo_%s.webp" % nome)) // 1024)


if __name__ == "__main__":
    main(*sys.argv[1:])
