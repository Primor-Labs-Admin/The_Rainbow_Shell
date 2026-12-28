// Modo Misto das duplas e triplas (voz.c): com linhas de uníssono (uni) e de diálogo (dia) para a mesma técnica, a cada golpe
// o motor sorteia um dos dois; o resultado vai para o registro CT_VOZ_LOG ("modo=unissono|dialogo").
// Uso: python3 -I tests/ct_voz_misto_test.py EXE   (o wrapper prepara o mapa, a raiz e o registro)
#include "../src/voz.h"
#include <stdio.h>
#include <stdlib.h>
int main(int argc, char** argv) {
  int n = argc > 1 ? atoi(argv[1]) : 1, tec = argc > 2 ? atoi(argv[2]) : 57;
  CtVozInit(48000); CtVozOpcao(1);
  for (int i = 0; i < n; i++) CtVozAcao(i, 0, tec, 0);
  return 0;
}
