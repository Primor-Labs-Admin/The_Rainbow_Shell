/* Mapa da memória (src/ct_memoria.c): blocos, perda, ponteiro solto, escrita fora, free repetido, realloc e fios.
 *   cc -std=gnu11 -O1 -pthread -DCT_MEMORIA_WRAP -I motor/src motor/tests/ct_memoria_test.c motor/src/ct_memoria.c \
 *      -Wl,--wrap=malloc,--wrap=calloc,--wrap=realloc,--wrap=free,--wrap=strdup -o t && ./t
 * (Os erros de propósito são o que se testa: compile com -Wno-use-after-free.) */
#include "ct_memoria.h"
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define FORA __attribute__((noinline, noclone))
typedef struct No { struct No* prox; char resto[200]; } No;
static int falhas, feitos; static void* volatile g_guarda[4]; static No* volatile g_lista; static void* volatile g_ponta;
#define OK(c) do { feitos++; if (!(c)) { falhas++; printf("FALHOU linha %d: %s\n", __LINE__, #c); } } while (0)
FORA void* esquece(size_t n) { void* p = malloc(n); g_guarda[0] = p; return p; }
FORA void* outro(size_t n) { void* p = calloc(1, n); g_guarda[1] = p; return p; }
FORA void poeNaLista(void) { No* n = malloc(sizeof *n); memset(n, 0, sizeof *n); n->prox = g_lista; g_lista = n; }
FORA void limpaPilha(void) { volatile char a[8192]; for (size_t i = 0; i < sizeof a; i++) a[i] = 0; }   /* (apaga ponteiros velhos da pilha) */
static unsigned long long campo(const char* t, const char* nome) { char b[40]; snprintf(b, sizeof b, "\n%s ", nome); const char* p = strstr(t, b); return p ? strtoull(p + strlen(b), NULL, 10) : ~0ull; }
/* a pilha que tem este número de bytes vivos */
typedef struct { unsigned id, b, bn, bp; unsigned long long v, n, p; } L;
static int lugar(const char* t, unsigned long long vivos, L* l) {
  for (const char* p = strstr(t, "\nl "); p; p = strstr(p + 1, "\nl "))
    if (sscanf(p, "\nl %u %llu %u %llu %u %llu %u", &l->id, &l->v, &l->b, &l->n, &l->bn, &l->p, &l->bp) == 7 && l->v == vivos) return 1;
  memset(l, 0, sizeof *l); return 0;
}
static int erros(const char* t, int tipo) { int n = 0, k; for (const char* p = strstr(t, "\ne "); p; p = strstr(p + 1, "\ne ")) if (sscanf(p, "\ne %d", &k) == 1 && k == tipo) n++; return n; }
static int pontas(const char* t, const void* alvo) { char b[64]; int n = 0; snprintf(b, sizeof b, " %llx ", (unsigned long long)(uintptr_t)alvo); for (const char* p = strstr(t, "\nx "); p; p = strstr(p + 1, "\nx ")) { const char* f = strchr(p + 1, '\n'); const char* q = strstr(p, b); if (q && (!f || q < f)) n++; } return n; }
static void* fio(void* a) {
  unsigned x = (unsigned)(uintptr_t)a * 7919 + 1; void* p[64] = { 0 };
  for (int i = 0; i < 20000; i++) { x = x * 1103515245u + 12345u; const unsigned k = x >> 20 & 63; if (x & 1) { free(p[k]); p[k] = malloc(x >> 8 & 511); } else p[k] = realloc(p[k], 1 + (x >> 8 & 511)); }
  for (int i = 0; i < 64; i++) free(p[i]);
  return NULL;
}
static volatile int g_anda;
static void* semParar(void* a) { while (g_anda) fio(a); return NULL; }
/* O modo 1 liga e desliga durante a partida, com outros fios reservando: nada quebra e, desligado, não conta nem custa. */
static void ligaDesliga(void) {
  int n = 0; L l; pthread_t f[3]; g_anda = 1; for (int i = 0; i < 3; i++) pthread_create(&f[i], NULL, semParar, (void*)(uintptr_t)(i + 1));
  for (int i = 0; i < 40; i++) { CtMemLiga(0); for (int k = 0; k < 200; k++) free(esquece(100)); CtMemDesliga(); }
  g_anda = 0; for (int i = 0; i < 3; i++) pthread_join(f[i], NULL);
  OK(CtMemModo() == 0 && CtMemTexto(&n, 0) == NULL);
  OK(CtMemLiga(0)); void* a = esquece(1234); char* t = CtMemTexto(&n, 0); OK(campo(t, "bytes") == 1234 && lugar(t, 1234, &l)); free(t);
  CtMemDesliga(); free(a);                               /* (bloco contado, solto depois de desligar) */
  CtMemLiga(0); t = CtMemTexto(&n, 0); OK(campo(t, "blocos") == 0 && campo(t, "reservas") == 0); free(t); CtMemDesliga();
}
int main(void) {
  int n = 0; char* t; L l;
  OK(CtMemModo() == 0 && CtMemTexto(&n, 1) == NULL);
  ligaDesliga();
  void* velho = malloc(77);                              /* de antes: não está no mapa, e soltar não é erro */
  OK(CtMemLiga(1) && CtMemModo() == 2);
  for (volatile int i = 0; i < 5; i++) esquece(1001);    /* (volatile: o GCC 11 desdobra o laço, e seriam cinco lugares) */
  t = CtMemTexto(&n, 0); OK(t && n == (int)strlen(t) && !strncmp(t, "TRSMEM1\n", 8));
  OK(campo(t, "bytes") == 5005 && campo(t, "blocos") == 5 && lugar(t, 5005, &l) && l.b == 5 && l.n == 5005); free(t);
  /* a varredura: uma lista presa a uma global é alcançada inteira; dos cinco esquecidos só o último tem dono */
  for (volatile int i = 0; i < 50; i++) poeNaLista();
  limpaPilha(); t = CtMemTexto(&n, 1);
  OK(campo(t, "varreu") == 1 && lugar(t, 5005, &l) && l.bp >= 3 && l.bp <= 4);
  OK(lugar(t, 50 * sizeof(No), &l) && l.b == 50 && l.bp == 0); free(t);
  while (g_lista) { No* x = g_lista; g_lista = x->prox; free(x); }
  /* ponteiro solto: uma global que continua apontando para o que já foi solto; zerada, some do relatório */
  void* alvo = malloc(4321); g_ponta = alvo; free(alvo);
  t = CtMemTexto(&n, 1); OK(pontas(t, (void*)g_ponta) >= 1); free(t);
  const uintptr_t era = (uintptr_t)g_ponta; g_ponta = NULL; t = CtMemTexto(&n, 1); OK(pontas(t, (void*)era) == 0); free(t);
  /* a marca: só o que veio depois e continua vivo */
  CtMemMarca(); void* p2 = outro(3000);
  t = CtMemTexto(&n, 0); OK(lugar(t, 3000, &l) && l.n == 3000 && l.bn == 1); OK(lugar(t, 5005, &l) && l.n == 0); free(t); free(p2);
  free(velho);
  /* realloc: o mesmo conteúdo, uma conta só; strdup entra */
  char* r = malloc(10); memcpy(r, "abcdefghi", 10); r = realloc(r, 50000); OK(!strcmp(r, "abcdefghi")); r = realloc(r, 21); OK(!strcmp(r, "abcdefghi"));
  t = CtMemTexto(&n, 0); OK(lugar(t, 21, &l) && l.b == 1); free(t); free(r);
  char* d = strdup("doze letras"); OK(!strcmp(d, "doze letras")); t = CtMemTexto(&n, 0); OK(lugar(t, 12, &l)); OK(erros(t, 1) == 0 && erros(t, 2) == 0); free(t); free(d);
  uint8_t* z = calloc(100, 7); int sujo = 0; for (int i = 0; i < 700; i++) sujo |= z[i];
  OK(!sujo); free(z);
  void* vazio = malloc(0); OK(vazio != NULL); free(vazio); free(NULL);
  /* muitos blocos: a tabela cresce e esvazia sem perder nenhum */
  t = CtMemTexto(&n, 0); const unsigned long long antes = campo(t, "blocos"); free(t);
  enum { N = 120000 }; void** m = malloc(N * sizeof *m); for (int i = 0; i < N; i++) m[i] = malloc((size_t)(i % 50));
  for (int i = 0; i < N; i += 2) free(m[i]);
  t = CtMemTexto(&n, 0); OK(campo(t, "blocos") == antes + 1 + N / 2); free(t);
  for (int i = 1; i < N; i += 2) free(m[i]);
  free(m);
  /* vários fios ao mesmo tempo */
  pthread_t f[6]; for (int i = 0; i < 6; i++) pthread_create(&f[i], NULL, fio, (void*)(uintptr_t)(i + 1));
  for (int i = 0; i < 6; i++) pthread_join(f[i], NULL);
  t = CtMemTexto(&n, 0); OK(campo(t, "blocos") <= antes + 60);   /* (a biblioteca de fios guarda alguns blocos por fio) */
   OK(erros(t, 1) == 0 && erros(t, 2) == 0); free(t);
  /* os erros: escrever um byte a mais (vivo e no free) e soltar duas vezes */
  volatile char* e = malloc(33); e[33] = 1; OK(CtMemConfere() == 1); free((void*)e);
  void* volatile dd = malloc(64); void* volatile de = dd; free(dd); free(de);
  t = CtMemTexto(&n, 0); OK(erros(t, 1) >= 1 && erros(t, 2) == 1); free(t);
  /* escrever num bloco já solto; e o dono certo de um ponteiro solto, mesmo com muitos do mesmo tamanho depois */
  volatile char* u = malloc(500); free((void*)u); OK(CtMemConfere() == 0); u[100] = 7; OK(CtMemConfere() == 1);
  t = CtMemTexto(&n, 0); OK(erros(t, 3) == 1); free(t); u[100] = (char)0xDD;
  g_ponta = outro(777); free(g_ponta); for (int i = 0; i < 100; i++) free(esquece(777));
  t = CtMemTexto(&n, 1); { const char* x = NULL; char b2[64]; unsigned re = ~0u, s1 = 0; snprintf(b2, sizeof b2, " %llx ", (unsigned long long)(uintptr_t)g_ponta);
    for (const char* p = strstr(t, "\nx 1 "); p; p = strstr(p + 1, "\nx 1 ")) if ((x = strstr(p, b2)) && x < strchr(p + 1, '\n')) { sscanf(x + strlen(b2), "%u %u", &re, &s1); break; }
    char b3[32]; snprintf(b3, sizeof b3, "\nl %u ", re); const char* q = strstr(t, b3); unsigned long long tot = 0; if (q) sscanf(q, "\nl %*u %*u %*u %*u %*u %*u %*u %*u %*u %llu", &tot);
    OK(x != NULL && tot == 777); }              /* (esquece somou 77700: outro, uma vez só) */
  free(t);
  CtMemDesliga(); OK(CtMemModo() == 2);                  /* (as guardas ficam até o fim) */
  printf("memoria: %d conferencias, %d falhas\n", feitos, falhas);
  return falhas != 0;
}
