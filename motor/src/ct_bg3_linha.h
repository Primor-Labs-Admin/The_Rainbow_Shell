#ifndef CT_BG3_LINHA_H
#define CT_BG3_LINHA_H
/* Uma linha das nuvens do mapa-múndi: os n pontos do BG3 a partir de (wx, wy), 8 por vez, em vez de um por um (worldBg3Px, field.c).
 * out[i] = a cor (paleta x 4 + índice) onde um bloco com prioridade tem cor; 0 onde não há nuvem. Devolve se há alguma.
 * 2bpp, desenhos em 0xE000, mapa de 64 x 32 em 0xF000 (duas telas de 32). */
#include <stdint.h>
#include <string.h>
static inline int CtBg3Linha(const uint8_t* vram, int wx, int wy, int n, uint8_t* out) {
  const int row = (wy >> 3) & 0x1F; int ha = 0;
  for (int i = 0; i < n; ) {
    const int x = wx + i, tx0 = x & 7, col = (x >> 3) & 0x3F; int q = 8 - tx0; if (q > n - i) q = n - i;
    const int mi = 0xF000 + ((col & 0x1F) + ((col & 0x20) << 5) + row * 0x20) * 2;
    const unsigned e = (unsigned)vram[mi] | (unsigned)vram[mi + 1] << 8;
    if (e & 0x2000) {
      const int ty = e & 0x8000 ? 7 - (wy & 7) : wy & 7, ba = (0xE000 + (int)(e & 0x3FF) * 16 + ty * 2) & 0xFFFF;
      const unsigned a = vram[ba], b = vram[(ba + 1) & 0xFFFF], pal = (e >> 10 & 7) * 4;
      if (a | b) {
        for (int j = 0; j < q; j++) { const int k = e & 0x4000 ? tx0 + j : 7 - tx0 - j; const unsigned v = (a >> k & 1) | (b >> k & 1) << 1; out[i + j] = (uint8_t)(v ? pal + v : 0); ha |= (int)v; }
        i += q; continue;
      }
    }
    memset(out + i, 0, (size_t)q); i += q;
  }
  return ha != 0;
}
#endif
