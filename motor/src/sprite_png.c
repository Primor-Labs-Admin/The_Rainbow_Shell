// sprite_png.c -- see sprite_png.h. Portable C (no zlib: a small inflate below), no directory listing (names come
// from indice.txt / novos.txt), so it builds the same on Linux, Windows and macOS.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "sprite_png.h"
#ifdef CT_ARTE_COMPACTA
#include "src/webp/decode.h"   // (motor/webp: libwebp, só o decodificador)
#endif
#if !defined(_WIN32) || defined(CT_WIN_POSIX)
#include "ct_te_state_store.h"
#endif

// ---- inflate (RFC 1950/1951), enough for PNG -------------------------------------------------------------------
typedef struct { const uint8_t* s; size_t n, p; uint32_t bit, nb; uint8_t* o; size_t on, oc, limit; int err; } Inf;
static int ibit(Inf* z, int k) {
  while (z->nb < (uint32_t)k) { if (z->p >= z->n) { z->err = 1; return 0; } z->bit |= (uint32_t)z->s[z->p++] << z->nb; z->nb += 8; }
  int v = (int)(z->bit & ((1u << k) - 1)); z->bit >>= k; z->nb -= (uint32_t)k; return v;
}
static void iput(Inf* z, uint8_t c) {
  if (z->err || z->on >= z->limit) { z->err = 1; return; }
  if (z->on == z->oc) { z->oc = z->oc ? z->oc * 2 : 65536; uint8_t* t = (uint8_t*)realloc(z->o, z->oc); if (!t) { z->err = 1; return; } z->o = t; }
  z->o[z->on++] = c;
}
typedef struct { uint16_t cnt[16], sym[288]; } Huf;
static int hbuild(Huf* h, const uint8_t* len, int n) {
  uint16_t offs[16]; memset(h->cnt, 0, sizeof h->cnt);
  if (n < 1 || n > 288) return 0;
  for (int i = 0; i < n; i++) { if (len[i] > 15) return 0; h->cnt[len[i]]++; }
  int left = 1;
  for (int i = 1; i <= 15; i++) { left = 2 * left - h->cnt[i]; if (left < 0) return 0; }
  h->cnt[0] = 0; offs[1] = 0;
  for (int i = 1; i < 15; i++) offs[i + 1] = (uint16_t)(offs[i] + h->cnt[i]);
  for (int i = 0; i < n; i++) if (len[i]) h->sym[offs[len[i]]++] = (uint16_t)i;
  return 1;
}
static int hdec(Inf* z, const Huf* h) {
  int code = 0, first = 0, index = 0;
  for (int l = 1; l < 16; l++) {
    code |= ibit(z, 1); int c = h->cnt[l];
    if (code >= first && code - first < c && index + code - first < 288) return h->sym[index + (code - first)];
    index += c; first += c; first <<= 1; code <<= 1;
    if (z->err) return -1;
  }
  z->err = 1; return -1;
}
static const uint16_t LB[29] = {3,4,5,6,7,8,9,10,11,13,15,17,19,23,27,31,35,43,51,59,67,83,99,115,131,163,195,227,258};
static const uint8_t LX[29] = {0,0,0,0,0,0,0,0,1,1,1,1,2,2,2,2,3,3,3,3,4,4,4,4,5,5,5,5,0};
static const uint16_t DB[30] = {1,2,3,4,5,7,9,13,17,25,33,49,65,97,129,193,257,385,513,769,1025,1537,2049,3073,4097,6145,8193,12289,16385,24577};
static const uint8_t DX[30] = {0,0,0,0,1,1,2,2,3,3,4,4,5,5,6,6,7,7,8,8,9,9,10,10,11,11,12,12,13,13};
static void iblock(Inf* z, const Huf* lt, const Huf* dt) {
  for (;;) {
    int s = hdec(z, lt); if (z->err || s < 0) { z->err = 1; return; }
    if (s < 256) { iput(z, (uint8_t)s); continue; }
    if (s == 256) return;
    s -= 257; if (s >= 29) { z->err = 1; return; }
    int len = LB[s] + ibit(z, LX[s]);
    int d = hdec(z, dt); if (d < 0 || d >= 30) { z->err = 1; return; }
    size_t dist = (size_t)DB[d] + (size_t)ibit(z, DX[d]);
    if (dist > z->on) { z->err = 1; return; }
    for (int k = 0; k < len && !z->err; k++) iput(z, z->o[z->on - dist]);
  }
}
static uint8_t* inflate_zlib(const uint8_t* s, size_t n, size_t* outLen, size_t limit) {
  Inf z; memset(&z, 0, sizeof z); z.s = s; z.n = n; z.limit = limit;
  if (n < 2 || (s[0] & 0x0F) != 8 || ((s[0] << 8) | s[1]) % 31) return NULL;
  z.p = 2;
  int last = 0;
  while (!last && !z.err) {
    last = ibit(&z, 1); int type = ibit(&z, 2);
    if (type == 0) {
      z.bit = 0; z.nb = 0;
      if (z.p + 4 > z.n) { z.err = 1; break; }
      unsigned len = s[z.p] | (s[z.p + 1] << 8); z.p += 4;
      if (z.p + len > z.n) { z.err = 1; break; }
      for (unsigned k = 0; k < len; k++) iput(&z, s[z.p + k]);
      z.p += len;
    } else if (type == 1) {
      uint8_t l[288]; Huf lt, dt;
      for (int i = 0; i < 288; i++) l[i] = i < 144 ? 8 : i < 256 ? 9 : i < 280 ? 7 : 8;
      hbuild(&lt, l, 288); for (int i = 0; i < 30; i++) l[i] = 5; hbuild(&dt, l, 30);
      iblock(&z, &lt, &dt);
    } else if (type == 2) {
      static const uint8_t ORD[19] = {16,17,18,0,8,7,9,6,10,5,11,4,12,3,13,2,14,1,15};
      int hl = ibit(&z, 5) + 257, hd = ibit(&z, 5) + 1, hc = ibit(&z, 4) + 4;
      uint8_t cl[19] = {0}, l[320] = {0}; Huf ct, lt, dt;
      for (int i = 0; i < hc; i++) cl[ORD[i]] = (uint8_t)ibit(&z, 3);
      if (hl > 286 || hd > 32 || !hbuild(&ct, cl, 19)) { z.err = 1; break; }
      for (int i = 0; i < hl + hd && !z.err;) {
        int sy = hdec(&z, &ct), rep = 0; uint8_t v = 0;
        if (sy < 0) { z.err = 1; break; }
        if (sy < 16) { l[i++] = (uint8_t)sy; continue; }
        if (sy == 16) { if (!i) { z.err = 1; break; } v = l[i - 1]; rep = 3 + ibit(&z, 2); }
        else if (sy == 17) rep = 3 + ibit(&z, 3); else rep = 11 + ibit(&z, 7);
        if (i + rep > hl + hd) { z.err = 1; break; }
        while (rep--) l[i++] = v;
      }
      if (z.err) break;
      if (!hbuild(&lt, l, hl) || !hbuild(&dt, l + hl, hd)) { z.err = 1; break; }
      iblock(&z, &lt, &dt);
    } else z.err = 1;
  }
  if (z.err) { free(z.o); return NULL; }
  *outLen = z.on; return z.o;
}

// ---- PNG (indexed only) --------------------------------------------------------------------------------------------
static uint32_t be32(const uint8_t* d) { return (uint32_t)d[0] << 24 | (uint32_t)d[1] << 16 | (uint32_t)d[2] << 8 | d[3]; }
static uint8_t* slurp(const char* path, size_t* n) {
  FILE* f = fopen(path, "rb"); if (!f) return NULL;
  fseek(f, 0, SEEK_END); long l = ftell(f); rewind(f);
  uint8_t* d = l > 0 && l <= 134217728 ? (uint8_t*)malloc((size_t)l) : NULL;
  if (!d || fread(d, 1, (size_t)l, f) != (size_t)l) { fclose(f); free(d); return NULL; }
  fclose(f); *n = (size_t)l; return d;
}
int CtPngReadIndexed(const char* path, int* W, int* H, uint8_t** outIdx, uint8_t pal[768], int* npal) {
  size_t n = 0; uint8_t* d = slurp(path, &n);
  if (!d) return 0;
  static const uint8_t SIG[8] = {0x89, 'P', 'N', 'G', 13, 10, 26, 10};
  int ok = 0, w = 0, h = 0, depth = 0, ctype = -1, inter = 0; size_t p = 8, idn = 0, idc = 0; uint8_t* id = NULL;
  *npal = 0;
  if (n < 8 || memcmp(d, SIG, 8)) goto out;
  while (p + 12 <= n) {
    uint32_t ln = be32(d + p); const uint8_t* t = d + p + 4; const uint8_t* c = d + p + 8;
    if (ln > n - p - 12) goto out;
    if (!memcmp(t, "IHDR", 4) && ln >= 13) { w = (int)be32(c); h = (int)be32(c + 4); depth = c[8]; ctype = c[9]; inter = c[12]; }
    else if (!memcmp(t, "PLTE", 4)) { *npal = (int)(ln / 3 > 256 ? 256 : ln / 3); memcpy(pal, c, (size_t)*npal * 3); }
    else if (!memcmp(t, "IDAT", 4)) {
      if (idn + ln > idc) { idc = (idn + ln) * 2; uint8_t* q = (uint8_t*)realloc(id, idc); if (!q) goto out; id = q; }
      memcpy(id + idn, c, ln); idn += ln;
    } else if (!memcmp(t, "IEND", 4)) break;
    p += 12 + ln;
  }
  if (ctype != 3 || inter || (depth != 1 && depth != 2 && depth != 4 && depth != 8) || w <= 0 || h <= 0 || w > 4096 || h > 16384 || (size_t)w * (size_t)h > 8388608 || *npal == 0 || !id) goto out;
  {
    size_t bpl = ((size_t)w * (size_t)depth + 7) / 8;
    size_t rl = 0; uint8_t* raw = inflate_zlib(id, idn, &rl, (bpl + 1) * (size_t)h);
    if (!raw || rl != (bpl + 1) * (size_t)h) { free(raw); goto out; }
    uint8_t* px = (uint8_t*)malloc((size_t)w * (size_t)h);
    uint8_t* prev = (uint8_t*)calloc(bpl, 1);
    if (!px || !prev) { free(px); free(prev); free(raw); goto out; }
    for (int y = 0; y < h; y++) {
      uint8_t f = raw[(size_t)y * (bpl + 1)]; uint8_t* L = raw + (size_t)y * (bpl + 1) + 1;
      if (f > 4) { free(px); free(prev); free(raw); goto out; }
      for (size_t i = 0; i < bpl; i++) {
        int a = i ? L[i - 1] : 0, b = prev[i], cc = i ? prev[i - 1] : 0, v = L[i];
        if (f == 1) v += a; else if (f == 2) v += b; else if (f == 3) v += (a + b) >> 1;
        else if (f == 4) { int pp = a + b - cc, pa = abs(pp - a), pb = abs(pp - b), pc = abs(pp - cc); v += (pa <= pb && pa <= pc) ? a : pb <= pc ? b : cc; }
        L[i] = (uint8_t)v;
      }
      for (int x = 0; x < w; x++) { size_t bit = (size_t)x * (size_t)depth;
        px[(size_t)y * (size_t)w + (size_t)x] = (uint8_t)((L[bit >> 3] >> (8 - depth - (int)(bit & 7))) & ((1 << depth) - 1)); }
      memcpy(prev, L, bpl);
    }
    free(prev); free(raw);
    *W = w; *H = h; *outIdx = px; ok = 1;
  }
out:
  free(id); free(d); return ok;
}

// The Rainbow Shell: a mod's art may come as WebP. The text files keep saying X.png; without an X.png, X.webp is read.
static int irmao(const char* path, char* o, size_t cap) {
  const size_t n = strlen(path); if (n < 5 || n + 2 > cap || strcmp(path + n - 4, ".png")) return 0;
  memcpy(o, path, n - 4); strcpy(o + n - 4, ".webp"); return 1;
}
int CtArteTem(const char* path) {
  char p[4200]; FILE* f = fopen(path, "rb");
#ifdef CT_ARTE_COMPACTA
  if (!f && irmao(path, p, sizeof p)) f = fopen(p, "rb");
#else
  (void)p; (void)irmao;
#endif
  if (!f) return 0;
  fclose(f); return 1;
}
#ifdef CT_ARTE_COMPACTA
static int webpRgba(const uint8_t* d, size_t n, int* W, int* H, uint8_t** out) {
  int w = 0, h = 0;
  if (!WebPGetInfo(d, n, &w, &h) || w <= 0 || h <= 0 || w > 8192 || h > 16384 || (size_t)w * (size_t)h > 67108864) return 0;
  const size_t len = (size_t)w * 4 * (size_t)h; uint8_t* px = (uint8_t*)malloc(len); if (!px) return 0;
  if (!WebPDecodeRGBAInto(d, n, px, len, w * 4)) { free(px); return 0; }
  *W = w; *H = h; *out = px; return 1;
}
#endif

int CtPngReadRgba(const char* path, int* W, int* H, uint8_t** out) {
  size_t n = 0; uint8_t* d = slurp(path, &n);
#ifdef CT_ARTE_COMPACTA
  char alt[4200]; if (!d && irmao(path, alt, sizeof alt)) d = slurp(alt, &n);
  if (d && n > 12 && !memcmp(d, "RIFF", 4) && !memcmp(d + 8, "WEBP", 4)) { const int r = webpRgba(d, n, W, H, out); free(d); return r; }
#endif
  if (!d) return 0;
  static const uint8_t SIG[8] = {0x89, 'P', 'N', 'G', 13, 10, 26, 10};
  int ok = 0, w = 0, h = 0, good = 0; size_t p = 8, idn = 0; uint8_t* id = (uint8_t*)malloc(n); uint8_t* px = NULL;
  if (!id || n < 8 || memcmp(d, SIG, 8)) goto out;
  while (p + 12 <= n) {
    uint32_t ln = be32(d + p); const uint8_t* t = d + p + 4; const uint8_t* c = d + p + 8;
    if (ln > n - p - 12) goto out;
    if (!memcmp(t, "IHDR", 4) && ln >= 13) { w = (int)be32(c); h = (int)be32(c + 4); good = c[8] == 8 && c[9] == 6 && !c[12]; }
    else if (!memcmp(t, "IDAT", 4)) { memcpy(id + idn, c, ln); idn += ln; }
    else if (!memcmp(t, "IEND", 4)) break;
    p += 12 + ln;
  }
  if (!good || w <= 0 || h <= 0 || w > 8192 || h > 16384 || (size_t)w * (size_t)h > 67108864) goto out;
  {
    const size_t bpl = (size_t)w * 4; size_t rl = 0;
    uint8_t* raw = inflate_zlib(id, idn, &rl, (bpl + 1) * (size_t)h);
    px = (uint8_t*)malloc(bpl * (size_t)h);
    if (!raw || !px || rl != (bpl + 1) * (size_t)h) { free(raw); goto out; }
    for (int y = 0; y < h; y++) {
      const uint8_t* s = raw + (size_t)y * (bpl + 1); const int f = *s++;
      uint8_t* L = px + (size_t)y * bpl; const uint8_t* up = y ? L - bpl : NULL;
      if (f > 4) { free(raw); goto out; }
      for (size_t i = 0; i < bpl; i++) {
        int a = i >= 4 ? L[i - 4] : 0, b = up ? up[i] : 0, cc = up && i >= 4 ? up[i - 4] : 0, v = s[i];
        if (f == 1) v += a; else if (f == 2) v += b; else if (f == 3) v += (a + b) >> 1;
        else if (f == 4) { int pp = a + b - cc, pa = abs(pp - a), pb = abs(pp - b), pc = abs(pp - cc); v += (pa <= pb && pa <= pc) ? a : pb <= pc ? b : cc; }
        L[i] = (uint8_t)v;
      }
    }
    free(raw); *W = w; *H = h; *out = px; px = NULL; ok = 1;
  }
out:
  free(px); free(id); free(d); return ok;
}

// ---- the overlay ---------------------------------------------------------------------------------------------------
static uint32_t rd32(const uint8_t* d) { return (uint32_t)d[0] | (uint32_t)d[1] << 8 | (uint32_t)d[2] << 16 | (uint32_t)d[3] << 24; }
static void wr32(uint8_t* d, uint32_t v) { d[0] = (uint8_t)v; d[1] = (uint8_t)(v >> 8); d[2] = (uint8_t)(v >> 16); d[3] = (uint8_t)(v >> 24); }

typedef struct { uint32_t type, id; uint8_t* data; uint32_t len; int isNew; } Mod;   // a rewritten / added entry
typedef struct { char name[64]; char src; uint32_t srcId, pos, ntiles, pal; int palOwner; int nspr; uint32_t* spr; uint32_t* sprPal; } Sheet;
static Mod* g_mod; static int g_nmod, g_cmod;
static char g_newName[64][48]; static int g_newCount;

static Mod* modGet(const CtAssets* a, uint32_t type, uint32_t id) {
  for (int i = 0; i < g_nmod; i++) if (g_mod[i].type == type && g_mod[i].id == id) return &g_mod[i];
  uint32_t ln = 0; const uint8_t* b = CtAssetGet(a, type, id, &ln);
  if (!b) return NULL;
  if (g_nmod == g_cmod) return NULL;               // the array never moves (callers hold its pointers)
  uint8_t* copy=(uint8_t*)malloc(ln?ln:1); if (!copy) return NULL;
  Mod* m = &g_mod[g_nmod++]; m->type = type; m->id = id; m->len = ln; m->isNew = 0;
  m->data = copy; memcpy(m->data, b, ln);
  return m;
}
static Mod* modNew(uint32_t type, uint32_t id, const uint8_t* data, uint32_t len) {
  if (g_nmod == g_cmod) return NULL;
  uint8_t* copy=(uint8_t*)malloc(len?len:1); if (!copy) return NULL;
  Mod* m = &g_mod[g_nmod++]; m->type = type; m->id = id; m->len = len; m->isNew = 1;
  m->data = copy; memcpy(m->data, data, len); return m;
}
// The type-37 table that covers ROM offset `off`: its id, or (uint32_t)-1.
static uint32_t tableOf(const CtAssets* a, uint32_t off) {
  for (uint32_t k = 0; k < a->count; k++) {
    const uint8_t* e = a->data + 12 + (size_t)k * 16;
    if (rd32(e) == CT_ASSET_TABLE && rd32(e + 4) <= off && off - rd32(e + 4) < rd32(e + 12)) return rd32(e + 4);
  }
  return (uint32_t)-1;
}
static void enc4(const uint8_t* t, uint8_t* c) {
  memset(c, 0, 32);
  for (int y = 0; y < 8; y++) for (int x = 0; x < 8; x++) { int v = t[y * 8 + x], s = 7 - x;
    c[2 * y] |= (uint8_t)((v & 1) << s); c[2 * y + 1] |= (uint8_t)(((v >> 1) & 1) << s);
    c[16 + 2 * y] |= (uint8_t)(((v >> 2) & 1) << s); c[17 + 2 * y] |= (uint8_t)(((v >> 3) & 1) << s); }
}
static uint16_t rgb2bgr(const uint8_t* c) { return (uint16_t)((c[0] >> 3) | (c[1] >> 3) << 5 | (c[2] >> 3) << 10); }
static void bgr2rgb(uint16_t w, uint8_t* o) { int r = w & 31, g = (w >> 5) & 31, b = (w >> 10) & 31;
  o[0] = (uint8_t)((r << 3) | (r >> 2)); o[1] = (uint8_t)((g << 3) | (g >> 2)); o[2] = (uint8_t)((b << 3) | (b >> 2)); }

// One palette record (12 BGR555 colours at ROM `pal`) from PNG colours 1..12: the table and every sprite that uses it.
static void applyPalette(const CtAssets* a, const Sheet* sh, int nsh, uint32_t pal, const uint8_t* rgb) {
  uint32_t tb = tableOf(a, pal);
  Mod* t = tb != (uint32_t)-1 ? modGet(a, CT_ASSET_TABLE, tb) : NULL;
  for (int c = 0; c < 12; c++) {
    uint16_t w = rgb2bgr(rgb + (c + 1) * 3);
    if (t && pal - tb + 2 * (uint32_t)c + 1 < t->len) { t->data[pal - tb + 2 * c] = (uint8_t)w; t->data[pal - tb + 2 * c + 1] = (uint8_t)(w >> 8); }
  }
  for (int s = 0; s < nsh; s++)
    for (int k = 0; k < sh[s].nspr; k++) {
      if (sh[s].sprPal[k] != pal) continue;
      Mod* m = modGet(a, CT_ASSET_SPRITE, sh[s].spr[k]);
      if (!m || m->len < 52) continue;
      for (int c = 0; c < 12; c++) bgr2rgb(rgb2bgr(rgb + (c + 1) * 3), m->data + 4 + (c + 1) * 3);
    }
}

// Lay a sheet image over its entries. diff: index >= 16 keeps the pixel, and the palette is left alone.
// Returns 1 if applied, 0 if refused (logged).
static int applySheet(const CtAssets* a, const Sheet* sh, int nsh, const Sheet* s, const char* path, int diff) {
  int w, h, np; uint8_t* px = NULL; uint8_t pal[768];
  if (!CtPngReadIndexed(path, &w, &h, &px, pal, &np)) { fprintf(stderr, "sprites: RECUSADO %s (não é PNG indexado legível)\n", path); return 0; }
  if (w != 128 || h != (int)((s->ntiles + 15) / 16) * 8) {
    fprintf(stderr, "sprites: RECUSADO %s (%dx%d; a folha %s tem 128x%u)\n", path, w, h, s->name, ((s->ntiles + 15) / 16) * 8);
    free(px); return 0;
  }
  for (int i = 0; !diff && i < w * h; i++) if (px[i] > 15) { fprintf(stderr, "sprites: RECUSADO %s (cor %d > 15)\n", path, px[i]); free(px); return 0; }
  Mod* src = modGet(a, s->src == 'L' ? CT_ASSET_LZ : CT_ASSET_TABLE, s->srcId);
  if (!src || (uint64_t)s->pos + (uint64_t)s->ntiles * 32 > src->len) { fprintf(stderr, "sprites: RECUSADO %s (a fonte da folha não está no contêiner)\n", path); free(px); return 0; }
  uint8_t tile[64], c4[32];
  for (uint32_t k = 0; k < s->ntiles; k++) {
    int bx = (int)(k % 16) * 8, by = (int)(k / 16) * 8, any = 0;
    uint8_t* cur = src->data + s->pos + k * 32;             // start from what is there (diff keeps the rest)
    for (int y = 0; y < 8; y++) for (int x = 0; x < 8; x++) { int sft = 7 - x;
      tile[y * 8 + x] = (uint8_t)(((cur[2 * y] >> sft) & 1) | ((cur[2 * y + 1] >> sft) & 1) << 1 | ((cur[16 + 2 * y] >> sft) & 1) << 2 | ((cur[17 + 2 * y] >> sft) & 1) << 3); }
    for (int y = 0; y < 8; y++) for (int x = 0; x < 8; x++) {
      uint8_t v = px[(size_t)(by + y) * (size_t)w + (size_t)(bx + x)];
      if (diff && v >= 16) continue;
      tile[y * 8 + x] = v; any = 1;
    }
    if (!any) continue;
    enc4(tile, c4); memcpy(cur, c4, 32);
    for (int q = 0; q < s->nspr; q++) {
      Mod* m = modGet(a, CT_ASSET_SPRITE, s->spr[q]);
      if (!m || m->len < 52) continue;
      uint32_t nt = m->data[2] | (uint32_t)m->data[3] << 8;
      if (k < nt && 52 + (k + 1) * 64 <= m->len) memcpy(m->data + 52 + k * 64, tile, 64);
    }
  }
  if (!diff && s->palOwner && np >= 13) applyPalette(a, sh, nsh, s->pal, pal);
  free(px); return 1;
}

// A new sprite: an indexed PNG up to 32x32 -> a class-0 blob (4 units of 16x16, 16 tiles, 1 frame) + a 1-frame anim.
static int addNew(const char* name, const char* path) {
  int w, h, np; uint8_t* px = NULL; uint8_t pal[768];
  if (g_newCount >= 64) return 0;
  if (!CtPngReadIndexed(path, &w, &h, &px, pal, &np) || w > 32 || h > 32) {
    fprintf(stderr, "sprites: RECUSADO sprite novo %s (PNG indexado até 32x32)\n", path); free(px); return 0; }
  uint32_t id = 0x10000u + (uint32_t)g_newCount;
  uint8_t blob[4 + 48 + 16 * 64 + 40]; memset(blob, 0, sizeof blob);
  blob[0] = 0; blob[1] = 1; blob[2] = 16; blob[3] = 0;
  for (int c = 1; c < 16 && c < np; c++) bgr2rgb(rgb2bgr(pal + c * 3), blob + 4 + c * 3);
  for (int t = 0; t < 16; t++)
    for (int y = 0; y < 8; y++) for (int x = 0; x < 8; x++) {
      int ix = (t % 4) * 8 + x, iy = (t / 4) * 8 + y;
      uint8_t v = (ix < w && iy < h) ? px[iy * w + ix] : 0;
      blob[52 + t * 64 + y * 8 + x] = v > 15 ? 0 : v;
    }
  uint8_t* fr = blob + 52 + 16 * 64;
  for (int u = 0; u < 4; u++) {                        // unit u covers 16x16 at ((u&1)*16, (u>>1)*16); chips TL TR BL BR
    int gx = (u & 1) * 2, gy = (u >> 1) * 2;
    int chip[4] = { gy * 4 + gx, gy * 4 + gx + 1, (gy + 1) * 4 + gx, (gy + 1) * 4 + gx + 1 };
    for (int k = 0; k < 4; k++) { fr[(u * 4 + k) * 2] = (uint8_t)chip[k]; fr[(u * 4 + k) * 2 + 1] = 0; }
    fr[32 + u * 2] = (uint8_t)(int8_t)((u & 1) * 16 - 16);          // anchor: bottom centre of the 32x32 box
    fr[32 + u * 2 + 1] = (uint8_t)(int8_t)((u >> 1) * 16 - 32);
  }
  static const uint8_t ANIM[1 + 1 + 5] = { 1, 1, 0, 0, 0, 0, 1 };
  int start=g_nmod;
  if (!modNew(CT_ASSET_SPRITE,id,blob,sizeof blob) || !modNew(CT_ASSET_SPRITEANIM,id,ANIM,sizeof ANIM)) {
    while (g_nmod>start) free(g_mod[--g_nmod].data);
    free(px); return 0;
  }
  snprintf(g_newName[g_newCount], sizeof g_newName[0], "%s", name);
  g_newCount++;
  free(px); return 1;
}
int CtSpriteNewId(const char* name) {
  for (int i = 0; i < g_newCount; i++) if (!strcmp(g_newName[i], name)) return 0x10000 + i;
  return -1;
}

#if !defined(_WIN32) || defined(CT_WIN_POSIX)
/* The effective CTAS digest already covers sheet pixels. The runtime name
 * registry is separate from CTAS: bind each assigned ID to its actual blobs. */
int CtSpritesRegistryDigest(const CtAssets* a,uint8_t out[32]){
  if(!out)return 0;memset(out,0,32);
  if(!a||!a->data||a->len<12||g_newCount<0||g_newCount>64||
     rd32(a->data+8)!=a->count||rd32(a->data+4)!=a->version||!CtAssetsValidate(a->data,a->len))return 0;
  uint8_t b[12+64*116]={0};memcpy(b,"TRSSPR01",8);CtTeStatePut32(b+8,(uint32_t)g_newCount);
  for(int i=0;i<g_newCount;i++){
    uint8_t* e=b+12+116*(size_t)i;uint32_t id=0x10000u+(uint32_t)i,n=0;
    if(!g_newName[i][0]||CtSpriteNewId(g_newName[i])!=(int)id)return 0;
    CtTeStatePut32(e,id);memcpy(e+4,g_newName[i],strlen(g_newName[i]));
    const uint8_t* p=CtAssetGet(a,CT_ASSET_SPRITE,id,&n);if(!p||!n)return 0;CtTeSha256(p,n,e+52);
    p=CtAssetGet(a,CT_ASSET_SPRITEANIM,id,&n);if(!p||!n)return 0;CtTeSha256(p,n,e+84);
  }
  CtTeSha256(b,12+116*(size_t)g_newCount,out);return 1;
}
#endif

static uint32_t crc32buf(const uint8_t* d, size_t n) {
  static uint32_t T[256]; static int init;
  if (!init) { for (uint32_t i = 0; i < 256; i++) { uint32_t c = i; for (int k = 0; k < 8; k++) c = c & 1 ? 0xEDB88320u ^ (c >> 1) : c >> 1; T[i] = c; } init = 1; }
  uint32_t c = 0xFFFFFFFFu; for (size_t i = 0; i < n; i++) c = T[(c ^ d[i]) & 0xFF] ^ (c >> 8); return c ^ 0xFFFFFFFFu;
}
/* Never use a silently truncated resource path (it may name a different file). */
static int joinPath(char* o, size_t n, const char* a, const char* b) {
  size_t l=strlen(a), r=strlen(b), sep=!(l && (a[l-1]=='/' || a[l-1]=='\\'));
  if(l>=n || sep>=n-l || r>=n-l-sep){if(n)o[0]=0;return 0;}
  memcpy(o,a,l);if(sep)o[l++]='/';memcpy(o+l,b,r+1);return 1;
}
static int fileExists(const char* p) { FILE* f = fopen(p, "rb"); if (f) fclose(f); return f != NULL; }

int CtSpritesOverlay(CtAssets* a, const char* datPath) {
  const char* off = getenv("CT_SPRITES");
  const char* selectedMods = getenv("CT_SPRITES_MODS");
  int strict = off && !strcmp(off,"selected");
  g_newCount=0;
  if (strict && (!selectedMods || !*selectedMods)) return -1;
  if(selectedMods&&strlen(selectedMods)>=4096)return strict?-1:0;
  if (off && !strcmp(off, "0")) return 0;
  // No implicit overlay from extracted/edited folders on a neutral launch.
  if (!(off && !strcmp(off, "1")) && !(selectedMods && *selectedMods)) return 0;
  char base[1024], dir[1024], p[1200];
  const char* env = getenv("CT_SPRITES_DIR");
  if (env && *env) {if(strlen(env)>=sizeof base)return strict?-1:0;strcpy(base,env);}
  else {
    if(!datPath || strlen(datPath)>=sizeof dir)return strict?-1:0;
    strcpy(dir,datPath);
    char* sl = strrchr(dir, '/'); char* bs = strrchr(dir, '\\'); if (bs > sl) sl = bs;
    if (sl) *sl = 0; else snprintf(dir, sizeof dir, ".");
    if(!joinPath(base,sizeof base,dir,"sprites"))return strict?-1:0;
  }
  if(!joinPath(p,sizeof p,base,"indice.txt"))return strict?-1:0;
  FILE* f = fopen(p, "r");
  const char* mods = getenv("CT_SPRITES_MODS");
  if (!f) {
    if (mods && *mods) fprintf(stderr, "sprites: CT_SPRITES_MODS pedido mas falta %s (extraia os sprites primeiro)\n", p);
    return strict?-1:0;
  }
  // header: CTSPR 1 <sha256> <bytes> <crc32>: the index belongs to THIS container
  char line[8192]; unsigned ver = 0; char sha[80] = {0}; unsigned long nb = 0, crc = 0;
  if (!fgets(line, sizeof line, f) || sscanf(line, "CTSPR %u %79s %lu %lx", &ver, sha, &nb, &crc) != 4 || ver != 1) {
    fprintf(stderr, "sprites: %s sem cabeçalho CTSPR 1: camada desligada\n", p); fclose(f); return strict?-1:0; }
  if (nb != (unsigned long)a->len || crc != (unsigned long)crc32buf(a->data, (size_t)a->len)) {
    fprintf(stderr, "sprites: %s é de outro ct_assets.dat (extraia de novo): camada desligada\n", p); fclose(f); return strict?-1:0; }
  Sheet* sh = NULL; int nsh = 0, csh = 0, failed=0;
  while (fgets(line, sizeof line, f)) {
    Sheet s; memset(&s, 0, sizeof s); int used = 0;
    if (sscanf(line, "folha %63s %c %u %u %u %u %d %d%n", s.name, &s.src, &s.srcId, &s.pos, &s.ntiles, &s.pal, &s.palOwner, &s.nspr, &used) != 8) continue;
    if (s.nspr < 0 || s.nspr > 4096 || !s.ntiles || s.ntiles > 32768 ||
        strspn(s.name, "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_-") != strlen(s.name)) continue;
    s.spr = (uint32_t*)calloc((size_t)s.nspr + 1, 4); s.sprPal = (uint32_t*)calloc((size_t)s.nspr + 1, 4);
    if (!s.spr || !s.sprPal || nsh>=4096) {free(s.spr);free(s.sprPal);failed=1;break;}
    const char* q = line + used;
    for (int k = 0; k < s.nspr; k++) { int u2 = 0; if (sscanf(q, " %u/%u%n", &s.spr[k], &s.sprPal[k], &u2) != 2) { s.nspr = k; break; } q += u2; }
    if (nsh == csh) {
      int cap=csh?csh*2:256; Sheet* grown=(Sheet*)realloc(sh,sizeof(Sheet)*(size_t)cap);
      if (!grown) {free(s.spr);free(s.sprPal);failed=1;break;}
      sh=grown;csh=cap;
    }
    sh[nsh++] = s;
  }
  fclose(f);
  g_nmod = 0; g_newCount = 0;
  g_cmod = (int)a->count + 256; g_mod = (Mod*)calloc((size_t)g_cmod, sizeof(Mod));
  if (failed || !g_mod) {free(g_mod);g_mod=NULL;g_cmod=0;for(int i=0;i<nsh;i++){free(sh[i].spr);free(sh[i].sprPal);}free(sh);return strict?-1:0;}
  int nBase = 0, nEd = 0, nMod = 0, nNew = 0, nRef = 0;
  char ed[1024], pd[1024]; snprintf(pd, sizeof pd, "%s", base);
  { char* sl = strrchr(pd, '/'); char* bs = strrchr(pd, '\\'); if (bs > sl) sl = bs; if (sl) *sl = 0; else snprintf(pd, sizeof pd, "."); }
  const char* ee = getenv("CT_SPRITES_EDITADOS");
  int edOk=ee&&*ee ? strlen(ee)<sizeof ed : joinPath(ed,sizeof ed,pd,"sprites_editados");
  if(ee&&*ee&&edOk)strcpy(ed,ee);
  if (off && !strcmp(off, "1")) for (int i = 0; i < nsh; i++) { // legacy development-only layer 1: the extracted sheets
    char rel[128]; snprintf(rel, sizeof rel, "folhas/%s.png", sh[i].name);
    if(!joinPath(p,sizeof p,base,rel)){nRef++;continue;}
    if (fileExists(p)) { if (applySheet(a, sh, nsh, &sh[i], p, 0)) nBase++; else nRef++; }
  }
  if (off && !strcmp(off, "1")) for (int i = 0; i < nsh; i++) { // legacy development-only layer 2: the user's edits
    char rel[128]; snprintf(rel, sizeof rel, "folhas/%s.png", sh[i].name);
    if(!edOk || !joinPath(p,sizeof p,ed,rel)){nRef++;continue;}
    if (fileExists(p)) { if (applySheet(a, sh, nsh, &sh[i], p, 0)) nEd++; else nRef++; }
  }
  if (mods && *mods) {                                           // layer 3: the mods, in the order given
    char list[4096]; strcpy(list,mods);
    for (char* m = strtok(list, ";"); m; m = strtok(NULL, ";")) {
      if (!*m) continue;
      for (int i = 0; i < nsh; i++) {
        char rel[128]; snprintf(rel, sizeof rel, "folhas/%s.png", sh[i].name);
        if(!joinPath(p,sizeof p,m,rel)){nRef++;continue;}
        if (fileExists(p)) { if (applySheet(a, sh, nsh, &sh[i], p, 1)) nMod++; else nRef++; }
      }
      if(!joinPath(p,sizeof p,m,"novos.txt")){nRef++;continue;}
      FILE* nf = fopen(p, "r");
      while (nf && fgets(line, sizeof line, nf)) {
        char nm[48] = {0}; if (sscanf(line, "%47s", nm) != 1 || nm[0] == '#' || strspn(nm, "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_-") != strlen(nm)) continue;
        char rel[128]; snprintf(rel, sizeof rel, "novos/%s.png", nm);
        if(!joinPath(p,sizeof p,m,rel)){nRef++;continue;}
        if (CtSpriteNewId(nm) < 0 && addNew(nm, p)) { nNew++; fprintf(stderr, "sprites: novo \"%s\" = id 0x%X\n", nm, CtSpriteNewId(nm)); }
        else nRef++;
      }
      if (nf) fclose(nf);
    }
  }
  // Rebuild the container: the directory grows by the new entries, old blobs keep their bytes (shifted), every
  // rewritten / new entry is appended and its directory line repointed.
  int nAdd = 0; uint64_t extra = 0; long diffBytes = 0;
  for (int i = 0; i < g_nmod; i++) {
    nAdd += g_mod[i].isNew; extra += g_mod[i].len;
    if (!g_mod[i].isNew) { uint32_t ln = 0; const uint8_t* o = CtAssetGet(a, g_mod[i].type, g_mod[i].id, &ln);
      for (uint32_t k = 0; k < ln && k < g_mod[i].len; k++) diffBytes += o[k] != g_mod[i].data[k]; }
  }
  if (strict && (nRef || (!nMod && !nNew))) failed=1;
  if (g_nmod && !failed) {
    uint32_t cnt = a->count, ncnt = cnt + (uint32_t)nAdd, shift = 16u * (uint32_t)nAdd;
    size_t oldBody = (size_t)a->len - 12 - (size_t)cnt * 16;
    size_t nlen = 12 + (size_t)ncnt * 16 + oldBody + (size_t)extra;
    uint8_t* d = (nlen<=536870912u && ncnt<=100000) ? (uint8_t*)malloc(nlen) : NULL;
    if (!d) { failed=1; goto cleanup; }
    memcpy(d, a->data, 12); wr32(d + 8, ncnt);
    memcpy(d + 12, a->data + 12, (size_t)cnt * 16);
    for (uint32_t k = 0; k < cnt; k++) wr32(d + 12 + k * 16 + 8, rd32(d + 12 + k * 16 + 8) + shift);
    memcpy(d + 12 + (size_t)ncnt * 16, a->data + 12 + (size_t)cnt * 16, oldBody);
    size_t at = 12 + (size_t)ncnt * 16 + oldBody; uint32_t nx = cnt;
    for (int i = 0; i < g_nmod; i++) {
      Mod* m = &g_mod[i]; uint8_t* e = NULL;
      if (m->isNew) e = d + 12 + (size_t)(nx++) * 16;
      else for (uint32_t k = 0; k < cnt && !e; k++) { uint8_t* q = d + 12 + k * 16; if (rd32(q) == m->type && rd32(q + 4) == m->id) e = q; }
      if (!e) continue;
      wr32(e, m->type); wr32(e + 4, m->id); wr32(e + 8, (uint32_t)at); wr32(e + 12, m->len);
      memcpy(d + at, m->data, m->len); at += m->len;
    }
    free((void*)a->data); a->data = d; a->len = (int)nlen; a->count = ncnt;
  }
cleanup:
  fprintf(stderr, "sprites: %d folhas no índice; aplicadas %d extraídas + %d editadas + %d de mods, %d sprites novos, %d recusadas; "
                  "%d entradas reescritas, %ld bytes diferentes do original\n",
          nsh, nBase, nEd, nMod, nNew, nRef, g_nmod, diffBytes);
  for (int i = 0; i < g_nmod; i++) free(g_mod[i].data);
  free(g_mod); g_mod = NULL; g_nmod = g_cmod = 0;
  for (int i = 0; i < nsh; i++) { free(sh[i].spr); free(sh[i].sprPal); }
  free(sh);
  if (failed) {g_newCount=0;return strict?-1:0;}
  return nBase + nEd + nMod + nNew;
}
