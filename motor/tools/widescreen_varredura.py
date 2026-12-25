#!/usr/bin/env python3
"""Varredura da tela larga: abre cada sala, guarda o quadro 110 e compara dois executáveis.

    widescreen_varredura.py fotos  EXE PASTA --assets CT_ASSETS --tables CT_TABLES [--modo original|21:9|16:9] [--salas 0-511] [-j 8]
    widescreen_varredura.py compara PASTA_ANTES PASTA_DEPOIS

O motor roda em tempo real, sem janela (SDL "dummy"); CT_OVERLAY_SHOT liga o modo interativo, sem o qual a tela larga
fica desligada e a foto sai com 256 colunas -- por isso "fotos" confere a largura. As fotos saem da ROM do jogador:
guarde a pasta fora do Git.
"""
import argparse
import concurrent.futures as cf
import os
import struct
import subprocess
import tempfile
import time

LARGURA = {'original': 256, '16:9': 398, '21:9': 522}


def foto(a, loc):
    saida = os.path.join(a.pasta, '%d_f110.raw' % loc)
    if os.path.exists(saida):
        return None
    with tempfile.TemporaryDirectory(prefix='ct_varre_') as d:
        env = dict(os.environ, HOME=d, XDG_DATA_HOME=d, SDL_VIDEODRIVER='dummy', SDL_AUDIODRIVER='dummy',
                   CT_OVERLAY_SHOT=os.path.join(d, 'o.bmp') + '@9999999:9', CT_WIDE_WHY='1',
                   CT_WIDESHOTS=os.path.join(a.pasta, str(loc)), CT_WIDESHOTS_FROM='110', CT_WIDESHOTS_EVERY='100000')
        if a.modo != 'original':
            ini = os.path.join(d, 's.ini')
            with open(ini, 'w') as f:
                f.write('[video]\nwindow_scale=1\nscale=integer\naspect=pixel\nfilter=nearest\nwidescreen=%s\n' % a.modo)
            env.update(CT_SETTINGS=ini, CT_PRESENT_MOD='native', CT_PRESENT_PROFILE=a.modo + ',0,0')
        with open(os.path.join(a.pasta, '%d.log' % loc), 'w') as log:
            p = subprocess.Popen([os.path.abspath(a.exe), '--assets', os.path.abspath(a.assets), '--tables',
                                  os.path.abspath(a.tables), '--scene', str(loc)], cwd=d, env=env, stdout=log, stderr=log)
            fim = time.time() + 20
            while time.time() < fim and p.poll() is None and not (os.path.exists(saida) and os.path.getsize(saida) > 8):
                time.sleep(.05)
            time.sleep(.05)
            p.kill(); p.wait()
    if not os.path.exists(saida):
        return 'sala %d: sem foto' % loc
    w = struct.unpack('<I', open(saida, 'rb').read(4))[0]
    return None if w == LARGURA[a.modo] else 'sala %d: largura %d, esperada %d' % (loc, w, LARGURA[a.modo])


def compara(a):
    iguais = 0; mudou = []; centro = []; falta = []
    for loc in range(512):
        p = [os.path.join(x, '%d_f110.raw' % loc) for x in (a.antes, a.depois)]
        if not all(map(os.path.exists, p)):
            falta.append(loc); continue
        A, B = (open(x, 'rb').read() for x in p)
        if A == B:
            iguais += 1; continue
        mudou.append(loc)
        w = struct.unpack('<I', A[:4])[0]; c = (w - 256) // 2
        if A[:8] != B[:8] or any(A[8 + (y * w + c) * 3:8 + (y * w + c + 256) * 3] != B[8 + (y * w + c) * 3:8 + (y * w + c + 256) * 3]
                                 for y in range(224)):
            centro.append(loc)
    print('varredura: %d iguais, %d mudaram, %d sem foto' % (iguais, len(mudou), len(falta)))
    print('mudaram também nas 256 colunas do meio: %s' % (centro or 'nenhuma'))
    return 1 if falta else 0


def main():
    p = argparse.ArgumentParser(); s = p.add_subparsers(dest='acao', required=True)
    f = s.add_parser('fotos'); f.add_argument('exe'); f.add_argument('pasta')
    f.add_argument('--assets', required=True); f.add_argument('--tables', required=True)
    f.add_argument('--modo', choices=LARGURA, default='21:9'); f.add_argument('--salas', default='0-511'); f.add_argument('-j', type=int, default=8)
    c = s.add_parser('compara'); c.add_argument('antes'); c.add_argument('depois')
    a = p.parse_args()
    if a.acao == 'compara':
        return compara(a)
    a.pasta = os.path.abspath(a.pasta); os.makedirs(a.pasta, exist_ok=True)
    ini, _, fim = a.salas.partition('-')
    with cf.ThreadPoolExecutor(a.j) as ex:
        erros = [r for r in ex.map(lambda l: foto(a, l), range(int(ini), int(fim or ini) + 1)) if r]
    print('\n'.join(erros) or 'fotos: todas com %d colunas' % LARGURA[a.modo])
    return 1 if erros else 0


if __name__ == '__main__':
    raise SystemExit(main())
