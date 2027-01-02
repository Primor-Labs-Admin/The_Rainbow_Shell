/* As nuvens de 8 em 8 (src/ct_bg3_linha.h) contra a conta ponto a ponto de field.c (worldBg3Px), copiada aqui como gabarito. */
#include "ct_bg3_linha.h"
#include <stdio.h>
#include <stdlib.h>
static uint8_t px(const uint8_t* vram, int wx, int wy, int* prio, int* palBase) {
  int col = (wx >> 3) & 0x3F, row = (wy >> 3) & 0x1F;
  int mi = 0xF000 + ((col & 0x1F) + ((col & 0x20) << 5) + row * 0x20) * 2;
  uint16_t e = (uint16_t)(vram[mi] | (vram[mi + 1] << 8));
  *prio = (e >> 13) & 1; *palBase = ((e >> 10) & 7) * 4;
  int t = e & 0x3FF, tx = wx & 7, ty = wy & 7;
  if (e & 0x4000) tx = 7 - tx;
  if (e & 0x8000) ty = 7 - ty;
  int ba = (0xE000 + t * 16 + ty * 2) & 0xFFFF, k = 7 - tx;
  return (uint8_t)(((vram[ba] >> k) & 1) | (((vram[(ba + 1) & 0xFFFF] >> k) & 1) << 1));
}
int main(void) {
  uint8_t* vram = (uint8_t*)malloc(65536); uint8_t out[600]; unsigned s = 11; long feitos = 0; if (!vram) return 2;
  for (int volta = 0; volta < 40; volta++) {
    for (int i = 0; i < 65536; i++) { s = s * 1103515245u + 12345u; const unsigned r = s >> 16; vram[i] = (uint8_t)(volta % 3 == 0 && (r & 0x700) ? 0 : r); }   /* (uma em três quase vazia) */
    for (int c = 0; c < 1500; c++) {
      s = s * 1103515245u + 12345u; const int wx = (int)(s >> 8 & 0x1FFFF) - 65536; s = s * 1103515245u + 12345u; const int wy = (int)(s >> 8 & 0xFFFF) - 32768;
      s = s * 1103515245u + 12345u; const int n = (int)((s >> 16) % 560); memset(out, 0xEE, sizeof out);
      const int ha = CtBg3Linha(vram, wx, wy, n, out); int tem = 0;
      for (int i = 0; i < n; i++) { int p, b; const int v = px(vram, wx + i, wy, &p, &b), q = v && p ? b + v : 0; tem |= q; if (out[i] != q) { printf("FALHOU: volta %d x %d y %d ponto %d: %d, devia ser %d\n", volta, wx, wy, i, out[i], q); return 1; } }
      if (out[n] != 0xEE || ha != (tem != 0)) { printf("FALHOU: passou do fim, ou errou se ha nuvem (n %d)\n", n); return 1; }
      feitos += n;
    }
  }
  printf("nuvens por linha: %ld pontos iguais\n", feitos); free(vram); return 0;
}
