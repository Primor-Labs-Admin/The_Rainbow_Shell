// romview.c - see romview.h.
#include "romview.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#if !defined(_WIN32) || defined(CT_WIN_POSIX)
#include "ct_te_state_store.h"
#endif

typedef struct { long start, len; const uint8_t* bytes; } RomTable;
#define ROMVIEW_MAX 16384                              // (the battle's scripts alone are ~700 runs)
static RomTable g_tab[ROMVIEW_MAX];
static int g_ntab;

static int tabCmp(const void* a, const void* b) {
  long x = ((const RomTable*)a)->start, y = ((const RomTable*)b)->start;
  return x < y ? -1 : x > y;
}

static int collect(const CtAssets* as, RomTable* out, int cap) {
  int n = 0;
  for (uint32_t k = 0; as && k < as->count && n < cap; k++) {
    const uint8_t* e = as->data + 12 + (size_t)k * 16;
    uint32_t type = (uint32_t)(e[0] | e[1] << 8 | e[2] << 16 | (uint32_t)e[3] << 24);
    if (type != CT_ASSET_TABLE) continue;
    uint32_t id = (uint32_t)(e[4] | e[5] << 8 | e[6] << 16 | (uint32_t)e[7] << 24);
    uint32_t off = (uint32_t)(e[8] | e[9] << 8 | e[10] << 16 | (uint32_t)e[11] << 24);
    uint32_t len = (uint32_t)(e[12] | e[13] << 8 | e[14] << 16 | (uint32_t)e[15] << 24);
    out[n].start = (long)id; out[n].len = (long)len; out[n].bytes = as->data + off; n++;
  }
  qsort(out, (size_t)n, sizeof *out, tabCmp);
  return n;
}

// Copy the small optional text pair; no dangling pointers to transient CTAS storage.
static char g_itemDesc[CT_MENU_DESC_ITEMS][CT_MENU_DESC_ITEM_WIDTH];
static char g_techDesc[CT_MENU_DESC_TECHS][CT_MENU_DESC_TECH_WIDTH];
static int g_descPresent;

void CtRomViewUse(const CtAssets* as) {
  g_ntab = as ? collect(as, g_tab, ROMVIEW_MAX) : 0;
  g_descPresent=0;
  if (!as || !as->data) return;
  uint32_t il=0, tl=0;
  const uint8_t* items=CtAssetGet(as,CT_ASSET_MENU_DESC,0,&il);
  const uint8_t* techs=CtAssetGet(as,CT_ASSET_MENU_DESC,1,&tl);
  if (!items || !techs || il!=sizeof g_itemDesc || tl!=sizeof g_techDesc) return;
  memcpy(g_itemDesc,items,sizeof g_itemDesc);
  memcpy(g_techDesc,techs,sizeof g_techDesc);
  g_descPresent=1;
}
const char* CtRomViewMenuDesc(int kind,int id) {
  if (!g_descPresent || id<0) return NULL;
  if (kind==0 && id<CT_MENU_DESC_ITEMS) return g_itemDesc[id];
  if (kind==1 && id<CT_MENU_DESC_TECHS) return g_techDesc[id];
  return NULL;
}

void CtRomViewPatch(int (*apply)(uint8_t* img, long len)) {
  const char* mp = getenv("CT_ROM_MEMPATCH");
  if (apply && g_ntab && mp && *mp) {
    long top = 0;
    for (int k = 0; k < g_ntab; k++) if (g_tab[k].start + g_tab[k].len > top) top = g_tab[k].start + g_tab[k].len;
    uint8_t* img = (uint8_t*)calloc((size_t)top, 1);
    if (!img) return;
    for (int k = 0; k < g_ntab; k++) memcpy(img + g_tab[k].start, g_tab[k].bytes, (size_t)g_tab[k].len);
    apply(img, top);
    for (int k = 0; k < g_ntab; k++) g_tab[k].bytes = img + g_tab[k].start;
  }
}

// ---- A ponte de mods (src/ct_mods.c, etapa B4): uma imagem gravável das tabelas e as faixas trocadas por mods.
static uint8_t* g_wimg; static long g_wtop;
typedef struct { long start, len; } ModRange;
#define MODRANGE_MAX 8192
static ModRange g_mod[MODRANGE_MAX];
static int g_nmod;
static long g_modReads;

uint8_t* CtRomViewWritable(long* top) {
  if (!g_ntab) { if (top) *top = 0; return NULL; }
  if (!g_wimg) {
    long t = 0;
    for (int k = 0; k < g_ntab; k++) if (g_tab[k].start + g_tab[k].len > t) t = g_tab[k].start + g_tab[k].len;
    uint8_t* img = (uint8_t*)calloc((size_t)t, 1);
    if (!img) { if (top) *top = 0; return NULL; }
    for (int k = 0; k < g_ntab; k++) memcpy(img + g_tab[k].start, g_tab[k].bytes, (size_t)g_tab[k].len);
    for (int k = 0; k < g_ntab; k++) g_tab[k].bytes = img + g_tab[k].start;
    g_wimg = img; g_wtop = t;
  }
  if (top) *top = g_wtop;
  return g_wimg;
}

void CtRomViewMark(long off, long len) {
  if (g_nmod < MODRANGE_MAX && len > 0) { g_mod[g_nmod].start = off; g_mod[g_nmod].len = len; g_nmod++; }
}
long CtRomViewMarkedReads(void) { return g_modReads; }
#if !defined(_WIN32) || defined(CT_WIN_POSIX)
/* A canonical digest of the current table view, including in-memory patches.
 * Ordered exactly as the lookup table is ordered; overlapping ranges remain
 * distinct. Missing/overflowing tables fail closed. Not a complete identity. */
int CtRomViewEffectiveDigest(uint8_t out[32]) {
  if (!out) return 0;
  memset(out,0,32);
  if (g_ntab<=0 || g_ntab>=ROMVIEW_MAX) return 0;
  size_t size=12u+(size_t)g_ntab*40u;
  uint8_t* manifest=malloc(size); if(!manifest) return 0;
  memcpy(manifest,"TRSTAB01",8); CtTeStatePut32(manifest+8,(uint32_t)g_ntab);
  for(int i=0;i<g_ntab;i++){
    const RomTable* t=&g_tab[i];
    if(!t->bytes||t->start<0||t->len<=0||t->start>0xffffffL||t->len>0x1000000L-t->start){free(manifest);return 0;}
    uint8_t* e=manifest+12+(size_t)i*40;
    CtTeStatePut32(e,(uint32_t)t->start);CtTeStatePut32(e+4,(uint32_t)t->len);
    CtTeSha256(t->bytes,(size_t)t->len,e+8);
  }
  CtTeSha256(manifest,size,out);free(manifest);return 1;
}
#endif

// CT_ROMVIEW_CENSO=<arquivo>: quantas leituras cada tabela recebeu (gravado na saída do jogo): "INICIO TAMANHO LEITURAS".
// Serve para saber o que o motor lê de fato antes de escrever um mod (o achado das paletas da D0).
static long* g_censo; static int g_censoOn = -1;
static void censoGrava(void) {
  const char* p = getenv("CT_ROMVIEW_CENSO"); FILE* f = p ? fopen(p, "w") : NULL;
  if (!f) return;
  for (int k = 0; k < g_ntab; k++) fprintf(f, "%06lX %ld %ld\n", g_tab[k].start, g_tab[k].len, g_censo[k]);
  fclose(f);
}
static void censoConta(const RomTable* t) {
  if (g_censoOn < 0) {
    g_censoOn = getenv("CT_ROMVIEW_CENSO") && g_ntab;
    if (g_censoOn) { g_censo = (long*)calloc((size_t)g_ntab, sizeof(long)); if (g_censo) atexit(censoGrava); else g_censoOn = 0; }
  }
  if (g_censoOn) g_censo[t - g_tab]++;
}
static void modCount(long off, long len) {
  for (int k = 0; k < g_nmod; k++)
    if (off < g_mod[k].start + g_mod[k].len && g_mod[k].start < off + len) { g_modReads++; return; }
}

static const RomTable* find(long off) {
  int lo = 0, hi = g_ntab - 1;
  while (lo <= hi) {                                  // the last table starting at or before `off`
    int mid = (lo + hi) / 2;
    if (g_tab[mid].start <= off) lo = mid + 1; else hi = mid - 1;
  }
  for (int k = hi; k >= 0 && k > hi - 4; k--)         // (tables may overlap: C0's sine and trig share F900-F93F)
    if (off >= g_tab[k].start && off < g_tab[k].start + g_tab[k].len) return &g_tab[k];
  return NULL;
}

int CtRomViewHas(long off) { return find(off) != NULL; }

// CT_ROMVIEW_MISSLOG=<file> (`%d` = the process id): every read of a ROM image no table covered, once per 4 KB page and
// caller: `PAGE CALLER kind exe` (CALLER = the calling instruction relative to the executable; tools/rom_census.py
// --viewmiss names it through build/TheRainbowShell.map). CT_ROM_CENSUS sees these reads inside CtRomByte; this says whose.
#ifdef _MSC_VER
#include <intrin.h>
__declspec(dllimport) void* __stdcall GetModuleHandleA(const char* name);
__declspec(dllimport) unsigned long __stdcall GetModuleFileNameA(void* m, char* p, unsigned long n);
__declspec(dllimport) unsigned long __stdcall GetCurrentProcessId(void);
#define VIEW_CALLER() ((uintptr_t)_ReturnAddress() - (uintptr_t)GetModuleHandleA(NULL))
#define VIEW_PID() ((int)GetCurrentProcessId())
#else
#include <unistd.h>
#define VIEW_CALLER() ((uintptr_t)__builtin_return_address(0))
#define VIEW_PID() ((int)getpid())
#endif
static int g_missOn = -1;
static void viewMiss(long off, uintptr_t caller, const char* kind) {
  static FILE* f; static uint64_t seen[8192]; static int nseen; static char exe[64] = "?";
  if (g_missOn < 0) {
    const char* p = getenv("CT_ROMVIEW_MISSLOG"); char path[1024];
    g_missOn = 0;
    if (p && strstr(p, "%d")) { snprintf(path, sizeof path, p, VIEW_PID()); p = path; }
    if (p && *p && (f = fopen(p, "w")) != NULL) g_missOn = 1;
#ifdef _MSC_VER
    { char m[512] = ""; GetModuleFileNameA(NULL, m, sizeof m); const char* b = m;
      for (const char* q = m; *q; q++) if (*q == '\\' || *q == '/') b = q + 1;
      snprintf(exe, sizeof exe, "%s", b); }
#else
    { char m[512]; ssize_t n = readlink("/proc/self/exe", m, sizeof m - 1);
      if (n > 0) { m[n] = 0; const char* b = strrchr(m, '/'); snprintf(exe, sizeof exe, "%.63s", b ? b + 1 : m); } }
#endif
  }
  if (!g_missOn) return;
  uint64_t key = ((uint64_t)(off >> 12) << 40) ^ (uint64_t)caller;
  for (int i = 0; i < nseen; i++) if (seen[i] == key) return;
  if (nseen < 8192) seen[nseen++] = key;
  fprintf(f, "%06lX %llX %s %s\n", (unsigned long)(off & ~0xFFFL), (unsigned long long)caller, kind, exe);
  fflush(f);
}

void CtRomCopy(uint8_t* dst, const uint8_t* rom, long romLen, long off, long n) {
  for (long i = 0; i < n; i++) dst[i] = CtRomByte(rom, romLen, off + i);
}

const uint8_t* CtRomPtr(const uint8_t* rom, long romLen, long off, long len) {
  const RomTable* t = g_ntab ? find(off) : NULL;
  if (t && off + len <= t->start + t->len) { if (g_censoOn) censoConta(t); if (g_nmod) modCount(off, len); return t->bytes + (off - t->start); }
  if (g_missOn && g_ntab && rom && romLen > 0x100000) viewMiss(off, VIEW_CALLER(), "ptr");
  return (rom && off >= 0 && off + len <= romLen) ? rom + off : NULL;
}

uint8_t CtRomByte(const uint8_t* rom, long romLen, long off) {
  const RomTable* t = g_ntab ? find(off) : NULL;
  if (t) { if (g_censoOn) censoConta(t); if (g_nmod) modCount(off, 1); return t->bytes[off - t->start]; }
  if (g_missOn && g_ntab && rom && romLen > 0x100000) viewMiss(off, VIEW_CALLER(), "byte");
  return (rom && off >= 0 && off < romLen) ? rom[off] : 0;
}

long CtRomViewCompare(const uint8_t* rom, long romLen, const CtAssets* as) {
  static RomTable t[ROMVIEW_MAX];
  int n = collect(as, t, ROMVIEW_MAX);
  long bytes = 0;
  if (!n) { printf("tab-data: the container holds no table\n"); return -1; }
  for (int k = 0; k < n; k++) {
    if (t[k].start + t[k].len > romLen || memcmp(t[k].bytes, rom + t[k].start, (size_t)t[k].len)) {
      long i = 0;
      while (i < t[k].len && t[k].start + i < romLen && t[k].bytes[i] == rom[t[k].start + i]) i++;
      printf("tab-data: the table at %06lX (%ld bytes) differs at +%ld\n", t[k].start, t[k].len, i);
      return -1;
    }
    bytes += t[k].len;
  }
  return bytes;
}
