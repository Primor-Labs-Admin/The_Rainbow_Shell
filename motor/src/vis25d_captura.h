// vis25d_captura.h -- opt-in capture of the 2.5D renderer's exact inputs, for offline replay and timing (R06).
//
// CT_25D_CAPTURA=PASTA writes one file per rendered frame (q000000.t25d, ...) with everything Ct25dRender reads:
// width, scale, scene, brightness, the profile, the owners, the world marks, the frame and the map canvas under the
// screen (already unwrapped). CT_25D_CAPTURA_MAX limits the count (default 600) and CT_25D_CAPTURA_PASSO keeps one
// rendered frame in N (default 1, every frame). Nothing is written without the
// variable. The files hold game pictures: keep them in a private folder, never in Git, CI artifacts or packages.
// Replay: motor/tests/ct_25d_replay.c.
#ifndef CT_VIS25D_CAPTURA_H
#define CT_VIS25D_CAPTURA_H
#include "vis25d.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CT_25D_CAPTURA_MAGIC "T25DCAP1"

static inline void Ct25dCapturaPut32(FILE* f, long v) {
  unsigned char b[4] = {(unsigned char)(v & 255), (unsigned char)((v >> 8) & 255), (unsigned char)((v >> 16) & 255),
                        (unsigned char)((v >> 24) & 255)};
  fwrite(b, 1, 4, f);
}

// Writes the frame when CT_25D_CAPTURA is set. Returns 1 when a file was written.
static inline int Ct25dCaptura(const CtMotFrame* m, const uint8_t* fb, int w, int k, const char* profile) {
  static int count = -1, limit = 600, step = 1, seen = 0;
  static char dir[512];
  if (count < 0) {
    const char* d = getenv("CT_25D_CAPTURA");
    const char* n = getenv("CT_25D_CAPTURA_MAX");
    const char* st = getenv("CT_25D_CAPTURA_PASSO");
    if (st && *st) { step = atoi(st); if (step < 1) step = 1; if (step > 10000) step = 10000; }
    count = 0;
    if (!d || !*d || strlen(d) >= sizeof dir - 32) { limit = 0; return 0; }
    snprintf(dir, sizeof dir, "%s", d);
    if (n && *n) { limit = atoi(n); if (limit < 0) limit = 0; if (limit > 100000) limit = 100000; }
  }
  if (count >= limit || !m || !fb || w <= 0 || w > CT_MOT_W) return 0;
  if (seen++ % step) return 0;
  char path[600];
  snprintf(path, sizeof path, "%s/q%06d.t25d", dir, count);
  FILE* f = fopen(path, "wb");
  if (!f) { limit = 0; fprintf(stderr, "[25d captura] cannot write %s; capture stopped\n", path); return 0; }
  const int N = w * CT_MOT_H;
  const int hasCanvas = m->canvas && m->cW > 0 && m->cH > 0;
  char prof[65] = {0};
  if (profile) snprintf(prof, sizeof prof, "%s", profile);
  fwrite(CT_25D_CAPTURA_MAGIC, 1, 8, f);
  Ct25dCapturaPut32(f, w); Ct25dCapturaPut32(f, k); Ct25dCapturaPut32(f, m->scene); Ct25dCapturaPut32(f, m->bright);
  Ct25dCapturaPut32(f, hasCanvas);
  // The canvas strip below is the canvas pixel each screen pixel would read; mx0/mx1 move to screen columns.
  Ct25dCapturaPut32(f, hasCanvas ? m->mx0 - m->canvasX0 : 0);
  Ct25dCapturaPut32(f, hasCanvas ? m->mx1 - m->canvasX0 : 0);
  fwrite(prof, 1, 64, f);
  fwrite(m->own, 1, (size_t)N, f);
  fwrite(m->world, 1, (size_t)N, f);
  fwrite(fb, 1, (size_t)N * 3, f);
  for (int y = 0; y < CT_MOT_H; y++) for (int x = 0; x < w; x++) {
    unsigned char c[3] = {0, 0, 0};
    if (hasCanvas) {
      int ux = m->canvasX0 + x;
      int cy = (m->canvasY0 + y) % m->cH; if (cy < 0) cy += m->cH;
      int cx = ux % m->cW; if (cx < 0) cx += m->cW;
      memcpy(c, m->canvas + ((size_t)cy * m->cW + cx) * 3, 3);
    }
    fwrite(c, 1, 3, f);
  }
  int ok = !ferror(f);
  if (fclose(f) || !ok) { limit = 0; fprintf(stderr, "[25d captura] write failed; capture stopped\n"); return 0; }
  count++;
  return 1;
}
#endif
