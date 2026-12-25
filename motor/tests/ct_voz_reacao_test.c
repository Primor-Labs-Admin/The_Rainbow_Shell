// Reações do grupo (voz.c, CtVozGrupo/CtVozGolpe): fala de dor no golpe, fala de quem viu um amigo cair, e silêncio nos outros casos.
// Uso: python3 -I tests/ct_voz_reacao_test.py EXE   (o wrapper prepara o mapa e a raiz por variáveis de ambiente)
#include "../src/voz.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int hp[3] = {100, 100, 100}, mx[3] = {100, 100, 100}, quem[3] = {0, 1, 4}, apto[3] = {1, 1, 1};   // Crono, Marle, Frog
static int q;
static int toca(int quadros) {          // avança a luta; 1 = saiu som
  int som = 0;
  for (int i = 0; i < quadros; i++) {
    int16_t b[1600] = {0};
    CtVozQuadro(++q); CtVozGrupo(q, hp, mx, quem, apto); CtVozMix(b, 800);
    for (int k = 0; k < 1600; k++) som |= b[k] != 0;
  }
  return som;
}
int main(int argc, char** argv) {
  if (argc != 2) return 2;
  const char* c = argv[1]; int r = -1;
  CtVozInit(48000); CtVozOpcao(1); toca(5);
  if (!strcmp(c, "dor")) { CtVozGolpe(0, 30); r = toca(3); }
  else if (!strcmp(c, "nada")) r = toca(120);
  else if (!strcmp(c, "inapto")) { apto[0] = 0; CtVozGolpe(0, 30); r = toca(60); }
  else if (!strcmp(c, "caiu")) { hp[0] = 0; r = toca(3); }                          // Crono cai: fala Marle ou Frog
  else if (!strcmp(c, "ultimo")) { hp[1] = hp[2] = 0; toca(400); hp[0] = 0; r = toca(60); }   // ninguém sobrou para falar
  else if (!strcmp(c, "folga")) { CtVozGolpe(0, 30); toca(60); CtVozGolpe(0, 30); r = toca(30); }   // logo depois da outra: calado
  else if (!strcmp(c, "fraco")) { r = 0; for (int i = 0; i < 40; i++) { CtVozGolpe(0, 5); r |= toca(20); } }   // golpe pequeno, nível normal
  else if (!strcmp(c, "forte")) { r = 0; for (int i = 0; i < 40; i++) { CtVozGolpe(0, 40); r |= toca(20); } }  // sorteio de 35%, 40 golpes
  else return 2;
  printf("%d\n", r); return 0;
}
