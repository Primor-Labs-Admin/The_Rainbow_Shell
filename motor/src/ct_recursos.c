/* Painel de recursos: ver ct_recursos.h e docs/PAINEL_DE_RECURSOS.md. */
#include "ct_recursos.h"
#include "ct_memoria.h"
#include "ct_perfil.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#define PSAPI_VERSION 2   /* GetProcessMemoryInfo na kernel32: nenhuma biblioteca a mais */
#include <windows.h>
#include <psapi.h>
#else
#include <signal.h>
#include <time.h>
#include <unistd.h>
#endif

static double agoraMs(void) {
#ifdef _WIN32
  static LARGE_INTEGER f; LARGE_INTEGER t; if (!f.QuadPart) QueryPerformanceFrequency(&f);
  QueryPerformanceCounter(&t); return (double)t.QuadPart * 1e3 / (double)f.QuadPart;
#else
  struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (double)t.tv_sec * 1e3 + (double)t.tv_nsec / 1e6;
#endif
}

/* ---- contas ---- */
static int topo(const CtRecConta* c) { return c->n > 0 ? c->pilha[(c->n > 8 ? 8 : c->n) - 1] : CT_REC_LOGICA; }
static void fecha(CtRecConta* c, double agora) { if (c->aberto) c->ms[topo(c)] += agora - c->desde; c->desde = agora; }
void CtRecContaIni(CtRecConta* c, int parte, double agora) {
  fecha(c, agora);
  if (c->n < 8) c->pilha[c->n] = parte >= 0 && parte < CT_REC_N ? parte : CT_REC_LOGICA;
  c->n++;                                   /* (mais fundo que 8: conta na oitava) */
}
void CtRecContaFim(CtRecConta* c, double agora) { fecha(c, agora); if (c->n > 0) c->n--; }
void CtRecContaQuadroIni(CtRecConta* c, double agora) { c->aberto = 1; c->desde = c->trabIni = agora; memcpy(c->antes, c->ms, sizeof c->antes); }
void CtRecContaQuadroFim(CtRecConta* c, double agora, int pulado) {
  if (!c->aberto) return;
  fecha(c, agora); c->aberto = 0;
  const double t = agora - c->trabIni;
  if (t >= CT_REC_PARADA_MS) { memcpy(c->ms, c->antes, sizeof c->ms); c->paradas++; return; }
  const int b = t < 0 ? 0 : t > 63 ? 63 : (int)t;
  if (c->quadros < CT_REC_LISTA) c->lista[c->quadros] = (uint16_t)(t * 10 + .5);
  c->trab += t; if (t > c->pior) { c->pior = t; for (int i = 0; i < CT_REC_N; i++) c->nopior[i] = c->ms[i] - c->antes[i]; }
  c->hist[b]++; c->quadros++; c->pulados += pulado != 0;
}
int CtRecContaTexto(const CtRecConta* c, double janelaMs, char* out, int max) {
  static const char* const nome[CT_REC_N] = { "logica", "mapa", "imagem", "25d", "mundo", "salas", "som", "vozes", "entrega" };
  const double q = c->quadros ? c->quadros : 1; unsigned soma = 0; int p99 = 0;
  for (int i = 0; i < 64; i++) { soma += c->hist[i]; if (soma * 100ull >= c->quadros * 99ull) { p99 = i + 1; break; } }
  int n = snprintf(out, (size_t)max, "TRSREC1\njanela %.0f\nquadros %u\npulados %u\nparadas %u\ntrabalho %.3f\np99 %d\npior %.3f\n",
                   janelaMs, c->quadros, c->pulados, c->paradas, c->trab / q, c->quadros ? p99 : 0, c->pior);
  for (int i = 0; i < CT_REC_N && n > 0 && n < max; i++) n += snprintf(out + n, (size_t)(max - n), "parte.%s %.3f\npior.%s %.3f\n", nome[i], c->ms[i] / q, nome[i], c->nopior[i]);
  if (n > 0 && n < max && c->quadros) {
    n += snprintf(out + n, (size_t)(max - n), "lista ");
    for (unsigned i = 0; i < c->quadros && i < CT_REC_LISTA && n < max; i++) n += snprintf(out + n, (size_t)(max - n), "%s%u", i ? "," : "", c->lista[i]);
    if (n < max) n += snprintf(out + n, (size_t)(max - n), "\n");
  }
  return n > 0 && n < max ? n : 0;
}

/* ---- processo ---- */
int CtRecProcesso(long pid, double* usuarioMs, double* sistemaMs, uint64_t* memoria) {
#ifdef _WIN32
  HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, (DWORD)pid); if (!h) return 0;
  FILETIME a, b, k, u; PROCESS_MEMORY_COUNTERS m; DWORD fim = 0; memset(&m, 0, sizeof m); m.cb = sizeof m;
  const int ok = GetExitCodeProcess(h, &fim) && fim == STILL_ACTIVE && GetProcessTimes(h, &a, &b, &k, &u) && GetProcessMemoryInfo(h, &m, sizeof m);
  CloseHandle(h); if (!ok) return 0;
  *usuarioMs = (double)(((uint64_t)u.dwHighDateTime << 32) | u.dwLowDateTime) / 1e4;
  *sistemaMs = (double)(((uint64_t)k.dwHighDateTime << 32) | k.dwLowDateTime) / 1e4;
  *memoria = m.WorkingSetSize; return 1;
#elif defined(__linux__)
  char p[64], b[1024]; snprintf(p, sizeof p, "/proc/%ld/stat", pid);
  FILE* f = fopen(p, "r"); if (!f) return 0;
  const size_t n = fread(b, 1, sizeof b - 1, f); fclose(f); b[n] = 0;
  const char* e = strrchr(b, ')');          /* (o nome do programa pode ter espaços e parênteses) */
  char estado = 0; unsigned long long u = 0, k = 0; long long rss = 0;
  if (!e || sscanf(e + 1, " %c %*d %*d %*d %*d %*d %*u %*u %*u %*u %*u %llu %llu %*d %*d %*d %*d %*d %*d %*u %*u %lld", &estado, &u, &k, &rss) != 4 || estado == 'Z') return 0;
  const double t = 1e3 / (double)sysconf(_SC_CLK_TCK);
  *usuarioMs = (double)u * t; *sistemaMs = (double)k * t; *memoria = (uint64_t)(rss < 0 ? 0 : rss) * (uint64_t)sysconf(_SC_PAGESIZE);
  return 1;
#else
  (void)pid; (void)usuarioMs; (void)sistemaMs; (void)memoria; return 0;
#endif
}
int CtRecVigia(const char* arg) {
  char* fim = NULL; const long pid = arg ? strtol(arg, &fim, 10) : 0; double u, s; uint64_t m;
  if (pid <= 0 || !fim || *fim) return 2;
#ifndef _WIN32
  signal(SIGPIPE, SIG_IGN);
#endif
  while (CtRecProcesso(pid, &u, &s, &m)) {
    if (printf("%.1f %.1f %llu %.1f\n", u, s, (unsigned long long)m, agoraMs()) < 0 || fflush(stdout)) break;
#ifdef _WIN32
    Sleep(1000);
#else
    { const struct timespec t = { 1, 0 }; nanosleep(&t, NULL); }
#endif
  }
  return 0;
}

/* ---- a partida ---- */
#ifndef CT_RECURSOS_SO_CONTAS
#include "ct_abalone_embed.h"
unsigned g_recConsultas, g_recGravacoes, g_recFalhas, g_recBytes;   /* a conversa com o launcher, neste segundo (ct_abalone_embed.h) */
static CtRecConta g_rec; static double g_recT0 = -1; static int g_recQuer, g_recCena = -1;
void CtRecCena(int cena) { g_recCena = cena; }
void CtRecIni(int parte) { CtRecContaIni(&g_rec, parte, agoraMs()); }
void CtRecFim(void) { CtRecContaFim(&g_rec, agoraMs()); }
void CtRecQuadroIni(void) { CtPerfilEspera(0); CtRecContaQuadroIni(&g_rec, agoraMs()); }
#if !defined(_WIN32) || defined(CT_WIN_POSIX)
/* (no fio de fundo: montar e gravar isto no fio do jogo atrasava um quadro por segundo) */
static void gravaPerfil(const char* t, int n) { CtEmbedWrite("perfil", "perfil.tmp", t, (size_t)n, NULL, 0); }
static void gravaMapa(void) { int n = 0; char* p = CtMemTexto(&n, 0); if (p) CtEmbedWrite("memoria", "memoria.tmp", p, (size_t)n, NULL, 0); free(p); }
#define MEM_SEM_PEDIDO 10                   /* segundos sem ninguém na página da memória: o mapa desliga */
#endif
void CtRecQuadroFim(int pulado) {
  static int on = -1; if (on < 0) on = CtEmbedEnabled();
  const double t = agoraMs(); CtRecContaQuadroFim(&g_rec, t, pulado);
  CtPerfilEspera(1);                        /* (daqui até CtRecQuadroIni é espera pelo relógio) */
  if (g_recT0 < 0) g_recT0 = t;
  if (t - g_recT0 < 1000) return;
#if !defined(_WIN32) || defined(CT_WIN_POSIX)
  if (on) {
    const int antes = g_recQuer; g_recQuer = CtEmbedTake("recursos-quer");
    char b[4096]; int n;                    /* (o primeiro segundo depois de ligar tem medida inteira: as partes contam sempre) */
    if ((g_recQuer || antes) && (n = CtRecContaTexto(&g_rec, t - g_recT0, b, (int)sizeof b - 256)) > 0) {
      const double q = g_rec.quadros ? g_rec.quadros : 1; double espera = 0;
#ifdef CT_WIN_POSIX
      static double antes_; espera = ct_win_espera_ms - antes_; antes_ = ct_win_espera_ms;
#endif
      n += snprintf(b + n, 256, "cena %d\narq.consultas %.1f\narq.gravacoes %.1f\narq.kb %.1f\narq.falhas %u\narq.espera %.2f\n", g_recCena, g_recConsultas / q, g_recGravacoes / q, g_recBytes / q / 1024, g_recFalhas, espera); CtEmbedWrite("recursos", "recursos.tmp", b, (size_t)n, NULL, 0); }
    /* o mapa da memória: "memoria-quer" conta, "memoria-varre" também segue os ponteiros, "memoria-marca" recomeça a conta do que cresceu */
    const int varre = CtEmbedTake("memoria-varre"), quer = CtEmbedTake("memoria-quer"), marca = CtEmbedTake("memoria-marca");
    if ((varre || quer || marca) && !CtMemLiga(0)) CtEmbedWrite("memoria", "memoria.tmp", "TRSMEM0\n", 8, NULL, 0);
    else if (varre) { char* p = CtMemTexto(&n, 1); if (p) CtEmbedWrite("memoria", "memoria.tmp", p, (size_t)n, NULL, 0); free(p); }   /* (este para o jogo de propósito: os ponteiros não podem andar) */
    else if (quer) CtPerfilFundo(gravaMapa);
    if (marca) CtMemMarca();
    static int sozinho; sozinho = varre || quer || marca ? 0 : sozinho + 1;
    if (sozinho >= MEM_SEM_PEDIDO && CtMemModo() == 1) CtMemDesliga();
    static int meu;                         /* (o perfil pedido por aqui, não o de CT_PERFIL) */
    const int vivo = CtEmbedTake("perfil-vivo");
    if (meu && vivo) CtPerfilPede();
    else if (meu) { CtPerfilPara(); meu = 0; }
    else if (vivo && !CtPerfilEstado()) {
      CtPerfilVivo(gravaPerfil); meu = CtPerfilLiga(0);
      if (meu) CtPerfilEspera(1);
    }
  }
#endif
  __atomic_store_n(&g_recConsultas, 0, __ATOMIC_RELAXED); __atomic_store_n(&g_recGravacoes, 0, __ATOMIC_RELAXED);
  __atomic_store_n(&g_recFalhas, 0, __ATOMIC_RELAXED); __atomic_store_n(&g_recBytes, 0, __ATOMIC_RELAXED);
  const int prof = g_rec.n; int pilha[8]; memcpy(pilha, g_rec.pilha, sizeof pilha);
  memset(&g_rec, 0, sizeof g_rec); g_rec.n = prof; memcpy(g_rec.pilha, pilha, sizeof pilha); g_recT0 = t;
}
#endif
