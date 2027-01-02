#!/usr/bin/env python3
"""Um perfil do motor por arquivo e linha, abrindo também as funções embutidas (inline) pelo compilador.

    python3 -I tools/perfil_linhas.py PERFIL.txt MOTOR_COM_LINHAS [--top 30] [--addr2line addr2line]

MOTOR_COM_LINHAS é o MESMO executável que gravou o perfil, compilado com -DCMAKE_C_FLAGS=-g: os endereços só valem para
ele. Os perfis ficam em "perfis", na pasta de dados (docs/PAINEL_DE_RECURSOS.md).
"""
import argparse, collections, importlib.util, subprocess, sys
from pathlib import Path


def ler(texto: str):
    """-> (ms de trabalho, {endereço no motor: ms próprios}, {biblioteca: ms próprios})"""
    l = texto.splitlines()
    if not l or l[0] != "TRSPERF1":
        raise ValueError("não é um perfil TRSPERF1")
    total = espera = 0.0
    nomes, motor, fora = {}, collections.Counter(), collections.Counter()
    for x in l[1:]:
        c = x.split(" ")
        if c[0] == "ms": total = float(c[1])
        elif c[0] == "espera": espera = float(c[1])
        elif c[0] == "m": nomes[int(c[1])] = " ".join(c[2:])
        elif c[0] == "n" and float(c[4]) > 0:
            if c[2] == "0": motor[int(c[3], 16)] += float(c[4])
            else: fora[nomes.get(int(c[2]), "?")] += float(c[4])
    return total - espera, motor, fora


def main() -> int:
    p = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    p.add_argument("perfil", type=Path)
    p.add_argument("motor", type=Path)
    p.add_argument("--top", type=int, default=30)
    p.add_argument("--addr2line", default="addr2line")
    a = p.parse_args()
    s = importlib.util.spec_from_file_location("motor_simbolos", Path(__file__).with_name("motor_simbolos.py"))
    sim = importlib.util.module_from_spec(s); s.loader.exec_module(sim)
    base = sim.base_da_imagem(a.motor.read_bytes())
    trabalho, motor, fora = ler(a.perfil.read_text(encoding="utf-8"))
    linhas, funcoes = collections.Counter(), collections.Counter()
    if motor:
        ends = list(motor)
        r = subprocess.run([a.addr2line, "-a", "-f", "-i", "-e", str(a.motor)], input="".join(f"{base + e:#x}\n" for e in ends),
                           capture_output=True, text=True, check=True).stdout.splitlines()
        # cada endereço: uma linha 0x..., depois pares função / arquivo:linha, da mais embutida para fora
        blocos = []
        for x in r:
            if x.startswith("0x"): blocos.append([])
            else: blocos[-1].append(x)
        for e, b in zip(ends, blocos):
            onde = b[1].split(" (")[0].replace("\\", "/").rsplit("/", 1)[-1] if len(b) > 1 else "?"
            linhas[(onde, b[0] if b else "?")] += motor[e]
            funcoes[b[0] if b else "?"] += motor[e]
    for nome, t in fora.items(): funcoes[f"[{nome}]"] += t
    pct = lambda t: f"{t:9.1f} ms {100 * t / max(trabalho, .001):5.1f}%"
    print(f"trabalho: {trabalho:.0f} ms\n\nTempo próprio por função (embutidas separadas)")
    for n, t in funcoes.most_common(a.top): print(pct(t), n)
    print("\nTempo próprio por linha")
    for (onde, n), t in linhas.most_common(a.top): print(pct(t), f"{onde}  {n}")
    if linhas and all(o.startswith("?") for o, _ in linhas): print("\nSem linhas: compile o motor com -g.", file=sys.stderr)
    return 0


if __name__ == "__main__":
    sys.exit(main())
