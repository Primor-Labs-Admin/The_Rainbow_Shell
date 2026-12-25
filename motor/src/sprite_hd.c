// sprite_hd.c -- see sprite_hd.h.
#include "sprite_hd.h"
#include "scene.h"
#include "sprite_png.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { HD_SPR = 7, HD_FRAMES = 512 };
static CtSprHdFrame g_hd[HD_SPR][HD_FRAMES];
static int g_hdOn = -1;
static const CtAssets* g_hdAssets;

static int hdLoad(const char* dir) {
  char path[4096], line[256], name[128];
  if (snprintf(path, sizeof path, "%s/hd.txt", dir) >= (int)sizeof path) return 0;
  FILE* f = fopen(path, "r");
  if (!f) { fprintf(stderr, "[sprites-hd] RECUSADO: %s nao abre\n", path); return 0; }
  int scale = 0, w = 0, h = 0, ox = 0, oy = 0, sw = 0, sh = 0, n = 0, bad = 0, ln = 0; uint8_t* sheet = NULL;
  while (!bad && fgets(line, sizeof line, f)) {
    int a, b, c, d, n1 = 1, t1 = 1, lp = 0; ln++;
    if (line[0] == '#' || line[strspn(line, " \t\r\n")] == 0) continue;
    if (sscanf(line, "escala %d", &a) == 1) { scale = a; bad = a != CT_SPRHD_SCALE; }
    else if (sscanf(line, "celula %d %d %d %d", &a, &b, &c, &d) == 4) {
      w = a; h = b; ox = c; oy = d; bad = w < 8 || w > 256 || h < 8 || h > 256 || ox < 0 || ox > w || oy < 0 || oy > h;
    } else if (sscanf(line, "folha %127s", name) == 1) {
      bad = strchr(name, '/') || strchr(name, '\\') || strstr(name, "..") || !scale || !w ||
            snprintf(path, sizeof path, "%s/%s", dir, name) >= (int)sizeof path ||
            !(sheet = NULL, CtPngReadRgba(path, &sw, &sh, &sheet)) || sw % (w * scale) || sh % (h * scale);
    } else if (sscanf(line, "quadro %d %d %d", &a, &b, &c) == 3 ||
               sscanf(line, "anima %d %d %d %d %d %d", &a, &b, &c, &n1, &t1, &lp) == 6) {
      int cols = sheet ? sw / (w * scale) : 0, rows = sheet ? sh / (h * scale) : 0;
      bad = !sheet || a < 0 || a >= HD_SPR || b < 0 || b >= HD_FRAMES || c < 0 || n1 < 1 || n1 > 64 || t1 < 1 || t1 > 600 || c > cols * rows - n1;
      if (!bad) {
        CtSprHdFrame* q = &g_hd[a][b];
        if (!q->rgba) n++;
        q->rgba = sheet + ((size_t)(c / cols) * h * scale * sw + (size_t)(c % cols) * w * scale) * 4;
        q->n = n1; q->t = t1; q->loop = lp != 0; q->cell = c; q->cols = cols;
        q->stride = sw; q->w = w; q->h = h; q->ox = ox; q->oy = oy;
      }
    } else bad = 1;
  }
  fclose(f);
  if (bad || !n) {                                       // (all or nothing; the sheets read stay allocated: once a run)
    memset(g_hd, 0, sizeof g_hd);
    fprintf(stderr, "[sprites-hd] RECUSADO: %s, linha %d\n", dir, ln); return 0;
  }
  fprintf(stderr, "[sprites-hd] %d quadros de %s\n", n, dir);
  return 1;
}
int CtSprHdOn(void) {
  if (g_hdOn < 0) { const char* d = getenv("CT_SPRITES_HD"); g_hdOn = d && *d ? hdLoad(d) : 0; }
  return g_hdOn;
}
void CtSprHdAssets(const CtAssets* a) { g_hdAssets = a; }
const CtSprHdFrame* CtSprHdGet(int s, int fr) {
  if (!CtSprHdOn() || s < 0 || s >= HD_SPR || fr < 0 || fr >= HD_FRAMES || !g_hd[s][fr].rgba) return NULL;
  return &g_hd[s][fr];
}

// The original frame's picture (index + colours), kept: what the recorded pixels are compared with.
typedef struct { int ready; int box[4]; uint8_t* idx; uint8_t pal[48]; int n; } Orig;
static Orig g_orig[HD_SPR][HD_FRAMES];
static const Orig* origOf(int s, int fr) {
  fr &= CT_SPRHD_CRIT - 1;                               // (a critical hit's art stands for the same frame)
  Orig* o = &g_orig[s][fr];
  if (o->ready) return o->ready > 0 ? o : NULL;
  o->ready = -1;
  static uint8_t buf[CT_SPR_W * CT_SPR_H];
  uint32_t len = 0; const uint8_t* b = g_hdAssets ? CtAssetGet(g_hdAssets, CT_ASSET_SPRITE, (uint32_t)s, &len) : NULL;
  if (!b || !CtComposeSpriteBox(b, len, fr, buf, o->pal, o->box) || o->box[2] < o->box[0]) return NULL;
  int w = o->box[2] - o->box[0] + 1, h = o->box[3] - o->box[1] + 1;
  if (!(o->idx = (uint8_t*)malloc((size_t)w * h))) return NULL;
  for (int y = 0; y < h; y++) for (int x = 0; x < w; x++)
    if ((o->idx[y * w + x] = buf[(y + o->box[1]) * CT_SPR_W + x + o->box[0]]) != 0) o->n++;
  o->ready = 1;
  return o;
}

// The cell of an animated frame: by how long this object has held the game's frame.
static const CtSprHdFrame* stepOf(const CtSprHdFrame* fr, const CtMotFrame* m, int i) {
  static struct { int id, fr; uint32_t t0, seen; } st[128];
  static CtSprHdFrame out[128];
  int key = m->sprKey[i];                                // (a field object; a fight's combatant from 64, its copies from 80)
  if (key >= 0x30100 && key < 0x30100 + 48) key -= 0x30100 - 80; else if (key >= 0x30000 && key < 0x30000 + 16) key -= 0x30000 - 64;
  if (key < 0 || key >= 128) return fr;
  if (st[key].id != m->sprId[i] || st[key].fr != m->sprFr[i] || m->tick - st[key].seen > 2) {
    st[key].id = m->sprId[i]; st[key].fr = m->sprFr[i]; st[key].t0 = m->tick;
  }
  st[key].seen = m->tick;
  if (fr->n < 2) return fr;
  uint32_t k = (m->tick - st[key].t0) / (uint32_t)fr->t;
  k = fr->loop ? k % (uint32_t)fr->n : k < (uint32_t)fr->n ? k : (uint32_t)fr->n - 1;
  const int c = fr->cell + (int)k, h = CT_SPRHD_SCALE * fr->h, w = CT_SPRHD_SCALE * fr->w;
  const uint8_t* sheet = fr->rgba - ((size_t)(fr->cell / fr->cols) * h * fr->stride + (size_t)(fr->cell % fr->cols) * w) * 4;
  out[key] = *fr; out[key].rgba = sheet + ((size_t)(c / fr->cols) * h * fr->stride + (size_t)(c % fr->cols) * w) * 4;
  static int dbg = -1; if (dbg < 0) dbg = getenv("CT_SPRITES_HD_LOG") != NULL;
  if (dbg) fprintf(stderr, "[sprites-hd] passo tick %u obj %d quadro %d celula %d\n", m->tick, key, m->sprFr[i], c);
  return &out[key];
}

int CtSprHdObjects(const CtMotFrame* m, CtSprHdObj* out, int max, uint8_t* of) {
  int n = 0;
  memset(of, 0, CT_MOT_MAXSPR);
  if (!CtSprHdOn() || !g_hdAssets) return 0;
  for (int i = 0; i < m->nspr && n < max; i++) {
    if (of[i] || m->sprId[i] < 0) continue;
    const CtSprHdFrame* fr = CtSprHdGet(m->sprId[i], m->sprFr[i]);
    const Orig* o = fr ? origOf(m->sprId[i], m->sprFr[i]) : NULL;
    if (!fr && getenv("CT_SPRITES_HD_LOG")) fprintf(stderr, "[sprites-hd] sem arte: spr %d quadro %d tick %u\n", m->sprId[i], m->sprFr[i], m->tick);
    if (!o) continue;
    CtSprHdObj* q = &out[n];
    memset(q, 0, sizeof *q);
    q->fr = stepOf(fr, m, i); q->tag = i; q->last = -1; q->x = m->sprX[i] - m->camX + m->hdX; q->y = m->sprY[i] - m->camY - (m->sprKey[i] >= 0x30000);   // (a fight's cells stand at the foot itself, a line up)
    uint8_t mine[CT_MOT_MAXSPR] = {0};
    for (int j = i; j < m->nspr; j++) if (m->sprKey[j] == m->sprKey[i] && m->sprId[j] == m->sprId[i] && m->sprFr[j] == m->sprFr[i]) mine[j] = 1;
    // the pixels the game put down, against the original frame at the anchor (one line below the OAM's Y: field.c spritePixels)
    const int bw = o->box[2] - o->box[0] + 1, bh = o->box[3] - o->box[1] + 1;
    const int x0 = q->x - CT_SPR_OX + o->box[0], y0 = q->y - CT_SPR_OY + 1 + o->box[1];
    long hit = 0, miss = 0, a[3] = {0}, b[3] = {0};
    for (int k = 0; k < m->nspx; k++) {
      const int t = (m->spx[k].own & 0x7F) - CT_MOT_SPR;
      if (t < 0 || t >= CT_MOT_MAXSPR || !mine[t]) continue;
      const int x = m->spx[k].x - x0, y = m->spx[k].y - y0;
      const int v = (unsigned)x < (unsigned)bw && (unsigned)y < (unsigned)bh ? o->idx[y * bw + x] : 0;
      if (v) hit++; else miss++;
      q->last = k;
      if ((unsigned)m->spx[k].y < CT_MOT_H) q->row[m->spx[k].y] = m->spx[k].hole ? 3 : (m->spx[k].own & CT_MOT_FRONT) ? 2 : 1;
      // (a colour the sheet leaves black is one the game fills in: the weapon's, by the weapon carried)
      if (v && !m->spx[k].hole && !m->spx[k].mix && (o->pal[v * 3] | o->pal[v * 3 + 1] | o->pal[v * 3 + 2])) { const uint8_t* p = o->pal + v * 3;
        a[0] += m->spx[k].r; a[1] += m->spx[k].g; a[2] += m->spx[k].b; b[0] += p[0]; b[1] += p[1]; b[2] += p[2]; }
    }
    static int dbg = -1; if (dbg < 0) dbg = getenv("CT_SPRITES_HD_LOG") != NULL;
    if (dbg) fprintf(stderr, "[sprites-hd] obj %d spr %d quadro %d em %d,%d: %ld iguais, %ld fora, %d no original\n",
                     m->sprKey[i], m->sprId[i], m->sprFr[i], q->x, q->y, hit, miss, o->n);
    // (a fight names the frame itself: its tiles may be a picture behind it, and the screen's edge cut it)
    if (m->sprKey[i] >= 0x30000 ? q->last < 0 : hit < 12 || miss * 20 > hit) continue;           // another picture than the frame's: the game's own pixels stay
    for (int c = 0; c < 3; c++) { long g = b[c] ? (a[c] * 256 + b[c] / 2) / b[c] : 256; q->gain[c] = g > 248 && g < 264 ? 256 : g > 1024 ? 1024 : (int)g; }
    // the art reaches past the original's lines: they take the nearest line's place in depth
    { int y, first = -1, lastv = 0;
      for (y = 0; y < CT_MOT_H; y++) { if (q->row[y]) { if (first < 0) first = y; lastv = q->row[y]; } else if (first >= 0) q->row[y] = (int8_t)lastv; }
      for (y = 0; y < first; y++) q->row[y] = q->row[first];
      for (y = 0; y < CT_MOT_H; y++) if (q->row[y] == 3) q->row[y] = 0; }
    n++;
    for (int j = i; j < m->nspr; j++) if (mine[j]) of[j] = (uint8_t)n;
  }
  return n;
}
