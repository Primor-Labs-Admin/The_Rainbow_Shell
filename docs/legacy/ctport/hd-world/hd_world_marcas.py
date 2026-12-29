#!/usr/bin/env python3
"""Marcas de um cenário do HD-World (motor/src/cenario_hd.h): dizem ao motor qual quadro do jogo um desenho substitui.

    python3 tools/hd_world_marcas.py QUADRO_DO_JOGO.png ARTE.png SAIDA.txt

QUADRO_DO_JOGO.png (tamanho do jogo) fica só na máquina de quem desenha: NUNCA no Git nem no pacote. A saída traz só um
número (FNV-1a de 64 bits) por bloco de 8x8, sobre os pixels que a arte cobre; nenhuma cor do jogo sai daqui.
"""
import sys
import numpy as np
from PIL import Image


def marcas(ref, arte):
    h, w = ref.shape[:2]
    e = arte.shape[1] // w
    if e not in (1, 2, 4) or arte.shape[:2] != (h * e, w * e):
        raise SystemExit("a arte precisa ter 1, 2 ou 4 vezes o tamanho do quadro")
    cobre = arte[::e, ::e, 3] >= 128
    linhas = ["marcas %d %d" % (w, h)]
    for by in range(0, h, 8):
        linha = []
        for bx in range(0, w, 8):
            m = 14695981039346656037
            for y in range(by, min(by + 8, h)):
                for x in range(bx, min(bx + 8, w)):
                    if cobre[y, x]:
                        for c in ref[y, x, :3]:
                            m = ((m ^ int(c)) * 1099511628211) & 0xFFFFFFFFFFFFFFFF
            linha.append("%016x" % m)
        linhas.append(" ".join(linha))
    return "\n".join(linhas) + "\n"


if __name__ == "__main__":
    if len(sys.argv) != 4:
        raise SystemExit(__doc__)
    r, a = (np.array(Image.open(p).convert("RGBA")) for p in sys.argv[1:3])
    with open(sys.argv[3], "w") as f:
        f.write(marcas(r, a))
