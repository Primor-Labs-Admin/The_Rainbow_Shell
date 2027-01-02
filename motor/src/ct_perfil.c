/* Perfil por amostras: ver ct_perfil.h e docs/PAINEL_DE_RECURSOS.md. */
#if defined(__linux__) && !defined(_GNU_SOURCE)
#define _GNU_SOURCE
#endif
#include "ct_perfil.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#if defined(_WIN32) && (defined(__x86_64__) || defined(_M_X64))
#define PERFIL_WIN 1
#include <windows.h>
#elif defined(__linux__) && !defined(__ANDROID__) && defined(__GLIBC__)
#define PERFIL_LINUX 1
#include <dlfcn.h>
#include <errno.h>
#include <execinfo.h>
#include <signal.h>
#include <sys/syscall.h>
#include <time.h>
#include <ucontext.h>
#include <unistd.h>
#endif

#if defined(PERFIL_WIN) || defined(PERFIL_LINUX)
/* A árvore de chamadas: um nó por (quem chamou, endereço). Tudo reservado antes: nada de malloc com o fio suspenso. */
enum { NOS = 1 << 16, TAB = 1 << 18, FUNDO = 96 };
typedef struct { uintptr_t pc; double ms; int pai; } No;
static No* g_no; static int* g_tab; static int g_n;
static double g_espera, g_total, g_antes, g_fim; static unsigned g_amostras, g_perdidas, g_cortadas;
static volatile int g_estado, g_dorme, g_pare;

/* O intervalo varia ao acaso de 0,5 a 1,5 ms: um passo fixo entraria em sincronia com o quadro e veria sempre as mesmas partes. */
static unsigned g_acaso = 2463534242u;
static unsigned intervaloUs(void) { g_acaso ^= g_acaso << 13; g_acaso ^= g_acaso >> 17; g_acaso ^= g_acaso << 5; return 500 + g_acaso % 1000; }

static int filho(int pai, uintptr_t pc) {
  uint64_t h = ((uint64_t)pc * 0x9E3779B97F4A7C15ull) ^ ((uint64_t)(unsigned)pai * 0xC2B2AE3D27D4EB4Full); h ^= h >> 29;
  for (unsigned i = (unsigned)h & (TAB - 1);; i = (i + 1) & (TAB - 1)) {
    const int k = g_tab[i];
    if (!k) {
      if (g_n >= NOS) return -1;
      g_no[g_n].pc = pc; g_no[g_n].pai = pai; g_no[g_n].ms = 0; g_tab[i] = g_n + 1; return g_n++;
    }
    if (g_no[k - 1].pai == pai && g_no[k - 1].pc == pc) return k - 1;
  }
}
/* pc[0] é onde o fio está; pc[n-1], o começo do programa. Cada amostra vale o tempo desde a anterior. */
static void soma(const uintptr_t* pc, int n, double agora) {
  const double dt = agora - g_antes; g_antes = agora; g_total += dt; g_amostras++;
  if (g_dorme) { g_espera += dt; return; }
  if (n >= FUNDO) g_cortadas++;
  int no = -1;
  for (int i = n - 1; i >= 0; i--) { const int f = filho(no, pc[i]); if (f < 0) break; no = f; }
  if (no >= 0) g_no[no].ms += dt; else g_perdidas++;
}
static int prepara(double agora, double segundos) {
  if (g_estado) return 0;
  if (!g_no) g_no = malloc(NOS * sizeof *g_no);
  if (!g_tab) g_tab = malloc(TAB * sizeof *g_tab);
  if (!g_no || !g_tab) return 0;
  memset(g_tab, 0, TAB * sizeof *g_tab); g_n = 0; g_espera = g_total = 0; g_amostras = g_perdidas = g_cortadas = 0; g_pare = 0;
  g_antes = agora; g_fim = segundos > 0 ? agora + segundos * 1e3 : 0; return 1;
}
#endif

#ifdef PERFIL_WIN
static HANDLE g_fio, g_alvo; static uintptr_t g_topo;
static double agoraMs(void) { static LARGE_INTEGER f; LARGE_INTEGER t; if (!f.QuadPart) QueryPerformanceFrequency(&f); QueryPerformanceCounter(&t); return (double)t.QuadPart * 1e3 / (double)f.QuadPart; }
static uintptr_t meuInicio(void) { return (uintptr_t)GetModuleHandleW(NULL); }
/* (Com o alvo suspenso, nada que possa pedir uma trava dele: nem malloc, nem stdio. Um perfil só se liga a pedido: o risco
 *  que sobra é suspender no meio da carga de uma DLL.) */
static int pilha(uintptr_t* pc) {
  static CONTEXT c; int n = 0; memset(&c, 0, sizeof c); c.ContextFlags = CONTEXT_CONTROL | CONTEXT_INTEGER;
  if (!GetThreadContext(g_alvo, &c)) return 0;
  while (c.Rip && n < FUNDO) {
    pc[n] = (uintptr_t)c.Rip - (n ? 1 : 0); n++;      /* (um endereço de volta aponta para depois da chamada) */
    DWORD64 base = 0, quadro = 0; void* dados = NULL; const DWORD64 rsp = c.Rsp;
    if (rsp & 7 || rsp + 8 > g_topo) break;
    PRUNTIME_FUNCTION f = RtlLookupFunctionEntry(c.Rip, &base, NULL);
    if (f) RtlVirtualUnwind(UNW_FLAG_NHANDLER, base, c.Rip, f, &c, &dados, &quadro, NULL);
    else { c.Rip = *(const DWORD64*)(uintptr_t)rsp; c.Rsp += 8; }
    if (c.Rsp <= rsp) break;
  }
  return n;
}
static DWORD WINAPI amostrador(LPVOID nada) {
  (void)nada; static uintptr_t pc[FUNDO];
#ifndef CREATE_WAITABLE_TIMER_HIGH_RESOLUTION
#define CREATE_WAITABLE_TIMER_HIGH_RESOLUTION 2
#endif
  HANDLE r = CreateWaitableTimerExW(NULL, NULL, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS);
  SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_HIGHEST);
  while (!g_pare) {
    LARGE_INTEGER d; d.QuadPart = -10LL * (LONGLONG)intervaloUs();
    if (!r || !SetWaitableTimer(r, &d, 0, NULL, NULL, FALSE) || WaitForSingleObject(r, 50) != WAIT_OBJECT_0) Sleep(1);
    if (SuspendThread(g_alvo) == (DWORD)-1) break;
    const int n = pilha(pc); const double t = agoraMs(); ResumeThread(g_alvo);
    soma(pc, n, t); if (g_fim > 0 && t >= g_fim) break;
  }
  if (r) CloseHandle(r);
  g_estado = 2; return 0;
}
int CtPerfilLiga(double segundos) {
  if (!prepara(agoraMs(), segundos)) return 0;
  g_topo = (uintptr_t)((NT_TIB*)NtCurrentTeb())->StackBase;
  if (!DuplicateHandle(GetCurrentProcess(), GetCurrentThread(), GetCurrentProcess(), &g_alvo, 0, FALSE, DUPLICATE_SAME_ACCESS)) return 0;
  g_estado = 1; g_fio = CreateThread(NULL, 0, amostrador, NULL, 0, NULL);
  if (!g_fio) { CloseHandle(g_alvo); g_estado = 0; return 0; }
  return 1;
}
static void encerra(void) { g_pare = 1; WaitForSingleObject(g_fio, INFINITE); CloseHandle(g_fio); CloseHandle(g_alvo); g_fio = g_alvo = NULL; }
static uintptr_t modulo(uintptr_t pc, char* nome, size_t max) {
  HMODULE m = NULL; char p[MAX_PATH] = "";
  if (!GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCSTR)pc, &m) || !GetModuleFileNameA(m, p, sizeof p)) return 0;
  const char* b = strrchr(p, '\\'); snprintf(nome, max, "%.63s", b ? b + 1 : p); return (uintptr_t)m;
}
#elif defined(PERFIL_LINUX)
static timer_t g_rel; extern const char __executable_start[];
static double agoraMs(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (double)t.tv_sec * 1e3 + (double)t.tv_nsec / 1e6; }
static uintptr_t meuInicio(void) { return (uintptr_t)__executable_start; }
static void sinal(int s, siginfo_t* i, void* u) {
  (void)s; (void)i; const int erro = errno; if (g_estado != 1 || g_pare) return;
  static void* b[FUNDO + 8]; static uintptr_t pc[FUNDO]; const int n = backtrace(b, FUNDO + 8); int k = 0, m = 0; uintptr_t aqui = 0;
#if defined(__x86_64__)
  aqui = (uintptr_t)((ucontext_t*)u)->uc_mcontext.gregs[REG_RIP];
#elif defined(__aarch64__)
  aqui = (uintptr_t)((ucontext_t*)u)->uc_mcontext.pc;
#else
  (void)u;
#endif
  while (k < n && (uintptr_t)b[k] != aqui) k++;        /* (antes: este tratador e a entrada do sinal) */
  if (k == n) { pc[m++] = aqui; k = n; }
  for (; k < n && m < FUNDO; k++) { pc[m] = (uintptr_t)b[k] - (m ? 1 : 0); m++; }
  const double t = agoraMs(); soma(pc, m, t); if (g_fim > 0 && t >= g_fim) { g_estado = 2; return; }
  const struct itimerspec d = { { 0, 0 }, { 0, (long)intervaloUs() * 1000 } }; timer_settime(g_rel, 0, &d, NULL);
  errno = erro;
}
int CtPerfilLiga(double segundos) {
  void* b[4]; (void)backtrace(b, 4);                   /* (a primeira chamada carrega a libgcc: fora do sinal) */
  if (!prepara(agoraMs(), segundos)) return 0;
  struct sigaction a; memset(&a, 0, sizeof a); a.sa_sigaction = sinal; a.sa_flags = SA_SIGINFO | SA_RESTART; sigemptyset(&a.sa_mask);
  struct sigevent e; memset(&e, 0, sizeof e); e.sigev_notify = SIGEV_THREAD_ID; e.sigev_signo = SIGPROF;
#ifndef sigev_notify_thread_id
#define sigev_notify_thread_id _sigev_un._tid
#endif
  e.sigev_notify_thread_id = (pid_t)syscall(SYS_gettid);
  const struct itimerspec d = { { 0, 0 }, { 0, 1000000 } };      /* (cada amostra marca a próxima) */
  if (sigaction(SIGPROF, &a, NULL) || timer_create(CLOCK_MONOTONIC, &e, &g_rel)) return 0;
  g_estado = 1;
  if (timer_settime(g_rel, 0, &d, NULL)) { g_estado = 0; timer_delete(g_rel); return 0; }
  return 1;
}
static void encerra(void) { g_pare = 1; timer_delete(g_rel); signal(SIGPROF, SIG_IGN); }
static uintptr_t modulo(uintptr_t pc, char* nome, size_t max) {
  Dl_info d; if (!dladdr((void*)pc, &d) || !d.dli_fname) return 0;
  const char* b = strrchr(d.dli_fname, '/'); snprintf(nome, max, "%.63s", b ? b + 1 : d.dli_fname); return (uintptr_t)d.dli_fbase;
}
#endif

#if defined(PERFIL_WIN) || defined(PERFIL_LINUX)
int CtPerfilEstado(void) { return g_estado; }
void CtPerfilEspera(int sim) { g_dorme = sim; }
/* TRSPERF1, totais, "m ID NOME" por biblioteca (0 = o motor) e "n PAI MODULO ENDERECO MS" por nó, na ordem dos números
 * (o primeiro é 0; pai -1 = raiz). O endereço é relativo ao começo do módulo, como no arquivo de símbolos. */
char* CtPerfilTexto(int* tamanho) {
  if (!g_estado) return NULL;
  encerra();
  const size_t max = 8192 + (size_t)g_n * 64; char* t = malloc(max); if (!t) { g_estado = 0; return NULL; }
  struct { uintptr_t ini; char nome[64]; } m[64]; int nm = 1; m[0].ini = meuInicio(); snprintf(m[0].nome, sizeof m[0].nome, "motor");
  int* de = malloc(((size_t)g_n + 1) * sizeof *de); if (!de) { free(t); g_estado = 0; return NULL; }
  for (int i = 0; i < g_n; i++) {
    char nome[64] = "?"; const uintptr_t b = modulo(g_no[i].pc, nome, sizeof nome); int k = 0;
    while (k < nm && m[k].ini != b) k++;
    if (k == nm) { if (nm < 64) { m[nm].ini = b; snprintf(m[nm].nome, sizeof m[nm].nome, "%s", nome); nm++; } else k = 63; }
    de[i] = k;
  }
  size_t n = (size_t)snprintf(t, max, "TRSPERF1\nms %.1f\nespera %.1f\namostras %u\nperdidas %u\ncortadas %u\n", g_total, g_espera, g_amostras, g_perdidas, g_cortadas);
  for (int k = 0; k < nm; k++) n += (size_t)snprintf(t + n, max - n, "m %d %s\n", k, m[k].nome);
  for (int i = 0; i < g_n; i++) n += (size_t)snprintf(t + n, max - n, "n %d %d %llx %.2f\n", g_no[i].pai, de[i], (unsigned long long)(g_no[i].pc - m[de[i]].ini), g_no[i].ms);
  free(de); g_estado = 0; *tamanho = (int)n; return t;
}
#else
int CtPerfilLiga(double segundos) { (void)segundos; return 0; }
int CtPerfilEstado(void) { return 0; }
void CtPerfilEspera(int sim) { (void)sim; }
char* CtPerfilTexto(int* tamanho) { (void)tamanho; return NULL; }
#endif

static const char* g_arquivo;
static void naSaida(void) {
  int n = 0; char* t = CtPerfilTexto(&n); FILE* f = t ? fopen(g_arquivo, "wb") : NULL;
  if (f) { fwrite(t, 1, (size_t)n, f); fclose(f); }
  free(t);
}
void CtPerfilAmbiente(void) {
  g_arquivo = getenv("CT_PERFIL");
  if (g_arquivo && *g_arquivo && CtPerfilLiga(0)) atexit(naSaida);
}
