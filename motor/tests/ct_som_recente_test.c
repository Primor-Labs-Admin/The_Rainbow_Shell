#include "ct_som_recente.h"
#include <stdio.h>
static int falhas;
static void ck(int ok, const char* m) { if (!ok) { falhas++; printf("FALHOU: %s\n", m); } }
int main(void) {
  CtSomRecente r; uint8_t c[44]; const void *a, *b; size_t an, bn;
  ck(!CtSomRecenteAbre(&r, 100), "taxa absurda recusada"); CtSomRecentePoe(&r, NULL, 5); ck(!CtSomRecenteWav(&r, c, &a, &an, &b, &bn), "desligado: nada");
  ck(CtSomRecenteAbre(&r, 48000), "abre"); ck(!CtSomRecenteWav(&r, c, &a, &an, &b, &bn), "vazio: nada");
  static int16_t bl[801 * 2]; uint32_t k = 0;
  for (int q = 0; q < 2000; q++) {                       // 33 s em blocos que não dividem o anel
    for (int i = 0; i < 801; i++, k++) { bl[i * 2] = (int16_t)(k & 0x7fff); bl[i * 2 + 1] = (int16_t)(k >> 15); }
    CtSomRecentePoe(&r, bl, 801);
    if (q == 3) { ck(CtSomRecenteWav(&r, c, &a, &an, &b, &bn) && an + bn == 801 * 4 * 4 && !bn, "parcial: só o que há"); }
  }
  ck(CtSomRecenteWav(&r, c, &a, &an, &b, &bn) && an + bn == 48000u * 15 * 4, "cheio: 15 s");
  uint32_t n = k - 48000 * 15; int ordem = 1;
  for (int parte = 0; parte < 2; parte++) { const int16_t* s = (const int16_t*)(parte ? b : a); const size_t t = (parte ? bn : an) / 4;
    for (size_t i = 0; i < t; i++, n++) if (s[i * 2] != (int16_t)(n & 0x7fff) || s[i * 2 + 1] != (int16_t)(n >> 15)) ordem = 0; }
  ck(ordem && n == k, "do mais antigo ao mais novo, sem salto");
  ck(!memcmp(c, "RIFF", 4) && !memcmp(c + 8, "WAVEfmt ", 8) && !memcmp(c + 36, "data", 4) && c[22] == 2 && c[34] == 16, "cabeçalho WAV");
  CtSomRecenteFecha(&r); printf(falhas ? "%d falhas\n" : "ok\n", falhas); return falhas != 0;
}
