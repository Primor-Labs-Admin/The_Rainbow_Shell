#ifndef CT_25D_NEAREST_H
#define CT_25D_NEAREST_H
#include <stdint.h>
// For each cell, find the closest map pixel in its row. Equal distances
// select the left pixel, as in the original search; -1 means no map pixel.
static inline void Ct25dNearestRow(const uint8_t* kind, int w, int* nearest) {
  int left = -1, right = -1;
  for (int x = 0; x < w; x++) {
    if (kind[x] == 1) left = x;
    nearest[x] = left;
  }
  for (int x = w - 1; x >= 0; x--) {
    if (kind[x] == 1) right = x;
    if (right >= 0 && (nearest[x] < 0 || right - x < x - nearest[x])) nearest[x] = right;
  }
}
#endif
