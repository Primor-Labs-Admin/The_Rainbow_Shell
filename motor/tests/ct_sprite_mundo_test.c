// ct_sprite_mundo_test.c -- the overworld figures' loader and clock (src/sprite_mundo.c), without the game.
// Uso: python3 -I tests/ct_sprite_mundo_test.py EXE   (o wrapper prepara a pasta e a variável de ambiente)
#include <stdio.h>
#include "../src/sprite_mundo.h"
int main(void) {
  if (!CtSprMundoOn()) { printf("off %d\n", CtSprMundoHas(0)); return 0; }
  printf("on");
  for (int h = 0; h < 7; h++) printf(" %d", CtSprMundoHas(h));
  uint32_t t = 100;   // each cell's red is its number: standing, two cells of 3 frames, the wrap, a gap of 1 frame, standing
  printf(" |");
  for (int d = 0; d < 4; d++) printf(" %d", CtSprMundoStep(1, 0, d, 0, 0, t).rgba[0]);
  printf(" |");
  for (int i = 0; i < 7; i++) printf(" %d", CtSprMundoStep(1, 0, 1, 1, 0, ++t).rgba[0]);
  printf(" |");
  for (int i = 0; i < 4; i++) printf(" %d", CtSprMundoStep(1, 0, 1, 0, 0, ++t).rgba[0]);
  printf(" | %d %d %d", CtSprMundoFrame(0xE35E).rgba ? CtSprMundoFrame(0xE35E).rgba[0] : -1,   // (the Epoch's steps)
         CtSprMundoFrame(0xE5EC).rgba ? CtSprMundoFrame(0xE5EC).rgba[0] : -1, CtSprMundoFrame(0xE384).rgba ? 0 : -1);
  printf("\n"); return 0;
}
