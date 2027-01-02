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
#include <pthread.h>
#include <semaphore.h>
#include <signal.h>
#include <sys/syscall.h>
#include <time.h>
#include <ucontext.h>
#include <unistd.h>
#endif

#if defined(PERFIL_WIN) || defined(PERFIL_LINUX)
/* A árvore de chamadas: um nó por (quem chamou, endereço). Tudo reservado antes: nada de malloc com o fio suspenso. São dois
 * bancos: enquanto um recebe amostras, o fio de fundo escreve o outro. */
#ifndef CT_PERFIL_NOS
#define CT_PERFIL_NOS (1 << 16)
#endif
enum { NOS = CT_PERFIL_NOS, TAB = NOS * 4, FUNDO = 96 };   /* (potência de 2) */
typedef struct { uintptr_t pc; double ms; int pai; } No;
typedef struct { No* no; int* tab; int n; double espera, total; unsigned amostras, perdidas, cortadas; } Banco;
static Banco g_banco[2]; static Banco* volatile g_v = &g_banco[0];
static double g_antes, g_fim;
static volatile int g_estado, g_dorme, g_pare;
/* g_pede: querem o que há; g_livre: o outro banco está limpo; g_cheio: o outro banco espera o fio de fundo. */
static int g_pede, g_livre, g_cheio; static void (*g_escreve)(const char*, int); static void (*g_tarefa)(void);
#if defined(__GNUC__)
#define LE(x) __atomic_load_n(&(x), __ATOMIC_ACQUIRE)
#define POE(x, v) __atomic_store_n(&(x), (v), __ATOMIC_RELEASE)
#else
#define LE(x) (*(volatile int*)&(x))
#define POE(x, v) (*(volatile int*)&(x) = (v))
#endif
static void limpa(Banco* b) { memset(b->tab, 0, TAB * sizeof *b->tab); b->n = 0; b->espera = b->total = 0; b->amostras = b->perdidas = b->cortadas = 0; }
static void acordaFundo(void);

/* O intervalo varia ao acaso de 0,5 a 1,5 ms: um passo fixo entraria em sincronia com o quadro e veria sempre as mesmas partes. */
static unsigned g_acaso = 2463534242u;
static unsigned intervaloUs(void) { g_acaso ^= g_acaso << 13; g_acaso ^= g_acaso >> 17; g_acaso ^= g_acaso << 5; return 500 + g_acaso % 1000; }

static int filho(Banco* b, int pai, uintptr_t pc) {
  uint64_t h = ((uint64_t)pc * 0x9E3779B97F4A7C15ull) ^ ((uint64_t)(unsigned)pai * 0xC2B2AE3D27D4EB4Full); h ^= h >> 29;
  for (unsigned i = (unsigned)h & (TAB - 1);; i = (i + 1) & (TAB - 1)) {
    const int k = b->tab[i];
    if (!k) {
      if (b->n >= NOS) return -1;
      b->no[b->n].pc = pc; b->no[b->n].pai = pai; b->no[b->n].ms = 0; b->tab[i] = b->n + 1; return b->n++;
    }
    if (b->no[k - 1].pai == pai && b->no[k - 1].pc == pc) return k - 1;
  }
}
/* pc[0] é onde o fio está; pc[n-1], o começo do programa. Cada amostra vale o tempo desde a anterior. Com a árvore cheia a amostra
 * é PERDIDA e contada: pôr o tempo em quem chamou culparia a função errada. */
static void soma(const uintptr_t* pc, int n, double agora) {
  Banco* b = g_v; const double dt = agora - g_antes; g_antes = agora; b->total += dt; b->amostras++;
  if (g_dorme) b->espera += dt;
  else {
    if (n >= FUNDO) b->cortadas++;
    int no = -1, i = n - 1; for (; i >= 0; i--) { const int f = filho(b, no, pc[i]); if (f < 0) break; no = f; }
    if (i < 0 && no >= 0) b->no[no].ms += dt; else b->perdidas++;
  }
  if (LE(g_pede) && LE(g_livre)) { g_v = b == &g_banco[0] ? &g_banco[1] : &g_banco[0]; POE(g_pede, 0); POE(g_livre, 0); POE(g_cheio, 1); acordaFundo(); }
}
static int prepara(double agora, double segundos) {
  if (g_estado || LE(g_cheio)) return 0;               /* (o fio de fundo ainda escreve o fim do perfil anterior) */
  for (int i = 0; i < 2; i++) {
    if (!g_banco[i].no) g_banco[i].no = malloc(NOS * sizeof *g_banco[i].no);
    if (!g_banco[i].tab) g_banco[i].tab = malloc(TAB * sizeof *g_banco[i].tab);
    if (!g_banco[i].no || !g_banco[i].tab) return 0;
    limpa(&g_banco[i]);
  }
  g_v = &g_banco[0]; g_pare = 0; POE(g_pede, 0); POE(g_livre, 1);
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
  (void)s; (void)i; if (g_estado != 1 || g_pare) return;
  const int erro = errno;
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
  const double t = agoraMs(); soma(pc, m, t); if (g_fim > 0 && t >= g_fim) { g_estado = 2; errno = erro; return; }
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
/* ---- o fio de fundo: um só, criado na primeira vez, dormindo quando não há o que escrever ---- */
#ifdef PERFIL_WIN
static HANDLE g_sinal;
static void acordaFundo(void) { if (g_sinal) SetEvent(g_sinal); }
#define ESPERA_SINAL() WaitForSingleObject(g_sinal, INFINITE)
#else
static sem_t g_sinal; static int g_temSinal;
static void acordaFundo(void) { if (g_temSinal) sem_post(&g_sinal); }        /* (pode ser chamada de um sinal) */
#define ESPERA_SINAL() while (sem_wait(&g_sinal) && errno == EINTR) {}
#endif
static char* texto(Banco* b, int* tamanho);
static void fundo(void) {
  for (;;) {
    ESPERA_SINAL();
    if (LE(g_cheio)) {
      Banco* b = g_v == &g_banco[0] ? &g_banco[1] : &g_banco[0]; int n = 0; char* t = g_escreve ? texto(b, &n) : NULL;
      if (t) g_escreve(t, n);
      free(t); limpa(b); POE(g_cheio, 0); POE(g_livre, 1);
    }
    void (*f)(void) = LE(g_tarefa); if (f) { f(); POE(g_tarefa, NULL); }
  }
}
#ifdef PERFIL_WIN
static DWORD WINAPI fundoFio(LPVOID nada) { (void)nada; fundo(); return 0; }
static int temFundo(void) {
  static int ok; if (ok) return 1;
  if (!g_sinal && !(g_sinal = CreateEventA(NULL, FALSE, FALSE, NULL))) return 0;
  HANDLE f = CreateThread(NULL, 0, fundoFio, NULL, 0, NULL); if (!f) return 0;
  SetThreadPriority(f, THREAD_PRIORITY_BELOW_NORMAL); CloseHandle(f); return ok = 1;
}
#else
static void* fundoFio(void* nada) { (void)nada; fundo(); return NULL; }
static int temFundo(void) {
  static int ok; if (ok) return 1;
  if (!g_temSinal) { if (sem_init(&g_sinal, 0, 0)) return 0; g_temSinal = 1; }
  pthread_t f; if (pthread_create(&f, NULL, fundoFio, NULL)) return 0;
  pthread_detach(f); return ok = 1;
}
#endif
void CtPerfilVivo(void (*escreve)(const char*, int)) { g_escreve = escreve; temFundo(); }
void CtPerfilPede(void) { if (g_estado == 1 && g_escreve) POE(g_pede, 1); }
int CtPerfilFundo(void (*tarefa)(void)) { if (LE(g_tarefa) || !temFundo()) return 0; POE(g_tarefa, tarefa); acordaFundo(); return 1; }
void CtPerfilPara(void) { if (g_estado) { encerra(); g_estado = 0; } }

int CtPerfilEstado(void) { return g_estado; }
void CtPerfilEspera(int sim) { g_dorme = sim; }
/* TRSPERF1, totais, "m ID NOME" por biblioteca (0 = o motor) e "n PAI MODULO ENDERECO MS" por nó, na ordem dos números
 * (o primeiro é 0; pai -1 = raiz). O endereço é relativo ao começo do módulo, como no arquivo de símbolos. */
static char* texto(Banco* b, int* tamanho) {
  const No* g_no = b->no; const int g_n = b->n;
  const size_t max = 8192 + (size_t)g_n * 64; char* t = malloc(max); if (!t) return NULL;
  struct { uintptr_t ini; char nome[64]; } m[64]; int nm = 1; m[0].ini = meuInicio(); snprintf(m[0].nome, sizeof m[0].nome, "motor");
  int* de = malloc(((size_t)g_n + 1) * sizeof *de); if (!de) { free(t); return NULL; }
  for (int i = 0; i < g_n; i++) {
    char nome[64] = "?"; const uintptr_t b = modulo(g_no[i].pc, nome, sizeof nome); int k = 0;
    while (k < nm && m[k].ini != b) k++;
    if (k == nm) { if (nm < 64) { m[nm].ini = b; snprintf(m[nm].nome, sizeof m[nm].nome, "%s", nome); nm++; } else k = 63; }
    de[i] = k;
  }
  size_t n = (size_t)snprintf(t, max, "TRSPERF1\nms %.1f\nespera %.1f\namostras %u\nperdidas %u\ncortadas %u\n", b->total, b->espera, b->amostras, b->perdidas, b->cortadas);
  for (int k = 0; k < nm; k++) n += (size_t)snprintf(t + n, max - n, "m %d %s\n", k, m[k].nome);
  for (int i = 0; i < g_n; i++) n += (size_t)snprintf(t + n, max - n, "n %d %d %llx %.2f\n", g_no[i].pai, de[i], (unsigned long long)(g_no[i].pc - m[de[i]].ini), g_no[i].ms);
  free(de); *tamanho = (int)n; return t;
}
char* CtPerfilTexto(int* tamanho) {
  if (!g_estado) return NULL;
  encerra(); char* t = texto(g_v, tamanho); g_estado = 0; return t;
}
#else
int CtPerfilLiga(double segundos) { (void)segundos; return 0; }
int CtPerfilEstado(void) { return 0; }
void CtPerfilEspera(int sim) { (void)sim; }
char* CtPerfilTexto(int* tamanho) { (void)tamanho; return NULL; }
void CtPerfilVivo(void (*escreve)(const char*, int)) { (void)escreve; }
void CtPerfilPede(void) {}
void CtPerfilPara(void) {}
int CtPerfilFundo(void (*tarefa)(void)) { tarefa(); return 1; }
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
