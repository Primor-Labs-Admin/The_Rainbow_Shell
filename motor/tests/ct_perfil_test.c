/* Perfil por amostras (src/ct_perfil.c): a pilha de um trabalho conhecido.
 *   cc -std=gnu11 -O1 -I motor/src motor/tests/ct_perfil_test.c motor/src/ct_perfil.c -o t && ./t */
#include "ct_perfil.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <time.h>
#ifdef _WIN32
#include <windows.h>
#define BASE ((uintptr_t)GetModuleHandleW(NULL))
static double ms(void) { return (double)GetTickCount64(); }
static void dorme(int n) { Sleep((DWORD)n); }
#else
extern const char __executable_start[];
#define BASE ((uintptr_t)__executable_start)
static double ms(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (double)t.tv_sec * 1e3 + (double)t.tv_nsec / 1e6; }
static void dorme(int n) { const double f = ms() + n; while (ms() < f) { const struct timespec t = { 0, 1000000 }; nanosleep(&t, NULL); } }
#endif
#define FORA __attribute__((noinline, noclone))
static volatile unsigned g_x; static int falhas, feitos;
#define OK(c) do { feitos++; if (!(c)) { falhas++; printf("FALHOU linha %d: %s\n", __LINE__, #c); } } while (0)
FORA void gira(double t) { const double f = ms() + t; while (ms() < f) for (int i = 0; i < 2000; i++) g_x = g_x * 1664525u + 1013904223u; }
FORA void pesada(void) { gira(300); g_x++; }
FORA void leve(void) { gira(100); g_x++; }
FORA void recursiva(int n) { if (n) recursiva(n - 1); else gira(50); g_x++; }
/* Tempo com a função `de` em algum lugar da pilha. Os nós dela caem entre o começo dela e o da próxima função daqui. */
static uintptr_t fimDe(uintptr_t de) {
  const uintptr_t f[] = { (uintptr_t)gira, (uintptr_t)pesada, (uintptr_t)leve, (uintptr_t)recursiva }; uintptr_t r = de + (de == (uintptr_t)gira ? 256 : 64);
  for (int i = 0; i < 4; i++) if (f[i] > de && f[i] < r) r = f[i];
  return r;
}
static double dentro(const char* t, uintptr_t de) {
  double soma = 0; static char tem[70000]; int n = 0; const uintptr_t ate = fimDe(de), base = BASE;
  for (const char* p = strstr(t, "\nn "); p; p = strstr(p + 1, "\nn ")) {
    int q, m; unsigned long long a; double v; if (sscanf(p, "\nn %d %d %llx %lf", &q, &m, &a, &v) != 4) return -1;
    if (q >= n) return -2;                             /* (o pai vem sempre antes) */
    tem[n] = (q >= 0 && tem[q]) || (m == 0 && base + a >= de && base + a < ate);
    if (tem[n]) soma += v;
    n++;
  }
  return soma;
}
static double g_soma, g_perdidas; static int g_textos, g_outro; static const void* g_fioMedido;
#ifdef _WIN32
#define EU ((const void*)(uintptr_t)GetCurrentThreadId())
#else
#include <pthread.h>
#define EU ((const void*)(uintptr_t)pthread_self())
#endif
static void recebe(const char* t, int n) { double v = 0; unsigned p = 0; if (n > 0 && sscanf(t, "TRSPERF1\nms %lf\nespera %*f\namostras %*u\nperdidas %u", &v, &p) == 2) { g_soma += v; g_perdidas += p; g_textos++; g_outro += EU != g_fioMedido; } }
int main(void) {
#if defined(CT_PERFIL_NOS) && CT_PERFIL_NOS < 128
  /* a árvore pequena enche: o que não coube é contado como perdido, e não vai para quem chamou */
  { int k = 0; double tot = 0, dentroDela = 0; unsigned am = 0, per = 0; CtPerfilLiga(0); for (int i = 0; i < 6; i++) recursiva(70);
    char* c = CtPerfilTexto(&k); sscanf(c, "TRSPERF1\nms %lf\nespera %*f\namostras %u\nperdidas %u", &tot, &am, &per); dentroDela = dentro(c, (uintptr_t)recursiva); free(c);
    printf("arvore cheia: %u amostras, %u perdidas, %.0f de %.0f ms atribuidos\n", am, per, dentroDela, tot); OK(per > am / 2); OK(dentroDela < tot / 2); }
  printf("perfil (pequeno): %d conferencias, %d falhas\n", feitos, falhas); return falhas != 0;
#endif
  int n = 0; double v;
  OK(CtPerfilEstado() == 0 && CtPerfilTexto(&n) == NULL);
  OK(CtPerfilLiga(0)); OK(!CtPerfilLiga(0)); OK(CtPerfilEstado() == 1);
  pesada(); leve(); recursiva(20);
  CtPerfilEspera(1); dorme(100); CtPerfilEspera(0);
  char* t = CtPerfilTexto(&n); OK(t && n == (int)strlen(t) && !strncmp(t, "TRSPERF1\nms ", 12) && CtPerfilEstado() == 0);
  if (t) {
    double total = 0, espera = 0; unsigned am = 0, per = 1; sscanf(t, "TRSPERF1\nms %lf\nespera %lf\namostras %u\nperdidas %u", &total, &espera, &am, &per);
    const double a = dentro(t, (uintptr_t)pesada), b = dentro(t, (uintptr_t)leve), r = dentro(t, (uintptr_t)recursiva), g = dentro(t, (uintptr_t)gira);
    printf("total %.0f espera %.0f amostras %u: pesada %.0f leve %.0f recursiva %.0f gira %.0f\n", total, espera, am, a, b, r, g);
    OK(total > 500 && am > 50 && per == 0);
    /* (proporções, não tempos exatos: a máquina do CI pode estar ocupada) */
    OK(a > 2 * b && a < 4.5 * b); OK(r > 0 && r < b); OK(g > .9 * (a + b + r)); OK(espera > 70 && espera < total / 2);
  }
  free(t);
  /* com prazo: acaba sozinho, e pode recomeçar */
  OK(CtPerfilLiga(.1)); gira(300); OK(CtPerfilEstado() == 2);
  t = CtPerfilTexto(&n); v = 0; if (t) sscanf(t, "TRSPERF1\nms %lf", &v);
  OK(v >= 99 && v < 290); free(t);
  OK(CtPerfilLiga(0)); free(CtPerfilTexto(&n)); OK(CtPerfilEstado() == 0);
  /* ao vivo: o pedido não custa ao fio medido, quem escreve é outro fio, e nenhum tempo se perde entre um pedido e outro */
  g_fioMedido = EU; CtPerfilVivo(recebe); OK(CtPerfilLiga(0)); const double ini = ms(); double pior = 0;
  for (int i = 0; i < 8; i++) { gira(60); const double a = ms(); CtPerfilPede(); const double d = ms() - a; if (d > pior) pior = d; }
  gira(60); const double durou = ms() - ini; dorme(60); CtPerfilPara(); dorme(60);
  printf("ao vivo: %d textos, %.0f de %.0f ms, pior pedido %.3f ms\n", g_textos, g_soma, durou, pior);
  OK(g_textos >= 7 && g_outro == g_textos && g_perdidas == 0); OK(g_soma > durou - 130 && g_soma <= durou + 130); OK(pior < 5 && CtPerfilEstado() == 0);
  const int antes = g_textos; OK(CtPerfilLiga(0)); CtPerfilPara(); dorme(30); OK(g_textos == antes);
  printf("perfil: %d conferencias, %d falhas\n", feitos, falhas);
  return falhas != 0;
}
