#!/usr/bin/env python3
"""Auditoria do pacote The Rainbow Shell: nenhum trecho da ROM dentro do que distribuímos (só lê; a ROM é do produtor).

    python3 -I tools/te_auditar_pacote.py PASTA ROM.sfc

Usa o mesmo varredor de tools/ctvarre_rom.py (janela 24, bytes crus + números tirados do texto, também dentro dos
.tar) e classifica cada achado medindo o trecho igual de verdade:
  * sequência de contagem (01 02 03 ... cada byte = anterior + 1): tabela identidade comum a qualquer programa
    (aparece até na libSDL2 oficial); não é conteúdo do jogo -> falso positivo, listado. Vale também a contagem de
    16 bits (00 00 01 00 02 00 ...: cada palavra = anterior + 1, as pontas coerentes), que o compilador gera como
    constante de laço vetorizado (achada no motor desde a 1.0.9: 0..31, 64 B). Nos números tirados do
    texto (chaves "0","1","2"... dos JSON de tradução) vale crescente com passo de 1 a 3 (chave que falta);
  * os 3 trechos curtos aceitos do motor (motor/ORIGEM.md: src/menu.c, tools/parse_ppu_state.py,
    tools/regress_checks.json), só dentro do código-fonte do kit, e as 2 tabelas funcionais de src/menu.c
    compiladas no binário do motor e no oráculo pronto do pacote Windows (ACEITOS_BIN) -> aceitos, listados;
  * qualquer outro -> PROIBIDO (sai com 1).
"""
import importlib.util
import io
import os
import sys
import tarfile

AQUI = os.path.dirname(os.path.abspath(__file__))
spec = importlib.util.spec_from_file_location('ctvarre', os.path.join(AQUI, 'ctvarre_rom.py'))
cv = importlib.util.module_from_spec(spec)
spec.loader.exec_module(cv)
ACEITOS = {'src/menu.c', 'tools/parse_ppu_state.py', 'tools/regress_checks.json'}
# As mesmas tabelas funcionais compiladas no binário do motor (endereços, não arte nem texto):
#   0x3FB6FA CT_LOADER_NODE (src/menu.c, 24 B: posições do cursor da tela Carregar, já aceita no fonte)
#   0x3FFA7B CT_SAVE_RECS   (src/menu.c, 8 registros de 5 B: endereços/tamanhos de RAM que formam um slot de save;
#            sem ela o save do motor não seria compatível com o .srm original)
ACEITOS_BIN = {0x3FB6FA: 24, 0x3FFA7B: 40}
# Binários compilados de src/menu.c que vão nos pacotes: o motor (Linux e Windows) e, no Windows, o oráculo pronto da
# primeira abertura (no Linux ele é compilado na máquina de quem joga).
BINARIOS_DO_MOTOR = {'motor/TheRainbowShell-motor', 'motor/TheRainbowShell-motor.exe', 'kit/setup/oraculo/ct.exe'}
W = 24


def contagem16(t):
    """t é uma contagem de palavras de 16 bits (little-endian) que crescem de 1 em 1, começando em qualquer byte?"""
    for a in (0, 1):
        w = [t[i] | t[i + 1] << 8 for i in range(a, len(t) - 1, 2)]
        if len(w) < 8 or any((w[j + 1] - w[j]) & 0xFFFF != 1 for j in range(len(w) - 1)):
            continue
        if a == 1 and t[0] != ((w[0] - 1) & 0xFFFF) >> 8:          # byte alto da palavra anterior
            continue
        if (len(t) - a) % 2 and t[-1] != (w[-1] + 1) & 0xFF:         # byte baixo da palavra seguinte
            continue
        return True
    # (zeros de alinhamento antes de uma contagem que começa em 0: a constante {0,1,2,...} de 16 bits que o compilador
    #  põe em .rodata para laços vetorizados, colada ao preenchimento -- ainda uma tabela identidade, não o jogo)
    z = 0
    while z < len(t) and t[z] == 0:
        z += 1
    r = t[z:]
    if z >= 2 and len(r) >= 16 and all((r[i] | (r[i + 1] if i + 1 < len(r) else (i // 2 + 1) & 0xFF00) << 8) == i // 2 + 1
                                       for i in range(0, len(r), 2)):
        return True
    return False


def arquivos(pasta):
    for raiz, ds, fs in os.walk(pasta):
        ds.sort()
        for f in sorted(fs):
            p = os.path.join(raiz, f)
            rel = os.path.relpath(p, pasta)
            d = open(p, 'rb').read()
            yield rel, d, None
            if f.endswith('.tar'):
                with tarfile.open(fileobj=io.BytesIO(d)) as t:
                    for m in t.getmembers():
                        if m.isfile():
                            yield rel + '!' + m.name, t.extractfile(m).read(), m.name


def main():
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    pasta, rom = sys.argv[1], open(sys.argv[2], 'rb').read()
    idx = {}
    for o in range(len(rom) - W + 1):
        j = rom[o:o + W]
        if len(set(j)) >= 8 and j not in idx:
            idx[j] = o
    falsos, aceitos, proibidos, n = [], [], [], 0
    for rel, d, interno in arquivos(pasta):
        n += 1
        cand = [(d, 1)] + ([] if b'\0' in d else [(r, 3) for r in cv.corridas(d.decode('utf-8', 'replace'))])
        for r, passo in cand:
            i = 0
            while i <= len(r) - W:
                o = idx.get(r[i:i + W])
                if o is None:
                    i += 1
                    continue
                k = W
                while i + k < len(r) and o + k < len(rom) and r[i + k] == rom[o + k]:
                    k += 1
                trecho = r[i:i + k]
                desc = '%s (+%d, %d B iguais à ROM 0x%06X)' % (rel, i, k, o)
                # bytes crus: contagem exata (+1); números tirados do texto: chaves/índices crescentes (passo 1 a 3)
                if all(1 <= ((trecho[j + 1] - trecho[j]) & 255) <= passo for j in range(k - 1)) or (passo == 1 and contagem16(trecho)):
                    falsos.append(desc)
                elif interno in ACEITOS or (rel.replace(os.sep, '/') in BINARIOS_DO_MOTOR and k <= ACEITOS_BIN.get(o, 0)):
                    aceitos.append(desc)
                else:
                    proibidos.append(desc)
                i += k
    for t, lst in (('FALSO POSITIVO (contagem 01 02 03... de 8 ou 16 bits)', falsos), ('ACEITO (motor/ORIGEM.md)', aceitos),
                   ('PROIBIDO', proibidos)):
        for x in lst:
            print('%s: %s' % (t, x))
    print('auditoria: %d arquivos; falsos positivos %d; aceitos %d; proibidos %d'
          % (n, len(falsos), len(aceitos), len(proibidos)))
    return 1 if proibidos else 0


if __name__ == '__main__':
    sys.exit(main())
