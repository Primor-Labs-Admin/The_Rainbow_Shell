#!/usr/bin/env python3
"""Proporção da Lucca nos Personagens em HD (docs/LUCCA_PROPORCAO.md): cabeça 18% menor, tronco 28% mais estreito,
pernas e sombra 12% mais estreitas. Só mexe nos quadros dela; os pés ficam no mesmo ponto.

    python3 tools/lucca_proporcao.py ENTRADA SAIDA      (ENTRADA = a pasta sprites_hd/personagens_hd com a arte original)

Grava em SAIDA só as 9 folhas mudadas, em WebP sem perdas. Não muda a ENTRADA. Recusa arte que não seja a
original da 1.2.0, para não reduzir duas vezes. Precisa de Pillow e numpy. Nenhuma arte vai no Git: aqui só há números.
"""
import hashlib
import os
import sys

import numpy as np
from PIL import Image, ImageDraw

CABECA, PERNAS, TRONCO = 0.82, 0.88, 0.72
MEIA = 28                  # meia largura do tronco com as mangas: fora disso o pixel só se desloca, sem deformar
PES = 232                  # linha dos pés na célula (âncora 58 x escala 4)
LUCCA = 2                  # o número dela no hd.txt

# pixels da arte original (RGBA, transparente zerado) de cada folha
ORIGINAL = {
    "lucca": "64ab897f4ee15e47509e4bf06aa8683d8ce9302fadadb1ae11cc38798ce1ea21",
    "feira_iguais": "33354cc52f8e85ba950b0cb7417c1243dbd9e96b6e56d44ff5681eefb59f987d",
    "feira_10": "b11f59c410958c15b86198ea940a741c8c1b07ba730d7b1625ef4e1013029dc0",
    "feira_11": "98d0f5a780d1e9c6e4c06327b2b13e715fdd37f6077f9253e90a69efa4a3c175",
    "feira_12": "07296944158f5ddbc8bdca42ba46bd88cea0a502d83cc4cf774d66f5db69b6bf",
    "feira_13": "7e645b64242ea0cdfbda5813c9b95ffeb1dab6624153bb98f6562b3a563d3f75",
    "feira_14": "dc24c9186f4aa884c5253ad2329f4ef56cdd201e3503076eb320a601275cbd21",
    "feira_27": "80cb61b8f910e89d2a41aea2e012a74083c9195807dafdb8d40e438ddfc2b322",
    "feira_28": "e7a8de0a9e3f5cc4cbd3458850305da77cced4c6ecf05fa460447902b884613c",
}

# braços e pistola acima do pescoço, que não são cabeça: (folha, célula) -> polígonos, em pixels da célula
BRACOS = {
('feira_11',6):[[(155,130),(175,130),(175,155),(145,155),(152,145)]],
    ('feira_11',7):[[(155,130),(175,130),(175,155),(145,155),(152,145)]],
    ('feira_12',1):[[(92,80),(111,80),(110,100),(107,110),(105,126),(108,140),(114,150),(92,150)]],
    ('feira_12',2):[[(92,130),(106,128),(110,145),(112,152),(92,152)]],
    ('feira_12',3):[[(153,80),(172,80),(168,110),(157,150),(149,150),(155,138),(159,128),(159,112),(153,104)]],
    ('feira_12',4):[[(92,96),(106,96),(106,112),(105,120),(108,135),(114,150),(100,150),(92,115)]],
    ('feira_12',9):[[(88,86),(108,86),(108,105),(106,108),(110,125),(118,150),(100,150),(90,105)]],
    ('feira_12',10):[[(148,85),(170,85),(165,115),(158,140),(150,152),(143,150),(150,135),(153,115),(148,100)]],
    ('feira_13',0):[[(160,86),(180,86),(180,146),(156,146),(160,130)]],
    ('feira_13',1):[[(84,80),(104,80),(104,130),(108,150),(84,150)]],
    ('feira_13',2):[[(84,80),(102,80),(103,130),(110,150),(84,150)]],
    ('feira_13',3):[[(156,80),(175,80),(175,150),(150,150),(156,120)]],
    ('feira_13',4):[[(160,78),(182,78),(182,150),(150,150),(160,130)]],
    ('feira_13',5):[[(160,85),(182,85),(182,150),(150,150),(160,130)]],
    ('feira_13',6):[[(84,80),(105,80),(105,130),(112,150),(84,150)]],
    ('feira_13',7):[[(86,85),(106,85),(105,130),(110,150),(86,150)]],
    ('feira_13',8):[[(84,80),(103,80),(103,130),(110,150),(84,150)]],
    ('feira_13',9):[[(84,85),(103,85),(104,130),(112,150),(84,150)]],
    ('feira_13',10):[[(149,80),(172,80),(172,150),(146,150),(150,135),(149,125)]],
    ('feira_13',11):[[(150,85),(174,85),(174,150),(146,150),(151,135),(150,120)]],
    ('feira_14',6):[[(85,108),(103,108),(105,125),(110,135),(118,150),(85,150)],[(159,105),(176,105),(176,150),(143,150),(153,132),(159,125)]],
    ('feira_14',7):[[(152,90),(172,90),(168,120),(158,150),(147,150),(153,135),(157,125),(157,105),(153,100)]],
    ('feira_14',8):[[(85,106),(103,106),(103,125),(110,136),(116,150),(85,150)],[(159,106),(174,106),(174,150),(143,150),(153,134),(159,128)]],
    ('feira_14',9):[[(86,90),(105,90),(103,108),(98,115),(97,130),(102,142),(106,152),(92,150),(86,110)]],
    ('feira_27',14):[[(160,80),(178,80),(178,146),(157,146),(157,136),(161,134),(166,124),(166,105),(160,98)]],
    ('feira_28',1):[[(84,78),(104,78),(104,130),(108,150),(84,150)]],
    ('feira_28',4):[[(82,78),(101,78),(101,125),(110,150),(82,150)]],
    ('feira_28',7):[[(155,80),(175,80),(175,150),(150,150),(155,125)]],
    ('feira_28',9):[[(76,115),(99,115),(104,135),(115,146),(110,160),(76,160)],[(182,115),(162,115),(155,135),(146,146),(150,160),(182,160)]],
    ('feira_28',11):[[(76,115),(96,115),(103,134),(112,146),(110,160),(76,160)],[(162,115),(182,115),(182,160),(148,160),(146,148),(158,134)]],
    ('feira_28',12):[[(76,115),(97,115),(103,133),(112,146),(110,160),(76,160)],[(162,115),(182,115),(182,160),(148,160),(146,148),(158,134)]],
}

# trechos de manga que o capacete escondia: (folha, célula) -> linhas
MANGAS = {
('feira_12',3):[[(147,147),(155,128),(161,106)]],
    ('feira_14',9):[[(110,150),(103,128),(98,106)]],
}


def assinatura(im):
    a = np.array(im.convert("RGBA"))
    a[a[:, :, 3] == 0] = 0
    return hashlib.sha256(repr(a.shape).encode() + a.tobytes()).hexdigest()


def quadros(hd):
    """As células (folha, número) da Lucca no hd.txt e o tamanho da célula de cada folha, em pixels da arte."""
    celulas, tamanho, celula, folha = set(), {}, None, None
    with open(hd, encoding="utf-8") as f:
        for linha in f:
            p = linha.split()
            if not p or p[0].startswith("#"):
                continue
            if p[0] == "celula":
                celula = (int(p[1]) * 4, int(p[2]) * 4)
            elif p[0] == "folha":
                folha = p[1][:-4]
                tamanho[folha] = celula
            elif p[0] in ("quadro", "anima") and int(p[1]) == LUCCA:
                for i in range(int(p[4]) if p[0] == "anima" else 1):
                    celulas.add((folha, int(p[3]) + i))
    return sorted(celulas), tamanho


def separa(im):
    """A máscara da cabeça, a linha do pescoço e o meio do cabelo (o cabelo roxo é o que só a cabeça tem)."""
    a = np.array(im).astype(int)
    r, g, b, op = a[..., 0], a[..., 1], a[..., 2], a[..., 3] > 128
    ys, xs = np.where(op & (r > 60) & (b > 70) & (b > g + 30) & (r > g + 25))
    corte = int(np.percentile(ys, 98.5)) + 2
    x0, x1 = int(np.percentile(xs, 1)) - 9, int(np.percentile(xs, 99)) + 9
    yy, xx = np.mgrid[0:a.shape[0], 0:a.shape[1]]
    amarelo = (r > 180) & (g > 140) & (b < 110)
    cabeca = (yy < corte) & (xx >= x0) & (xx <= x1) & ~(amarelo & (yy > corte - 13))   # o lenço fica no corpo
    cabeca |= (yy < int(np.percentile(ys, 2)) + 4) & (xx >= x0 - 10) & (xx <= x1 + 10)  # a antena
    return cabeca, corte, (np.percentile(xs, 2) + np.percentile(xs, 98)) / 2


def afina(corpo, eixo, amostras=4):
    """Estreita em volta do eixo: o tronco por TRONCO, as pernas por PERNAS, com passagem suave na barra."""
    w, h = corpo.size
    grande = np.array(corpo.convert("RGBa").resize((w * amostras, h), Image.BICUBIC).convert("RGBA"))
    saida = np.zeros_like(grande)
    d = (np.arange(w * amostras) + 0.5) / amostras - eixo
    tronco = np.sign(d) * np.where(np.abs(d) <= MEIA, TRONCO * np.abs(d), TRONCO * MEIA + np.abs(d) - MEIA)
    for y in range(h):
        t = min(max((y - (PES - 34)) / 10, 0), 1)
        origem = np.interp(d, (1 - t) * tronco + t * PERNAS * d, d, left=-1e9, right=1e9)
        i = np.floor((origem + eixo) * amostras).astype(int)
        dentro = (i >= 0) & (i < w * amostras)
        saida[y, dentro] = grande[y, i[dentro]]
    return Image.fromarray(saida).convert("RGBa").resize((w, h), Image.BOX).convert("RGBA")


def ajusta(im, bracos=(), mangas=()):
    a = np.array(im)
    cabeca, corte, meio = separa(im)
    if bracos:
        m = Image.new("L", im.size)
        d = ImageDraw.Draw(m)
        for q in bracos:
            d.polygon(q, fill=255)
        cabeca &= np.array(m) == 0
    _, xs = np.where(a[corte + 6:corte + 45, :, 3] > 160)
    eixo = float(np.median(xs))
    topo, resto = a.copy(), a.copy()
    topo[~cabeca] = 0
    resto[cabeca] = 0
    corpo = Image.fromarray(resto)
    if mangas:
        base = Image.new("RGBA", im.size)
        d = ImageDraw.Draw(base)
        for linha in mangas:
            d.line(linha, fill=(62, 28, 12, 255), width=11, joint="curve")
            d.line(linha, fill=(122, 138, 22, 255), width=7, joint="curve")
        base.alpha_composite(corpo)
        corpo = base
    saida = afina(corpo, eixo)
    w = im.size[0]
    menor = Image.fromarray(topo).crop((0, 0, w, corte)).resize((round(w * CABECA), round(corte * CABECA)), Image.LANCZOS)
    camada = Image.new("RGBA", im.size)
    camada.paste(menor, (round(eixo + (meio - eixo) * PERNAS - meio * CABECA), corte - menor.height))
    saida.alpha_composite(camada)
    return saida


def arquivo(pasta, folha):
    for fim in (".webp", ".png"):
        c = os.path.join(pasta, folha + fim)
        if os.path.isfile(c):
            return c
    sys.exit("falta a folha " + folha)


def main(entrada, saida):
    if os.path.realpath(entrada) == os.path.realpath(saida):
        sys.exit("SAIDA tem de ser outra pasta")
    celulas, tamanho = quadros(os.path.join(entrada, "hd.txt"))
    folhas = sorted({f for f, _ in celulas})
    if folhas != sorted(ORIGINAL):
        sys.exit("o hd.txt mudou: as folhas da Lucca são outras: " + " ".join(folhas))
    antes = {f: Image.open(arquivo(entrada, f)).convert("RGBA") for f in folhas}
    for f in folhas:                                   # tudo conferido antes de gravar a primeira
        if assinatura(antes[f]) != ORIGINAL[f]:
            sys.exit(f + ": não é a arte original (já ajustada ou redesenhada); nada foi gravado")
    os.makedirs(saida, exist_ok=True)
    for f in folhas:
        nova = antes[f].copy()
        w, h = tamanho[f]
        por_linha = nova.width // w
        for _, k in (c for c in celulas if c[0] == f):
            x, y = k % por_linha * w, k // por_linha * h
            quadro = antes[f].crop((x, y, x + w, y + h))
            nova.paste(ajusta(quadro, BRACOS.get((f, k), ()), MANGAS.get((f, k), ())), (x, y))
        nova.save(os.path.join(saida, f + ".webp"), "WEBP", lossless=True, quality=100, method=6, exact=True)
    print(f"{len(celulas)} desenhos em {len(folhas)} folhas gravados em {saida}")


if __name__ == "__main__":
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    main(sys.argv[1], sys.argv[2])
