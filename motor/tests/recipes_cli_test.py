#!/usr/bin/env python3
"""Regressão do bloqueio P0 (CI 48402372569: argument_parse no replay de receitas).

setup.py passa opções e uma lista de nomes ao recipes.py; o argparse do Python 3.10-3.12 recusava
`make --progress a b` ("unrecognized arguments"). Sem ROM: usa `show`, que só lê tools/recipes/.
Roda com cada python3.X encontrado. Controle negativo: parse_args simples (o código antigo) tem que
recusar a forma antiga em Python < 3.13.
    python3 tests/recipes_cli_test.py
"""
import os, shutil, subprocess, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
NEG = r'''
import argparse
ap = argparse.ArgumentParser(); ap.add_argument('cmd'); ap.add_argument('names', nargs='*')
ap.add_argument('--progress', action='store_true')
try:
    ap.parse_args(['make', '--progress', 'a', 'b']); print('aceita')
except SystemExit:
    print('recusa')
'''
fail = 0
ran = 0
setup = open(os.path.join(ROOT, 'tools', 'setup.py'), encoding='utf-8').read()
if "'tools/recipes.py', '--progress', 'make'] + need" not in setup:
    print('FALHOU: setup.py mudou a forma da chamada'); fail = 1
for py in sorted({p for p in (shutil.which('python3.%d' % v) for v in range(10, 15)) if p} | {sys.executable}):
    ran += 1
    for args in (['show', '--progress', 'atb_vram', 'attract_boot'], ['--progress', 'show', 'atb_vram', 'attract_boot'],
                 ['show', 'atb_vram', '--progress', 'attract_boot'], ['show', 'atb_vram', 'attract_boot', '--progress']):
        p = subprocess.run([py, 'tools/recipes.py'] + args, cwd=ROOT, capture_output=True, text=True)
        lines = [l for l in p.stdout.splitlines() if ': [' in l]
        if p.returncode or len(lines) < 2:
            print('FALHOU %s %s (rc=%d, linhas=%d)' % (py, ' '.join(args), p.returncode, len(lines))); fail = 1
    ver = int(subprocess.check_output([py, '-c', 'import sys;print(sys.version_info[1])'], text=True))
    neg = subprocess.run([py, '-c', NEG], capture_output=True, text=True).stdout.strip()
    if ver < 13 and neg != 'recusa':
        print('FALHOU: controle negativo não reproduziu em %s' % py); fail = 1
    print('%s: 4 ordens ok; controle negativo (parse_args antigo) = %s' % (py, neg))
if not ran:
    sys.exit('nenhum python encontrado')
print('RECIPES CLI PASS (%d interpretadores)' % ran if not fail else 'RECIPES CLI FALHOU')
sys.exit(fail)
