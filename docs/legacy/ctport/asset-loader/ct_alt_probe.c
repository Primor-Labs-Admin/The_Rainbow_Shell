/* Sonda do carregador: ct_alt_probe OUT DIR_DE_MOD... < pedidos ("id escala" por linha).
 * Para cada pedido imprime o que o carregador do motor fez: tamanho composto na tela ampliada OUT vezes. */
#include "../src/ct_alt.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(int argc, char** argv) {
  if (argc < 3) return 2;
  int out = atoi(argv[1]);
  CtAltSet* s = CtAltOpen((const char* const*)(argv + 2), argc - 2);
  if (!s) return 2;
  printf("carregados %d recusados %d conflitos %d\n", CtAltLoaded(s), CtAltRefused(s), CtAltConflicts(s));
  char id[64]; int scale;
  while (scanf("%63s %d", id, &scale) == 2) {
    const CtAltArt* a = CtAltFind(s, id, scale);
    if (!a) { printf("%s %d original\n", id, scale); continue; }
    int w = a->lw * out, h = a->lh * out;
    uint8_t* rgb = calloc((size_t)w * h, 3);
    if (!rgb) return 2;
    size_t n = CtAltDraw(rgb, w, h, out, 0, 0, a, 0, 0);
    int x0 = w, y0 = h, x1 = 0, y1 = 0;
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
      int sx = (int)((2L * x + 1) * a->scale / (2 * out)), sy = (int)((2L * y + 1) * a->scale / (2 * out));
      if (!a->idx[sy * a->w + sx]) continue;
      x0 = x < x0 ? x : x0;
      y0 = y < y0 ? y : y0;
      x1 = x + 1 > x1 ? x + 1 : x1;
      y1 = y + 1 > y1 ? y + 1 : y1;
    }
    uint64_t sum = 1469598103934665603ULL;
    for (size_t i = 0; i < (size_t)w * h * 3; i++) sum = (sum ^ rgb[i]) * 1099511628211ULL;
    printf("%s %d ok tela %dx%d pixels %zu caixa %d %d %d %d soma %016llx\n", id, scale, w, h, n, x0, y0, x1, y1,
           (unsigned long long)sum);
    free(rgb);
  }
  CtAltClose(s);
  return 0;
}
