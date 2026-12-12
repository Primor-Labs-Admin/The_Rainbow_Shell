#!/usr/bin/env python3
"""Ícone do JOGAR.exe (The Rainbow Shell, Windows): concha em espiral de arco-íris sobre fundo escuro.

Desenho original, só formas geométricas (arcos coloridos e um círculo), feito aqui mesmo, sem biblioteca de imagem:
o repositório público não leva arquivos binários; o pacote gera o .ico na hora.

    python3 -I tools/te_jogar_win/icone.py SAIDA.ico
"""
import math
import struct
import sys

CORES = [(231, 76, 60), (243, 156, 18), (241, 196, 15), (46, 204, 113), (52, 152, 219), (91, 92, 214), (155, 89, 182)]
FUNDO = (22, 24, 48)
CENTRO = (250, 245, 230)
BASE = 1024.0          # o desenho é pensado numa tela de 1024 e reduzido


def cor_em(x, y):
    """Cor (r, g, b, a) do ponto (x, y) na tela de 1024 x 1024."""
    m, raio_canto = 24.0, 200.0
    # fundo: quadrado de cantos redondos
    cx_q = min(max(x, m + raio_canto), BASE - m - raio_canto)
    cy_q = min(max(y, m + raio_canto), BASE - m - raio_canto)
    if (x < m or x > BASE - m or y < m or y > BASE - m) or math.hypot(x - cx_q, y - cy_q) > raio_canto:
        return (0, 0, 0, 0)
    cx, cy = BASE * 0.5, BASE * 0.56
    d = math.hypot(x - cx, y - cy)
    if d <= 70:
        return CENTRO + (255,)
    ang = math.degrees(math.atan2(y - cy, x - cx)) % 360.0      # 0 = direita, cresce no sentido horário (y para baixo)
    for i in range(len(CORES) - 1, -1, -1):                      # as faixas de dentro ficam por cima
        r, w = 400 - i * 46, 40
        a0 = (160 + i * 18) % 360.0
        if r - w <= d <= r and (ang - a0) % 360.0 <= 290:
            return CORES[i] + (255,)
    return FUNDO + (255,)


def desenha(tam, amostras=4):
    """Pixels BGRA de cima para baixo, com amostras x amostras pontos por pixel (bordas suaves)."""
    passo = BASE / tam
    px = []
    for j in range(tam):
        for i in range(tam):
            soma = [0, 0, 0, 0]
            for sj in range(amostras):
                for si in range(amostras):
                    r, g, b, a = cor_em((i + (si + 0.5) / amostras) * passo, (j + (sj + 0.5) / amostras) * passo)
                    soma[0] += r * a; soma[1] += g * a; soma[2] += b * a; soma[3] += a
            n = amostras * amostras
            a = soma[3] / n
            if a <= 0:
                px.append((0, 0, 0, 0))
            else:
                px.append((round(soma[2] / soma[3]), round(soma[1] / soma[3]), round(soma[0] / soma[3]), round(a)))
    return px


def imagem_ico(tam, px):
    """Uma imagem do .ico: cabeçalho BMP de 32 bits (altura dobrada), pixels de baixo para cima e máscara AND."""
    cab = struct.pack('<IiiHHIIiiII', 40, tam, tam * 2, 1, 32, 0, tam * tam * 4, 0, 0, 0, 0)
    corpo = bytearray()
    for j in range(tam - 1, -1, -1):
        for i in range(tam):
            corpo += bytes(px[j * tam + i])
    linha_mascara = ((tam + 31) // 32) * 4
    mascara = bytearray()
    for j in range(tam - 1, -1, -1):
        bits = bytearray(linha_mascara)
        for i in range(tam):
            if px[j * tam + i][3] == 0:
                bits[i // 8] |= 0x80 >> (i % 8)
        mascara += bits
    return cab + bytes(corpo) + bytes(mascara)


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    tamanhos = [256, 64, 48, 32, 16]
    imagens = [(t, imagem_ico(t, desenha(t, 4 if t >= 64 else 6))) for t in tamanhos]
    saida = struct.pack('<HHH', 0, 1, len(imagens))
    pos = 6 + 16 * len(imagens)
    for t, dados in imagens:
        saida += struct.pack('<BBBBHHII', t % 256, t % 256, 0, 0, 1, 32, len(dados), pos)
        pos += len(dados)
    for _, dados in imagens:
        saida += dados
    with open(sys.argv[1], 'wb') as f:
        f.write(saida)


if __name__ == '__main__':
    main()
