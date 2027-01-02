/* Mapa da memória: ver ct_memoria.h e docs/PAINEL_DE_RECURSOS.md. */
#if defined(__linux__) && !defined(_GNU_SOURCE)
#define _GNU_SOURCE
#endif
#include "ct_memoria.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef CT_MEMORIA_WRAP
#ifdef _WIN32
#include <windows.h>
static SRWLOCK g_trava = SRWLOCK_INIT;
#define TRAVA() AcquireSRWLockExclusive(&g_trava)
#define SOLTA() ReleaseSRWLockExclusive(&g_trava)
static double agoraS(void) { return (double)GetTickCount64() / 1e3; }
#else
#include <dlfcn.h>
#include <execinfo.h>
#include <pthread.h>
#include <time.h>
static pthread_mutex_t g_trava = PTHREAD_MUTEX_INITIALIZER;
#define TRAVA() pthread_mutex_lock(&g_trava)
#define SOLTA() pthread_mutex_unlock(&g_trava)
static double agoraS(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (double)t.tv_sec + (double)t.tv_nsec / 1e9; }
extern const char __executable_start[]; extern char __data_start[], _end[];
#endif

void* __real_malloc(size_t n); void* __real_calloc(size_t a, size_t b); void* __real_realloc(void* p, size_t n); void __real_free(void* p);

enum { FUNDO = 20, GUARDA = 16, ERROS = 32, SOLTOS = 1 << 14, MAPA = 4000, PONTAS = 200, CONFERE = 1 << 16 };
#define QUARENTENA ((size_t)64 << 20)
typedef struct { uintptr_t pc[FUNDO]; int n; uint64_t h; size_t bytes, pico, novos, tudo, perdidos; unsigned blocos, blocosNovos, blocosPerdidos; uint64_t vezes; } Lugar;   /* quem reserva: uma pilha */
typedef struct { uintptr_t p; size_t n; unsigned lugar; float s; uint8_t guarda, novo, visto; } Bloco;
typedef struct { uintptr_t p; size_t n; unsigned reservou, soltou; } Solto;   /* solto pelo jogo, ainda não devolvido ao sistema */
typedef struct { int tipo; uintptr_t p; size_t n; unsigned reservou, soltou; } Erro;   /* 1 escrita fora, 2 free repetido, 3 escrita depois do free */
typedef struct { int global; uintptr_t onde; size_t desloc; uintptr_t alvo; unsigned reservou, soltou; } Ponta;   /* ponteiro para bloco já solto */
static Bloco* g_b; static size_t g_bMax, g_bN;             /* tabela por endereço (potência de 2) */
static Lugar* g_l; static unsigned g_lMax, g_lN; static unsigned* g_lt; static unsigned g_ltMax;
/* A quarentena (modo 2): uma fila com os últimos blocos soltos. Enquanto estão nela o endereço não é reusado, então um ponteiro
 * para ele é mesmo um ponteiro solto, e quem escrever lá estraga o 0xDD e é pego quando o bloco sai. */
static Solto g_solto[SOLTOS]; static unsigned g_soltoN, g_soltoIni; static size_t g_preso;
static Erro g_erro[ERROS]; static unsigned g_erroN;
static size_t g_bytes, g_pico; static uint64_t g_reservas, g_solturas, g_alheios; static double g_t0, g_marca;
static volatile int g_modo; static int g_semMemoria;
/* Por fio: o que o próprio mapa reserva não entra nele. (No MinGW, _Thread_local chama malloc na primeira vez em cada fio, e
 * entraria aqui sem fim: no Windows, a TLS do sistema.) */
#ifdef _WIN32
static DWORD g_dentro = TLS_OUT_OF_INDEXES;
static int dentro(void) { const DWORD e = GetLastError(); const int v = TlsGetValue(g_dentro) != NULL; SetLastError(e); return v; }
#define DENTRO() dentro()
#define ENTRA(v) TlsSetValue(g_dentro, (v) ? (void*)1 : NULL)
#else
static _Thread_local int g_dentro;
#define DENTRO() g_dentro
#define ENTRA(v) (g_dentro = (v))
#endif

static size_t espalha(uintptr_t p) { uint64_t h = (uint64_t)p * 0x9E3779B97F4A7C15ull; return (size_t)(h ^ (h >> 32)); }

/* ---- tabelas (com a trava na mão) ---- */
static void cresceB(void) {
  const size_t max = g_bMax ? g_bMax * 2 : 1 << 16; Bloco* b = __real_calloc(max, sizeof *b); if (!b) { g_semMemoria = 1; return; }
  for (size_t i = 0; i < g_bMax; i++) if (g_b[i].p) { size_t k = espalha(g_b[i].p) & (max - 1); while (b[k].p) k = (k + 1) & (max - 1); b[k] = g_b[i]; }
  __real_free(g_b); g_b = b; g_bMax = max;
}
static Bloco* achaB(uintptr_t p) {
  if (!g_bMax) return NULL;
  for (size_t k = espalha(p) & (g_bMax - 1); g_b[k].p; k = (k + 1) & (g_bMax - 1)) if (g_b[k].p == p) return &g_b[k];
  return NULL;
}
static void tiraB(Bloco* b) {                              /* (fecha o buraco: quem vinha depois volta uma casa) */
  size_t i = (size_t)(b - g_b), j = i;
  for (;;) {
    j = (j + 1) & (g_bMax - 1); if (!g_b[j].p) break;
    const size_t k = espalha(g_b[j].p) & (g_bMax - 1);
    if (((j - k) & (g_bMax - 1)) >= ((j - i) & (g_bMax - 1))) { g_b[i] = g_b[j]; i = j; }
  }
  g_b[i].p = 0; g_bN--;
}
static unsigned lugarDe(const uintptr_t* pc, int n) {
  uint64_t h = 1469598103934665603ull; for (int i = 0; i < n; i++) h = (h ^ pc[i]) * 1099511628211ull;
  h ^= h >> 31;
  if (g_lN * 2 >= g_ltMax) {
    const unsigned max = g_ltMax ? g_ltMax * 2 : 1 << 13; unsigned* t = __real_calloc(max, sizeof *t); if (!t) { g_semMemoria = 1; return 0; }
    for (unsigned i = 0; i < g_lN; i++) { unsigned k = (unsigned)g_l[i].h & (max - 1); while (t[k]) k = (k + 1) & (max - 1); t[k] = i + 1; }
    __real_free(g_lt); g_lt = t; g_ltMax = max;
  }
  unsigned k = (unsigned)h & (g_ltMax - 1);
  for (; g_lt[k]; k = (k + 1) & (g_ltMax - 1)) { Lugar* l = &g_l[g_lt[k] - 1]; if (l->h == h && l->n == n && !memcmp(l->pc, pc, (size_t)n * sizeof *pc)) return g_lt[k] - 1; }
  if (g_lN == g_lMax) {
    const unsigned max = g_lMax ? g_lMax * 2 : 1024; Lugar* l = __real_realloc(g_l, max * sizeof *l); if (!l) { g_semMemoria = 1; return 0; }
    g_l = l; g_lMax = max;
  }
  Lugar* l = &g_l[g_lN]; memset(l, 0, sizeof *l); l->h = h; l->n = n; memcpy(l->pc, pc, (size_t)n * sizeof *pc);
  g_lt[k] = ++g_lN; return g_lN - 1;
}
static void erro(int tipo, uintptr_t p, size_t n, unsigned reservou, unsigned soltou) {
  for (unsigned i = 0; i < g_erroN && i < ERROS; i++) if (g_erro[i].tipo == tipo && g_erro[i].reservou == reservou && g_erro[i].soltou == soltou) return;
  if (g_erroN < ERROS) g_erro[g_erroN] = (Erro){ tipo, p, n, reservou, soltou };
  g_erroN++;
}
static int guardaBoa(const Bloco* b) { const uint8_t* g = (const uint8_t*)b->p + b->n; for (int i = 0; i < GUARDA; i++) if (g[i] != 0xFD) return 0; return 1; }

static int sujeiraBoa(const Solto* s) { const uint8_t* q = (const uint8_t*)s->p; const size_t n = s->n < CONFERE ? s->n : CONFERE; for (size_t i = 0; i < n; i++) if (q[i] != 0xDD) return 0; return 1; }
static void prende(uintptr_t p, size_t n, unsigned reservou, unsigned soltou) {
  memset((void*)p, 0xDD, n); g_solto[g_soltoN++ & (SOLTOS - 1)] = (Solto){ p, n, reservou, soltou }; g_preso += n;
  while (g_soltoN - g_soltoIni >= SOLTOS || (g_preso > QUARENTENA && g_soltoN - g_soltoIni > 1)) {
    const Solto s = g_solto[g_soltoIni++ & (SOLTOS - 1)]; g_preso -= s.n; if (!sujeiraBoa(&s)) erro(3, s.p, s.n, s.reservou, s.soltou);
    __real_free((void*)s.p);
  }
}

/* ---- a pilha de quem chamou ---- */
#define FORA __attribute__((noinline))
static FORA int pilha(uintptr_t* pc) {                     /* (sem esta função, sem entra/sai e sem o __wrap_) */
  void* b[FUNDO + 6]; int n = 0;
#ifdef _WIN32
  n = (int)RtlCaptureStackBackTrace(3, FUNDO, b, NULL); const int pula = 0;
#else
  n = backtrace(b, FUNDO + 3); const int pula = 3;
#endif
  int k = 0; for (int i = pula; i < n && k < FUNDO; i++) pc[k++] = (uintptr_t)b[i] - 1;
  return k;
}
static FORA void entra(void* p, size_t n, int guarda) {
  if (!p) return;
  uintptr_t pc[FUNDO]; const int k = pilha(pc);
  if (guarda) memset((uint8_t*)p + n, 0xFD, GUARDA);
  TRAVA();
  if (!g_modo) { SOLTA(); return; }                        /* (desligaram enquanto este fio reservava) */
  if (g_bN * 4 >= g_bMax * 3) cresceB();
  if (!g_semMemoria) {
    const unsigned l = lugarDe(pc, k); Bloco* v = achaB((uintptr_t)p); if (v) tiraB(v);   /* (solto por quem não passa por aqui) */
    size_t i = espalha((uintptr_t)p) & (g_bMax - 1); while (g_b[i].p) i = (i + 1) & (g_bMax - 1);
    g_b[i] = (Bloco){ (uintptr_t)p, n, l, (float)(agoraS() - g_t0), (uint8_t)guarda, 1, 0 }; g_bN++;
    if (l < g_lN) { Lugar* q = &g_l[l]; q->bytes += n; q->blocos++; q->novos += n; q->blocosNovos++; q->vezes++; q->tudo += n; if (q->bytes > q->pico) q->pico = q->bytes; }
    g_bytes += n; g_reservas++; if (g_bytes > g_pico) g_pico = g_bytes;
  }
  SOLTA();
}
/* Tira o bloco do mapa. Devolve 1 se o free de verdade deve acontecer já. */
static FORA int sai(void* p) {
  uintptr_t pc[FUNDO]; const int k = pilha(pc); int solta = 1;
  TRAVA();
  if (!g_modo) { SOLTA(); return 1; }
  const Bloco* b = achaB((uintptr_t)p);
  if (b) {
    const unsigned l = b->guarda ? lugarDe(pc, k) : 0;     /* (antes de q: a lista de lugares pode mudar de endereço) */
    Lugar* q = &g_l[b->lugar]; q->bytes -= b->n; q->blocos--; if (b->novo) { q->novos -= b->n; q->blocosNovos--; }
    g_bytes -= b->n; g_solturas++;
    if (b->guarda) {
      if (!guardaBoa(b)) erro(1, b->p, b->n, b->lugar, l);
      prende(b->p, b->n, b->lugar, l); solta = 0;
    }
    tiraB((Bloco*)b);
  } else if (g_modo == 2) {
    for (unsigned i = g_soltoN; i-- != g_soltoIni;) {
      const Solto s = g_solto[i & (SOLTOS - 1)];
      if (s.p == (uintptr_t)p) { erro(2, s.p, 0, s.reservou, lugarDe(pc, k)); solta = 0; break; }   /* (soltar de novo derrubaria o jogo antes do relatório) */
    }
    g_alheios += (unsigned)solta;
  }
  SOLTA(); return solta;
}

/* ---- no lugar de malloc e companhia ---- */
#define FOLGA (g_modo == 2 ? GUARDA : 0)
FORA void* __wrap_malloc(size_t n) {
  if (!g_modo || DENTRO() || n > SIZE_MAX - GUARDA) return __real_malloc(n);
  ENTRA(1); const int f = FOLGA; void* p = __real_malloc(n + (size_t)f); entra(p, n, f != 0); ENTRA(0); return p;
}
FORA void* __wrap_calloc(size_t a, size_t b) {
  if (!g_modo || DENTRO() || (b && a > (SIZE_MAX - GUARDA) / b)) return __real_calloc(a, b);
  ENTRA(1); const int f = FOLGA; void* p = __real_calloc(1, a * b + (size_t)f); entra(p, a * b, f != 0); ENTRA(0); return p;
}
FORA void __wrap_free(void* p) {
  if (!p || !g_modo || DENTRO()) { __real_free(p); return; }
  ENTRA(1); if (sai(p)) __real_free(p);
  ENTRA(0);
}
FORA void* __wrap_realloc(void* p, size_t n) {
  if (!g_modo || DENTRO() || n > SIZE_MAX - GUARDA) return __real_realloc(p, n);
  ENTRA(1); void* r = NULL; const int f = FOLGA;
  if (p && !n) { if (sai(p)) __real_free(p); }
  else {
    size_t antes = 0; int tinha = 0, havia = 0;
    TRAVA(); const Bloco* b = p ? achaB((uintptr_t)p) : NULL; if (b) { antes = b->n; tinha = b->guarda; havia = 1; } SOLTA();
    if (tinha) {                                           /* (com guardas: bloco novo, e o velho vai para a quarentena) */
      r = __real_malloc(n + (size_t)f); if (r) { memcpy(r, p, antes < n ? antes : n); entra(r, n, f != 0); if (sai(p)) __real_free(p); }
    } else if (!p || sai(p)) {                                 /* (sai antes: outro fio pode receber o endereço velho) */
      r = __real_realloc(p, n + (size_t)f); if (r) entra(r, n, f != 0); else if (havia) entra(p, antes, 0);
    }
  }
  ENTRA(0); return r;
}
FORA char* __wrap_strdup(const char* s) { const size_t n = strlen(s) + 1; char* p = __wrap_malloc(n); if (p) memcpy(p, s, n); return p; }

/* ---- pedidos ---- */
int CtMemModo(void) { return g_modo; }
void CtMemMarca(void) {
  TRAVA(); g_marca = agoraS() - g_t0;
  for (size_t i = 0; i < g_bMax; i++) g_b[i].novo = 0;
  for (unsigned i = 0; i < g_lN; i++) g_l[i].novos = g_l[i].blocosNovos = 0;
  SOLTA();
}
int CtMemLiga(int guardas) {
  if (g_modo) return 1;
#ifndef _WIN32
  void* b[4]; (void)backtrace(b, 4);                       /* (a primeira carrega a libgcc, que reserva) */
#endif
#ifdef _WIN32
  if (g_dentro == TLS_OUT_OF_INDEXES && (g_dentro = TlsAlloc()) == TLS_OUT_OF_INDEXES) return 0;
#endif
  g_t0 = agoraS(); g_marca = 0; g_modo = guardas ? 2 : 1; return 1;
}
void CtMemDesliga(void) {
  TRAVA();
  if (g_modo == 1) {
    g_modo = 0; __real_free(g_b); __real_free(g_l); __real_free(g_lt); g_b = NULL; g_l = NULL; g_lt = NULL;
    g_bMax = g_bN = g_bytes = g_pico = 0; g_lMax = g_lN = g_ltMax = 0; g_reservas = g_solturas = g_alheios = 0; g_erroN = 0; g_semMemoria = 0;
  }
  SOLTA();
}
static int confere(void) {
  int n = 0;
  for (size_t i = 0; i < g_bMax; i++) if (g_b[i].p && g_b[i].guarda && !guardaBoa(&g_b[i])) { n++; erro(1, g_b[i].p, g_b[i].n, g_b[i].lugar, g_b[i].lugar); }
  for (unsigned i = g_soltoIni; i != g_soltoN; i++) { const Solto s = g_solto[i & (SOLTOS - 1)]; if (!sujeiraBoa(&s)) { n++; erro(3, s.p, s.n, s.reservou, s.soltou); } }
  return n;
}
int CtMemConfere(void) { TRAVA(); const int n = confere(); SOLTA(); return n; }

/* ---- a varredura (com a trava na mão: nenhum bloco do mapa some no meio) ---- */
typedef struct { Bloco* b; size_t nb; size_t* fila; size_t nf; Solto* s; size_t ns; Ponta* q; int nq; uintptr_t ini; } Varre;
static int porEndereco(const void* a, const void* b) { const uintptr_t x = ((const Bloco*)a)->p, y = ((const Bloco*)b)->p; return x > y ? 1 : x < y ? -1 : 0; }
static int porSolto(const void* a, const void* b) { const uintptr_t x = ((const Solto*)a)->p, y = ((const Solto*)b)->p; return x > y ? 1 : x < y ? -1 : 0; }
/* Cada palavra de [de, ate) que aponta para dentro de um bloco o alcança; a que é o começo de um bloco solto é uma ponta. */
static FORA void varrePedaco(Varre* v, uintptr_t de, uintptr_t ate, int global, unsigned dono) {
  if (!v->nb) return;
  const uintptr_t lo = v->b[0].p, hi = v->b[v->nb - 1].p + v->b[v->nb - 1].n, slo = v->ns ? v->s[0].p : 1, shi = v->ns ? v->s[v->ns - 1].p : 0, ini = de;
  for (de = (de + 7) & ~(uintptr_t)7; de + 8 <= ate; de += 8) {
    if (de >= (uintptr_t)g_solto && de < (uintptr_t)(g_solto + SOLTOS)) { de = (uintptr_t)(g_solto + SOLTOS) - 8; continue; }
    if (de >= (uintptr_t)g_erro && de < (uintptr_t)(g_erro + ERROS)) continue;
    const uintptr_t x = *(const volatile uintptr_t*)de;
    if (x >= lo && x <= hi) {
      size_t a = 0, b = v->nb; while (a < b) { const size_t m = (a + b) / 2; if (v->b[m].p <= x) a = m + 1; else b = m; }
      if (a && x <= v->b[a - 1].p + v->b[a - 1].n) { if (!v->b[a - 1].visto) { v->b[a - 1].visto = 1; v->fila[v->nf++] = a - 1; } continue; }   /* (<=: um ponteiro para o fim ainda é de quem o tem) */
    }
    if (x >= slo && x <= shi && v->nq < PONTAS) {
      size_t a = 0, b = v->ns; while (a < b) { const size_t m = (a + b) / 2; if (v->s[m].p < x) a = m + 1; else b = m; }
      if (a < v->ns && v->s[a].p == x) {
        int ja = 0; for (int i = 0; i < v->nq && !ja; i++) ja = !global && !v->q[i].global && v->q[i].onde == dono && v->q[i].reservou == v->s[a].reservou;
        if (!ja) v->q[v->nq++] = (Ponta){ global, global ? de - v->ini : dono, global ? 0 : de - ini, x, v->s[a].reservou, v->s[a].soltou };
      }
    }
  }
}
static void varreTudo(Varre* v, uintptr_t quadro) {
  qsort(v->b, v->nb, sizeof *v->b, porEndereco);
  for (unsigned i = g_soltoIni; i != g_soltoN; i++) v->s[v->ns++] = g_solto[i & (SOLTOS - 1)];
  qsort(v->s, v->ns, sizeof *v->s, porSolto);
#ifdef _WIN32
  const IMAGE_NT_HEADERS* h = (const IMAGE_NT_HEADERS*)(v->ini + (uintptr_t)((const IMAGE_DOS_HEADER*)v->ini)->e_lfanew);
  const IMAGE_SECTION_HEADER* s = IMAGE_FIRST_SECTION(h);
  for (int i = 0; i < h->FileHeader.NumberOfSections; i++) if (s[i].Characteristics & IMAGE_SCN_MEM_WRITE) varrePedaco(v, v->ini + s[i].VirtualAddress, v->ini + s[i].VirtualAddress + s[i].Misc.VirtualSize, 1, 0);
  const uintptr_t topoPilha = (uintptr_t)((NT_TIB*)NtCurrentTeb())->StackBase;
#else
  varrePedaco(v, (uintptr_t)__data_start, (uintptr_t)_end, 1, 0);
  uintptr_t topoPilha = quadro; pthread_attr_t a; void* base; size_t tam;
  if (!pthread_getattr_np(pthread_self(), &a)) { if (!pthread_attr_getstack(&a, &base, &tam)) topoPilha = (uintptr_t)base + tam; pthread_attr_destroy(&a); }
#endif
  const int nq = v->nq; varrePedaco(v, quadro, topoPilha, 0, ~0u); v->nq = nq;   /* (a pilha alcança blocos, mas o lixo dela não é ponta) */
  while (v->nf) { const Bloco b = v->b[v->fila[--v->nf]]; varrePedaco(v, b.p, b.p + b.n, 0, b.lugar); }
  for (unsigned i = 0; i < g_lN; i++) g_l[i].perdidos = g_l[i].blocosPerdidos = 0;
  for (size_t i = 0; i < v->nb; i++) if (!v->b[i].visto) { g_l[v->b[i].lugar].perdidos += v->b[i].n; g_l[v->b[i].lugar].blocosPerdidos++; }
}

static uintptr_t modulo(uintptr_t pc, char* nome, size_t max) {
  char p[512] = ""; uintptr_t ini = 0;
#ifdef _WIN32
  HMODULE m = NULL; if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCSTR)pc, &m) && GetModuleFileNameA(m, p, sizeof p)) ini = (uintptr_t)m;
#else
  Dl_info d; if (dladdr((void*)pc, &d) && d.dli_fname) { snprintf(p, sizeof p, "%s", d.dli_fname); ini = (uintptr_t)d.dli_fbase; }
#endif
  const char* b = p; for (const char* c = p; *c; c++) if (*c == '/' || *c == '\\') b = c + 1;
  snprintf(nome, max, "%.63s", *b ? b : "?"); return ini;
}
static int maior(const void* a, const void* b) { const size_t x = ((const Bloco*)a)->n, y = ((const Bloco*)b)->n; return x < y ? 1 : x > y ? -1 : 0; }
typedef struct { char* t; size_t n, max; } Saida;
#define POE(...) do { if (s.t && s.n + 256 < s.max) s.n += (size_t)snprintf(s.t + s.n, s.max - s.n, __VA_ARGS__); } while (0)
/* TRSMEM1 e os totais; depois:
 *   l ID VIVOS BLOCOS NOVOS BLOCOS_NOVOS PERDIDOS BLOCOS_PERDIDOS PICO VEZES TOTAL MOD:END,...   uma pilha que reserva (a primeira chamou malloc)
 *   m ID MODULO
 *   b ENDERECO BYTES IDADE_S LUGAR NOVO ALCANCADO          os maiores blocos vivos (ALCANCADO -1: não varreu)
 *   e TIPO ENDERECO BYTES RESERVOU SOLTOU                  1 escrita fora do bloco, 2 free repetido, 3 escrita depois do free
 *   x GLOBAL ONDE DESLOCAMENTO ALVO RESERVOU SOLTOU        ponteiro para bloco já solto; ONDE é o endereço da global ou o lugar do bloco */
FORA char* CtMemTexto(int* tamanho, int varre) {
  if (!g_modo) return NULL;
  const int fora = !DENTRO(); ENTRA(1);
#ifdef _WIN32
  const uintptr_t ini0 = (uintptr_t)GetModuleHandleW(NULL);
#else
  const uintptr_t ini0 = (uintptr_t)__executable_start;
#endif
  TRAVA(); if (!g_modo) { SOLTA(); if (fora) ENTRA(0); return NULL; }
  if (varre) confere();                                    /* (ler todas as guardas segura a trava: só quando pedem o relatório) */
  Varre v; memset(&v, 0, sizeof v); v.ini = ini0; v.b = __real_malloc((g_bN + 1) * sizeof *v.b);
  if (v.b) for (size_t i = 0; i < g_bMax; i++) if (g_b[i].p) v.b[v.nb++] = g_b[i];
  if (varre) {
    v.fila = __real_malloc((g_bN + 1) * sizeof *v.fila); v.s = __real_malloc(SOLTOS * sizeof *v.s); v.q = __real_malloc(PONTAS * sizeof *v.q);
    if (v.b && v.fila && v.s && v.q) varreTudo(&v, (uintptr_t)__builtin_frame_address(0)); else varre = 0;
  }
  const unsigned nl = g_lN, ne = g_erroN < ERROS ? g_erroN : ERROS; Lugar* l = __real_malloc((nl + 1) * sizeof *l); Erro e[ERROS];
  if (l && nl) memcpy(l, g_l, nl * sizeof *l);
  memcpy(e, g_erro, sizeof e);
  const size_t bytes = g_bytes, pico = g_pico; const unsigned long long r = g_reservas, so = g_solturas, al = g_alheios; const double t = agoraS() - g_t0, marca = g_marca; const int falta = g_semMemoria;
  SOLTA();
  Saida s = { NULL, 0, 32768 + (size_t)nl * 640 + (size_t)MAPA * 80 }; s.t = v.b && l ? __real_malloc(s.max) : NULL;
  if (s.t) {
    struct { uintptr_t ini; char nome[64]; } m[64]; int nm = 1; m[0].ini = ini0; snprintf(m[0].nome, sizeof m[0].nome, "motor");
    POE("TRSMEM1\nmodo %d\nvarreu %d\nbytes %llu\nblocos %llu\npico %llu\nreservas %llu\nsolturas %llu\nalheios %llu\nsegundos %.1f\nmarca %.1f\nincompleto %d\n", g_modo, varre != 0, (unsigned long long)bytes, (unsigned long long)v.nb, (unsigned long long)pico, r, so, al, t, marca, falta);
    for (unsigned i = 0; i < nl; i++) {
      int usado = l[i].blocos != 0; for (unsigned k = 0; k < ne; k++) usado |= e[k].reservou == i || e[k].soltou == i;
      for (int k = 0; k < v.nq; k++) usado |= v.q[k].reservou == i || v.q[k].soltou == i;
      if (!usado && l[i].vezes < 1000) continue;            /* (já soltou tudo e reserva pouco: não conta história) */
      POE("l %u %llu %u %llu %u %llu %u %llu %llu %llu ", i, (unsigned long long)l[i].bytes, l[i].blocos, (unsigned long long)l[i].novos, l[i].blocosNovos, (unsigned long long)l[i].perdidos, l[i].blocosPerdidos, (unsigned long long)l[i].pico, (unsigned long long)l[i].vezes, (unsigned long long)l[i].tudo);
      for (int j = 0; j < l[i].n; j++) {
        int k = 0; char nome[64]; const uintptr_t ini = modulo(l[i].pc[j], nome, sizeof nome);
        while (k < nm && m[k].ini != ini) k++;
        if (k == nm) { if (nm < 64) { m[nm].ini = ini; memcpy(m[nm].nome, nome, sizeof nome); nm++; } else k = 63; }
        POE("%s%d:%llx", j ? "," : "", k, (unsigned long long)(l[i].pc[j] - m[k].ini));
      }
      POE("\n");
    }
    for (int k = 0; k < nm; k++) POE("m %d %s\n", k, m[k].nome);
    for (unsigned k = 0; k < ne; k++) POE("e %d %llx %llu %u %u\n", e[k].tipo, (unsigned long long)e[k].p, (unsigned long long)e[k].n, e[k].reservou, e[k].soltou);
    for (int k = 0; k < v.nq; k++) POE("x %d %llx %llu %llx %u %u\n", v.q[k].global, (unsigned long long)v.q[k].onde, (unsigned long long)v.q[k].desloc, (unsigned long long)v.q[k].alvo, v.q[k].reservou, v.q[k].soltou);
    qsort(v.b, v.nb, sizeof *v.b, maior);
    for (size_t i = 0; i < v.nb && i < MAPA; i++) POE("b %llx %llu %.1f %u %d %d\n", (unsigned long long)v.b[i].p, (unsigned long long)v.b[i].n, t - v.b[i].s, v.b[i].lugar, v.b[i].novo, varre ? v.b[i].visto : -1);
    *tamanho = (int)s.n;
  }
  __real_free(v.b); __real_free(v.fila); __real_free(v.s); __real_free(v.q); __real_free(l); if (fora) ENTRA(0);
  return s.t;
}
#else
int CtMemLiga(int guardas) { (void)guardas; return 0; }
int CtMemModo(void) { return 0; }
void CtMemDesliga(void) {}
void CtMemMarca(void) {}
int CtMemConfere(void) { return 0; }
char* CtMemTexto(int* tamanho, int varre) { (void)tamanho; (void)varre; return NULL; }
#endif

static const char* g_arquivo;
static void naSaida(void) {
  int n = 0; char* t = CtMemTexto(&n, 1); FILE* f = t ? fopen(g_arquivo, "wb") : NULL;
  if (f) { fwrite(t, 1, (size_t)n, f); fclose(f); }
  free(t);
}
void CtMemAmbiente(void) {
  const char* e = getenv("CT_MEMORIA"); if (!e || strcmp(e, "1") || !CtMemLiga(1)) return;
  g_arquivo = getenv("CT_MEMORIA_SAIDA"); if (g_arquivo && *g_arquivo) atexit(naSaida);
}
