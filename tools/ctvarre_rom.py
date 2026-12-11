#!/usr/bin/env python3
"""ctvarre_rom: procura trechos da ROM em todos os arquivos de uma pasta (só lê; não grava nada).

    python3 -I tools/ctvarre_rom.py <pasta> <rom.sfc> [janela=24] [--lista]

Feito na etapa B1 (docs/m8/motor_b1.md) para conferir código de terceiros antes de entrar no repositório.
Independente do detector do projeto de origem e mais rigoroso que ele em dois pontos (medido com controle negativo):
  * procura em TODAS as posições da corrida (o deles anda de meia em meia janela e perde corridas curtas desalinhadas);
  * lê também listas decimais ({ 8, 53, 3, 1 }), que o deles não lê.
Uma janela conta quando tem pelo menos 8 valores diferentes (tabela de zeros não é conteúdo). Fontes:
bytes crus de cada arquivo e corridas tiradas do texto: 0xNN, 0xNNNN (little-endian), $NN, listas decimais,
hexa corrido, despejos "12 34 56 ..." e base64. Pula só a pasta .git.
Sai com 1 se achar algo, 0 se a pasta estiver limpa. A última linha traz as contagens.
"""
import base64
import os
import re
import sys

HEX = re.compile(r'0[xX]([0-9A-Fa-f]{1,4})\b')
ASM = re.compile(r'\$([0-9A-Fa-f]{2})\b')
DEC = re.compile(r'(?<![\w.])(\d{1,3})(?![\w.])')
HS = re.compile(r'\b(?:[0-9A-Fa-f]{2}){12,}\b')
B64 = re.compile(r'[A-Za-z0-9+/]{32,}={0,2}')
DUMP = re.compile(r'(?:\b[0-9A-Fa-f]{2}\b[ \t]+){7,}\b[0-9A-Fa-f]{2}\b')


def corridas(texto):
    out, h, a, dd = [], [], [], []
    for linha in texto.split('\n'):
        v = HEX.findall(linha)
        if v:
            for x in v:
                x = int(x, 16)
                h += [x & 255, x >> 8] if x > 0xFF else [x]
        elif h:
            out.append(bytes(h)); h = []
        b = ASM.findall(linha)
        if b:
            a += [int(x, 16) for x in b]
        elif a:
            out.append(bytes(a)); a = []
        ds = [int(x) for x in DEC.findall(linha) if int(x) < 256] if ',' in linha else []
        if len(ds) >= 4:
            dd += ds
        elif dd:
            out.append(bytes(dd)); dd = []
        out += [bytes.fromhex(m.group(0)) for m in HS.finditer(linha)]
        out += [bytes(int(x, 16) for x in m.group(0).split()) for m in DUMP.finditer(linha)]
        for m in B64.finditer(linha):
            try:
                out.append(base64.b64decode(m.group(0), validate=True))
            except Exception:
                pass
    out += [bytes(r) for r in (h, a, dd) if r]
    return out


def main():
    args = [x for x in sys.argv[1:] if not x.startswith('--')]
    if len(args) < 2:
        sys.exit(__doc__)
    pasta, rom = args[0], open(args[1], 'rb').read()
    w = int(args[2]) if len(args) > 2 else 24
    idx = {}
    for o in range(len(rom) - w + 1):
        j = rom[o:o + w]
        if len(set(j)) >= 8 and j not in idx:
            idx[j] = o
    nf = nb = nr = 0
    achados = []
    for raiz, ds, fs in os.walk(pasta):
        ds[:] = sorted(d for d in ds if d != '.git')
        for f in sorted(fs):
            p = os.path.join(raiz, f)
            rel = os.path.relpath(p, pasta)
            d = open(p, 'rb').read()
            nf += 1; nb += len(d)
            cand = [('cru', d)]
            if b'\0' not in d:
                cand += [('texto', r) for r in corridas(d.decode('utf-8', 'replace'))]
            for tipo, r in cand:
                if len(r) < w:
                    continue
                nr += 1
                hit = next(((i, idx[r[i:i + w]]) for i in range(len(r) - w + 1) if r[i:i + w] in idx), None)
                if hit:
                    achados.append((rel, tipo, len(r), hit))
                    break
    for rel, tipo, n, (i, o) in achados:
        print('ACHADO: %s (%s, corrida de %d bytes, a partir de +%d igual à ROM em 0x%06X)' % (rel, tipo, n, i, o))
    print('arquivos %d (%d bytes); corridas de %d bytes ou mais conferidas: %d; janelas da ROM: %d; achados: %d'
          % (nf, nb, w, nr, len(idx), len(achados)))
    return 1 if achados else 0


if __name__ == '__main__':
    sys.exit(main())
