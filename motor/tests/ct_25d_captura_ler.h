/* ct_25d_captura_ler.h -- reads one frame written by vis25d_captura.h (CT_25D_CAPTURA) back into a CtMotFrame, for
 * ct_25d_replay.c and ct_25d_captura_test.c. The canvas comes back as a w x 224 strip already under the screen
 * (canvasX0 = canvasY0 = 0), with the scroll mask's columns moved the same way: Ct25dRender reads the same pixels. */
#ifndef CT_25D_CAPTURA_LER_H
#define CT_25D_CAPTURA_LER_H
#include "vis25d.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct { int w, k, scene, bright, hasCanvas, mx0, mx1; char profile[65]; } Header;

static long Ct25dLer32(const unsigned char* p) {
  unsigned long v = (unsigned long)p[0] | (unsigned long)p[1] << 8 | (unsigned long)p[2] << 16 | (unsigned long)p[3] << 24;
  return (long)(int32_t)v;
}
// m: the frame to fill (cleared first); fb and canvas: CT_MOT_W * CT_MOT_H * 3 bytes each. Returns 1 when whole.
static int Ct25dCapturaLer(const char* path, Header* h, CtMotFrame* m, uint8_t* fb, uint8_t* canvas) {
  FILE* f = fopen(path, "rb");
  if (!f) return 0;
  unsigned char head[8 + 7 * 4 + 64];
  int ok = fread(head, 1, sizeof head, f) == sizeof head && !memcmp(head, "T25DCAP1", 8);
  if (ok) {
    h->w = (int)Ct25dLer32(head + 8); h->k = (int)Ct25dLer32(head + 12); h->scene = (int)Ct25dLer32(head + 16);
    h->bright = (int)Ct25dLer32(head + 20); h->hasCanvas = (int)Ct25dLer32(head + 24); h->mx0 = (int)Ct25dLer32(head + 28);
    h->mx1 = (int)Ct25dLer32(head + 32); memcpy(h->profile, head + 36, 64); h->profile[64] = 0;
    ok = h->w > 0 && h->w <= CT_MOT_W && h->k >= 1 && h->k <= 4;
  }
  if (ok) {
    size_t n = (size_t)h->w * CT_MOT_H;
    memset(m, 0, sizeof *m);
    ok = fread(m->own, 1, n, f) == n && fread(m->world, 1, n, f) == n && fread(fb, 1, n * 3, f) == n * 3 &&
         fread(canvas, 1, n * 3, f) == n * 3 && fgetc(f) == EOF;
    m->valid = 1; m->w = h->w; m->scene = h->scene; m->bright = h->bright;
    if (h->hasCanvas) {
      m->canvas = canvas; m->cW = h->w; m->cH = CT_MOT_H; m->canvasX0 = 0; m->canvasY0 = 0;
      m->mx0 = h->mx0; m->mx1 = h->mx1;
    }
  }
  fclose(f);
  return ok;
}
#endif
