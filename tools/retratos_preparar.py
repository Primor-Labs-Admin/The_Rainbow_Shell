#!/usr/bin/env python3
"""retratos_preparar.py -- prepara a arte nova dos personagens para o módulo "retratos" (1.1.0).

As ilustrações originais (do produtor) NÃO ficam no repositório. Este programa só as transforma nos 15 PNG que o
Abalone espera (abalone/project/retratos.gd), sempre do mesmo jeito (mesma entrada = mesmos bytes):

  rosto/<nome>.png   retrato quadrado: recorte central, LADO x LADO (padrão 384), RGB;
  corpo/<nome>.png   figura de corpo inteiro: o fundo claro do papel sai (só a parte ligada às bordas da imagem, então
                     o branco de dentro do desenho fica), recorte justo, altura ALTURA (padrão 560), RGBA.

Uso (sempre python3 -I):
  retratos_preparar.py --rostos PASTA --corpos PASTA --saida PASTA [--lado 384] [--altura 560]
PASTA de rostos: crono marle lucca robo frog ayla magus epoch (.jpg ou .png); de corpos: os sete primeiros.
A saída é SAIDA/retratos/rosto/*.png e SAIDA/retratos/corpo/*.png. Precisa de Pillow e numpy.
"""
import argparse, sys
from pathlib import Path

NOMES = ["crono", "marle", "lucca", "robo", "frog", "ayla", "magus", "epoch"]
FIGURAS = 7


def achar(pasta, nome):
    for ext in (".png", ".jpg", ".jpeg"):
        p = Path(pasta) / (nome + ext)
        if p.is_file() and not p.is_symlink():
            return p
    sys.exit("falta a imagem de %s em %s" % (nome, pasta))


def rosto(origem, destino, lado):
    from PIL import Image
    im = Image.open(origem).convert("RGB")
    n = min(im.size)
    x0, y0 = (im.width - n) // 2, (im.height - n) // 2
    im = im.crop((x0, y0, x0 + n, y0 + n)).resize((lado, lado), Image.LANCZOS)
    im.save(destino, "PNG", optimize=True)


def fundo_ligado(cand):
    """A parte de `cand` (bool, 2D) ligada às bordas da imagem: varreduras alternadas até não mudar."""
    import numpy as np
    fora = np.zeros_like(cand)
    fora[0, :] = cand[0, :]; fora[-1, :] = cand[-1, :]; fora[:, 0] = cand[:, 0]; fora[:, -1] = cand[:, -1]
    while True:
        antes = int(fora.sum())
        # espalha ao longo das linhas e das colunas, nos dois sentidos, por trechos contínuos de candidatos
        for eixo in (1, 0):
            for inv in (False, True):
                a = fora if not inv else np.flip(fora, eixo)
                c = cand if not inv else np.flip(cand, eixo)
                # um candidato vira fundo se o anterior no eixo for fundo: acumulado por trechos
                barreira = ~c
                grupo = np.cumsum(barreira, axis=eixo)
                # dentro de cada trecho (mesmo grupo), "já apareceu fundo antes?": o maior grupo com fundo visto até aqui
                marca = np.where(a, grupo, -1)
                visto = np.maximum.accumulate(marca, axis=eixo)
                novo = c & (visto == grupo)
                if inv:
                    novo = np.flip(novo, eixo)
                fora |= novo
        if int(fora.sum()) == antes:
            return fora


def corpo(origem, destino, altura):
    import numpy as np
    from PIL import Image, ImageFilter
    im = Image.open(origem).convert("RGB")
    a = np.asarray(im).astype(np.int16)
    h, w, _ = a.shape
    q = 24
    cantos = np.concatenate([a[:q, :q].reshape(-1, 3), a[:q, -q:].reshape(-1, 3), a[-q:, :q].reshape(-1, 3), a[-q:, -q:].reshape(-1, 3)])
    papel = np.median(cantos, axis=0)
    dist = np.abs(a - papel).max(axis=2)
    sat = a.max(axis=2) - a.min(axis=2)
    lum = a.sum(axis=2) // 3
    # papel claro, mais a sombra cinza sem cor que o desenho põe no chão
    cand = (dist <= 20) | ((sat <= 16) & (lum >= 150))
    fora = fundo_ligado(cand)
    alfa = Image.fromarray(np.where(fora, 0, 255).astype(np.uint8), "L")
    alfa = alfa.filter(ImageFilter.MinFilter(3)).filter(ImageFilter.GaussianBlur(0.8))
    caixa = alfa.point(lambda v: 255 if v > 24 else 0).getbbox()
    if not caixa:
        sys.exit("figura vazia: %s" % origem)
    m = max(2, int(0.01 * (caixa[3] - caixa[1])))
    caixa = (max(0, caixa[0] - m), max(0, caixa[1] - m), min(w, caixa[2] + m), min(h, caixa[3] + m))
    rgba = im.convert("RGBA"); rgba.putalpha(alfa)
    rgba = rgba.crop(caixa)
    larg = max(1, round(rgba.width * altura / rgba.height))
    rgba = rgba.convert("RGBa").resize((larg, altura), Image.LANCZOS).convert("RGBA")   # alfa pré-multiplicado: sem franja
    rgba.save(destino, "PNG", optimize=True)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--rostos", required=True); ap.add_argument("--corpos", required=True); ap.add_argument("--saida", required=True)
    ap.add_argument("--lado", type=int, default=384); ap.add_argument("--altura", type=int, default=560)
    o = ap.parse_args()
    if not (256 <= o.lado <= 1024 and 128 <= o.altura <= 1024):
        sys.exit("lado: 256 a 1024; altura: 128 a 1024")
    base = Path(o.saida) / "retratos"
    (base / "rosto").mkdir(parents=True, exist_ok=True); (base / "corpo").mkdir(parents=True, exist_ok=True)
    for i, n in enumerate(NOMES):
        rosto(achar(o.rostos, n), base / "rosto" / (n + ".png"), o.lado)
        if i < FIGURAS:
            corpo(achar(o.corpos, n), base / "corpo" / (n + ".png"), o.altura)
        print("ok", n)


if __name__ == "__main__":
    main()
