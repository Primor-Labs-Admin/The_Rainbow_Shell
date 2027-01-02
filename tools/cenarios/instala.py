"""Põe um cenário desenhado no Blender (comum.grava) na pasta das salas, no formato "imagem" (docs/CENARIOS_NO_BLENDER.md).

    python instala.py CENARIO.exr FOTO PASTA_DAS_SALAS CENA NOME T D DIST K X0 Y0 [tom] [fundo de outro NOME] [area=X,Y,L,A] [igual=CENA,CENA] [tapete=r,g,b] [porta=ABERTA.exr,PX,PY,X,Y]

T D DIST K X0 Y0: os mesmos números dados a comum.camera. tom: "r,g,b,claro,viva" multiplica a cor; viva 1 = como desenhada, menos = mais cinza (a mesma mata em outra época).
Com o último argumento, a distância não é gravada de novo: usa a do outro cenário (mesma câmera, mesmas peças).
area: a sala é só este pedaço do mapa (T e D continuam os do mapa inteiro); o vazio em volta dela fica escuro.
igual: as outras cenas com o mesmo mapa (linha `igual` do cenario.txt: nada é guardado de novo).
saida=X,D/X,D: a beira do chão por onde se sai, no desenho da área (a seta dourada).
passa=X,Y,L,A/X,Y,L,A: onde o personagem anda por cima do que está nas camadas da frente (ponte, escada): ali nada o cobre.
chao=LEITURA.npz: a leitura de relevo_le.py; a beirada de grama que no jogo só cobre quem está no andar de baixo não cobre ninguém.
porta (várias, com +): o vão da porta desenhado com ela aberta, que entra no ponto PX,PY da imagem; a porta fechada vira um recorte, mostrado
enquanto o jogo mostra a porta fechada no ponto X,Y da sala. Com ",tampa" no fim (baú): a tampa aberta nunca fica à frente do recorte.
tapete=A,B,C: o pano vinho em outra época: vermelho x A, verde x B, azul = vermelho x C.
troca=OUTRO.exr,PX,PY (vários, com +): um pedaço desenhado de outro jeito, no ponto PX,PY da imagem (os dois tronos do ano 600).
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


def sala(f):
    """Onde há sala no mapa plano: o vazio é a cor mais comum, fora do contorno."""
    c, n = np.unique(f.reshape(-1, 3), axis=0, return_counts=True)
    s = (f != c[n.argmax()]).any(-1)
    y, x = np.ogrid[-9:10, -9:10]
    s = N.binary_fill_holes(N.binary_closing(np.pad(s, 48), np.ones((3, 3)), 2))
    s = N.binary_closing(s, y * y + x * x <= 81)                             # (o contorno do mapa anda em degraus: fecha as mordidas)
    s = (N.gaussian_filter(s.astype(np.float32), 5) > .5)[48:-48, 48:-48]
    q, n = N.label(s)                                                        # (um pedaço de outra sala, cortado pela beira, sai)
    for i in range(1, n + 1):
        g = q == i
        if g.sum() < s.sum() * .2 and (g[0].any() or g[-1].any() or g[:, 0].any() or g[:, -1].any()):
            s &= ~g
    return N.gaussian_filter(s.astype(np.float32), 1.6)


def main(exr, foto, pasta, cena, nome, T, D, dist, K, x0, y0, *resto):
    opc = dict(a.split("=") for a in resto if "=" in a)
    tom, fundo = ([a for a in resto if "=" not in a] + ["", ""])[:2]
    T, D, dist, K, x0, y0 = float(T), float(D), int(dist), int(K), float(x0), float(y0)
    cor, z = le(exr)
    folhas = []
    for q in opc["troca"].split("+") if "troca" in opc else ():
        arq, px, py = q.split(",")
        c2, z2 = le(arq)
        r = np.s_[int(py):int(py) + z2.shape[0], int(px):int(px) + z2.shape[1]]
        cor, z = cor.copy(), z.copy()
        cor[r], z[r] = c2, z2
    for q in opc["porta"].split("+") if "porta" in opc else ():              # a sala fica com a porta aberta; a fechada, à parte
        arq, px, py, qx, qy, *tampa = q.split(",")
        c2, z2 = le(arq)
        r = np.s_[int(py):int(py) + z2.shape[0], int(px):int(px) + z2.shape[1]]
        m = N.binary_dilation(N.binary_opening(np.abs(z[r] - z2) > 2, np.ones((3, 3))), iterations=2)
        folhas.append((r, m, cor[r].copy(), z[r].copy(), px, py, qx, qy))
        cor, z = cor.copy(), z.copy()
        cor[r], z[r] = np.where(m[..., None], c2, cor[r]), np.where(m, np.maximum(z2, z[r]) if tampa else z2, z[r])

    def pinta(cor):
        if "tapete" in opc:                                                  # (o pano vinho, medido antes do tom: à luz da tocha o azul cai)
            r = np.maximum(cor[..., 0], 1e-4)
            m = (np.clip((cor[..., 2] / r - .15) / .08, 0, 1) * np.clip((.45 - cor[..., 1] / r) / .15, 0, 1))[..., None]
        if tom:
            *c, claro, viva = map(float, tom.split(","))
            cinza = cor.mean(-1, keepdims=True)
            cor = np.clip(cinza * (1 - viva) + cor * viva, 0, None) * np.array(c) * claro
        if "tapete" in opc:
            a, b, c = map(float, opc["tapete"].split(","))
            cor = cor * (1 - m) + m * np.stack([cor[..., 0] * a, cor[..., 1] * b, cor[..., 0] * c], -1)
        return tela(cor)
    cor = pinta(cor)
    f = np.asarray(Image.open(foto + "_0.ppm").convert("RGB"))
    ax, ay, al, aa = map(int, opc["area"].split(",")) if "area" in opc else (0, 0, f.shape[1], f.shape[0])
    corte = np.s_[ay:ay + aa, ax:ax + al]
    forma = f
    if not f.any():                                                          # (a nave da catedral: a foto chapada sai preta; a forma da sala vem das camadas)
        forma = np.zeros_like(f)
        for i in (1, 2, 3):
            if os.path.exists(foto + "_%d.ppm" % i):
                c = np.asarray(Image.open(foto + "_%d.ppm" % i).convert("RGB"))
                forma = np.where((c != (255, 0, 255)).any(-1)[..., None], c, forma)
    f, forma, T, D = f[corte], forma[corte], T - ax, D - ay
    cx, cy = round(-x0 * K), round(-y0 * K)
    # o capim rente ao chão vira chão liso na distância: os pés não somem nele, e a distância comprime muito melhor
    v = np.arange(z.shape[0])[:, None] - cy
    plano = dist - v * dist / (dist * K + v)
    z = np.where(np.abs(plano - z) < 2 * 4.5, plano, np.round(N.median_filter(z, 3) / 2) * 2)
    z0 = z
    # só cobre o personagem o que também cobre no jogo (camadas 3 e 4 da foto): o resto conta como chão, e ninguém some atrás
    # de tronco ou folha que no original fica atrás dele
    cobre = np.zeros(f.shape[:2], bool)
    for i in (3, 4):
        cobre |= (np.asarray(Image.open(foto + "_%d.ppm" % i).convert("RGB"))[corte] != (255, 0, 255)).any(-1)
    if "chao" in opc:
        le_ = np.load(opc["chao"])
        cobre &= ~((le_["classe"] == 0) & ~le_["folhas"].astype(bool))[corte]
    for q in opc.get("passa", "").split("/"):
        if q:
            a, b, c_, e = map(int, q.split(","))
            cobre[max(b - ay, 0):b - ay + e, max(a - ax, 0):a - ax + c_] = False
    cobre = N.gaussian_filter(np.pad(cobre, 160, mode="edge").astype(np.float32), 1.5)
    linha = D + v * dist / (dist * K + v)                     # (a linha do mapa plano de cada linha da imagem)
    coluna = T + (np.arange(z.shape[1])[None] - cx) * plano / (dist * K)
    livre = N.map_coordinates(cobre, [np.broadcast_to(linha + 160, z.shape), coluna + 160], order=1, mode="nearest") < .5
    z = np.where(livre, np.maximum(z, plano), z)
    if "area" in opc:
        # cada ponto volta ao lugar dele no mapa plano pela própria distância (parede alta não escorrega)
        zz = np.where(z0 < dist * 2, z0, plano)
        s = N.map_coordinates(np.pad(sala(forma), 8), [D + 8 + v * zz / (dist * K), T + 8 + (np.arange(z.shape[1])[None] - cx) * zz / (dist * K)], order=1)
        s = np.where(z0 < dist * 2, np.clip((s - .42) / .3, 0, 1), 0)          # (onde não há nada modelado, também)
        cor = (cor * s[..., None] + np.array((24, 8, 8)) * (1 - s[..., None])).astype(np.uint8)   # (a cor com que o motor cobre o resto da tela)
        # o escuro em volta: onde no jogo ele passa por cima do personagem (as saídas), fica na frente dele aqui também
        z = np.where(s <= .5, np.where(livre, plano, plano - 140), z)
    d = np.where((z > 0) & (z < dist * 2.5), 1 / np.maximum(z, 1), 0)
    topo = float(d.max())
    d = np.where(d > 0, np.maximum(1, np.round(d / topo * 65535)), 0).astype(np.uint16)
    p = lambda n: os.path.join(pasta, n)
    kb = 0
    if fundo:
        Image.fromarray(cor).save(p("relevo_%s.webp" % nome), "WEBP", quality=95, method=6)
    else:
        kb = salva(p("relevo_%s.webp" % nome), p("fundo_%s.webp" % nome), cor, d)
    recorte = ""
    if folhas:                                                               # (todas numa folha só, uma embaixo da outra)
        fc, fd, linhas, alto = [], [], "", 0
        larga = max(f_[1].shape[1] for f_ in folhas)
        cheia = cor.copy()
        for r, m, c2, z2, px, py, qx, qy in folhas:
            c2, pl = pinta(c2), np.broadcast_to(plano, z.shape)[r]
            z2 = np.where(livre[r], np.maximum(z2, pl), z2) - 4              # (um pouco à frente do vão)
            d2 = np.where(m, np.clip(np.round(1 / z2 / topo * 65535), 1, 65535), 0).astype(np.uint16)
            c2 = np.where(m[..., None], c2, c2[m].mean(0).astype(np.uint8))
            cheia[r] = np.where(m[..., None], c2, cor[r])
            sobra = larga - m.shape[1]
            fc.append(np.pad(c2, ((0, 0), (0, sobra), (0, 0)), mode="edge"))
            fd.append(np.pad(d2, ((0, 0), (0, sobra))))
            linhas += "quando %s %s %s.png\nrecorte %s %s %d %d 0 %d\nsempre\n" % (qx, qy, nome, px, py, m.shape[1], m.shape[0], alto)
            alto += m.shape[0]
        kb += salva(p("recortes_%s.webp" % nome), p("recortes_fundo_%s.webp" % nome), np.concatenate(fc), np.concatenate(fd))
        recorte = "recortes recortes_%s.png recortes_fundo_%s.png\n" % (nome, nome), linhas
        cor = cheia
    # a figura plana (aparece só enquanto a imagem carrega)
    a, b = round(cx - T * K), round(cy - D * K)
    if "area" in opc:                                                        # (pela mesma perspectiva: nada pula quando a imagem chega)
        q, X = np.mgrid[0:f.shape[0] * K, 0:f.shape[1] * K] / K
        zz = dist / (dist - (q - D))
        q, X = cy + (q - D) * K * zz, cx + (X - T) * K * zz
        cor = np.stack([N.map_coordinates(cor[..., i], [q, X], order=1) for i in range(3)], -1)
        a = b = 0
    plana = Image.fromarray(cor[b:b + f.shape[0] * K, a:a + f.shape[1] * K]).resize((f.shape[1], f.shape[0]), Image.LANCZOS)
    plana.convert("RGBA").save(p(nome + ".webp"), "WEBP", quality=90, method=6)
    open(p(nome + ".txt"), "w").write(marcas(f))
    with open(p("relevo_%s.txt" % nome), "w", encoding="utf-8") as o:
        o.write("# pecas (%s) desenhadas no blender: tools/cenarios\natlas relevo_%s.png\nimagem fundo_%s.png %d %d %d %.3f %.3f %d %.17g\n%ssemluz\n%s%s"
                % (nome, nome, fundo or nome, K, cx, cy, T, D, dist, topo, recorte[0] if recorte else "", "".join("saida %s %s\n" % tuple(q.split(",")) for q in opc["saida"].split("/")) if "saida" in opc else "",
                   recorte[1] if recorte else ""))
    c = open(p("cenario.txt"), encoding="utf-8").read()
    iguais = opc.get("igual", "").replace(",", " ")
    if iguais:                                       # (uma linha só por cena: com duas o motor recusa a lista inteira)
        c = "".join(l + "\n" for l in c.splitlines() if not l.startswith("igual %s " % cena) or l == "igual %s %s" % (cena, iguais))
    for l in ["area %s %d %d %s.txt %s.png" % (cena, ax, ay, nome, nome), "relevo %s.png relevo_%s.txt" % (nome, nome)] + (["igual %s %s" % (cena, iguais)] if iguais else []):
        if l not in c.splitlines():
            c += l + "\n"
    open(p("cenario.txt"), "w", encoding="utf-8").write(c)
    print(nome, cor.shape, "KB", kb or os.path.getsize(p("relevo_%s.webp" % nome)) // 1024)


if __name__ == "__main__":
    main(*sys.argv[1:])
