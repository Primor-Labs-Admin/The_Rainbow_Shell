// texto_jogo.c -- DEV09 game text table (TRSTXT/1, CT_TEXTO_JOGO) and the English -> PT map built in memory from the
// player's own data. See texto_jogo.h. Code written for this project.
//
// Nothing here changes what the game reads: the table is only asked by the presentation (ct_ui.c, the fronts' own
// screens). With no CT_TEXTO_JOGO every answer is NULL / the fallback.
#include "texto_jogo.h"
#include "ct_ui.h"
#include "romview.h"
#ifdef CT_DATAFREE
// The menu's baked tables (filled from the player's pack, src/datapack.c). A build that compiles the generated
// headers in (no CT_DATAFREE) reads only what romview serves: names of items/techs, descriptions, chapters and eras
// are then not in the English -> PT map (the by-id answers still work).
#include "tables/menu_romdata.h"
#include "tables/menu_desc.h"
#include "tables/menu_techrom.h"
#include "tables/menu_loader.h"
#define TJ_TABELAS 1
#endif
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TJ_ARQ_MAX (4L * 1024 * 1024)
#define TJ_TEXTO_MAX 1000                             // bytes of one TEXTO after unescaping
#define TJ_VAR '\x01'                                 // a variable part inside a decoded original

static const char* const kCat[CT_TXT_N] = { "ITEM", "TECNICA", "INIMIGO", "DESC_ITEM", "DESC_TECNICA", "CAPITULO",
                                            "ERA", "LUGAR", "ROTULO", "BATALHA", "PERSONAGEM", "SISTEMA" };
static const int kMax[CT_TXT_SISTEMA] = { 255, 255, 255, 255, 255, 63, 15, 255, 4095, 1023, 15 };   // = the tool's
// Collision priority (texto_jogo.h): lower first.
static const int kPrio[CT_TXT_SISTEMA] = { 0, 1, 2, 8, 9, 6, 7, 5, 3, 4, 10 };

static int g_base[CT_TXT_SISTEMA + 1];
static const char** g_txt;                           // [g_base[CT_TXT_SISTEMA]] by category base + id
static const char kIgual[] = "=";
static int g_cont[CT_TXT_N];
static char* g_arena;                                // the table's texts (one allocation; pointers stay valid)
typedef struct { const char* k; const char* t; int linha; } Sis;
static Sis* g_sis; static int g_nsis;
static int g_carregou, g_ativo, g_en;      // g_en: the table is the English-names one (CT_NOMES_EN), see CtTextoJogoNomesEn

// ---------------------------------------------------------------------------------------------------- UTF-8 helpers
static int utf8Valido(const unsigned char* s, size_t n) {
  for (size_t i = 0; i < n;) {
    unsigned c = s[i]; int k;
    if (c < 0x80) k = 0;
    else if ((c & 0xE0) == 0xC0 && c >= 0xC2) k = 1;
    else if ((c & 0xF0) == 0xE0) k = 2;
    else if ((c & 0xF8) == 0xF0 && c <= 0xF4) k = 3;
    else return 0;
    if (k && i + (size_t)k >= n) return 0;
    for (int j = 1; j <= k; j++) if ((s[i + (size_t)j] & 0xC0) != 0x80) return 0;
    i += (size_t)k + 1;
  }
  return 1;
}
static int pontos(const char* s) { int n = 0; for (; *s; s++) if (((unsigned char)*s & 0xC0) != 0x80) n++; return n; }
static int temLetra(const char* s) {
  for (const unsigned char* p = (const unsigned char*)s; *p; p++)
    if ((*p >= 'A' && *p <= 'Z') || (*p >= 'a' && *p <= 'z') || *p == 0xC3) return 1;   // C3 xx = À..ÿ
  return 0;
}
// The comparison key (the same as tools/te_textos_ptbr.py normalizar): “”„ -> ", ‘’ -> ', every run of blanks and
// line breaks -> one space, trimmed. Returns the length, -1 when it does not fit.
static int normalizar(const char* s, char* out, int cap) {
  int w = 0, esp = 0;
  for (const unsigned char* p = (const unsigned char*)s; *p;) {
    unsigned char c = *p; char o = 0; int adv = 1;
    if (c == 0xE2 && p[1] == 0x80 && (p[2] == 0x9C || p[2] == 0x9D || p[2] == 0x9E)) { o = '"'; adv = 3; }
    else if (c == 0xE2 && p[1] == 0x80 && (p[2] == 0x98 || p[2] == 0x99)) { o = '\''; adv = 3; }
    if (!o && (c == ' ' || c == '\t' || c == '\n' || c == '\r')) { esp = 1; p++; continue; }
    if (esp && w) { if (w + 1 >= cap) return -1; out[w++] = ' '; }
    esp = 0;
    if (o) { if (w + 1 >= cap) return -1; out[w++] = o; p += adv; continue; }
    if (w + 1 >= cap) return -1;
    out[w++] = (char)c; p++;
  }
  out[w] = 0;
  return w;
}

// ---------------------------------------------------------------------------------------------------- the table
static void limpar(void) {
  free(g_arena); g_arena = NULL; free(g_txt); g_txt = NULL; free(g_sis); g_sis = NULL; g_nsis = 0;
  memset(g_cont, 0, sizeof g_cont); g_ativo = 0; g_en = 0;
}
static int sisCmp(const void* a, const void* b) {
  const Sis* x = (const Sis*)a; const Sis* y = (const Sis*)b;
  int c = strcmp(x->k, y->k); return c ? c : x->linha - y->linha;
}
static int chaveSistema(const char* s) {       // ^[a-z0-9_]+(\.[a-z0-9_]+)+$
  int partes = 1, n = 0;
  for (const char* p = s; *p; p++) {
    if (*p == '.') { if (!n) return 0; partes++; n = 0; continue; }
    if (!((*p >= 'a' && *p <= 'z') || (*p >= '0' && *p <= '9') || *p == '_')) return 0;
    n++;
  }
  return n && partes >= 2;
}
static void mapaLimpar(void);

int CtTextoJogoCarregarArquivo(const char* caminho) {
  limpar();
  mapaLimpar();
  g_carregou = 1;
  if (!caminho || !*caminho) return 0;
  FILE* f = fopen(caminho, "rb");
  if (!f) { fprintf(stderr, "[texto] tabela não abre: %s\n", caminho); return -1; }
  long n = -1;
  if (!fseek(f, 0, SEEK_END)) { n = ftell(f); fseek(f, 0, SEEK_SET); }
  if (n <= 0 || n > TJ_ARQ_MAX) { fclose(f); fprintf(stderr, "[texto] tabela vazia ou grande demais: %s\n", caminho); return -1; }
  char* d = (char*)malloc((size_t)n + 1);
  g_arena = (char*)malloc((size_t)n + 1);
  for (int c = 0; c < CT_TXT_SISTEMA; c++) g_base[c + 1] = g_base[c] + kMax[c] + 1;
  g_txt = (const char**)calloc((size_t)g_base[CT_TXT_SISTEMA], sizeof *g_txt);
  if (!d || !g_arena || !g_txt || fread(d, 1, (size_t)n, f) != (size_t)n) {
    fclose(f); free(d); limpar(); fprintf(stderr, "[texto] tabela não lida: %s\n", caminho); return -1;
  }
  fclose(f);
  d[n] = 0;
  char* p = d;
  if (n >= 3 && (unsigned char)p[0] == 0xEF && (unsigned char)p[1] == 0xBB && (unsigned char)p[2] == 0xBF) p += 3;
  size_t aw = 0; int total = 0, ruins = 0, linha = 0, cabecalho = 0, capSis = 0;
  // CT_TEXTO_MANTER: categories (ITEM,TECNICA,INIMIGO,LUGAR...) whose names stay as the game wrote them. Their lines are
  // skipped, so those ids answer NULL and the drawn-text map never pairs them: the PT text keeps everything else.
  int manter[CT_TXT_N] = { 0 };
  { const char* m = getenv("CT_TEXTO_MANTER");
    for (int c = 0; m && *m && c < CT_TXT_SISTEMA; c++) {
      size_t kl = strlen(kCat[c]);
      for (const char* q = m; (q = strstr(q, kCat[c])); q += kl)
        if ((q == m || q[-1] == ',') && (q[kl] == 0 || q[kl] == ',')) { manter[c] = 1; break; }
    } }
  while (p < d + n) {
    char* fim = memchr(p, '\n', (size_t)(d + n - p));
    char* prox = fim ? fim + 1 : d + n;
    if (!fim) fim = d + n;
    if (fim > p && fim[-1] == '\r') fim--;
    *fim = 0;
    linha++;
    char* ln = p; p = prox;
    if (!cabecalho) {
      if (strcmp(ln, "TRSTXT/1")) { free(d); limpar(); fprintf(stderr, "[texto] não é TRSTXT/1: %s\n", caminho); return -1; }
      cabecalho = 1; continue;
    }
    if (!*ln || *ln == '#') continue;
    char* t1 = strchr(ln, '\t'); char* t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    if (!t1 || !t2 || strchr(t2 + 1, '\t')) { ruins++; continue; }
    *t1 = 0; *t2 = 0;
    int cat = -1;
    for (int c = 0; c < CT_TXT_N; c++) if (!strcmp(ln, kCat[c])) cat = c;
    const char* sid = t1 + 1; const char* src = t2 + 1;
    if (cat < 0 || !*src) { ruins++; continue; }
    if (manter[cat]) continue;                                // kept as the game wrote it (CT_TEXTO_MANTER)
    long id = -1;
    if (cat != CT_TXT_SISTEMA) {
      char* e = NULL;
      id = (sid[0] == '0' && (sid[1] == 'x' || sid[1] == 'X')) ? strtol(sid + 2, &e, 16) : strtol(sid, &e, 10);
      if (!*sid || !e || *e || id < 0 || id > kMax[cat]) { ruins++; continue; }
    } else if (!chaveSistema(sid)) { ruins++; continue; }
    // unescape into the arena (never longer than the source line)
    char* out = g_arena + aw; size_t w = 0; int ok = 1;
    for (const char* q = src; *q; q++) {
      char c = *q;
      if (c == '\\' && q[1]) { q++; c = *q == 'n' ? '\n' : *q == 't' ? '\t' : *q; }
      else if ((unsigned char)c < 0x20) { ok = 0; break; }
      out[w++] = c;
    }
    out[w] = 0;
    if (!ok || !w || w > TJ_TEXTO_MAX || !utf8Valido((const unsigned char*)out, w)) { ruins++; continue; }
    const char* texto = (w == 1 && out[0] == '=') ? kIgual : out;
    if (cat == CT_TXT_SISTEMA) {
      size_t kl = strlen(sid);
      char* k = g_arena + aw + w + 1;                          // the key after the text (fits: the line held both)
      memcpy(k, sid, kl + 1);
      if (g_nsis == capSis) {
        capSis = capSis ? capSis * 2 : 64;
        Sis* ns = (Sis*)realloc(g_sis, (size_t)capSis * sizeof *ns);
        if (!ns) { ruins++; continue; }
        g_sis = ns;
      }
      g_sis[g_nsis].k = k; g_sis[g_nsis].t = texto; g_sis[g_nsis].linha = linha; g_nsis++;
      aw += w + 1 + kl + 1;
    } else {
      const char** slot = &g_txt[g_base[cat] + id];
      if (*slot) { ruins++; continue; }                       // a repeated id: the first one stays
      *slot = texto;
      g_cont[cat]++;
      aw += w + 1;
    }
    total++;
  }
  free(d);
  if (!cabecalho) { limpar(); fprintf(stderr, "[texto] não é TRSTXT/1: %s\n", caminho); return -1; }
  if (g_nsis) {
    qsort(g_sis, (size_t)g_nsis, sizeof *g_sis, sisCmp);
    int k = 0;
    for (int i = 0; i < g_nsis; i++) if (!k || strcmp(g_sis[k - 1].k, g_sis[i].k)) g_sis[k++] = g_sis[i]; else ruins++;
    g_cont[CT_TXT_SISTEMA] = g_nsis = k;
  }
  g_ativo = total > 0;
  fprintf(stderr, "[texto] %d textos do jogo carregados (%d linhas recusadas) de %s\n", total, ruins, caminho);
  return total;
}

void CtTextoJogoCarregar(void) {
  if (g_carregou) return;
  const char* p = getenv("CT_TEXTO_JOGO");
  if (!p || !*p) {
    // 27/12: no PT table. The English-names table (CT_NOMES_EN: a few tech names, e.g. "Ice 2" -> "Glacier Fall") loads in
    // its own mode: names and the replacement of drawn text work, but CtTextoJogoAtivo() stays 0 (nothing else of the PT mode).
    const char* e = getenv("CT_NOMES_EN");
    if (e && *e && CtTextoJogoCarregarArquivo(e) > 0) g_en = 1;
    g_carregou = 1;
    return;
  }
  // CT_TEXTO_ABALONE (only set with the Abalone interface on): the same table with the words free of the game's letter
  // limit (full item names, fuller descriptions). Classic windows never get it. Unreadable: fall back to CT_TEXTO_JOGO.
  const char* a = getenv("CT_TEXTO_ABALONE");
  // 30/12: with the Abalone interface on (TRS_UI_ABALONE=1) and no explicit table, the one next to CT_TEXTO_JOGO is used: the
  // launcher's own path comparison could fail (the players saw the short classic names in the new interfaces), so the motor
  // decides by itself. Classic windows (TRS_UI_ABALONE unset) never get it.
  if (a && *a && CtTextoJogoCarregarArquivo(a) > 0) return;
  if (a && *a) fprintf(stderr, "[texto] tabela da interface Abalone não serviu: %s\n", a);
  const char* ui = getenv("TRS_UI_ABALONE");
  if (ui && !strcmp(ui, "1")) {
    char viz[4096];
    static const char kJogo[] = "textos_jogo.txt", kAbal[] = "textos_abalone.txt";
    size_t pl = strlen(p), jl = sizeof kJogo - 1;
    if (pl >= jl && !strcmp(p + pl - jl, kJogo) && pl - jl + sizeof kAbal < sizeof viz) {
      memcpy(viz, p, pl - jl);
      memcpy(viz + pl - jl, kAbal, sizeof kAbal);
      if ((!a || strcmp(a, viz)) && CtTextoJogoCarregarArquivo(viz) > 0) return;
    }
  }
  CtTextoJogoCarregarArquivo(p);
}
int CtTextoJogoAtivo(void) { if (!g_carregou) CtTextoJogoCarregar(); return g_ativo && !g_en; }
int CtTextoJogoNomesEn(void) { if (!g_carregou) CtTextoJogoCarregar(); return g_ativo && g_en; }
int CtTextoJogoTroca(void) { if (!g_carregou) CtTextoJogoCarregar(); return g_ativo; }
int CtTextoJogoContagem(int cat) { if (!g_carregou) CtTextoJogoCarregar(); return (cat >= 0 && cat < CT_TXT_N) ? g_cont[cat] : 0; }

static const char* porId(int cat, int idx) {
  if (!g_carregou) CtTextoJogoCarregar();
  if (!g_ativo || cat < 0 || cat >= CT_TXT_SISTEMA || idx < 0 || idx > kMax[cat]) return NULL;
  return g_txt[g_base[cat] + idx];
}
const char* CtTextoJogo(int cat, int idx) {
  const char* t = porId(cat, idx);
  return t == kIgual ? NULL : t;
}
const char* CtTextoSistema(const char* chave, const char* fallback) {
  if (!g_carregou) CtTextoJogoCarregar();
  if (!g_ativo || !chave || !g_nsis) return fallback;
  int lo = 0, hi = g_nsis - 1;
  while (lo <= hi) {
    int m = (lo + hi) / 2, c = strcmp(chave, g_sis[m].k);
    if (!c) return g_sis[m].t == kIgual ? fallback : g_sis[m].t;
    if (c < 0) hi = m - 1; else lo = m + 1;
  }
  return fallback;
}

// ----------------------------------------------------------------------------- the English -> PT map (in memory)
// Built once from the player's data the motor already holds (the baked tables of the pack, romview's tables), with
// the decoding rules of ct_ui.c. Only the pairs whose id has a PT in the table enter it.
typedef struct { uint32_t chave, pt; uint8_t cat; uint16_t id; uint16_t ptLen; } Cand;   // offsets into g_buf
typedef struct { uint32_t ped[10]; int n; uint32_t pt; uint8_t cat; uint16_t id; } Molde;  // n pieces = vars + 1
#define TJ_IGUAL 0xFFFFFFFFu                                                                  // pt = keep the game's
static char* g_buf; static uint32_t g_nbuf, g_capbuf;
static Cand* g_cand; static int g_ncand, g_capcand;
static Molde* g_molde; static int g_nmolde, g_capmolde;
static int g_mapa;                                    // 0 not built, 1 built

static void mapaLimpar(void) {
  free(g_buf); g_buf = NULL; g_nbuf = g_capbuf = 0;
  free(g_cand); g_cand = NULL; g_ncand = g_capcand = 0;
  free(g_molde); g_molde = NULL; g_nmolde = g_capmolde = 0;
  g_mapa = 0;
}
static uint32_t guarda(const char* s, size_t n) {    // copy into g_buf, NUL-terminated; TJ_IGUAL if no memory
  if (g_nbuf + n + 1 > g_capbuf) {
    uint32_t cap = g_capbuf ? g_capbuf : 64 * 1024;
    while (g_nbuf + n + 1 > cap) cap *= 2;
    char* nb = (char*)realloc(g_buf, cap);
    if (!nb) return TJ_IGUAL;
    g_buf = nb; g_capbuf = cap;
  }
  uint32_t at = g_nbuf;
  memcpy(g_buf + at, s, n); g_buf[at + n] = 0; g_nbuf += (uint32_t)n + 1;
  return at;
}
static void candAdd(const char* chave, const char* pt, int cat, int id) {
  if (pontos(chave) < 2 || !temLetra(chave)) return;          // "Y", "1", "/" are never replaced
  if (g_ncand == g_capcand) {
    int cap = g_capcand ? g_capcand * 2 : 1024;
    Cand* nc = (Cand*)realloc(g_cand, (size_t)cap * sizeof *nc);
    if (!nc) return;
    g_cand = nc; g_capcand = cap;
  }
  Cand* c = &g_cand[g_ncand];
  c->chave = guarda(chave, strlen(chave));
  if (c->chave == TJ_IGUAL) return;
  if (pt == kIgual) { c->pt = TJ_IGUAL; c->ptLen = (uint16_t)strlen(chave); }
  else { size_t l = strlen(pt); c->pt = guarda(pt, l); if (c->pt == TJ_IGUAL) return; c->ptLen = (uint16_t)l; }
  c->cat = (uint8_t)cat; c->id = (uint16_t)id;
  g_ncand++;
}
static int candCmp(const void* a, const void* b) {
  const Cand* x = (const Cand*)a; const Cand* y = (const Cand*)b;
  int c = strcmp(g_buf + x->chave, g_buf + y->chave);
  if (c) return c;
  if (kPrio[x->cat] != kPrio[y->cat]) return kPrio[x->cat] - kPrio[y->cat];
  if (x->ptLen != y->ptLen) return (int)x->ptLen - (int)y->ptLen;
  return (int)x->id - (int)y->id;
}
static int moldeCmp(const void* a, const void* b) {
  const Molde* x = (const Molde*)a; const Molde* y = (const Molde*)b;
  if (kPrio[x->cat] != kPrio[y->cat]) return kPrio[x->cat] - kPrio[y->cat];
  return (int)x->id - (int)y->id;
}
// One decoded original (UTF-8, may hold line breaks and TJ_VAR) for (cat, id).
static void original(int cat, int id, const char* bruto) {
  const char* pt = porId(cat, id);
  if (!pt || !bruto) return;
  char chave[1200];
  if (normalizar(bruto, chave, (int)sizeof chave) <= 0) return;
  if (strchr(chave, TJ_VAR)) {                                 // a pattern: fixed pieces around the variable parts
    if (pt == kIgual || g_nmolde >= 4096) return;
    int lit = 0; for (const char* q = chave; *q; q++) if (*q != TJ_VAR && *q != ' ') lit++;
    if (lit < 3) return;
    Molde m; memset(&m, 0, sizeof m);
    const char* q = chave;
    for (;;) {
      const char* v = strchr(q, TJ_VAR);
      size_t l = v ? (size_t)(v - q) : strlen(q);
      if (m.n >= 10) return;
      m.ped[m.n] = guarda(q, l); if (m.ped[m.n] == TJ_IGUAL) return; m.n++;
      if (!v) break;
      q = v + 1;
    }
    for (const char* r = pt; *r; r++)                          // a {k} the original has no part for: not a pattern
      if (r[0] == '{' && r[1] >= '1' && r[1] <= '9' && r[2] == '}' && r[1] - '0' > m.n - 1) return;
    m.pt = guarda(pt, strlen(pt)); if (m.pt == TJ_IGUAL) return;
    m.cat = (uint8_t)cat; m.id = (uint16_t)id;
    if (g_nmolde == g_capmolde) {
      int cap = g_capmolde ? g_capmolde * 2 : 64;
      Molde* nm = (Molde*)realloc(g_molde, (size_t)cap * sizeof *nm);
      if (!nm) return;
      g_molde = nm; g_capmolde = cap;
    }
    g_molde[g_nmolde++] = m;
    return;
  }
  candAdd(chave, pt, cat, id);
  // A text of several lines may be drawn line by line: each line is a key too (PT line by line when the PT has the
  // same number of lines; else the first line gets the whole PT in one line and the others nothing).
  const char* a = bruto; while (*a == ' ' || *a == '\n') a++;
  size_t bl = strlen(a); while (bl && (a[bl - 1] == ' ' || a[bl - 1] == '\n')) bl--;
  if (!memchr(a, '\n', bl) || bl >= 1200) return;
  char lin[1200]; memcpy(lin, a, bl); lin[bl] = 0;
  int nl = 1; for (size_t i = 0; i < bl; i++) if (lin[i] == '\n') nl++;
  int np = 1; if (pt != kIgual) for (const char* r = pt; *r; r++) if (*r == '\n') np++;
  char ptl[1200]; const char* ptp = pt;
  char* ls = lin;
  for (int i = 0; i < nl; i++) {
    char* e = strchr(ls, '\n'); if (e) *e = 0;
    char k[1200];
    if (normalizar(ls, k, (int)sizeof k) > 0) {
      if (pt == kIgual) candAdd(k, kIgual, cat, id);
      else if (np == nl) {
        const char* pe = strchr(ptp, '\n'); size_t pl = pe ? (size_t)(pe - ptp) : strlen(ptp);
        if (pl < sizeof ptl) { memcpy(ptl, ptp, pl); ptl[pl] = 0; if (pl) candAdd(k, ptl, cat, id); }
      } else if (i == 0) {
        size_t pl = strlen(pt);
        if (pl < sizeof ptl) {
          memcpy(ptl, pt, pl + 1);
          for (char* r = ptl; *r; r++) if (*r == '\n') *r = ' ';
          candAdd(k, ptl, cat, id);
        }
      } else candAdd(k, "", cat, id);
    }
    if (np == nl && pt != kIgual) { const char* pe = strchr(ptp, '\n'); ptp = pe ? pe + 1 : ptp + strlen(ptp); }
    if (!e) break;
    ls = e + 1;
  }
}

// --- the decoders (tools/te_textos_ptbr.py: the same rules, the same order)
typedef struct { char s[1200]; int n; } Buf;
static void bput(Buf* b, const char* u) { size_t k = strlen(u); if (b->n + (int)k < (int)sizeof b->s - 1) { memcpy(b->s + b->n, u, k); b->n += (int)k; b->s[b->n] = 0; } }
static void bputc(Buf* b, char c) { char u[2] = { c, 0 }; bput(b, u); }
static void bvazio(Buf* b) { b->n = 0; b->s[0] = 0; }
static void menuCh(Buf* b, int v) { char u[8]; if (CtUiDecodeMenuCode(v, u)) bput(b, u); }
static void vwfCh(Buf* b, int v) { char u[8]; if (CtUiDecodeVwfCode(v, u)) bput(b, u); }
static int rb(long off) { return CtRomByte(NULL, 0, off); }
static int rw(long off) { return rb(off) | rb(off + 1) << 8; }
static int tem(long off) { return CtRomViewHas(off); }
static void nomeRegistro(Buf* b, const uint8_t* r) {           // an 11-byte name record: icons 20-2F separate
  bvazio(b);
  for (int i = 0; i < 11; i++) { if (r[i] >= 0x20 && r[i] <= 0x2F) bputc(b, ' '); else menuCh(b, r[i]); }
}
static void vwfEntrada(Buf* b, int x) {                        // a dictionary entry (DE:FA00)
  long o = 0x1E0000 + rw(0x1EFA00 + (long)x * 2);
  int k = rb(o);
  for (int i = 0; i < k;) { int c = rb(o + 1 + i); if (c == 1 || c == 2) { i += 2; continue; } vwfCh(b, c); i++; }
}
static void vwfString(Buf* b, long off) {                      // vwf.c's string: dictionary, controls, variables
  bvazio(b);
  for (int n = 0; n < 600; n++) {
    if (!tem(off)) break;
    int a = rb(off++);
    if (a == 0) break;
    if (a >= 0xA0) vwfCh(b, a);
    else if (a == 1 || a == 2) off++;
    else if (a >= 0x21) vwfEntrada(b, a - 0x21);
    else if (a == 3) off++;
    else if (a >= 5 && a <= 0x0C) bputc(b, '\n');
    else if (a == 0x0D || a == 0x0E || a == 0x0F || a == 0x11 || a == 0x1F || (a >= 0x13 && a <= 0x1D) || a == 0x20) bputc(b, TJ_VAR);
    else if (a == 0x12) {
      int c = rb(off++);
      if (c >= 8) vwfEntrada(b, c - 8 + 0x1F); else if (c == 0 || c == 1) bputc(b, TJ_VAR); else break;
    } else if (a == 0x1E) { for (int i = 0; i < 5; i++) vwfCh(b, rb(0x026146 + i)); }
    else break;
  }
}
static const uint8_t kMenuOps[16] = { 0, 0, 2, 4, 3, 2, 2, 2, 1, 1, 1, 4, 3, 0, 0, 0 };
// The runs of string sid of FF:C457 as menu.c's mRomRun cuts them; simb[k] = the run holds a symbol code (80-9F).
static int menuTrechos(int sid, Buf* runs, int* simb, int cap) {
  long t = 0x3FC457 + 2L * sid;
  long a = 0x3F0000 + rw(t);
  int nr = 0, aberto = 0, nc = 0; uint8_t cur[96];
  for (int it = 0; it < 256; it++) {
    if (!tem(a)) break;
    int c = rb(a++);
    if (c >= 0x80 && c != 0xFF && (aberto || c != 0xEF)) { if (!aberto) { aberto = 1; nc = 0; } if (nc < 96) cur[nc++] = (uint8_t)c; continue; }
    if (aberto) {
      while (nc && cur[nc - 1] == 0xEF) nc--;
      if (nr < cap) { bvazio(&runs[nr]); simb[nr] = 0;
        for (int i = 0; i < nc; i++) { menuCh(&runs[nr], cur[i]); if (cur[i] >= 0x80 && cur[i] <= 0x9F) simb[nr] = 1; } }
      nr++; aberto = 0;
    }
    if (c == 0) break;
    if (c < 0x10) a += kMenuOps[c];
  }
  return nr < cap ? nr : cap;
}

static void montarMapa(void) {
  Buf b;
#ifdef TJ_TABELAS
  long base = (long)CTROMCC_BASE;
  for (int i = 1; i < 242; i++) { nomeRegistro(&b, ctRomCC + i * 11); original(CT_TXT_ITEM, i, b.s); }
  long t0 = 0x0C15C4 - base;
  for (int i = 1; i < 117; i++)
    if (t0 + i * 11 + 11 <= (long)sizeof ctRomCC) { nomeRegistro(&b, ctRomCC + t0 + i * 11); original(CT_TXT_TECNICA, i, b.s); }
#endif
  for (int i = 0; i < 251; i++) {
    uint8_t r[11]; int ok = 1;
    for (int k = 0; k < 11; k++) { long o = 0x0C6500 + i * 11 + k; if (!tem(o)) ok = 0; r[k] = (uint8_t)rb(o); }
    if (ok) { nomeRegistro(&b, r); original(CT_TXT_INIMIGO, i, b.s); }
  }
#ifdef TJ_TABELAS
  for (int i = 0; i < 242; i++) {
    const char* s = CtRomViewMenuDesc(0, i); if (!s) s = ctItemDesc[i];
    bvazio(&b); for (int k = 0; k < 36 && s[k]; k++) vwfCh(&b, (uint8_t)s[k]);
    original(CT_TXT_DESC_ITEM, i, b.s);
  }
  for (int i = 1; i < 121; i++) {
    const char* s = CtRomViewMenuDesc(1, i); if (!s) s = ctTechDesc[i];
    bvazio(&b); for (int k = 0; k < 32 && s[k]; k++) vwfCh(&b, (uint8_t)s[k]);
    original(CT_TXT_DESC_TECNICA, i, b.s);
  }
  for (int pass = 0; pass < 2; pass++)
    for (int i = 0; i < (pass ? 8 : CT_LOADER_CHAPTERS); i++) {
      const char* s = pass ? ctLoaderEra[i] : ctLoaderChapter[i];
      if (!s) continue;
      bvazio(&b);
      for (const unsigned char* q = (const unsigned char*)s; *q; q++) {   // latin-1 -> UTF-8
        char u[3] = { 0 };
        if (*q < 0x80) u[0] = (char)*q; else { u[0] = (char)(0xC0 | *q >> 6); u[1] = (char)(0x80 | (*q & 0x3F)); }
        bput(&b, u);
      }
      original(pass ? CT_TXT_ERA : CT_TXT_CAPITULO, i, b.s);
    }
#endif
  for (int i = 0; i < 112; i++) {
    long o = 0x060000 + rw(0x06F400 + 2L * i);
    if (!tem(o)) continue;
    vwfString(&b, o); original(CT_TXT_LUGAR, i, b.s);
  }
  { static Buf runs[16]; int simb[16];
    for (int sid = 0; sid < 64; sid++) {
      int nr = menuTrechos(sid, runs, simb, 16);
      for (int k = 0; k < nr; k++) {
        if (sid == 15 || sid == 62 || sid == 63 || ((sid == 35 || sid == 36) && k <= 4) || simb[k]) continue;
        original(CT_TXT_ROTULO, sid * 16 + k, runs[k].s);
      }
    } }
#ifdef TJ_TABELAS
  { long cbase = (long)CTROMCFG_BASE;
    for (int k = 0; k < 49; k++) {
      long so = 0x3F0000 + (ctRomCfg[2 * k] | ctRomCfg[2 * k + 1] << 8) - cbase;
      bvazio(&b);
      for (int i = 0; i < 24; i++) { long j = so + i; if (j < 0 || j >= (long)sizeof ctRomCfg || !ctRomCfg[j]) break; menuCh(&b, ctRomCfg[j]); }
      original(CT_TXT_ROTULO, 1024 + k, b.s);
    } }
#endif
  for (int k = 0; k < 4; k++) {
    int ok = 1; for (int i = 0; i < 10; i++) if (!tem(0x02A3BA + k * 10 + i)) ok = 0;
    if (!ok) continue;
    bvazio(&b);
    for (int i = 0; i < 10; i++) { int c = rb(0x02A3BA + k * 10 + i); if (!c) break; menuCh(&b, c); }
    original(CT_TXT_ROTULO, 1100 + k, b.s);
  }
#ifdef TJ_TABELAS
  { char vistos[10][16]; int nv = 0;
    for (int i = 1; i < 242 && nv < 10; i++) {
      nomeRegistro(&b, ctRomCC + i * 11);
      char k1[64]; if (normalizar(b.s, k1, (int)sizeof k1) <= 0) continue;          // only items with a name
      char c[13]; memcpy(c, ctItemCat[i], 12); c[12] = 0;
      char k2[16]; if (normalizar(c, k2, (int)sizeof k2) <= 0) continue;
      int novo = 1; for (int v = 0; v < nv; v++) if (!strcmp(vistos[v], k2)) novo = 0;
      if (novo) { strcpy(vistos[nv], k2); original(CT_TXT_ROTULO, 1110 + nv, k2); nv++; }
    } }
#endif
  for (int k = 0; k < 6; k++) {
    long o = 0x3F0000 + rw(0x3FCF3D + 2L * k);
    if (!tem(o)) continue;
    vwfString(&b, o); original(CT_TXT_ROTULO, 1130 + k, b.s);
  }
  for (int t = 0; t < 2; t++)
    for (int r = 0; r < 6; r++) {
      long o = (t ? 0x0CFA6B : 0x0CFA41) + r * 7L; int ok = 1;
      for (int c = 0; c < 7; c++) if (!tem(o + c)) ok = 0;
      if (!ok) continue;
      bvazio(&b); for (int c = 0; c < 7; c++) menuCh(&b, rb(o + c));
      original(CT_TXT_ROTULO, (t ? 1150 : 1140) + r, b.s);
    }
  for (int i = 0; i < 227; i++) { vwfString(&b, 0x0C0000 + rw(0x0CCBC9 + 2L * i)); original(CT_TXT_BATALHA, i, b.s); }
  for (int i = 0; i < 14; i++) { vwfString(&b, 0x0E0000 + rw(0x0EEF11 + 2L * i)); original(CT_TXT_BATALHA, 256 + i, b.s); }
  static const char* const kNomes[8] = { "Crono", "Marle", "Lucca", "Robo", "Frog", "Ayla", "Magus", "Epoch" };
  for (int i = 0; i < 8; i++) original(CT_TXT_PERSONAGEM, i, kNomes[i]);
  if (g_ncand) qsort(g_cand, (size_t)g_ncand, sizeof *g_cand, candCmp);
  if (g_nmolde) qsort(g_molde, (size_t)g_nmolde, sizeof *g_molde, moldeCmp);
}

// The data is there once the pack and romview's tables are in: the enemy names' table is the witness.
static int dadosProntos(void) { return tem(0x0C6500) && tem(0x3FC457); }

int CtTextoJogoMapa(void) {
  if (!g_ativo) return 0;
  if (!g_mapa) {
    if (!dadosProntos()) return 0;
    mapaLimpar();
    montarMapa();
    g_mapa = 1;
    fprintf(stderr, "[texto] mapa do texto do jogo: %d textos e %d moldes (dos dados do jogador, em memória)\n",
            g_ncand, g_nmolde);
  }
  return g_ncand + g_nmolde;
}

static const Cand* busca(const char* chave, int cat) {
  int lo = 0, hi = g_ncand - 1, ach = -1;
  while (lo <= hi) {                                             // the first candidate of the key = the best one
    int m = (lo + hi) / 2, c = strcmp(chave, g_buf + g_cand[m].chave);
    if (!c) { ach = m; hi = m - 1; } else if (c < 0) hi = m - 1; else lo = m + 1;
  }
  if (ach < 0) return NULL;
  if (cat >= 0)
    for (int i = ach; i < g_ncand && !strcmp(chave, g_buf + g_cand[i].chave); i++) if (g_cand[i].cat == cat) return &g_cand[i];
  return &g_cand[ach];
}

static char g_saida[8][1600]; static int g_nsaida;
static char* saida(void) { char* s = g_saida[g_nsaida]; g_nsaida = (g_nsaida + 1) & 7; s[0] = 0; return s; }

// A variable part: the PT of a known text (a name), else as it came.
static void parteTraduzida(const char* s, size_t n, char* out, size_t cap) {
  char p[512]; if (n >= sizeof p) n = sizeof p - 1;
  memcpy(p, s, n); p[n] = 0;
  const Cand* c = busca(p, -1);
  const char* t = (c && c->pt != TJ_IGUAL) ? g_buf + c->pt : p;
  snprintf(out, cap, "%s", t);
}
static const char* casaMolde(const Molde* m, const char* k) {
  const char* ini[10]; size_t len[10];                          // the variable parts found
  const char* p0 = g_buf + m->ped[0]; size_t l0 = strlen(p0);
  if (strncmp(k, p0, l0)) return NULL;
  const char* q = k + l0;
  const char* last = g_buf + m->ped[m->n - 1]; size_t ll = strlen(last), kl = strlen(k);
  if (kl < l0 + ll || strcmp(k + kl - ll, last)) return NULL;
  const char* fimVars = k + kl - ll;
  for (int i = 1; i < m->n; i++) {
    const char* ped = g_buf + m->ped[i];
    const char* f;
    if (i == m->n - 1) f = fimVars;
    else { if (q + 1 > fimVars) return NULL; f = strstr(q + 1, ped); if (!f || f + strlen(ped) > fimVars) return NULL; }
    if (f <= q) return NULL;                                     // every variable part has at least one character
    ini[i - 1] = q; len[i - 1] = (size_t)(f - q);
    q = f + strlen(ped);
  }
  char* out = saida(); size_t w = 0, cap = sizeof g_saida[0];
  for (const char* r = g_buf + m->pt; *r && w + 1 < cap; r++) {
    if (r[0] == '{' && r[1] >= '1' && r[1] <= '9' && r[2] == '}' && r[1] - '1' < m->n - 1) {
      char t[512]; parteTraduzida(ini[r[1] - '1'], len[r[1] - '1'], t, sizeof t);
      size_t tl = strlen(t); if (w + tl >= cap) break;
      memcpy(out + w, t, tl); w += tl; r += 2; continue;
    }
    out[w++] = *r;
  }
  out[w] = 0;
  return out;
}
static const char* trocaChave(const char* k, int cat, int* manter) {
  *manter = 0;
  const Cand* c = busca(k, cat);
  if (c) { if (c->pt == TJ_IGUAL) { *manter = 1; return NULL; } return g_buf + c->pt; }
  for (int i = 0; i < g_nmolde; i++) { const char* r = casaMolde(&g_molde[i], k); if (r) return r; }
  return NULL;
}

const char* CtTextoJogoTrocarCat(const char* utf8, int cat) {
  if (!g_carregou) CtTextoJogoCarregar();
  if (!g_ativo || !utf8 || !*utf8) return NULL;
  if (!g_mapa && !CtTextoJogoMapa()) return NULL;
  char k[1200];
  int n = normalizar(utf8, k, (int)sizeof k);
  if (n < 2 || !temLetra(k)) return NULL;
  int manter;
  const char* r = trocaChave(k, cat, &manter);
  if (r || manter) return r;
  // a trailing count (":12", " 12", ":  3"): translate the rest and put the count back
  int e = n; while (e > 0 && k[e - 1] >= '0' && k[e - 1] <= '9') e--;
  if (e == n || e == 0) return NULL;
  int s = e; while (s > 0 && (k[s - 1] == ' ' || k[s - 1] == ':')) s--;
  if (s == e) return NULL;
  if (s < 2) return NULL;
  char cab[1200]; memcpy(cab, k, (size_t)s); cab[s] = 0;
  r = trocaChave(cab, cat, &manter);
  if (!r) return NULL;
  char* out = saida();
  snprintf(out, sizeof g_saida[0], "%s%s", r, k + s);
  return out;
}
const char* CtTextoJogoTrocar(const char* utf8) { return CtTextoJogoTrocarCat(utf8, -1); }
