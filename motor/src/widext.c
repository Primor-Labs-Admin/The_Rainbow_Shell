// widext.c -- validated CTWD v3 external margin resources (see widext.h).
#include "widext.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define WIDEXT_LOCATIONS 0x200
#define WIDEXT_SET_BYTES (128 * 64)
#define WIDEXT_SHEET_BYTES (256 * 256)
#define WIDEXT_IMAGES 8
#define WIDEXT_MAX_BYTES (128L * 1024L * 1024L)

static int g_loaded;
static CtWideExt g_ext[WIDEXT_LOCATIONS];
static uint8_t* g_file; // published only after the entire file has been validated
static const uint8_t* g_set[256];
typedef struct { char name[64]; int w, h; const uint8_t* rgba; } WidextImage;
static WidextImage g_img[WIDEXT_IMAGES];
static int g_nimg;

typedef struct { const uint8_t* data; size_t len, off; } Reader;
static const uint8_t* take(Reader* r, size_t n) {
  if (n > r->len - r->off) return NULL;
  const uint8_t* p = r->data + r->off;
  r->off += n;
  return p;
}
static unsigned rd16(const uint8_t* p) { return (unsigned)p[0] | (unsigned)p[1] << 8; }
static uint32_t rd32(const uint8_t* p) { return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }
static int tag(const Reader* r, const char* s) {
  return r->len - r->off >= 4 && !memcmp(r->data + r->off, s, 4);
}

static void clear_partial(void) {
  for (int i = 0; i < WIDEXT_LOCATIONS; ++i) {
    free((void*)g_ext[i].planes);
    free((void*)g_ext[i].metaIds);
    free((void*)g_ext[i].metaCorners);
  }
  memset(g_ext, 0, sizeof g_ext);
  memset(g_set, 0, sizeof g_set);
  memset(g_img, 0, sizeof g_img);
  g_nimg = 0;
}

// CTWD v3 (LE): header; sets; sheets; locations; optional SPCL; optional PALS.
// Do not expose a partial parse. Bounds are checked before pointer arithmetic or allocation.
static int parse(Reader* r) {
  const uint8_t* p = take(r, 20);
  if (!p || memcmp(p, "CTWD", 4) || rd32(p + 4) != 3) return 0;
  uint32_t nloc = rd32(p + 8), nset = rd32(p + 12), nsheet = rd32(p + 16);
  if (nloc > WIDEXT_LOCATIONS || nset > 255 || nsheet > 65536u) return 0;
  for (uint32_t i = 0; i < nset; ++i) {
    p = take(r, 1 + WIDEXT_SET_BYTES);
    if (!p || p[0] == 255 || g_set[p[0]]) return 0;
    for (size_t j = 1; j <= WIDEXT_SET_BYTES; ++j)
      if (p[j] > 15) return 0;
    g_set[p[0]] = p + 1;
  }
  if (nsheet > (r->len - r->off) / WIDEXT_SHEET_BYTES) return 0;
  const uint8_t* sheets = take(r, (size_t)nsheet * WIDEXT_SHEET_BYTES);
  for (uint32_t i = 0; i < nloc; ++i) {
    p = take(r, 4);
    if (!p) return 0;
    unsigned loc = rd16(p), w = p[2], h = p[3];
    if (loc >= WIDEXT_LOCATIONS || !w || !h || g_ext[loc].planes) return 0;
    CtWideExt* e = &g_ext[loc];
    size_t n = 5u * w * h;
    p = take(r, 2 * n);
    if (!p) return 0;
    uint16_t* planes = malloc(n * sizeof *planes);
    if (!planes) return 0;
    e->planes = planes;
    e->w = (int)w; e->h = (int)h;
    for (size_t k = 0; k < n; ++k) {
      unsigned v = rd16(p + 2*k);
      if (v > 2048) return 0; // eight supported pages, 0 is transparent
      planes[k] = (uint16_t)v;
    }
    p = take(r, 8);
    if (!p) return 0;
    for (int s = 0; s < 6; ++s) {
      if (p[s] != 255 && !g_set[p[s]]) return 0;
      e->slotChips[s] = p[s] == 255 ? NULL : g_set[p[s]];
    }
    unsigned nm = rd16(p + 6);
    if (nm > 512) return 0;
    e->nMeta = (int)nm;
    p = take(r, (size_t)nm * 18);
    if (!p) return 0;
    if (nm) {
      uint16_t* ids = malloc(nm * sizeof *ids);
      uint8_t* corners = malloc(nm * 16u);
      e->metaIds = ids; e->metaCorners = corners;
      if (!ids || !corners) return 0;
      unsigned char seen[512] = {0};
      for (unsigned m = 0; m < nm; ++m) {
        const uint8_t* q = p + 18*m;
        unsigned id = rd16(q);
        if (id >= 512 || seen[id]) return 0;
        seen[id] = 1; ids[m] = (uint16_t)id;
        for (unsigned k = 0; k < 4; ++k) {
          const uint8_t* c = q + 2 + 4*k;
          if (rd16(c) > 1023 || c[2] > 15 || c[3] > 7) return 0;
        }
        memcpy(corners + 16*m, q + 2, 16);
      }
    }
    p = take(r, 1);
    if (!p || *p > 7) return 0;
    unsigned np = *p;
    for (unsigned k = 0; k < np; ++k) {
      p = take(r, 3);
      if (!p) return 0;
      unsigned pg = p[0], s = rd16(p + 1);
      if (pg < 1 || pg >= 8 || s >= nsheet || e->pageSheet[pg]) return 0;
      e->pageSheet[pg] = sheets + (size_t)s * WIDEXT_SHEET_BYTES;
    }
  }
  if (tag(r, "SPCL")) {
    p = take(r, 8);
    if (!p || rd32(p + 4) > WIDEXT_IMAGES) return 0;
    unsigned n = rd32(p + 4);
    for (unsigned i = 0; i < n; ++i) {
      p = take(r, 1);
      if (!p || !*p || *p >= sizeof g_img[0].name) return 0;
      unsigned l = *p;
      p = take(r, l + 4);
      if (!p) return 0;
      WidextImage* im = &g_img[g_nimg];
      for (unsigned k = 0; k < l; ++k) {
        if (p[k] < 32 || p[k] > 126 || p[k] == '/' || p[k] == 92) return 0;
      }
      memcpy(im->name, p, l); im->name[l] = 0;
      for (int j = 0; j < g_nimg; ++j)
        if (!strcmp(im->name, g_img[j].name)) return 0;
      im->w = (int)rd16(p + l); im->h = (int)rd16(p + l + 2);
      if (!im->w || !im->h || im->w > 4096 || im->h > 4096) return 0;
      im->rgba = take(r, (size_t)im->w * (size_t)im->h * 4);
      if (!im->rgba) return 0;
      ++g_nimg;
    }
  }
  if (tag(r, "PALS")) {
    p = take(r, 8);
    if (!p || rd32(p + 4) > nloc) return 0;
    unsigned n = rd32(p + 4);
    for (unsigned i = 0; i < n; ++i) {
      p = take(r, 258);
      if (!p) return 0;
      unsigned loc = rd16(p);
      if (loc >= WIDEXT_LOCATIONS || !g_ext[loc].planes || g_ext[loc].steamPal) return 0;
      g_ext[loc].steamPal = p + 2;
    }
  }
  return r->off == r->len && (nloc || g_nimg);
}

static void widextLoad(void) {
  g_loaded = 1;
  const char* path = getenv("CT_WIDE_DAT");
  if (!path || !*path) return;
  FILE* f = fopen(path, "rb");
  if (!f) return;
  long len = -1;
  if (!fseek(f, 0, SEEK_END)) len = ftell(f);
  if (len < 20 || len > WIDEXT_MAX_BYTES || fseek(f, 0, SEEK_SET)) {
    fclose(f); return;
  }
  uint8_t* d = malloc((size_t)len);
  if (!d) { fclose(f); return; }
  size_t got = fread(d, 1, (size_t)len, f);
  int extra = fgetc(f);
  int bad = ferror(f);
  fclose(f);
  Reader r = { d, (size_t)len, 0 };
  if (got != (size_t)len || extra != EOF || bad || !parse(&r)) {
    clear_partial();
    free(d);
    return;
  }
  g_file = d;
}

void CtWideExtReportUse(int surface) {
  static unsigned seen;
  static const char* const names[] = {"field", "battle", "special"};
  if (surface < 0 || surface >= 3 || (seen & (1u << surface))) return;
  seen |= 1u << surface;
  if (!g_file) return;
  const char* selected = getenv("CT_WIDE_MOD");
  const char* path = getenv("CT_WIDE_REPORT");
  if (!selected || !*selected || !path || !*path) return;
  FILE* f = fopen(path, "a");
  if (!f) return;
  fprintf(f, "CTWD/3 composed %s\n", names[surface]);
  fclose(f);
}

int CtWideExtAvailable(void) {
  if (!g_loaded) widextLoad();
  return g_file != NULL;
}
int CtWideExtGet(int location, CtWideExt* out) {
  if (!CtWideExtAvailable() || !out || location < 0 || location >= WIDEXT_LOCATIONS || !g_ext[location].planes) return 0;
  *out = g_ext[location];
  return 1;
}
const uint8_t* CtWideExtImage(const char* name, int* w, int* h) {
  if (!CtWideExtAvailable() || !name || !w || !h) return NULL;
  for (int i = 0; i < g_nimg; ++i)
    if (!strcmp(g_img[i].name, name)) { *w = g_img[i].w; *h = g_img[i].h; return g_img[i].rgba; }
  return NULL;
}
