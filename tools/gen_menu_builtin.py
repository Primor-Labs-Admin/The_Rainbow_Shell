#!/usr/bin/env python3
"""Gera motor/src/menu_wide_builtin.c: o layout do menu do Y embutido no motor (texto, fonte e ícones próprios do
projeto, os mesmos do mod menus_amplos), para o menu novo existir sem mod instalado.
uso: tools/gen_menu_builtin.py PASTA_menus  (a pasta com menus.txt, fonte.png e icones/opcaoN.png)"""
import sys, os
from PIL import Image
d = sys.argv[1]
out = []
txt = open(os.path.join(d, "menus.txt"), "rb").read()
out.append("/* Gerado por tools/gen_menu_builtin.py: layout, fonte e ícones do menu do Y (arte própria do projeto). */")
out.append('#include "menu_wide_builtin.h"')
out.append("const char kMenuBuiltinTxt[] =")
for line in txt.decode("utf-8").split("\n"):
    esc = line.replace("\\", "\\\\").replace('"', '\\"')
    out.append('  "%s\\n"' % esc)
out[-1] += ";"
im = Image.open(os.path.join(d, "fonte.png")); assert im.size == (128, 128) and im.mode == "P"
px = im.load()
rows = []
for c in range(256):
    cx, cy = (c % 16) * 8, (c // 16) * 8
    for y in range(8):
        m = 0
        for x in range(8):
            if px[cx + x, cy + y]: m |= 0x80 >> x
        rows.append(m)
out.append("const unsigned char kMenuBuiltinFont[256 * 8] = {")
for i in range(0, len(rows), 16): out.append("  " + ",".join("0x%02X" % v for v in rows[i:i+16]) + ",")
out.append("};")
out.append("const CtMenuBuiltinIcon kMenuBuiltinIcons[6] = {")
for i in range(6):
    ic = Image.open(os.path.join(d, "icones", "opcao%d.png" % i)); assert ic.mode == "P" and ic.size[0] <= 32 and ic.size[1] <= 32
    pal = list(ic.getpalette() or [])[:768]; pal += [0] * (768 - len(pal))
    data = list(ic.getdata())
    out.append("  { %d, %d, {%s}, {%s} }," % (ic.size[0], ic.size[1], ",".join(map(str, pal)), ",".join(map(str, data))))
out.append("};")
open("motor/src/menu_wide_builtin.c", "w").write("\n".join(out) + "\n")
