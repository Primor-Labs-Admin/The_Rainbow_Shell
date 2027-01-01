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
  printf(" | %d %d %d", CtSprMundoFrame(0xE35E, 0).rgba ? CtSprMundoFrame(0xE35E, 0).rgba[0] : -1,   // (the Epoch's steps)
         CtSprMundoFrame(0xE5EC, 0).rgba ? CtSprMundoFrame(0xE5EC, 0).rgba[0] : -1, CtSprMundoFrame(0xE384, 0).rgba ? 0 : -1);
  // the idle scripts (`ocioso`): the lead's five steps, a follower's second step, an address between two steps, one past the
  // last script, and walking (which wins over the pose)
  static const int idle[] = { 0xE1B8, 0xE1BC, 0xE1C0, 0xE1C4, 0xE1C8, 0xE1D2, 0xE1BA, 0xE1FA };
  printf(" |"); t += 10;
  for (int i = 0; i < 8; i++) printf(" %d", CtSprMundoStep(1, 0, 1, 0, idle[i], ++t).rgba[0]);
  printf(" %d", CtSprMundoStep(1, 0, 1, 1, 0xE1B8, ++t).rgba[0]);
  printf("\n"); return 0;
}
