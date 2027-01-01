"""Da foto de um mapa de montanha (CT_CEN_FOTO) tira ONDE fica cada coisa e a altura de cada ponto do chão.

    python relevo_le.py FOTO SAIDA.npz [conferencia.png] [LARGURA ALTURA]

Cada ponto é chão (a altura não muda descendo a figura), paredão (desce 1 a cada ponto, porque a câmera olha a 45 graus) ou água (altura 0).
Com isso a altura sai de uma conta só, por mínimos quadrados; onde o desenho se contradiz, a diferença vira uma ladeira suave. As imagens
são do jogo, da ROM de quem faz: não vão para o Git nem para o pacote. O que sai daqui são contornos e alturas; nenhuma cor passa adiante.
"""
import os
import sys

import numpy as np
from PIL import Image, ImageDraw
from scipy import ndimage as N
from scipy import sparse as E
from scipy.sparse.csgraph import connected_components
from scipy.sparse.linalg import cg

GRAMA, PAREDE, AGUA = 0, 1, 2
CORTES = {"113": [[(244, 190), (256, 206)], [(0, 58), (8, 52)]]}


def maiores(m, n):
    q, _ = N.label(m, np.ones((3, 3)))
    t = np.bincount(q.ravel())
    t[0] = 0
    return (t >= n)[q]


def folhagem(a, v):
    """As folhas de outono: laranja, vermelho e o escuro entre elas."""
    r, g, b = (a[..., i].astype(int) for i in range(3))
    f = N.binary_closing((r > 100) & (r - g > 38) & (b < 70) & ~v, np.ones((3, 3)), iterations=3)
    return maiores(N.binary_opening(f, iterations=2), 250)


def classes(c):
    r, g, b = (c[..., i].astype(float) for i in range(3))
    alto, baixo = c.max(-1).astype(float), c.min(-1).astype(float)
    sat = (alto - baixo) / np.maximum(alto, 1)
    agua = (g > r + 4) & (b > r) & (alto < 90)
    agua = maiores(N.binary_opening(N.binary_closing(agua, np.ones((3, 3)), iterations=3), iterations=2), 200)
    cinza = (((sat < .48) & (alto > 62)) | ((alto <= 66) & (b > g - 2) & (r >= g))) & ~agua
    par = N.uniform_filter(cinza.astype(float), 5) > .55
    par = N.binary_closing(N.binary_opening(par, iterations=2), np.ones((3, 3)), iterations=2)
    par = N.binary_fill_holes(maiores(par, 450)) & ~agua        # (menor que isso é pedra solta)
    return agua, par, cinza


def resolve(L, corte, beira, cortes=(), base=0.0, voltas=3000):
    """A altura de cada ponto. corte: entre o ponto e o de baixo há um degrau que a figura não mostra (a beira de trás de um platô)."""
    h, w = L.shape
    risco = Image.new("L", (w, h))
    for q in cortes:                                         # (onde a folhagem esconde a beira, quem faz risca à mão)
        ImageDraw.Draw(risco).line([tuple(p) for p in q], fill=1, width=3)
    barra = (N.binary_dilation(beira, np.ones((3, 3))) | (np.asarray(risco) > 0)) & (L == GRAMA)
    i = np.arange(h * w).reshape(h, w)
    li, co, va, al, n = [], [], [], [], 0

    def liga(a, b, peso, dif):
        nonlocal n
        k = len(a)
        li.extend((np.arange(n, n + k),) * 2)
        co.extend((a, b))
        va.extend((np.full(k, -peso), np.full(k, peso)))
        al.append(np.full(k, peso * dif))
        n += k
    c, b = np.s_[:-1], np.s_[1:]
    livre = ~corte[:-1] & (L[:-1] != AGUA) & ((L[1:] != AGUA) | (L[:-1] == PAREDE))
    p = (L == PAREDE).astype(int)
    for u, v_ in ((c, b), (np.s_[:, :-1], np.s_[:, 1:])):    # (a água acompanha o pé dos paredões)
        m = (L[u] == AGUA) & (L[v_] == AGUA)
        liga(i[u][m], i[v_][m], 1., 0.)
    for a, e, dif in ((1, 1, -1.), (1, 0, -.5), (0, 1, -.5)):
        m = livre & (p[:-1] == a) & (p[1:] == e)
        liga(i[c][m], i[b][m], 3., dif)
    m = livre & (p[:-1] + p[1:] == 0) & ~barra[:-1] & ~barra[1:]
    liga(i[c][m], i[b][m], 1., 0.)
    g = (L == GRAMA) & ~barra
    m = g[:, :-1] & g[:, 1:]
    liga(i[:, :-1][m], i[:, 1:][m], 1., 0.)
    m = (L[:, :-1] == PAREDE) & (L[:, 1:] == PAREDE)
    liga(i[:, :-1][m], i[:, 1:][m], .5, 0.)
    # a beirada de cima de um paredão é do platô: desce reto até ele
    acima = np.zeros((h, w), bool)
    for y in range(h - 2, -1, -1):
        acima[y] = (L[y] == GRAMA) & ~corte[y] & ((L[y + 1] == PAREDE) | (acima[y + 1] & barra[y + 1]))
    m = livre & acima[:-1] & (p[1:] == 0) & (barra[:-1] | barra[1:])
    liga(i[c][m], i[b][m], 1., 0.)
    M = E.csr_matrix((np.concatenate(va), (np.concatenate(li), np.concatenate(co))), (n, h * w))
    _, peca = connected_components(M.T @ M, directed=False)
    solto = (np.bincount(peca)[peca] < 400).reshape(h, w)    # (ilhotas que nada prende: ficam com a altura do vizinho)
    A = M.T @ M + E.identity(h * w) * 1e-6
    s, _ = cg(A, M.T @ np.concatenate(al) + 1e-6 * base, rtol=1e-8, maxiter=voltas, M=E.diags(1 / A.diagonal()))
    H = s.reshape(h, w)
    k = N.distance_transform_edt(solto, return_distances=False, return_indices=True)
    H = H[k[0], k[1]]
    H = H - np.percentile(H, .5)                       # (o lugar mais baixo fica no zero)
    solta = barra & ~acima                                   # (o resto da beirada fica com o lado mais alto)
    alto = N.grey_dilation(np.where(solta, -1e9, H), footprint=np.ones((9, 9)))
    return np.where(solta & (alto > -1e8), alto, H)


def principal(foto, saida, conf=None, lar=None, alt=None):
    F = [np.asarray(Image.open("%s_%d.ppm" % (foto, k)).convert("RGB")) for k in range(5)]
    if lar:
        F = [f[:int(alt), :int(lar)] for f in F]
    V = [(f == (255, 0, 255)).all(-1) for f in F]
    fol = np.any([folhagem(F[k], V[k]) for k in (1, 2, 3, 4)], 0)
    # o chão: as camadas de baixo para cima, sem as folhas
    c, falta = np.zeros_like(F[0]), np.ones(F[0].shape[:2], bool)
    ordem = sorted((1, 2, 3, 4), key=lambda k: V[k].mean())
    for k in ordem:
        m = ~V[k] & falta & ~folhagem(F[k], V[k])
        c[m], falta = F[k][m], falta & ~m
    for k in ordem[1:]:                                      # (as beiradas que a outra camada põe por cima do chão)
        r, g, b = (F[k][..., i].astype(int) for i in range(3))
        m = ~V[k] & ~fol & ~((r - b > 45) & (r - g > 12))    # (menos a madeira)
        c[m] = F[k][m]
    i = N.distance_transform_edt(falta, return_distances=False, return_indices=True)
    c = c[i[0], i[1]]
    np.savez_compressed(saida, chao=c, folhas=fol)
    agua, par, cinza = classes(c)
    L = np.where(agua, AGUA, np.where(par, PAREDE, GRAMA)).astype(np.uint8)
    fiapo = (L == GRAMA) & ~maiores(L == GRAMA, 150)          # (restos de verde na margem)
    k = N.distance_transform_edt(fiapo, return_distances=False, return_indices=True)
    L = L[k[0], k[1]]
    agua, par = L == AGUA, L == PAREDE
    beira = cinza & ~par & ~agua & (c.max(-1) > 105)
    # a beira de trás: paredão ou água em cima, uma fila de pedrinhas claras e grama embaixo
    corte = np.zeros(L.shape, bool)
    luz = N.uniform_filter(c.max(-1).astype(float), 3)
    for y in range(2, L.shape[0] - 6):
        m = (L[y] != GRAMA) & (L[y + 1] == GRAMA)
        perto = beira[y - 1:y + 5].any(0) | ((luz[y + 1:y + 4].max(0) - luz[y - 2:y].mean(0)) > 75)
        corte[y] = m & ((L[y] == AGUA) | perto)
    H = resolve(L, corte, beira, CORTES.get(os.path.basename(foto).lstrip("c"), ()))
    np.savez_compressed(saida, chao=c, folhas=fol, classe=L, corte=corte, altura=H, beira=beira)
    print("altura", round(float(H.min())), round(float(H.max())), {n: int((L == k).sum()) for k, n in enumerate(("grama", "parede", "agua"))})
    if conf:
        cor = np.array([(96, 160, 70), (150, 130, 110), (30, 70, 120)], np.uint8)[L]
        cor[corte] = (255, 0, 0)
        cor[beira] = (240, 230, 200)
        cor[fol] = cor[fol] // 2 + np.array((110, 40, 0), np.uint8)
        g = (np.clip(H / max(H.max(), 1), 0, 1) * 255).astype(np.uint8)
        pal = np.array([(int(255 * abs(np.sin(t * 9))), int(255 * t), int(255 * (1 - t))) for t in np.linspace(0, 1, 256)], np.uint8)
        Image.fromarray(np.hstack([c, cor, pal[g]])).resize((c.shape[1] * 6, c.shape[0] * 2), 0).save(conf)


if __name__ == "__main__":
    principal(*sys.argv[1:])
