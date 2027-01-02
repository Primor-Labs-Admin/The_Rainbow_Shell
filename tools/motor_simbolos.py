#!/usr/bin/env python3
"""Nomes das funções do motor para o perfil do painel de recursos (docs/PAINEL_DE_RECURSOS.md).

    python3 -I tools/motor_simbolos.py MOTOR_COM_SIMBOLOS simbolos.txt [--nm nm]

Lê o executável ANTES do strip e escreve "ENDERECO NOME" por linha (hexadecimal, relativo ao começo do módulo, em ordem).
Depois, "= ENDERECO BYTES NOME" por variável global (o tamanho vai até a variável seguinte).
O arquivo vai ao lado do motor no pacote. Só nomes deste código-fonte: nada do jogo.
"""
import argparse, struct, subprocess, sys
from pathlib import Path


def base_da_imagem(b: bytes) -> int:
    """Onde o ligador pôs o módulo: ImageBase no Windows; no Linux, o menor endereço carregado."""
    if b[:2] == b"MZ":
        pe = struct.unpack_from("<I", b, 0x3C)[0]
        if b[pe:pe + 4] != b"PE\0\0" or struct.unpack_from("<H", b, pe + 24)[0] != 0x20B:
            raise ValueError("só PE de 64 bits")
        return struct.unpack_from("<Q", b, pe + 24 + 24)[0]
    if b[:5] == b"\x7fELF\x02":
        ini, tam, n = struct.unpack_from("<Q", b, 32)[0], *struct.unpack_from("<HH", b, 54)
        return min(struct.unpack_from("<Q", b, ini + i * tam + 16)[0] for i in range(n)
                   if struct.unpack_from("<I", b, ini + i * tam)[0] == 1)
    raise ValueError("não é um executável de 64 bits do Windows ou do Linux")


def funcoes(saida_nm: str, base: int) -> list:
    r = {}
    for linha in saida_nm.splitlines():
        c = linha.split()
        if len(c) != 3 or c[1] not in "tTwW" or c[2].startswith("."):
            continue
        a = int(c[0], 16) - base
        if a > 0 and (a not in r or c[1] in "TW"):
            r[a] = c[2]
    return sorted(r.items())


def globais(saida_nm: str, base: int) -> list:
    """[(endereço, bytes, nome)]: o Windows não guarda o tamanho; vale a distância até o símbolo seguinte."""
    v = []
    for linha in saida_nm.splitlines():
        c = linha.split()
        if len(c) == 3 and c[1] in "dDbBrRsStTwW":
            v.append((int(c[0], 16) - base, c[1], c[2]))
    v.sort(key=lambda x: x[0])
    r = []
    for i, (a, t, n) in enumerate(v[:-1]):
        prox = next((x[0] for x in v[i + 1:i + 9] if x[0] > a), a)
        if a > 0 and t in "dDbBsS" and prox > a and not n.startswith("."):
            r.append((a, prox - a, n))
    return r


def main() -> int:
    p = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    p.add_argument("motor", type=Path)
    p.add_argument("saida", type=Path)
    p.add_argument("--nm", default="nm")
    a = p.parse_args()
    nm = subprocess.run([a.nm, "-n", "--defined-only", str(a.motor)], capture_output=True, text=True, check=True).stdout
    f = funcoes(nm, base_da_imagem(a.motor.read_bytes()))
    if len(f) < 100:
        print(f"{a.motor}: só {len(f)} funções; o executável já passou pelo strip?", file=sys.stderr)
        return 1
    g = globais(nm, base_da_imagem(a.motor.read_bytes()))
    a.saida.write_text("".join(f"{x:x} {n}\n" for x, n in f) + "".join(f"= {x:x} {t} {n}\n" for x, t, n in g), encoding="utf-8", newline="\n")
    print(f"{len(f)} funções e {len(g)} variáveis globais em {a.saida}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
