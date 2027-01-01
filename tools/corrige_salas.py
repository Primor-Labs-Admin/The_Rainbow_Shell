#!/usr/bin/env python3
"""Acertos nas salas 3D já prontas da Dobra Viva (docs/SALAS_SUMICOS_E_SAIDAS.md). A arte não fica no Git; os acertos, sim.

    python3 tools/corrige_salas.py PASTA            (PASTA = .../dobra_viva/mundo_25d/salas, a cópia que vai no pacote)
    python3 tools/corrige_salas.py PASTA --conferir (só confere; sai com 1 se faltar algum acerto)

Mexe só nas linhas de texto `apoio`, `rampa` e `saida` de relevo_<sala>.txt (formato: motor/src/cenario_25d.h). Pode rodar
de novo: o que já está certo fica como está. Números em pixels do mapa, a partir do canto da sala.
"""
import os
import sys

# (sala, linha antiga, linha nova)
TROCAS = [
    # a faixa da frente do quarto de cima da pousada inteira é chão: antes, fora da escada, quem pisava nela sumia
    ("pousada2", "rampa 130 126.2 190 127.6 -1.8 -33", "rampa -200 126.2 500 127.6 -1.8 -33"),
    # escadas laterais: quem subia ia parar à frente ou por baixo dos degraus; agora fica sempre logo atrás do corrimão
    ("lucca_salao", "apoio 32 80 80 112 48 0", "rampa 32 108.5 80 109.5 68.5 -2.5"),
    ("lucca_salao", "apoio 112 80 160 112 0 48", "rampa 112 108.5 160 109.5 68.5 -2.5"),
    ("prefeito_1f", "apoio 192 175 240 206 0 47", "rampa 192 202.5 240 203.5 64.5 -2.5"),
]

# objetos do jogo que ficam em cima de um móvel (sem isto, ficam no chão, dentro dele)
APOIOS = {
    "mercado": ["apoio 56 126 80 129.5 16 16"],            # o bicho branco do balcão
    "lucca_quarto": ["apoio 34 111 46 113 16 16",          # o mesmo bicho, na bancada
                     "apoio 98 82 110 84 16 16"],          # o portal fechado
    "lucca_cozinha": ["apoio 130 142 142 144 15 15"],      # a folha de papel na mesa
    "lucca_oficina": ["apoio 162 286 174 288 15 15"],      # quem fica em cima do tambor
    "feira439": ["apoio 690 215.5 718 264.5 -8 -8"],       # as latas na mesa da aposta
}

# saídas na borda da frente (lá não há porta à vista): meio e borda do piso
SAIDAS = {
    "sala": [(152, 188)], "prefeito_1f": [(344, 180)], "vizinho": [(176, 180)], "casa15": [(128, 180)],
    "pousada2": [(160, 148)], "pousada1": [(72, 316)], "loja39": [(64, 180)], "bilheteria": [(80, 180)],
    "mercado": [(64, 180)], "casa56": [(64, 180)], "casa61": [(48, 180)], "cafe53": [(48, 164)],
    "lucca_cozinha": [(64, 132)], "lucca_quarto": [(64, 212)], "lucca_pais": [(64, 164)], "lucca_salao": [(96, 148)],
    "lucca_oficina": [(56, 308)],
}


def corrige(nome, texto):
    linhas = texto.split("\n")
    for sala, velha, nova in TROCAS:
        if sala == nome and nova not in linhas:
            if linhas.count(velha) != 1:
                raise SystemExit("%s: não achei a linha '%s'" % (nome, velha))
            linhas[linhas.index(velha)] = nova
    novas = APOIOS.get(nome, []) + ["saida %g %g" % s for s in SAIDAS.get(nome, [])]
    novas = [l for l in novas if l not in linhas]
    if novas:                                                # (o primeiro apoio que serve vale: os novos vêm antes)
        i = next(i for i, l in enumerate(linhas) if l.startswith("atlas ")) + 1
        linhas[i:i] = novas
    return "\n".join(linhas)


def main(a):
    if not a or len(a) > 2 or a[1:] not in ([], ["--conferir"]):
        raise SystemExit(__doc__)
    mudou = 0
    for nome in sorted({t[0] for t in TROCAS} | set(APOIOS) | set(SAIDAS)):
        p = os.path.join(a[0], "relevo_%s.txt" % nome)
        with open(p, encoding="utf-8", newline="") as f:
            velho = f.read()
        novo = corrige(nome, velho)
        if novo != velho:
            mudou += 1
            print("%s: %s" % (nome, "falta acerto" if a[1:] else "corrigida"))
            if not a[1:]:
                with open(p + ".novo", "w", encoding="utf-8", newline="") as f:
                    f.write(novo)
                os.replace(p + ".novo", p)
    print("%d salas %s" % (mudou, "a corrigir" if a[1:] else "corrigidas"))
    return 1 if a[1:] and mudou else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
