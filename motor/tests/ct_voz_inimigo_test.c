// Sons de inimigos (voz.c, CtVozInimigo): toca só com mapa válido do personagem "inimigo", grupo pelo id da ROM.
// Uso: ct_voz_inimigo_test ID TIPO ESPERA_SOM   (o wrapper .py prepara o mapa e a raiz por variáveis de ambiente)
#include "../src/voz.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(int argc, char** argv) {
  if (argc == 5) {                      // rodízio: ARGV4 chamadas; imprime o pico de cada uma (sons com volumes diferentes)
    int id = (int)strtol(argv[1], NULL, 16), tipo = argv[2][0], rep = atoi(argv[4]);
    CtVozInit(48000); CtVozOpcao(1);
    for (int r = 0; r < rep; ++r) {
      static int16_t b[2 * 6000]; memset(b, 0, sizeof b);
      CtVozInimigo(r, id, tipo); CtVozMix(b, 6000);
      int pico = 0; for (int i = 0; i < 2 * 6000; ++i) if (abs(b[i]) > pico) pico = abs(b[i]);
      printf("PICO %d\n", pico);
    }
    return 0;
  }
  assert(argc == 4);
  int id = (int)strtol(argv[1], NULL, 16), tipo = argv[2][0], espera = atoi(argv[3]);
  CtVozInit(48000); CtVozOpcao(1);
  CtVozInimigo(0, id, tipo);
  int16_t b[3200] = {0}; int nz = 0;
  CtVozMix(b, 1600);
  for (int i = 0; i < 3200; ++i) nz += b[i] != 0;
  assert((nz > 0) == (espera != 0));
  printf("inimigo %02X %c: som=%d (esperado %d) OK\n", id, tipo, nz > 0, espera);
  return 0;
}
