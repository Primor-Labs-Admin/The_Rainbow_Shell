// ct_mods.c -- a ponte de mods do The Rainbow Shell no motor nativo (etapa B4). Ver ct_mods.h e docs/MODS_MOTOR.md.
// Código nosso (The Rainbow Shell), escrito para esta etapa: leitor de JSON mínimo, SHA-256 e a aplicação nas tabelas do romview.
#include "ct_mods.h"
#include "ct_mod_selection.h"
#include "romview.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ROM_SHA1 "de5822f4f2f7a55acb8926d4c0eaa63d5d989312"   // a única ROM aceita (a mesma do setup)

// ---------------------------------------------------------------- SHA-256 (FIPS 180-4)
static const uint32_t K256[64] = {
  0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,0xd807aa98,0x12835b01,
  0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,
  0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,
  0x06ca6351,0x14292967,0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
  0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,0x19a4c116,0x1e376c08,
  0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,
  0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2 };
#define ROR(x, n) (((x) >> (n)) | ((x) << (32 - (n))))
static void shaBlock(uint32_t h[8], const uint8_t b[64]) {
  uint32_t w[64];
  for (int i = 0; i < 16; i++) w[i] = (uint32_t)b[4*i] << 24 | (uint32_t)b[4*i+1] << 16 | (uint32_t)b[4*i+2] << 8 | b[4*i+3];
  for (int i = 16; i < 64; i++) {
    uint32_t s0 = ROR(w[i-15], 7) ^ ROR(w[i-15], 18) ^ (w[i-15] >> 3);
    uint32_t s1 = ROR(w[i-2], 17) ^ ROR(w[i-2], 19) ^ (w[i-2] >> 10);
    w[i] = w[i-16] + s0 + w[i-7] + s1;
  }
  uint32_t a = h[0], bb = h[1], c = h[2], d = h[3], e = h[4], f = h[5], g = h[6], hh = h[7];
  for (int i = 0; i < 64; i++) {
    uint32_t t1 = hh + (ROR(e, 6) ^ ROR(e, 11) ^ ROR(e, 25)) + ((e & f) ^ (~e & g)) + K256[i] + w[i];
    uint32_t t2 = (ROR(a, 2) ^ ROR(a, 13) ^ ROR(a, 22)) + ((a & bb) ^ (a & c) ^ (bb & c));
    hh = g; g = f; f = e; e = d + t1; d = c; c = bb; bb = a; a = t1 + t2;
  }
  h[0] += a; h[1] += bb; h[2] += c; h[3] += d; h[4] += e; h[5] += f; h[6] += g; h[7] += hh;
}
void CtModsSha256Hex(const uint8_t* p, long n, char out[65]) {
  uint32_t h[8] = { 0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19 };
  uint8_t blk[64]; long i = 0;
  for (; i + 64 <= n; i += 64) shaBlock(h, p + i);
  long r = n - i; memset(blk, 0, 64); memcpy(blk, p + i, (size_t)r); blk[r] = 0x80;
  if (r >= 56) { shaBlock(h, blk); memset(blk, 0, 64); }
  uint64_t bits = (uint64_t)n * 8;
  for (int k = 0; k < 8; k++) blk[63 - k] = (uint8_t)(bits >> (8 * k));
  shaBlock(h, blk);
  for (int k = 0; k < 8; k++) sprintf(out + 8 * k, "%08x", h[k]);
  out[64] = 0;
}

/* Opt-in ordered transcript of loader buffers, not all external media. */
#if !defined(_WIN32) || defined(CT_WIN_POSIX)
#include "ct_te_state_store.h"
static uint8_t g_trace[32];
static unsigned g_trace_count,g_trace_failed,g_trace_overlay,g_trace_apply;
static int traceOn(void){const char* s=getenv("CT_TE_STATE_PROBE_FRAME");return s&&*s;}
static void traceEvent(unsigned kind,const char* token,const uint8_t* bytes,size_t n){
  if(!traceOn())return;
  if(!token||strlen(token)>4095||(!bytes&&n)||g_trace_count==UINT32_MAX){g_trace_failed=1;return;}
  uint8_t b[112]={0};memcpy(b,"TRSMOD01",8);memcpy(b+8,g_trace,32);
  CtTeStatePut32(b+40,++g_trace_count);CtTeStatePut32(b+44,kind);
  CtTeSha256((const uint8_t*)token,strlen(token),b+48);
  CtTeSha256(bytes?bytes:(const uint8_t*)"",n,b+80);CtTeSha256(b,sizeof b,g_trace);
}
int CtModsTraceDigest(uint8_t out[32]){
  if(!out)return 0;memset(out,0,32);
  if(!traceOn()||g_trace_failed||!g_trace_overlay||!g_trace_apply||!g_trace_count)return 0;
  memcpy(out,g_trace,32);return 1;
}
#else
static void traceEvent(unsigned kind,const char* token,const uint8_t* bytes,size_t n){(void)kind;(void)token;(void)bytes;(void)n;}
int CtModsTraceDigest(uint8_t out[32]){if(out)memset(out,0,32);return 0;}
#endif

// ---------------------------------------------------------------- JSON mínimo (o suficiente para mod.json)
typedef enum { J_NULL, J_BOOL, J_NUM, J_STR, J_ARR, J_OBJ } JType;
typedef struct J { JType t; double num; char* str; struct J** kid; char** key; int n; } J;
typedef struct { const char* s; int err; } JP;
static void jws(JP* p) { while (*p->s == ' ' || *p->s == '\n' || *p->s == '\r' || *p->s == '\t') p->s++; }
static J* jnew(JType t) { J* j = (J*)calloc(1, sizeof(J)); if (j) j->t = t; return j; }
static void jfree(J* j) {
  if (!j) return;
  for (int i = 0; i < j->n; i++) { jfree(j->kid[i]); if (j->key) free(j->key[i]); }
  free(j->kid); free(j->key); free(j->str); free(j);
}
static char* jstr(JP* p) {                     // p->s em '"'
  size_t cap = 64, n = 0; char* o = (char*)malloc(cap);
  p->s++;
  while (o && *p->s && *p->s != '"') {
    char c = *p->s++;
    if (c == '\\') {
      char e = *p->s++;
      if (e == 'n') c = '\n'; else if (e == 't') c = '\t'; else if (e == 'r') c = '\r';
      else if (e == 'u') {                     // \uXXXX: guarda como UTF-8 (só o plano básico)
        unsigned v = 0;
        for (int k = 0; k < 4 && *p->s; k++) { char x = *p->s++; v = v * 16 + (unsigned)((x >= 'a') ? x - 'a' + 10 : (x >= 'A') ? x - 'A' + 10 : x - '0'); }
        char u[3]; int m = 0;
        if (v < 0x80) u[m++] = (char)v;
        else if (v < 0x800) { u[m++] = (char)(0xC0 | v >> 6); u[m++] = (char)(0x80 | (v & 63)); }
        else { u[m++] = (char)(0xE0 | v >> 12); u[m++] = (char)(0x80 | ((v >> 6) & 63)); u[m++] = (char)(0x80 | (v & 63)); }
        for (int k = 0; k < m; k++) { if (n + 2 > cap) { cap *= 2; o = (char*)realloc(o, cap); if (!o) return NULL; } o[n++] = u[k]; }
        continue;
      } else c = e;
    }
    if (n + 2 > cap) { cap *= 2; o = (char*)realloc(o, cap); if (!o) return NULL; }
    o[n++] = c;
  }
  if (*p->s != '"') { p->err = 1; free(o); return NULL; }
  p->s++;
  if (o) o[n] = 0;
  return o;
}
static J* jval(JP* p, int depth);
static int jpush(J* j, J* kid, char* key) {
  J** nk = (J**)realloc(j->kid, sizeof(J*) * (size_t)(j->n + 1));
  if (!nk) return 0;
  j->kid = nk;
  if (j->t == J_OBJ) { char** kk = (char**)realloc(j->key, sizeof(char*) * (size_t)(j->n + 1)); if (!kk) return 0; j->key = kk; j->key[j->n] = key; }
  j->kid[j->n++] = kid;
  return 1;
}
static J* jval(JP* p, int depth) {
  jws(p);
  if (depth > 64) { p->err = 1; return NULL; }
  char c = *p->s;
  if (c == '{' || c == '[') {
    J* j = jnew(c == '{' ? J_OBJ : J_ARR);
    p->s++; jws(p);
    if (*p->s == (c == '{' ? '}' : ']')) { p->s++; return j; }
    for (;;) {
      char* key = NULL;
      jws(p);
      if (c == '{') {
        if (*p->s != '"') { p->err = 1; break; }
        key = jstr(p); jws(p);
        if (*p->s != ':') { free(key); p->err = 1; break; }
        p->s++;
      }
      J* kid = jval(p, depth + 1);
      if (p->err || !kid || !jpush(j, kid, key)) { jfree(kid); free(key); p->err = 1; break; }
      jws(p);
      if (*p->s == ',') { p->s++; continue; }
      if (*p->s == (c == '{' ? '}' : ']')) { p->s++; return j; }
      p->err = 1; break;
    }
    jfree(j); return NULL;
  }
  if (c == '"') { J* j = jnew(J_STR); j->str = jstr(p); if (p->err) { jfree(j); return NULL; } return j; }
  if (!strncmp(p->s, "true", 4)) { p->s += 4; J* j = jnew(J_BOOL); j->num = 1; return j; }
  if (!strncmp(p->s, "false", 5)) { p->s += 5; return jnew(J_BOOL); }
  if (!strncmp(p->s, "null", 4)) { p->s += 4; return jnew(J_NULL); }
  if (c == '-' || (c >= '0' && c <= '9')) { char* e; double v = strtod(p->s, &e); p->s = e; J* j = jnew(J_NUM); j->num = v; return j; }
  p->err = 1; return NULL;
}
static J* jget(const J* o, const char* key) {
  if (!o || o->t != J_OBJ) return NULL;
  for (int i = 0; i < o->n; i++) if (o->key[i] && !strcmp(o->key[i], key)) return o->kid[i];
  return NULL;
}
static const char* jgets(const J* o, const char* key) { const J* v = jget(o, key); return (v && v->t == J_STR) ? v->str : NULL; }

// ---------------------------------------------------------------- a ponte
static FILE* g_log;
static long g_bytes;                           // bytes trocados no total (todos os mods aceitos)
static void logf_(const char* fmt, const char* a, const char* b, const char* why, long n1, long n2) {
  char line[512];
  snprintf(line, sizeof line, fmt, a, b, why ? why : "", n1, n2);
  fprintf(stderr, "[mods] %s\n", line);
  static int abriu;
  if (!abriu) { abriu = 1; const char* lp = getenv("CT_MODS_LOG"); if (lp && *lp) g_log = fopen(lp, "w"); }
  if (g_log) { fprintf(g_log, "%s\n", line); fflush(g_log); }
}

static char* readAll(const char* path, long* len) {
  FILE* f = fopen(path, "rb");
  if (!f) return NULL;
  if (fseek(f, 0, SEEK_END)) { fclose(f); return NULL; }
  long n = ftell(f);
  if (n < 0 || n > 536870912L || fseek(f, 0, SEEK_SET)) { fclose(f); return NULL; }
  char* b = (char*)malloc((size_t)n + 1);
  if (b && fread(b, 1, (size_t)n, f) != (size_t)n) { free(b); b = NULL; }
  fclose(f);
  if (b) { b[n] = 0; if (len) *len = n; }
  return b;
}

// "BB:AAAA" -> deslocamento no arquivo HiROM (o mesmo cálculo do mods.gd e do tools/ctmodapply.py)
static long addrOff(const char* a) {
  unsigned bank, ad;
  if (!a || sscanf(a, "%2x:%4x", &bank, &ad) != 2) return -1;
  return (long)(((bank & 0x3F) << 16) | ad);
}
static long hexBytes(const char* s, uint8_t** out) {
  long cap = 64, n = 0; uint8_t* o = (uint8_t*)malloc((size_t)cap);
  while (o && s && *s) {
    while (*s == ' ' || *s == '\n' || *s == '\t' || *s == ',') s++;
    if (!*s) break;
    unsigned v; int used = 0;
    if (sscanf(s, "%2x%n", &v, &used) != 1 || used != 2) { free(o); return -1; }
    if (n == cap) { cap *= 2; o = (uint8_t*)realloc(o, (size_t)cap); if (!o) return -1; }
    o[n++] = (uint8_t)v; s += 2;
  }
  *out = o;
  return o ? n : -1;
}

typedef struct { long off; int stride; long n; uint8_t* bytes; } Edit;
static long* g_used; static long g_nused, g_capused;     // bytes já trocados por mods anteriores (conflito)
static int usedHas(long off) { for (long i = 0; i < g_nused; i++) if (g_used[i] == off) return 1; return 0; }
static void usedAdd(long off) {
  if (g_nused == g_capused) { g_capused = g_capused ? g_capused * 2 : 1024; g_used = (long*)realloc(g_used, sizeof(long) * (size_t)g_capused); }
  if (g_used) g_used[g_nused++] = off;
}

// Confere e aplica uma opção inteira; 1 = aplicada, 0 = recusada (nada muda).
static int applyOption(const char* dir, const char* id, const char* opt) {
  char path[1024]; long len = 0;
  snprintf(path, sizeof path, "%s/%s/mod.json", dir, id);
  char* txt = readAll(path, &len);
  if (!txt) { logf_("RECUSADO %s=%s: %s", id, opt, "mod.json nao encontrado", 0, 0); return 0; }
  JP p = { txt, 0 };
  J* root = jval(&p, 0);
  int ok = 0; Edit* ed = NULL; int ned = 0;
  const char* why = NULL;
  if (!root || p.err) { why = "mod.json ilegivel"; goto fim; }
  { const char* sha = jgets(root, "rom_sha1");
    if (!sha || strcmp(sha, ROM_SHA1)) { why = "rom_sha1 de outra ROM"; goto fim; } }
  const J* opts = jget(root, "options"); const J* o = NULL;
  for (int i = 0; opts && opts->t == J_ARR && i < opts->n; i++) { const char* oid = jgets(opts->kid[i], "id"); if (oid && !strcmp(oid, opt)) o = opts->kid[i]; }
  if (!o) { why = "opcao inexistente"; goto fim; }
  if (jget(o, "core")) { why = "pede ajuste de nucleo (core) que o motor nativo ainda nao tem"; goto fim; }
  const J* ps = jget(o, "patches");
  int np = (ps && ps->t == J_ARR) ? ps->n : 0;
  if (!np) { why = "sem troca de tabela suportada"; goto fim; }
  ed = (Edit*)calloc((size_t)(np ? np : 1), sizeof(Edit));
  long top = 0; uint8_t* img = CtRomViewWritable(&top);
  if (np && !img) { why = "o motor nao tem tabelas da ROM carregadas"; goto fim; }
  for (int i = 0; i < np; i++) {
    const J* q = ps->kid[i];
    long off = addrOff(jgets(q, "addr"));
    const J* st = jget(q, "stride"); int stride = (st && st->t == J_NUM) ? (int)st->num : 1;
    const char* orig = jgets(q, "orig_sha256");
    uint8_t* b = NULL; long n = hexBytes(jgets(q, "bytes"), &b);
    if (off < 0 || n <= 0 || !orig || (stride != 1 && stride != 2)) { free(b); why = "troca mal escrita (addr, bytes, stride ou orig_sha256)"; goto fim; }
    ed[ned].off = off; ed[ned].stride = stride; ed[ned].n = n; ed[ned].bytes = b; ned++;
    uint8_t* cur = (uint8_t*)malloc((size_t)n);
    for (long k = 0; k < n; k++) {
      long a = off + k * stride;
      if (a >= top || !CtRomViewHas(a)) { free(cur); why = "byte fora das tabelas que o motor nativo le (a troca nao apareceria)"; goto fim; }
      if (usedHas(a)) { free(cur); why = "outro mod ja trocou este byte"; goto fim; }
      cur[k] = img[a];
    }
    char hx[65]; CtModsSha256Hex(cur, n, hx); free(cur);
    if (strcmp(hx, orig)) { why = "os bytes originais nao conferem (hash)"; goto fim; }
  }
  for (int i = 0; i < ned; i++) {               // tudo conferido: agora troca
    for (long k = 0; k < ed[i].n; k++) { long a = ed[i].off + k * ed[i].stride; img[a] = ed[i].bytes[k]; usedAdd(a); }
    CtRomViewMark(ed[i].off, (ed[i].n - 1) * ed[i].stride + 1);
    g_bytes += ed[i].n;
  }
  { long nb = 0; for (int i = 0; i < ned; i++) nb += ed[i].n;
    logf_("APLICADO %s=%s: %s%ld troca(s), %ld byte(s)", id, opt, "", ned, nb); }
  ok = 1;
fim:
  {char token[110];snprintf(token,sizeof token,"%s=%s",id,opt);
    traceEvent(ok?3u:4u,token,(const uint8_t*)txt,(size_t)len);}
  free(txt);
  if (!ok) logf_("RECUSADO %s=%s: %s", id, opt, why ? why : "?", 0, 0);
  for (int i = 0; i < ned; i++) free(ed[i].bytes);
  free(ed); jfree(root);
  return ok;
}


// ---------------------------------------------------------------- caminho 2: diferenças dos dados (.ctmd)
// tools/ctmodmotor.py monta os dados da ROM do jogador com o mod (uma vez, na máquina dele) e grava só as entradas do
// ct_assets.dat que mudaram, com o hash da entrada pura. Aqui elas entram por cima do contêiner, em memória, ao abrir.
#define OV_MAX 64
static char g_ovMods[OV_MAX][128]; static int g_nOvMods;      // id=opcao já atendidos pelo caminho 2
static int g_ovLogged;
static uint32_t rd32le(const uint8_t* p) { return (uint32_t)(p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24); }
static void wr32le(uint8_t* p, uint32_t v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); p[2] = (uint8_t)(v >> 16); p[3] = (uint8_t)(v >> 24); }

typedef struct { uint32_t type, id; long baseIdx; uint8_t* bytes; long len; uint8_t* mask; int resized; } OvEnt;

static int ovFind(OvEnt* e, int n, uint32_t t, uint32_t id) { for (int i = 0; i < n; i++) if (e[i].type == t && e[i].id == id) return i; return -1; }

// Uma diferença inteira ou nada. Devolve 1 = aplicada; 0 = recusada (why).
static int ovApplyFile(const uint8_t* d, uint32_t count, const uint8_t* f, long fl, OvEnt** ents, int* nent, int* cap,
                       const char** why, long* nbytes, int* nentries) {
  if (fl < 12 || memcmp(f, "CTMD", 4) || rd32le(f + 4) != 1) { *why = "diferenca (.ctmd) ilegivel"; return 0; }
  uint32_t n = rd32le(f + 8); long p = 12;
  if (!n || n > 100000 || (uint64_t)n*52+12>(uint64_t)fl) { *why = "quantidade de entradas invalida"; return 0; }
  // 1a passada: confere tudo (hash da entrada pura, limites, conflito com outro mod)
  for (int pass = 0; pass < 2; pass++) {
    p = 12; long nb = 0; uint64_t lastKey = 0, totalNew = 0;
    for (uint32_t k = 0; k < n; k++) {
      if (p + 12 + 32 + 8 > fl) { *why = "diferenca cortada"; return 0; }
      uint32_t t = rd32le(f + p), id = rd32le(f + p + 4), lp = rd32le(f + p + 8);
      const uint8_t* hsh = f + p + 12; uint32_t ln = rd32le(f + p + 44), nt = rd32le(f + p + 48); p += 52;
      uint64_t key=((uint64_t)t<<32)|id;
      if ((k && key<=lastKey) || ln>134217728u || (totalNew+=ln)>536870912u ||
          (uint64_t)nt*8>(uint64_t)(fl-p)) { *why="entrada duplicada, fora de ordem ou grande demais"; return 0; }
      lastKey=key;
      long bi = -1;
      for (uint32_t i = 0; i < count; i++) { const uint8_t* e = d + 12 + (size_t)i * 16; if (rd32le(e) == t && rd32le(e + 4) == id) { bi = i; break; } }
      if (lp == 0xFFFFFFFFu) { if (bi >= 0) { *why = "a diferenca cria uma entrada que ja existe"; return 0; } }
      else {
        if (bi < 0) { *why = "a entrada pura nao existe nestes dados"; return 0; }
        const uint8_t* e = d + 12 + (size_t)bi * 16;
        if (rd32le(e + 12) != lp) { *why = "dados de outra montagem (tamanho da entrada pura)"; return 0; }
        if (pass == 0) { char hx[65], want[65]; CtModsSha256Hex(d + rd32le(e + 8), lp, hx);
          for (int j = 0; j < 32; j++) sprintf(want + 2 * j, "%02x", hsh[j]);
          if (strcmp(hx, want)) { *why = "dados de outra montagem (hash da entrada pura)"; return 0; } }
      }
      int oi = ovFind(*ents, *nent, t, id);
      int resize = lp == 0xFFFFFFFFu || ln != lp;
      if (pass == 0 && oi >= 0 && (resize || (*ents)[oi].resized)) { *why = "outro mod ja mudou o tamanho desta entrada"; return 0; }
      if (pass == 1 && oi < 0) {                       // a entrada passa a existir no mapa de mudanças
        if (*nent == *cap) {
          int newcap=*cap?*cap*2:64;
          OvEnt* grown=(OvEnt*)realloc(*ents,sizeof(OvEnt)*(size_t)newcap);
          if (!grown) { *why="memoria insuficiente"; return 0; }
          *cap=newcap; *ents=grown;
        }
        OvEnt* o = &(*ents)[(*nent)++]; memset(o, 0, sizeof *o);
        o->type = t; o->id = id; o->baseIdx = bi; o->len = ln; o->resized = resize;
        o->bytes = (uint8_t*)calloc((size_t)(ln ? ln : 1), 1); o->mask = (uint8_t*)calloc((size_t)(ln ? ln : 1), 1);
        if (!o->bytes || !o->mask) { *why="memoria insuficiente"; return 0; }
        if (bi >= 0) { const uint8_t* e = d + 12 + (size_t)bi * 16; memcpy(o->bytes, d + rd32le(e + 8), (size_t)(lp < ln ? lp : ln)); }
        oi = *nent - 1;
      }
      uint64_t end=0;
      for (uint32_t j = 0; j < nt; j++) {
        if (p + 8 > fl) { *why = "diferenca cortada"; return 0; }
        uint32_t pos = rd32le(f + p), c = rd32le(f + p + 4); p += 8;
        if (!c || c>(uint64_t)(fl-p) || (uint64_t)pos+c>ln || pos<end || (resize && pos!=end)) {
          *why="trecho invalido ou sobreposto"; return 0;
        }
        end=(uint64_t)pos+c;
        if (pass == 0 && oi >= 0) for (uint32_t b = 0; b < c; b++) if ((*ents)[oi].mask[pos + b]) { *why = "outro mod ja trocou estes bytes dos dados"; return 0; }
        if (pass == 1) { OvEnt* o = &(*ents)[oi]; memcpy(o->bytes + pos, f + p, c); memset(o->mask + pos, 1, c); }
        p += c; nb += c;
      }
      if ((resize && end!=ln) || (!resize && !nt)) { *why="entrada incompleta"; return 0; }
    }
    if (p!=fl) { *why="bytes extras na diferenca"; return 0; }
    if (pass == 1) { *nbytes = nb; *nentries = (int)n; }
  }
  return 1;
}

static int requireCtmd(void) {
  const char* v = getenv("CT_MODS_REQUIRE_CTMD"); return v && !strcmp(v,"1");
}

// Recheck exact buffers in the native process, not just the frontend.
static int metaEq(const J* obj, const char* key, const char* value) {
  const char* got = jgets(obj,key); return got && !strcmp(got,value);
}
static int metaHash(const J* obj, const char* key, const uint8_t* bytes, long n) {
  char hex[65]; CtModsSha256Hex(bytes,n,hex); return metaEq(obj,key,hex);
}
static int provenance(const char* fp, const char* selection, const char* root,
                      const uint8_t* d, long dl, const uint8_t* diff, long fl) {
  char path[1500]; long n = 0;
  if (snprintf(path,sizeof path,"%s.json",fp) >= (int)sizeof path) return 0;
  char* txt = readAll(path,&n);
  if (!txt || n > 16384 || memchr(txt,0,(size_t)n)) { free(txt); return 0; }
  JP p = {txt,0}; J* meta = jval(&p,0); jws(&p);
  int ok = meta && !p.err && !*p.s && meta->t == J_OBJ && meta->n == 6 &&
    metaEq(meta,"formato","trsctmd/1") && metaEq(meta,"gerador","ctmodmotor-r02c-1") &&
    metaEq(meta,"selecao",selection) && metaHash(meta,"base_sha256",d,dl) &&
    metaHash(meta,"ctmd_sha256",diff,fl);
  const J* mf = jget(meta,"manifestos");
  int count = 0;
  char sel[1100]; snprintf(sel,sizeof sel,"%s",selection);
  char* save = NULL;
  for (char* tok = strtok_r(sel,"+",&save); ok && tok; tok = strtok_r(NULL,"+",&save)) {
    char* eq = strchr(tok,'='); if (!eq) { ok=0; break; }
    *eq=0; count++;
    if (snprintf(path,sizeof path,"%s/%s/mod.json",root,tok) >= (int)sizeof path) { ok=0; break; }
    char* manifest = readAll(path,&n);
    if (!manifest || !metaHash(mf,tok,(const uint8_t*)manifest,n)) ok=0;
    if(ok)traceEvent(9,tok,(const uint8_t*)manifest,(size_t)n);
    free(manifest);
  }
  if (!mf || mf->t != J_OBJ || mf->n != count) ok=0;
  jfree(meta); free(txt); return ok;
}

static void ovDirOf(const char* path, char* out, size_t cap) {
  const char* e = getenv("CT_MODS_DADOS");
  if (e && *e) { snprintf(out, cap, "%s", e); return; }
  const char* s1 = strrchr(path, '/'); const char* s2 = strrchr(path, '\\'); const char* sep = s1 > s2 ? s1 : s2;
  if (sep) snprintf(out, cap, "%.*s/mods", (int)(sep - path), path); else snprintf(out, cap, "mods");
}

static int modsOverlay(uint8_t** data, long* len, const char* path) {
  const char* list = getenv("CT_MODS");
  if (!list || !*list || !data || !*data || !len || *len < 12 || memcmp(*data, "CTAS", 4)) return 0;   // Modo Original
  if (!CtModSelectionValid(list)) { logf_("RECUSADO %s%s: %s", "selecao", "", "lista invalida ou duplicada", 0, 0); return requireCtmd() ? -1 : 0; }
  const char* root = getenv("CT_MODS_DIR");
  if (!root || !*root) { logf_("RECUSADO %s%s: %s", "selecao", "", "raiz externa nao informada", 0, 0); return requireCtmd() ? -1 : 0; }
  const uint8_t* d = *data; uint32_t count = rd32le(d + 8);
  if ((uint64_t)12 + (uint64_t)count * 16 > (uint64_t)*len) return requireCtmd() ? -1 : 0;
  for (uint32_t i=0;i<count;++i) {
    const uint8_t* e=d+12+(size_t)i*16;
    if ((uint64_t)rd32le(e+8)+rd32le(e+12) > (uint64_t)*len) return requireCtmd() ? -1 : 0;
  }
  char dir[1024]; ovDirOf(path ? path : "ct_assets.dat", dir, sizeof dir);
  OvEnt* ents = NULL; int nent = 0, cap = 0, used = 0, logNow = !g_ovLogged;
  char buf[4096]; snprintf(buf, sizeof buf, "%s", list);
  // B5: mods montados JUNTOS (tools/ctmodmotor.py montar A=x+B=y): dois mods que mudam a mesma entrada dos dados (o
  // mesmo texto decodificado, a mesma tabela) não se somam por diferenças separadas -- a ponte recusa o segundo --, então
  // a montagem conjunta grava uma diferença só, com o nome dos mods em ordem alfabética ligados por '+'. Se ela existe
  // para a lista pedida, vale ela (e só ela) por todos esses mods.
  char junto[1100] = ""; int nj = 0;
  { char tmp[4096], *tk[32]; snprintf(tmp, sizeof tmp, "%s", list);
    for (char* t = strtok(tmp, ","); t && nj < 32; t = strtok(NULL, ",")) { while (*t == ' ') t++; if (strchr(t, '=')) tk[nj++] = t; }
    for (int i = 1; i < nj; i++) for (int k = i; k > 0 && strcmp(tk[k - 1], tk[k]) > 0; k--) { char* x = tk[k]; tk[k] = tk[k - 1]; tk[k - 1] = x; }
    size_t total = nj > 0 ? (size_t)(nj - 1) : 0;
    for (int i = 0; i < nj; i++) total += strlen(tk[i]);
    if (nj > 1 && total > 250) {
      logf_("AVISO %s%s: %s", "conjunto", "", "nome CTMD composto excede limite; somente diferenças individuais serão consideradas", 0, 0);
    }
    for (int i = 0; i < nj && nj > 1 && total <= 250; i++) { size_t l = strlen(junto); snprintf(junto + l, sizeof junto - l, "%s%s", i ? "+" : "", tk[i]); }
    if (nj > 1 && total <= 250) { char fp[2200]; snprintf(fp, sizeof fp, "%s/%s.ctmd", dir, junto);
      FILE* t = fopen(fp, "rb"); if (t) { fclose(t); snprintf(buf, sizeof buf, "%s", junto); } else junto[0] = 0; }
    else junto[0] = 0; }
  if (requireCtmd() && nj > 1 && !junto[0]) {
    logf_("RECUSADO %s%s: %s", "conjunto", "", "montagem conjunta ausente", 0, 0);
    return -1;
  }
  for (char* tok = strtok(buf, ","); tok; tok = strtok(NULL, ",")) {
    while (*tok == ' ') tok++;
    if (!strchr(tok, '=')) continue;
    char fp[1300]; snprintf(fp, sizeof fp, "%s/%s.ctmd", dir, tok);
    long fl = 0; char* f = readAll(fp, &fl);
    if (!f) {
      if (requireCtmd()) { logf_("RECUSADO %s%s: %s", tok, "", "diferenca local ausente", 0, 0); return -1; }
      continue;
    }
    if (requireCtmd() && !provenance(fp,tok,root,d,*len,(const uint8_t*)f,fl)) {
      free(f); logf_("RECUSADO %s%s: %s",tok,"","proveniencia CTMD invalida",0,0); return -1;
    }
    const char* why = NULL; long nb = 0; int ne = 0;
    int ok = ovApplyFile(d, count, (const uint8_t*)f, fl, &ents, &nent, &cap, &why, &nb, &ne);
    traceEvent(ok?1u:2u,tok,(const uint8_t*)f,(size_t)fl);
    free(f);
    if (ok || (!requireCtmd() && !junto[0])) {                              // (junto: cada mod da lista conta como tratado pelos dados)
      char one[1100]; snprintf(one, sizeof one, "%s", tok);
      char* save = NULL;
      for (char* m = strtok_r(one, "+", &save); m; m = strtok_r(NULL, "+", &save)) {
        if (g_nOvMods >= OV_MAX) break;
        int seen = 0; for (int i = 0; i < g_nOvMods; i++) if (!strcmp(g_ovMods[i], m)) seen = 1;
        if (!seen) snprintf(g_ovMods[g_nOvMods++], sizeof g_ovMods[0], "%s", m);
      } }
    if (logNow) {
      char a[160]; snprintf(a, sizeof a, "%s", tok);
      if (ok) logf_("APLICADO %s (dados): %s%s%ld entrada(s), %ld byte(s) novos", a, "", "", ne, nb);
      else logf_("RECUSADO %s (dados): %s", a, why ? why : "?", "", 0, 0);
    }
    used += ok;
    if (!ok) {
      for (int i=0;i<nent;++i) { free(ents[i].bytes); free(ents[i].mask); }
      free(ents); return -1;
    }
  }
  g_ovLogged = 1;
  if (!nent) { free(ents); return used; }
  // novo contêiner: mesmo diretório (entradas novas no fim), conteúdos trocados no lugar dos puros
  uint32_t extra = 0; for (int i = 0; i < nent; i++) if (ents[i].baseIdx < 0) extra++;
  uint32_t nc = count + extra; uint64_t tot = 12 + (uint64_t)nc * 16;
  for (uint32_t i = 0; i < count; i++) { const uint8_t* e = d + 12 + (size_t)i * 16; tot += rd32le(e + 12); }
  for (int i = 0; i < nent; i++) tot += (uint64_t)ents[i].len;
  uint8_t* o = (tot<=536870912u && nc<=100000) ? (uint8_t*)malloc((size_t)tot) : NULL;
  if (!o) { for (int i = 0; i < nent; i++) { free(ents[i].bytes); free(ents[i].mask); } free(ents); return requireCtmd() ? -1 : 0; }
  memcpy(o, d, 12); wr32le(o + 8, nc);
  uint64_t at = 12 + (uint64_t)nc * 16;
  for (uint32_t i = 0; i < count; i++) {
    const uint8_t* e = d + 12 + (size_t)i * 16; uint8_t* oe = o + 12 + (size_t)i * 16;
    memcpy(oe, e, 8);
    const uint8_t* src = d + rd32le(e + 8); uint32_t ln = rd32le(e + 12);
    for (int k = 0; k < nent; k++) if (ents[k].baseIdx == (long)i) { src = ents[k].bytes; ln = (uint32_t)ents[k].len; break; }
    memcpy(o + at, src, ln); wr32le(oe + 8, (uint32_t)at); wr32le(oe + 12, ln); at += ln;
  }
  uint32_t j = count;
  for (int k = 0; k < nent; k++) if (ents[k].baseIdx < 0) {
    uint8_t* oe = o + 12 + (size_t)j++ * 16; wr32le(oe, ents[k].type); wr32le(oe + 4, ents[k].id);
    memcpy(o + at, ents[k].bytes, (size_t)ents[k].len); wr32le(oe + 8, (uint32_t)at); wr32le(oe + 12, (uint32_t)ents[k].len); at += (uint64_t)ents[k].len;
  }
  for (int i = 0; i < nent; i++) { free(ents[i].bytes); free(ents[i].mask); }
  free(ents);
  free(*data); *data = o; *len = (long)at;
  return used;
}

static int ovHandled(const char* tok) { for (int i = 0; i < g_nOvMods; i++) if (!strcmp(g_ovMods[i], tok)) return 1; return 0; }

static int modsApply(void) {
  const char* list = getenv("CT_MODS");
  if (!list || !*list) return 0;               // Modo Original: nada muda
  if (!CtModSelectionValid(list)) { logf_("RECUSADO %s%s: %s", "selecao", "", "lista invalida ou duplicada", 0, 0); return 0; }
  const char* dir = getenv("CT_MODS_DIR");
  if (!dir || !*dir) { logf_("RECUSADO %s%s: %s", "selecao", "", "raiz externa nao informada", 0, 0); return 0; }
  atexit(CtModsFinish);
  int applied = 0, asked = 0;
  char buf[4096]; snprintf(buf, sizeof buf, "%s", list);
  for (char* tok = strtok(buf, ","); tok; tok = strtok(NULL, ",")) {
    while (*tok == ' ') tok++;
    char* eq = strchr(tok, '=');
    if (!eq) { logf_("RECUSADO %s%s: %s", tok, "", "falta =opcao", 0, 0); asked++; continue; }
    if (ovHandled(tok)) { asked++; continue; }      // já entrou pelas diferenças dos dados (caminho 2)
    if (requireCtmd()) { logf_("RECUSADO %s%s: %s", tok, "", "montagem CTMD nao confirmada; sem fallback", 0, 0); asked++; continue; }
    *eq = 0; asked++;
    applied += applyOption(dir, tok, eq + 1);
  }
  char s[64]; snprintf(s, sizeof s, "%d de %d pelas tabelas, %d pelos dados", applied, asked - g_nOvMods, g_nOvMods);
  logf_("RESUMO mods: %s%s%s, %ld byte(s) trocados nas tabelas", s, "", "", g_bytes, 0);
  return applied;
}

int CtModsOverlay(uint8_t** data,long* len,const char* path){
  const char* selection=getenv("CT_MODS");traceEvent(5,selection?selection:"",NULL,0);
  int result=modsOverlay(data,len,path);
#if !defined(_WIN32) || defined(CT_WIN_POSIX)
  if(traceOn()){
    if(result<0||!data||!*data||!len||*len<12||memcmp(*data,"CTAS",4)||!CtModSelectionValid(selection))g_trace_failed=1;
    else g_trace_overlay=1;
    if(!g_trace_failed)traceEvent(6,selection?selection:"",*data,(size_t)*len);
  }
#endif
  return result;
}
int CtModsApply(void){
  const char* selection=getenv("CT_MODS");traceEvent(7,selection?selection:"",NULL,0);
  int result=modsApply();
#if !defined(_WIN32) || defined(CT_WIN_POSIX)
  if(traceOn()){
    if(!CtModSelectionValid(selection))g_trace_failed=1;
    else g_trace_apply=1;
    uint8_t n[4];CtTeStatePut32(n,(uint32_t)result);traceEvent(8,selection?selection:"",n,sizeof n);
  }
#endif
  return result;
}

long CtModsReads(void) { return CtRomViewMarkedReads(); }

void CtModsFinish(void) {
  const char* list = getenv("CT_MODS");
  if (!list || !*list) return;
  char s[32]; snprintf(s, sizeof s, "%ld", CtModsReads());
  logf_("LEITURAS de bytes trocados por mods: %s%s%s", s, "", "", 0, 0);
  if (g_log) { fclose(g_log); g_log = NULL; }
}
