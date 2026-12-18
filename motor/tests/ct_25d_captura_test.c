/* ct_25d_captura_test.c -- R06: a frame captured with CT_25D_CAPTURA (vis25d_captura.h) and read back
 * (ct_25d_captura_ler.h) renders byte for byte like the frame itself: a wrapped map canvas with a negative origin,
 * a scroll mask that cuts the screen, sprites over it, screen-fixed pixels and a widescreen margin. Synthetic frame,
 * no game data. Negative controls: a truncated file and a wrong magic are refused; capture is off without the
 * variable and stops at CT_25D_CAPTURA_MAX; CT_25D_CAPTURA_PASSO skips frames.
 * cc -std=c11 -O1 -g -fsanitize=address,undefined -I motor/src motor/tests/ct_25d_captura_test.c motor/src/vis25d.c -lm */
#define _POSIX_C_SOURCE 200809L
#include "vis25d_captura.h"
#include "ct_25d_captura_ler.h"
#include <assert.h>
#include <stdlib.h>
#include <unistd.h>

static CtMotFrame m, back;
static uint8_t fb[CT_MOT_W * CT_MOT_H * 3], fb2[CT_MOT_W * CT_MOT_H * 3], strip[CT_MOT_W * CT_MOT_H * 3];
static uint8_t canvas[600 * 300 * 3];
static uint8_t a[CT_MOT_W * CT_MOT_H * 3 * 16], b[CT_MOT_W * CT_MOT_H * 3 * 16];

int main(int argc, char** argv) {
  char dir[] = "/tmp/trs-25d-captura-XXXXXX";
  assert(mkdtemp(dir));
  const char* profile = "12,8,100,70,20,35,12,45,60,76,12,20,24,25,35";
  const int w = 398;
  for (size_t i = 0; i < sizeof canvas; i++) canvas[i] = (uint8_t)(i * 2654435761u >> 13);
  m.valid = 1; m.w = w; m.scene = 7; m.bright = 15;
  m.canvas = canvas; m.cW = 600; m.cH = 300; m.canvasX0 = -37; m.canvasY0 = 280; m.mx0 = -10; m.mx1 = 330;
  for (int y = 0; y < CT_MOT_H; y++) for (int x = 0; x < w; x++) {
    int i = y * w + x;
    m.own[i] = y < 16 ? CT_MOT_FIXED : (x < 20 || x >= w - 20) ? CT_MOT_FIXED :
               ((x - 60) * (x - 60) + (y - 120) * (y - 120) < 400) ? CT_MOT_SPR :
               ((x - 300) * (x - 300) + (y - 90) * (y - 90) < 300) ? CT_MOT_SPR + 2 :
               ((x - 348) * (x - 348) + (y - 170) * (y - 170) < 300) ? CT_MOT_SPR + 3 :   // across the mask's right edge
               ((x - 28) * (x - 28) + (y - 60) * (y - 60) < 100) ? CT_MOT_SPR + 4 :     // ...and its left edge
               x % 41 < 6 ? CT_MOT_BG2F : CT_MOT_BG1;
    m.world[i] = (x < 20 || x >= w - 20) && y >= 16;        // the widescreen margins: world pixels drawn screen-fixed
    for (int c = 0; c < 3; c++) fb[3 * i + c] = (uint8_t)(x * 7 + y * 3 + c * 50);
  }
  int ligado = argc > 1 && !strcmp(argv[1], "ligado");
  unsigned checks = 0;
  if (!ligado) {
    // No variable: nothing is written, however many frames.
    unsetenv("CT_25D_CAPTURA");
    for (int f = 0; f < 5; f++) assert(!Ct25dCaptura(&m, fb, w, 2, profile));
    char p0[600]; snprintf(p0, sizeof p0, "%s/q000000.t25d", dir);
    assert(access(p0, F_OK) != 0);
    rmdir(dir);
    printf("25d captura desligada: nada escrito\n");
    return 0;
  }
  setenv("CT_25D_CAPTURA", dir, 1); setenv("CT_25D_CAPTURA_MAX", "3", 1); setenv("CT_25D_CAPTURA_PASSO", "2", 1);
  const int expect[7] = {1, 0, 1, 0, 1, 0, 0};          // one frame in two, three at most
  for (int f = 0; f < 7; f++) { assert(Ct25dCaptura(&m, fb, w, 2, profile) == expect[f]); checks++; }
  char path[600];
  for (int f = 0; f < 4; f++) {
    snprintf(path, sizeof path, "%s/q%06d.t25d", dir, f);
    assert((access(path, F_OK) == 0) == (f < 3)); checks++;
  }
  snprintf(path, sizeof path, "%s/q000000.t25d", dir);
  Header h;
  assert(Ct25dCapturaLer(path, &h, &back, fb2, strip));
  assert(h.w == w && h.k == 2 && h.scene == 7 && h.bright == 15 && h.hasCanvas == 1 && !strcmp(h.profile, profile));
  assert(!memcmp(fb, fb2, (size_t)w * CT_MOT_H * 3) && !memcmp(m.own, back.own, (size_t)w * CT_MOT_H));
  checks += 2;
  for (int k = 1; k <= 4; k++) {
    size_t n = (size_t)w * k * CT_MOT_H * k * 3;
    memset(a, 0xA5, n); memset(b, 0x5A, n);
    assert(Ct25dSelect("captura", profile)); assert(Ct25dRender(&m, fb, w, k, a));
    assert(Ct25dSelect("captura", h.profile)); assert(Ct25dRender(&back, fb2, w, k, b));
    assert(!memcmp(a, b, n)); checks++;
  }
  // Negative: the canvas is really read (without it the sprites' ground comes from the row instead).
  { const uint8_t* keep = back.canvas; back.canvas = NULL;
    size_t n = (size_t)w * 2 * CT_MOT_H * 2 * 3;
    assert(Ct25dSelect("captura", profile)); assert(Ct25dRender(&m, fb, w, 2, a));
    assert(Ct25dSelect("captura", profile)); assert(Ct25dRender(&back, fb2, w, 2, b));
    assert(memcmp(a, b, n)); back.canvas = keep; checks++; }
  // Negative: truncated, wrong magic, trailing byte.
  { FILE* f = fopen(path, "rb"); assert(f); static uint8_t buf[2 * 1024 * 1024]; size_t len = fread(buf, 1, sizeof buf, f); fclose(f);
    char bad[640]; snprintf(bad, sizeof bad, "%s/ruim.t25d", dir);
    f = fopen(bad, "wb"); fwrite(buf, 1, len - 1, f); fclose(f); assert(!Ct25dCapturaLer(bad, &h, &back, fb2, strip)); checks++;
    buf[0] ^= 1; f = fopen(bad, "wb"); fwrite(buf, 1, len, f); fclose(f); assert(!Ct25dCapturaLer(bad, &h, &back, fb2, strip)); checks++;
    buf[0] ^= 1; f = fopen(bad, "wb"); fwrite(buf, 1, len, f); fputc(0, f); fclose(f); assert(!Ct25dCapturaLer(bad, &h, &back, fb2, strip)); checks++;
    remove(bad); }
  for (int f = 0; f < 3; f++) { snprintf(path, sizeof path, "%s/q%06d.t25d", dir, f); remove(path); }
  rmdir(dir);
  printf("25d captura: %u verificações (ida e volta igual byte a byte nas escalas 1-4, negativos recusados)\n", checks);
  return 0;
}
