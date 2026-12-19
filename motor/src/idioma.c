// External interface catalog. No optional translations compiled into the host.
#include "idioma.h"
#include "settings.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { char* en; char* pt; } Par;
#define CAT_MAX 1024
#define CAT_LINE 8192
static Par PARES[CAT_MAX];
static int NPARES, g_catRead;

// Accept only the original argument order and exact conversion spelling.
// No %n, positional arguments, dynamic widths, or unknown conversions.
static int spec(const char** p, const char** begin, size_t* len) {
  const char* s = strchr(*p, '%');
  if (!s) return 0;
  *begin = s++;
  if (*s == '%') { ++s; }
  else {
    while (*s && strchr("-+ #0", *s)) ++s;
    while (*s >= '0' && *s <= '9') ++s;
    if (*s == '.') { ++s; while (*s >= '0' && *s <= '9') ++s; }
    if (*s == 'l') ++s;
    if (!*s || !strchr("diuoxXfFeEgGaAcsp", *s)) return -1;
    ++s;
  }
  *len = (size_t)(s - *begin); *p = s; return 1;
}
static int sameFormats(const char* a, const char* b) {
  for (;;) {
    const char *x, *y; size_t nx, ny;
    int ax = spec(&a, &x, &nx), by = spec(&b, &y, &ny);
    if (ax < 0 || by < 0 || ax != by) return 0;
    if (!ax) return 1;
    if (nx != ny || memcmp(x,y,nx)) return 0;
  }
}
static char* unescape(const char* s) {
  char* out = (char*)malloc(strlen(s) + 1);
  if (!out) return NULL;
  char* p = out;
  while (*s) {
    char c = *s++;
    if (c == '\\') {
      c = *s++;
      if (c == 'n') c = '\n';
      else if (c == 'r') c = '\r';
      else if (c == 't') c = '\t';
      else if (c != '\\') { free(out); return NULL; }
    }
    *p++ = c;
  }
  *p = 0; return out;
}
static void readCatalog(void) {
  if (g_catRead) return;
  g_catRead = 1;
  const char* path = getenv("CT_IDIOMA_CATALOGO");
  if (!path || !*path) return;             // no implicit resource, no translation
  FILE* f = fopen(path,"rb");
  if (!f) { fprintf(stderr,"[catalog] refused: not found\n"); return; }
  char line[CAT_LINE]; int good = 1;
  if (!fgets(line,sizeof line,f) || strcmp(line,"TRSCAT/1\n")) good = 0;
  while (good && fgets(line,sizeof line,f)) {
    size_t n = strlen(line);
    if (!n || line[n-1] != '\n' || NPARES >= CAT_MAX) { good = 0; break; }
    line[--n] = 0;
    char* tab = strchr(line,'\t');
    if (!tab || strchr(tab+1,'\t')) { good = 0; break; }
    *tab = 0;
    char* a = unescape(line), *b = unescape(tab+1);
    if (!a || !b || !*a || !*b || !sameFormats(a,b)) good = 0;
    for (int i=0; good && i<NPARES; ++i) if (!strcmp(PARES[i].en,a)) good = 0;
    if (!good) { free(a); free(b); break; }
    PARES[NPARES].en = a; PARES[NPARES++].pt = b;
  }
  if (ferror(f) || !NPARES) good = 0;
  fclose(f);
  if (!good) {
    for (int i=0;i<NPARES;++i) { free(PARES[i].en); free(PARES[i].pt); }
    NPARES = 0;
    fprintf(stderr,"[catalog] refused: invalid catalog or format\n");
  } else fprintf(stderr,"[catalog] loaded %d entries\n",NPARES);
}
int CtIdiomaDisponivel(void) { readCatalog(); return NPARES > 0; }

static int g_env = -2;          // -2 = ainda não lido; -1 = sem CT_IDIOMA; senão o idioma
static int g_ini = -1;          // CtIdiomaLerIni: o idioma do arquivo, ou -1
static int g_semAcento;
static char* g_dobrado[CAT_MAX]; // as traduções sem acento, feitas na primeira vez

static int nomeIdioma(const char* v) {
  if (!v || !*v) return -1;
  if (!strncmp(v, "pt", 2)) return CT_IDIOMA_PT;
  if (!strncmp(v, "en", 2)) return CT_IDIOMA_EN;
  return -1;
}

int CtIdioma(void) {
  if (!CtIdiomaDisponivel()) return CT_IDIOMA_EN;
  if (g_env == -2) g_env = nomeIdioma(getenv("CT_IDIOMA"));
  if (g_env >= 0) return g_env;
  if (g_ini >= 0) return g_ini;
#ifdef CT_SEM_SETTINGS                       // o oráculo headless (ct) não liga settings.c (SDL): sem arquivo, inglês
  return CT_IDIOMA_EN;
#else
  return CtSettingsGet()->idioma == CT_IDIOMA_PT ? CT_IDIOMA_PT : CT_IDIOMA_EN;
#endif
}

void CtIdiomaSemAcento(int on) { g_semAcento = on != 0; }

int CtIdiomaLerIni(const char* path) {
  FILE* f = path ? fopen(path, "r") : NULL;
  if (!f) return 0;
  char line[256];
  int achou = 0;
  while (fgets(line, sizeof line, f)) {
    char* p = line;
    while (*p == ' ' || *p == '\t') p++;
    if (strncmp(p, "idioma", 6)) continue;
    p += 6;
    while (*p == ' ' || *p == '\t') p++;
    if (*p != '=') continue;
    p++;
    while (*p == ' ' || *p == '\t') p++;
    int v = nomeIdioma(p);
    if (v >= 0) { g_ini = v; achou = 1; }
  }
  fclose(f);
  return achou;
}

// Uma letra UTF-8 de dois bytes (C3 xx) com acento -> a letra sem acento; 0 = não é uma delas.
static char semAcento(unsigned char b) {
  static const char* const de = "\xA0\xA1\xA2\xA3\xA4\xA7\xA8\xA9\xAA\xAD\xB3\xB4\xB5\xBA\xBC"
                                "\x80\x81\x82\x83\x87\x89\x8A\x8D\x93\x94\x95\x9A";
  static const char* const para = "aaaaaceeeiooouuAAAACEEIOOOU";
  const char* q = strchr(de, (char)b);
  return q && b ? para[q - de] : 0;
}

static const char* dobrar(int i) {
  if (g_dobrado[i]) return g_dobrado[i];
  const unsigned char* s = (const unsigned char*)PARES[i].pt;
  size_t n = strlen((const char*)s);
  char* o = (char*)malloc(n + 1);
  if (!o) return PARES[i].pt;
  size_t k = 0;
  for (size_t j = 0; j < n; j++) {
    char c;
    if (s[j] == 0xC3 && j + 1 < n && (c = semAcento(s[j + 1])) != 0) { o[k++] = c; j++; }
    else o[k++] = (char)s[j];
  }
  o[k] = 0;
  g_dobrado[i] = o;
  return o;
}

const char* CtTr(const char* en) {
  if (!en || CtIdioma() != CT_IDIOMA_PT) return en;
  for (int i = 0; i < NPARES; i++)
    if (PARES[i].en == en || !strcmp(PARES[i].en, en)) return g_semAcento ? dobrar(i) : PARES[i].pt;
  return en;
}

int CtIdiomaPar(int n, const char** en, const char** pt) {
  readCatalog();
  if (n < 0 || n >= NPARES) return 0;
  *en = PARES[n].en; *pt = PARES[n].pt;
  return 1;
}
