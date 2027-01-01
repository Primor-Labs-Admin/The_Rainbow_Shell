// sprite_mundo.c -- see sprite_mundo.h.
#include "sprite_mundo.h"
#include "sprite_png.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { HEROES = 7, DIRS = 4, KEYS = 64, HOLD = 2 };   // HOLD: frames a walk survives without its flag (between two steps)
typedef struct { const uint8_t* sheet; int sw, cols, w, h, ox, oy, cell, n, t; } Clip;
static Clip g_clip[HEROES][2][DIRS], g_idle[HEROES];     // (g_idle: `ocioso`)
static int g_has[HEROES], g_on = -1;
enum { FRAMES = 64 };
static struct { int anim; Clip c; } g_frame[FRAMES]; static int g_frames;   // (`quadro`)

static int load(const char* dir) {
  char path[4096], line[256], name[128];
  if (snprintf(path, sizeof path, "%s/mundo.txt", dir) >= (int)sizeof path) return 0;
  FILE* f = fopen(path, "r");
  if (!f) { fprintf(stderr, "[sprites-mundo] RECUSADO: %s nao abre\n", path); return 0; }
  int scale = 0, w = 0, h = 0, ox = 0, oy = 0, sw = 0, sh = 0, bad = 0, ln = 0; uint8_t* sheet = NULL;
  while (!bad && fgets(line, sizeof line, f)) {
    int a, b, c, d, n = 1, t = 1, walk = 0; ln++;
    if (line[0] == '#' || line[strspn(line, " \t\r\n")] == 0) continue;
    if (sscanf(line, "escala %d", &a) == 1) { scale = a; bad = a != CT_SPRMUNDO_SCALE; }
    else if (sscanf(line, "celula %d %d %d %d", &a, &b, &c, &d) == 4) {
      w = a; h = b; ox = c; oy = d; bad = w < 8 || w > 64 || h < 8 || h > 64 || ox < 0 || ox > w || oy < 0 || oy > h;
    } else if (sscanf(line, "folha %127s", name) == 1) {
      sheet = NULL;                                        // (the sheets read stay allocated: once a run)
      bad = strchr(name, '/') || strchr(name, '\\') || strstr(name, "..") || !scale || !w ||
            snprintf(path, sizeof path, "%s/%s", dir, name) >= (int)sizeof path ||
            !CtPngReadRgba(path, &sw, &sh, &sheet) || sw % (w * scale) || sh % (h * scale);
    } else if ((c = sscanf(line, "quadro %x %d %d %d", (unsigned*)&a, &b, &n, &t)) >= 2) {
      int cells = sheet ? (sw / (w * scale)) * (sh / (h * scale)) : 0;
      bad = !sheet || c == 3 || n < 1 || n > 64 || t < 1 || t > 600 || a < 0 || a > 0xFFFF || b < 0 || b > cells - n || g_frames >= FRAMES;
      for (int i = 0; i < g_frames && !bad; i++) bad = g_frame[i].anim == a;
      if (!bad) { g_frame[g_frames].anim = a; g_frame[g_frames++].c = (Clip){ sheet, sw, sw / (w * scale), w, h, ox, oy, b, n, t }; }
    } else if (sscanf(line, "ocioso %d %d", &a, &b) == 2) {
      int cells = sheet ? (sw / (w * scale)) * (sh / (h * scale)) : 0;
      bad = !sheet || a < 0 || a >= HEROES || b < 0 || b > cells - 2;
      if (!bad) g_idle[a] = (Clip){ sheet, sw, sw / (w * scale), w, h, ox, oy, b, 2, 1 };
    } else if (sscanf(line, "parado %d %d %d", &a, &b, &c) == 3 ||
               (walk = sscanf(line, "anda %d %d %d %d %d", &a, &b, &c, &n, &t) == 5)) {
      int cells = sheet ? (sw / (w * scale)) * (sh / (h * scale)) : 0;
      bad = !sheet || a < 0 || a >= HEROES || b < 0 || b >= DIRS || n < 1 || n > 64 || t < 1 || t > 600 || c < 0 || c > cells - n;
      if (!bad) g_clip[a][walk][b] = (Clip){ sheet, sw, sw / (w * scale), w, h, ox, oy, c, n, t };
    } else bad = 1;
  }
  fclose(f);
  int heroes = 0;
  for (int i = 0; i < HEROES && !bad; i++) {
    int k = 0; for (int d = 0; d < DIRS; d++) k += (g_clip[i][0][d].sheet != NULL) + (g_clip[i][1][d].sheet != NULL);
    if (k && k < 2 * DIRS) { fprintf(stderr, "[sprites-mundo] personagem %d incompleto: %d de 8\n", i, k); bad = 1; }
    g_has[i] = k == 2 * DIRS; heroes += g_has[i];
  }
  if (bad || !heroes) {                                    // (all or nothing)
    memset(g_has, 0, sizeof g_has); g_frames = 0;
    fprintf(stderr, "[sprites-mundo] RECUSADO: %s, linha %d\n", dir, ln); return 0;
  }
  fprintf(stderr, "[sprites-mundo] %d personagem(ns) e %d quadro(s) da Epoch de %s\n", heroes, g_frames, dir);
  return 1;
}
int CtSprMundoOn(void) {
  if (g_on < 0) { const char* d = getenv("CT_SPRITES_MUNDO"); g_on = d && *d ? load(d) : 0; }
  return g_on;
}
int CtSprMundoHas(int hero) { return CtSprMundoOn() && hero >= 0 && hero < HEROES && g_has[hero]; }

static CtSprMundoArt artOf(const Clip* c, int cell) {
  CtSprMundoArt a = { 0 };
  a.stride = c->sw; a.w = c->w; a.h = c->h; a.ox = c->ox; a.oy = c->oy;
  a.rgba = c->sheet + ((size_t)(cell / c->cols) * c->h * CT_SPRMUNDO_SCALE * c->sw + (size_t)(cell % c->cols) * c->w * CT_SPRMUNDO_SCALE) * 4;
  return a;
}
CtSprMundoArt CtSprMundoFrame(int anim, uint32_t tick) {
  if (CtSprMundoOn()) for (int i = 0; i < g_frames; i++) if (g_frame[i].anim == anim) { const Clip* c = &g_frame[i].c; return artOf(c, c->cell + (int)(tick / (uint32_t)c->t % (uint32_t)c->n)); }
  return (CtSprMundoArt){ 0 };
}

// The idle scripts of the lead and the two followers ($C3:E000[A2..A4]): five steps of 4 bytes, 22 bytes from one to the next;
// steps 0, 2, 4 show the first picture (the last one held longest), 1 and 3 the second.
enum { IDLE_AT = 0xE1B8, IDLE_LEN = 22, IDLE_N = 3, IDLE_STEPS = 5 };
static int idleStep(int anim) {
  int d = anim - IDLE_AT; if (d < 0 || d >= IDLE_LEN * IDLE_N) return -1;
  d %= IDLE_LEN; return d % 4 || d / 4 >= IDLE_STEPS ? -1 : d / 4;
}

CtSprMundoArt CtSprMundoStep(int key, int hero, int dir, int walking, int anim, uint32_t tick) {
  static struct { int hero, on; uint32_t t0, last, seen; } st[KEYS];
  CtSprMundoArt a = { 0 };
  if (!CtSprMundoHas(hero) || key < 0 || key >= KEYS) return a;
  dir &= 3;
  if (st[key].hero != hero || tick - st[key].seen > HOLD) { st[key].hero = hero; st[key].on = 0; }
  st[key].seen = tick;
  if (walking) { if (!st[key].on) { st[key].on = 1; st[key].t0 = tick; } st[key].last = tick; }
  else if (st[key].on && tick - st[key].last > HOLD) st[key].on = 0;
  const int idle = st[key].on || !g_idle[hero].sheet ? -1 : idleStep(anim);
  if (idle >= 0) return artOf(&g_idle[hero], g_idle[hero].cell + (idle & 1));
  const Clip* c = &g_clip[hero][st[key].on][dir];
  int cell = c->cell + (st[key].on ? (int)((tick - st[key].t0) / (uint32_t)c->t % (uint32_t)c->n) : 0);
  return artOf(c, cell);
}
