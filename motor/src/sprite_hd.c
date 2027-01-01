// sprite_hd.c -- see sprite_hd.h.
#include "sprite_hd.h"
#include "scene.h"
#include "cenario_hd.h"
#include "sprite_png.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { HD_SPR = 512, HD_FRAMES = 512 };                     // (heroes 0-6 and every other field character)
static CtSprHdFrame g_hd[HD_SPR][HD_FRAMES];
static int g_hdOn = -1;
static const CtAssets* g_hdAssets;

static struct { int id; uint32_t tick; } g_shown[128];       // (field objects: when the whole frame was last on screen in its art)

static int hdLoad(const char* dir) {
  char path[4096], line[256], name[128];
  if (snprintf(path, sizeof path, "%s/hd.txt", dir) >= (int)sizeof path) return 0;
  FILE* f = fopen(path, "r");
  if (!f) { fprintf(stderr, "[sprites-hd] RECUSADO: %s nao abre\n", path); return 0; }
  int scale = 0, w = 0, h = 0, ox = 0, oy = 0, sw = 0, sh = 0, n = 0, bad = 0, ln = 0; uint8_t* sheet = NULL; uint8_t *arm = NULL, *armC = NULL;
  while (!bad && fgets(line, sizeof line, f)) {
    int a, b, c, d, n1 = 1, t1 = 1, lp = 0; ln++;
    if (line[0] == '#' || line[strspn(line, " \t\r\n")] == 0) continue;
    if (sscanf(line, "escala %d", &a) == 1) { scale = a; bad = a != CT_SPRHD_SCALE; }
    else if (sscanf(line, "celula %d %d %d %d", &a, &b, &c, &d) == 4) {
      w = a; h = b; ox = c; oy = d; bad = w < 8 || w > 256 || h < 8 || h > 256 || ox < 0 || ox > w || oy < 0 || oy > h;
    } else if (sscanf(line, "folha %127s", name) == 1) {
      bad = strchr(name, '/') || strchr(name, '\\') || strstr(name, "..") || !scale || !w ||
            snprintf(path, sizeof path, "%s/%s", dir, name) >= (int)sizeof path ||
            !(sheet = NULL, arm = armC = NULL, CtPngReadRgba(path, &sw, &sh, &sheet)) || sw % (w * scale) || sh % (h * scale);
    } else if (!strncmp(line, "arma ", 5)) {
      int v[9], aw = 0, ah = 0; arm = NULL;
      bad = !sheet || sscanf(line, "arma %127s %d %d %d %d %d %d %d %d %d", name, v, v + 1, v + 2, v + 3, v + 4, v + 5, v + 6, v + 7, v + 8) != 10 ||
            strchr(name, '/') || strchr(name, '\\') || strstr(name, "..") || snprintf(path, sizeof path, "%s/%s", dir, name) >= (int)sizeof path ||
            !CtPngReadRgba(path, &aw, &ah, &arm) || aw != sw || ah != sh || !(armC = (uint8_t*)malloc(9));
      for (int i = 0; !bad && i < 9; i++) { bad = v[i] < 0 || v[i] > 255; armC[i] = (uint8_t)v[i]; }
    } else if (sscanf(line, "quadro %d %d %d", &a, &b, &c) == 3 ||
               sscanf(line, "anima %d %d %d %d %d %d", &a, &b, &c, &n1, &t1, &lp) == 6) {
      int cols = sheet ? sw / (w * scale) : 0, rows = sheet ? sh / (h * scale) : 0;
      bad = !sheet || a < 0 || a >= HD_SPR || b < 0 || b >= HD_FRAMES || c < 0 || n1 < 1 || n1 > 64 || t1 < 1 || t1 > 600 || c > cols * rows - n1;
      if (!bad) {
        CtSprHdFrame* q = &g_hd[a][b];
        if (!q->rgba) n++;
        q->rgba = sheet + ((size_t)(c / cols) * h * scale * sw + (size_t)(c % cols) * w * scale) * 4;
        q->arm = arm ? arm + (q->rgba - sheet) : NULL; q->armC = armC;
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
  if (fr->arm) out[key].arm = fr->arm + (out[key].rgba - fr->rgba);
  static int dbg = -1; if (dbg < 0) dbg = getenv("CT_SPRITES_HD_LOG") != NULL;
  if (dbg) fprintf(stderr, "[sprites-hd] passo tick %u obj %d quadro %d celula %d\n", m->tick, key, m->sprFr[i], c);
  return &out[key];
}

// (the last cells made: a fight shows few at once, and a colour stays as long as the weapon does)
const CtSprHdFrame* CtSprHdArm(const CtSprHdFrame* fr, const uint8_t c[9]) {
  static struct { const uint8_t* src; uint8_t c[9]; uint32_t used; size_t cap; uint8_t* px; CtSprHdFrame fr; } k[24]; static uint32_t now;
  if (!fr || !fr->arm || !memcmp(c, fr->armC, 9)) return fr;
  int at = 0; now++;
  for (int i = 0; i < 24; i++) { if (k[i].src == fr->rgba && !memcmp(k[i].c, c, 9)) { k[i].used = now; return &k[i].fr; } if (k[i].used < k[at].used) at = i; }
  const int w = fr->w * CT_SPRHD_SCALE, h = fr->h * CT_SPRHD_SCALE; const size_t need = (size_t)w * h * 4;
  if (k[at].cap < need) { free(k[at].px); k[at].px = (uint8_t*)malloc(need); k[at].cap = k[at].px ? need : 0; k[at].src = NULL; if (!k[at].px) return fr; }
  for (int y = 0; y < h; y++) { const uint8_t *s = fr->rgba + (size_t)y * fr->stride * 4, *a = fr->arm + (size_t)y * fr->stride * 4; uint8_t* o = k[at].px + (size_t)y * w * 4;
    memcpy(o, s, (size_t)w * 4);
    for (int x = 0; x < w; x++, o += 4, a += 4) { if (!(a[0] | a[1] | a[2])) continue;
      for (int j = 0; j < 3; j++) { int v = o[j] * 255; for (int i = 0; i < 3; i++) v += a[i] * (c[i * 3 + j] - fr->armC[i * 3 + j]);
        v = v < 0 ? 0 : (v + 127) / 255; o[j] = (uint8_t)(v > 255 ? 255 : v); } } }
  k[at].src = fr->rgba; memcpy(k[at].c, c, 9); k[at].used = now;
  k[at].fr = *fr; k[at].fr.rgba = k[at].px; k[at].fr.stride = w; k[at].fr.arm = NULL;
  return &k[at].fr;
}
// The three colours the game gives this party member's weapon. While a flash or a shade is over the whole palette they are
// the last ones seen without it: the art takes that tint as a whole (CtSprHdObj.gain).
static const uint8_t* armOf(const CtMotFrame* m, int i, const Orig* o) {
  static uint8_t seen[8][9]; static uint8_t ok[8];
  const int s = m->sprId[i]; const uint16_t* p = m->sprPal[i]; if (s < 0 || s >= 8) return NULL;
  if (p[0]) { int same = 1, any = 0; uint8_t c[48];
    for (int j = 1; j < 16; j++) for (int e = 0; e < 3; e++) { const int v = p[j] >> e * 5 & 31; c[j * 3 + e] = (uint8_t)(v << 3 | v >> 2); }
    for (int j = 3; j < 39; j++) { const int d = c[j] - o->pal[j]; same &= d < 9 && d > -9; }
    for (int j = 39; j < 48; j++) any |= c[j];
    if (same && any) { memcpy(seen[s], c + 39, 9); ok[s] = 1; } }
  return ok[s] ? seen[s] : NULL;
}

// A big character's new pose reaches the screen in pieces over a few frames (Gato's arms): most of it is the frame's, the rest
// still the pose before. Whoever stood in its art keeps it meanwhile -- a moment, never for good.
static int halfWay(const CtMotFrame* m, int i, long hit, long miss) {
  const int key = m->sprKey[i]; if (key < 0 || key >= 128) return 0;
  return g_shown[key].id == m->sprId[i] && m->tick - g_shown[key].tick <= 30 && miss * 3 <= hit;
}

// A jump on the field puts the loose shadow some lines under the frame's own place for it (Frog's): what is off the frame is
// then one small patch of a single colour, and as much of the frame is missing.
static int looseShadow(const Orig* o, long hit, long miss, int flat) { return flat && miss <= 64 && miss * 4 <= hit && hit + miss <= o->n; }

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
    q->fr = stepOf(fr, m, i); if (q->fr->arm) { const uint8_t* c = armOf(m, i, o); if (c) q->fr = CtSprHdArm(q->fr, c); } q->tag = i; q->last = -1; q->x = m->sprX[i] - m->camX + m->hdX; q->y = m->sprY[i] - m->camY - (m->sprKey[i] >= 0x30000);   // (a fight's cells stand at the foot itself, a line up)
    uint8_t mine[CT_MOT_MAXSPR] = {0};
    for (int j = i; j < m->nspr; j++) if (m->sprKey[j] == m->sprKey[i] && m->sprId[j] == m->sprId[i] && m->sprFr[j] == m->sprFr[i]) mine[j] = 1;
    // the pixels the game put down, against the original frame at the anchor (one line below the OAM's Y: field.c spritePixels)
    const int bw = o->box[2] - o->box[0] + 1, bh = o->box[3] - o->box[1] + 1;
    const int x0 = q->x - CT_SPR_OX + o->box[0], y0 = q->y - CT_SPR_OY + 1 + o->box[1];
    int mflat = 1; uint8_t mc[3] = {0};
    long nflat = 0, hit = 0, miss = 0, a[3] = {0}, b[3] = {0};
    for (int k = 0; k < m->nspx; k++) {
      const int t = (m->spx[k].own & 0x7F) - CT_MOT_SPR;
      if (t < 0 || t >= CT_MOT_MAXSPR || !mine[t]) continue;
      const int x = m->spx[k].x - x0, y = m->spx[k].y - y0;
      const int v = (unsigned)x < (unsigned)bw && (unsigned)y < (unsigned)bh ? o->idx[y * bw + x] : 0;
      if (v) hit++; else { const uint8_t c[3] = { m->spx[k].r, m->spx[k].g, m->spx[k].b };
        if (!miss++) memcpy(mc, c, 3); mflat &= !memcmp(mc, c, 3); }
      if (!m->spx[k].hole && nflat >= 0) {               // (one colour for all of it, or not)
        const uint8_t c[3] = { m->spx[k].r, m->spx[k].g, m->spx[k].b };
        if (!nflat) memcpy(q->flatC, c, 3);
        nflat = memcmp(q->flatC, c, 3) ? -1 : nflat + 1;
      }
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
    if (m->sprKey[i] >= 0x30000 ? q->last < 0 : (hit < 12 || miss * 20 > hit) && !looseShadow(o, hit, miss, mflat) && !halfWay(m, i, hit, miss)) continue;           // another picture than the frame's: the game's own pixels stay
    if (m->sprKey[i] >= 0 && m->sprKey[i] < 128 && miss * 20 <= hit) { g_shown[m->sprKey[i]].id = m->sprId[i]; g_shown[m->sprKey[i]].tick = m->tick; }
    q->flat = nflat > 64;
    for (int c = 0; c < 3; c++) { long g = b[c] ? (a[c] * 256 + b[c] / 2) / b[c] : 256; q->gain[c] = g > 248 && g < 264 ? 256 : g > 1024 ? 1024 : (int)g; }
    { const int* z = CtCenHdLight(m->scene); q->sat = z ? z[0] : 256; for (int c = 0; z && c < 3; c++) q->gain[c] = q->gain[c] * z[c + 1] >> 8; }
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
