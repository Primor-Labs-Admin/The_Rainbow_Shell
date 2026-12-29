#include "ct_alt.h"
#include "sprite_png.h"
#include "ct_te_sha256.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ALT_MAX 8192
typedef struct { char id[40]; CtAltArt art; uint8_t* idx; uint8_t pal[768]; int mod, dead; } Entry;
struct CtAltSet { Entry** e; int n, refused, conflicts; };

static int hex32(const char* s, uint8_t out[32]) {
  if (strlen(s) != 64) return 0;
  for (int i = 0; i < 32; i++) { unsigned v; if (sscanf(s + 2 * i, "%2x", &v) != 1) return 0; out[i] = (uint8_t)v; }
  return 1;
}
static int safeName(const char* s) {
  size_t n = strlen(s);
  if (n < 5 || n > 120 || s[0] == '.' || strcmp(s + n - 4, ".png")) return 0;
  return strspn(s, "abcdefghijklmnopqrstuvwxyz0123456789_-.") == n && !strstr(s, "..");
}
static int fileHash(const char* path, const uint8_t want[32]) {
  FILE* f = fopen(path, "rb");
  if (!f) return 0;
  long n = -1;
  if (!fseek(f, 0, SEEK_END)) n = ftell(f);
  uint8_t* d = n > 0 && n <= 16 * 1024 * 1024 ? malloc((size_t)n) : NULL;
  int ok = d && !fseek(f, 0, SEEK_SET) && fread(d, 1, (size_t)n, f) == (size_t)n;
  if (ok) { uint8_t got[32]; CtTeSha256(d, (size_t)n, got); ok = !memcmp(got, want, 32); }
  free(d); fclose(f); return ok;
}
static void addLine(CtAltSet* s, const char* dir, int mod, char* line) {
  char* f[9]; int n = 0;
  for (char* p = strtok(line, "\t\r\n"); p && n < 9; p = strtok(NULL, "\t\r\n")) f[n++] = p;
  if (!n) return;
  uint8_t want[32]; char path[1024];
  int k = n == 8 ? atoi(f[1]) : 0, lw = n == 8 ? atoi(f[2]) : 0, lh = n == 8 ? atoi(f[3]) : 0;
  if (n != 8 || strlen(f[0]) >= 40 || (k != 2 && k != 4 && k != 8) || lw < 1 || lh < 1 || lw > 1024 || lh > 1024 ||
      !safeName(f[6]) || !hex32(f[7], want) || s->n >= ALT_MAX ||
      (size_t)snprintf(path, sizeof path, "%s/alt/%s", dir, f[6]) >= sizeof path || !fileHash(path, want)) {
    s->refused++; return;
  }
  Entry* e = calloc(1, sizeof *e);
  Entry** grown = e ? realloc(s->e, sizeof *s->e * (size_t)(s->n + 1)) : NULL;
  if (!grown) { free(e); s->refused++; return; }
  s->e = grown;
  int w = 0, h = 0, npal = 0;
  if (!CtPngReadIndexed(path, &w, &h, &e->idx, e->pal, &npal) || w != lw * k || h != lh * k) {
    free(e->idx); free(e); s->refused++; return;
  }
  strcpy(e->id, f[0]);
  e->mod = mod;
  e->art = (CtAltArt){k, lw, lh, atoi(f[4]), atoi(f[5]), w, h, e->idx, e->pal};
  for (int i = 0; i < s->n; i++) {
    Entry* o = s->e[i];
    if (o->art.scale != k || strcmp(o->id, e->id)) continue;
    if (!o->dead) s->conflicts++;
    o->dead = e->dead = 1;              /* disputa: os dois saem e vale o original */
  }
  s->e[s->n++] = e;
}
CtAltSet* CtAltOpen(const char* const* dirs, int ndirs) {
  CtAltSet* s = calloc(1, sizeof *s);
  if (!s) return NULL;
  for (int m = 0; m < ndirs; m++) {
    char path[1024], line[512];
    if ((size_t)snprintf(path, sizeof path, "%s/alt/indice.txt", dirs[m]) >= sizeof path) continue;
    FILE* f = fopen(path, "r");
    if (!f) continue;
    if (!fgets(line, sizeof line, f) || strcmp(line, "CTALT1\n")) s->refused++;
    else while (fgets(line, sizeof line, f)) addLine(s, dirs[m], m, line);
    fclose(f);
  }
  return s;
}
void CtAltClose(CtAltSet* s) {
  if (!s) return;
  for (int i = 0; i < s->n; i++) { free(s->e[i]->idx); free(s->e[i]); }
  free(s->e); free(s);
}
const CtAltArt* CtAltFind(const CtAltSet* s, const char* id, int scale) {
  if (!s || !id || scale == 1) return NULL;
  for (int i = 0; i < s->n; i++)
    if (!s->e[i]->dead && s->e[i]->art.scale == scale && !strcmp(s->e[i]->id, id)) return &s->e[i]->art;
  return NULL;
}
int CtAltLoaded(const CtAltSet* s) {
  int n = 0;
  if (s) for (int i = 0; i < s->n; i++) n += !s->e[i]->dead;
  return n;
}
int CtAltRefused(const CtAltSet* s) { return s ? s->refused : 0; }
int CtAltConflicts(const CtAltSet* s) { return s ? s->conflicts : 0; }
size_t CtAltDraw(uint8_t* rgb, int width, int height, int out, int x, int y,
                 const CtAltArt* a, int flipH, int flipV) {
  size_t wrote = 0;
  if (!rgb || !a || out < 1 || out > 8) return 0;
  for (int oy = 0; oy < a->lh * out; oy++) {
    int dy = y * out + oy;
    if (dy < 0 || dy >= height) continue;
    int sy = (int)((2L * oy + 1) * a->scale / (2 * out));      /* centro do pixel de saída */
    if (flipV) sy = a->h - 1 - sy;
    for (int ox = 0; ox < a->lw * out; ox++) {
      int dx = x * out + ox;
      if (dx < 0 || dx >= width) continue;
      int sx = (int)((2L * ox + 1) * a->scale / (2 * out));
      if (flipH) sx = a->w - 1 - sx;
      uint8_t c = a->idx[sy * a->w + sx];
      if (!c) continue;
      memcpy(rgb + 3 * ((size_t)dy * width + dx), a->pal + 3 * c, 3);
      wrote++;
    }
  }
  return wrote;
}
