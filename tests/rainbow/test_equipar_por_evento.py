#!/usr/bin/env python3
"""A arma que um evento equipa (op D5) e o conserto das partidas que a op estragava até a 1.1.9.

Compila as rotinas de verdade (motor/src/move.c e menu.c) com tabelas inventadas; não usa ROM nem save.
Com um argumento, lê move.c dali: a versão antiga tem de falhar.
"""
import os
from pathlib import Path
import subprocess
import sys
import tempfile

root = Path(__file__).resolve().parents[2]
move = Path(sys.argv[1] if len(sys.argv) > 1 else root / "motor/src/move.c").read_text(encoding="utf-8")
menu = (root / "motor/src/menu.c").read_text(encoding="utf-8")


def trecho(src, ini, fim):
    a = src.index(ini)
    return src[a:src.index(fim, a)]


fixture = r'''
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <stdio.h>
/* O pacote do jogador só tem os limites dos tipos (C2:88A7, cinco bytes); qualquer outra leitura dá zero. */
static uint8_t CtRomByte(const uint8_t* rom, long len, long off) {
  static const uint8_t lim[5] = { 0x00, 0x5A, 0x7B, 0x94, 0xBC };
  (void)rom; (void)len; return off >= 0x288A7 && off < 0x288AC ? lim[off - 0x288A7] : 0;
}
#define MR(o) CtRomByte(rom, 0x400000L, (long)(o))
static uint8_t ctEqMask[242], ctEqBonusIdx[242], ctEqPower[256], ctEqStatOff[7] = { 0, 1, 2, 3, 4, 5, 6 };
static uint8_t ctEqStatCap[7] = { 99, 99, 99, 99, 99, 99, 99 };
static uint8_t ctEqRange[8] = { 0x00, 0x5A, 0x7B, 0x94, 0x5A, 0x7B, 0x94, 0xBC }, ctEqSheetOff[4] = { 0x29, 0x27, 0x28, 0x2A };
static uint16_t ctEqBonusSet[256], ctEqAyla[100];
'''
fixture += trecho(menu, "// C2/87FA: find the slot holding", "// The stored-description table's shape")
fixture += trecho(move, "// C2/8D1C: one PC record.", "// C2/F5ED -- map")
fixture += r'''
static uint8_t m[0x20000], antes[0x20000];
static int ok, ruim;
static void ck(int c, const char* n) { if (c) ok++; else { ruim++; printf("FALHA %s\n", n); } }
static uint8_t* ficha(int c) { return m + 0x2600 + c * 0x50; }
static int tem(int id) { int n = 0; for (int i = 0; i < 256; i++) if (m[0x2400 + i] == id) n += m[0x2500 + i]; return n; }
static void grupo(void) {
  memset(m, 0, sizeof m);
  for (int c = 0; c < 7; c++) { uint8_t* s = ficha(c); s[0] = (uint8_t)c; s[3] = s[5] = 200; s[0x0B] = 9; s[0x12] = 12;
    s[0x27] = 0x7B; s[0x28] = 0x5A; s[0x2A] = 0x94; s[0x29] = (uint8_t)(c == 5 ? 0 : 0x10 + c); }
  ficha(4)[0x29] = 0x3C;
  for (int c = 0; c < 7; c++) CtMenuEquipWriteBack(m, c);
}
static void d5(int pc, int item) { static uint8_t rom[1]; m[0x04C0] = (uint8_t)pc; m[0x04C9] = (uint8_t)item; ctVmC2Leaf10(m, rom, 0x400000); }
int main(void) {
  ctEqPower[0x3B] = 6; ctEqPower[0x3C] = 10; ctEqPower[0x3D] = 75; ctEqPower[0x3E] = 90; ctEqPower[0x42] = 200;
  grupo(); d5(4, 0x3D);
  ck(ficha(4)[0] == 4 && ficha(4)[0x29] == 0x3D, "a Gruta Magica poe a Masamune no Frog");
  ck(tem(0x3C) == 1 && !tem(0x3D) && !tem(4), "a espada antiga vai para a bolsa");
  { const int a = (CtMenuEquipWriteBack(m, 4), ficha(4)[0x3D]); CtMenuEquipApply(m, m + 0x10000, 4, 0, 0x3C); ck(ficha(4)[0x3D] < a, "trocar a arma muda o ataque"); }
  grupo(); for (int pc = 1; pc < 6; pc++) d5(pc, 0);
  { int certo = 1; for (int c = 0; c < 7; c++) certo &= ficha(c)[0] == c; ck(certo, "o Blackbird nao mexe no numero de ninguem"); }
  ck(ficha(4)[0x29] == 0 && ficha(4)[0x28] == 0x5A && ficha(4)[0x27] == 0x7B && ficha(4)[0x2A] == 0x94, "o Blackbird tira as quatro pecas");

  grupo(); memcpy(antes, m, sizeof m);
  ck(CtMenuSheetRepair(m, m + 0x10000) == 0 && !memcmp(antes, m, sizeof m), "partida certa nao muda um byte");
  grupo(); ficha(4)[0] = 0x3D; m[0x2400] = 4; m[0x2500] = 1;                  // o que a 1.1.9 gravava na gruta
  ck(CtMenuSheetRepair(m, m + 0x10000) == 1 && ficha(4)[0] == 4 && ficha(4)[0x29] == 0x3D && tem(0x3C) == 1, "partida da gruta: a Masamune volta");
  ck(ficha(4)[0x3D] == (5 * 75 + 12 * 9) / 9, "e o ataque e o dela");
  ck(CtMenuSheetRepair(m, m + 0x10000) == 0, "consertar de novo nao faz nada");
  grupo(); ficha(4)[0] = 0; ficha(3)[0] = 0; ficha(1)[0] = 0; m[0x2400] = 0x3D; m[0x2500] = 1;
  ck(CtMenuSheetRepair(m, m + 0x10000) == 3 && ficha(1)[0] == 1 && ficha(3)[0] == 3 && ficha(4)[0] == 4, "partida do Blackbird: os numeros voltam");
  ck(ficha(4)[0x29] == 0x3C && tem(0x3D) == 1, "quem ja tem a Masamune nao ganha outra");
  grupo(); ficha(4)[0] = 0x3D; ficha(4)[0x29] = 0x42; CtMenuSheetRepair(m, m + 0x10000);
  ck(ficha(4)[0] == 4 && ficha(4)[0x29] == 0x42 && !tem(0x3D), "a Masamune restaurada fica");
  memset(m, 0, sizeof m); ck(CtMenuSheetRepair(m, m + 0x10000) == 0, "fichas vazias ficam como estao");
  printf("equipar por evento: %d ok, %d falhas\n", ok, ruim);
  return ruim != 0;
}
'''
with tempfile.TemporaryDirectory() as td:
    p = Path(td) / "fixture.c"
    p.write_text(fixture, encoding="utf-8")
    exe = Path(td) / "fixture"
    subprocess.run([os.environ.get("CC", "cc"), "-std=c11", "-O1", "-g", "-w", "-fsanitize=undefined",
                    "-fno-sanitize-recover=all", str(p), "-o", str(exe)], check=True)
    sys.exit(subprocess.run([str(exe)]).returncode)
