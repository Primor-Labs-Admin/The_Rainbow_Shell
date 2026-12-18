/* ct_25d_replay.c -- R06: replays 2.5D frames captured with CT_25D_CAPTURA (vis25d_captura.h), compares the
 * current renderer with the R04 baseline byte for byte and times both, frame by frame.
 *
 * Build (the baseline is motor/src/vis25d.c at the R04 reference, its public symbols renamed):
 *   git show 8760fe8d8510b005765be6f2fefc61e8b63e3184:motor/src/vis25d.c > /tmp/vis25d-r04.c
 *   cc -std=c11 -O3 -I motor/src -DCt25dSelect=Baseline25dSelect -DCt25dOn=Baseline25dOn \
 *      -DCt25dRender=Baseline25dRender -c /tmp/vis25d-r04.c -o /tmp/r04.o
 *   cc -std=c11 -O3 -pthread -I motor/src motor/tests/ct_25d_replay.c motor/src/vis25d.c /tmp/r04.o -lm -o /tmp/ct_25d_replay
 * Run:
 *   ct_25d_replay [-k 1,2,3,4] [-r REPS] [-p PROFILE] [-t THREADS] [-s] FILE...
 *   -k: scales to render each frame at (default: the scale captured); -r: timed repetitions per frame (the median
 *   is kept; default 3); -p: profile instead of the captured one; -t: helper threads for the current renderer
 *   (Ct25dSetParallel; the baseline always runs on one thread); -s: only the current renderer (no baseline).
 * Prints, per scale and renderer: frames, mean, p50, p95, p99, max, frames over 12 / 16.67 / 33.3 / 50 ms, and
 * the number of frames whose RGB differs from the baseline. Exit 1 if any frame differs or nothing was read.
 * The capture files hold game pictures: they stay in a private folder; this program writes no picture. */
#define _POSIX_C_SOURCE 200809L
#include "vis25d.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include <pthread.h>
#include <semaphore.h>

/* -t N: N helper threads through Ct25dSetParallel, with the same work sharing as the motor's pool
 * (vis25d_paralelo.h, there on SDL threads). */
static struct { sem_t go, done; int workers; Ct25dRows fn; void* ctx; int rows, chunk, next; pthread_mutex_t mu; } g_pool;
static void poolWork(void) {
  for (;;) {
    pthread_mutex_lock(&g_pool.mu); int c = g_pool.next++; pthread_mutex_unlock(&g_pool.mu);
    int r0 = c * g_pool.chunk; if (r0 >= g_pool.rows) break;
    int r1 = r0 + g_pool.chunk; if (r1 > g_pool.rows) r1 = g_pool.rows;
    g_pool.fn(g_pool.ctx, r0, r1);
  }
}
static void* poolThread(void* u) { (void)u; for (;;) { sem_wait(&g_pool.go); poolWork(); sem_post(&g_pool.done); } return NULL; }
static void poolRun(Ct25dRows fn, void* ctx, int rows) {
  g_pool.fn = fn; g_pool.ctx = ctx; g_pool.rows = rows;
  g_pool.chunk = rows / ((g_pool.workers + 1) * 4); if (g_pool.chunk < 2) g_pool.chunk = 2;
  g_pool.next = 0;
  for (int i = 0; i < g_pool.workers; i++) sem_post(&g_pool.go);
  poolWork();
  for (int i = 0; i < g_pool.workers; i++) sem_wait(&g_pool.done);
}
static void poolStart(int n) {
  sem_init(&g_pool.go, 0, 0); sem_init(&g_pool.done, 0, 0); pthread_mutex_init(&g_pool.mu, NULL);
  for (int i = 0; i < n; i++) { pthread_t t; if (pthread_create(&t, NULL, poolThread, NULL)) break; pthread_detach(t); g_pool.workers++; }
  if (g_pool.workers) Ct25dSetParallel(poolRun);
}

int Baseline25dSelect(const char*, const char*);
int Baseline25dRender(const CtMotFrame*, const uint8_t*, int, int, uint8_t*);

#include "ct_25d_captura_ler.h"

static CtMotFrame g_m;
static uint8_t g_fb[CT_MOT_W * CT_MOT_H * 3], g_canvas[CT_MOT_W * CT_MOT_H * 3];
static uint8_t g_a[CT_MOT_W * CT_MOT_H * 3 * 16], g_b[CT_MOT_W * CT_MOT_H * 3 * 16];
static int readFrame(const char* path, Header* h) { return Ct25dCapturaLer(path, h, &g_m, g_fb, g_canvas); }
static double nowMs(void) {
  struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t);
  return t.tv_sec * 1000.0 + t.tv_nsec / 1e6;
}
static int cmpd(const void* a, const void* b) {
  double x = *(const double*)a, y = *(const double*)b; return x < y ? -1 : x > y;
}
static double pct(const double* s, int n, double q) {
  if (n <= 0) return 0;
  int i = (int)(q * (n - 1) + 0.5); if (i < 0) i = 0; if (i >= n) i = n - 1;
  return s[i];
}
static void report(const char* who, int k, double* t, int n, int diffs, int cmp) {
  if (!n) return;
  double sum = 0; int o12 = 0, o16 = 0, o33 = 0, o50 = 0;
  for (int i = 0; i < n; i++) { sum += t[i]; o12 += t[i] > 12.0; o16 += t[i] > 16.667; o33 += t[i] > 33.333; o50 += t[i] > 50.0; }
  qsort(t, (size_t)n, sizeof *t, cmpd);
  printf("%-8s k=%d frames=%d mean=%.3f p50=%.3f p95=%.3f p99=%.3f max=%.3f ms  >12ms=%d >16.67ms=%d >33.3ms=%d >50ms=%d",
         who, k, n, sum / n, pct(t, n, 0.50), pct(t, n, 0.95), pct(t, n, 0.99), t[n - 1], o12, o16, o33, o50);
  if (cmp) printf("  rgb_diff_frames=%d", diffs);
  printf("\n");
}

int main(int argc, char** argv) {
  int ks[4] = {0}, nk = 0, reps = 3, solo = 0;
  const char* profile = NULL;
  int first = 1;
  for (; first < argc && argv[first][0] == '-'; first++) {
    if (!strcmp(argv[first], "-k") && first + 1 < argc) {
      for (const char* p = argv[++first]; *p && nk < 4; p++) if (*p >= '1' && *p <= '4') ks[nk++] = *p - '0';
    } else if (!strcmp(argv[first], "-r") && first + 1 < argc) { reps = atoi(argv[++first]); if (reps < 1) reps = 1; if (reps > 99) reps = 99; }
    else if (!strcmp(argv[first], "-p") && first + 1 < argc) profile = argv[++first];
    else if (!strcmp(argv[first], "-s")) solo = 1;
    else if (!strcmp(argv[first], "-t") && first + 1 < argc) { int t = atoi(argv[++first]); if (t > 0) poolStart(t > 15 ? 15 : t); }
    else { fprintf(stderr, "unknown option %s\n", argv[first]); return 2; }
  }
  int files = argc - first;
  if (files <= 0) { fprintf(stderr, "usage: ct_25d_replay [-k 1234] [-r N] [-p PROFILE] [-t N] [-s] FILE...\n"); return 2; }
  int scales = nk ? nk : 1;
  double* tc = calloc((size_t)files * scales, sizeof *tc);
  double* tb = calloc((size_t)files * scales, sizeof *tb);
  int* nc = calloc((size_t)scales, sizeof *nc);
  int* diff = calloc((size_t)scales, sizeof *diff);
  int kOf[4] = {0}, bad = 0, read = 0;
  char selected[65] = "";
  if (!tc || !tb || !nc || !diff) return 2;
  for (int fi = 0; fi < files; fi++) {
    Header h;
    if (!readFrame(argv[first + fi], &h)) { fprintf(stderr, "skip %s (unreadable)\n", argv[first + fi]); bad++; continue; }
    const char* prof = profile ? profile : h.profile;
    if (strcmp(prof, selected)) {
      // A new profile restarts both renderers' per-scene light estimate exactly as the motor's selection does.
      if (!Ct25dSelect("replay", prof) || (!solo && !Baseline25dSelect("replay", prof))) {
        fprintf(stderr, "invalid profile %s\n", prof); return 2;
      }
      snprintf(selected, sizeof selected, "%s", prof);
    }
    read++;
    for (int si = 0; si < scales; si++) {
      int k = nk ? ks[si] : h.k;
      kOf[si] = k;
      size_t bytes = (size_t)h.w * k * CT_MOT_H * k * 3;
      double best[99], bb[99];
      for (int r = 0; r < reps; r++) {
        // Different filler in each output: a row a renderer leaves unwritten shows up as a difference.
        memset(g_a, 0xA5, bytes); memset(g_b, 0x5A, bytes);
        // Alternate which renderer goes first so neither always finds a warm cache.
        if (!solo && (r & 1)) { double t0 = nowMs(); int okb = Baseline25dRender(&g_m, g_fb, h.w, k, g_b); bb[r] = nowMs() - t0; if (!okb) bad++; }
        double t0 = nowMs(); int okc = Ct25dRender(&g_m, g_fb, h.w, k, g_a); best[r] = nowMs() - t0; if (!okc) bad++;
        if (!solo && !(r & 1)) { double t1 = nowMs(); int okb = Baseline25dRender(&g_m, g_fb, h.w, k, g_b); bb[r] = nowMs() - t1; if (!okb) bad++; }
        if (!solo && r == 0 && memcmp(g_a, g_b, bytes)) diff[si]++;
      }
      qsort(best, (size_t)reps, sizeof *best, cmpd);
      tc[(size_t)si * files + nc[si]] = best[reps / 2];
      if (!solo) { qsort(bb, (size_t)reps, sizeof *bb, cmpd); tb[(size_t)si * files + nc[si]] = bb[reps / 2]; }
      nc[si]++;
    }
  }
  int anyDiff = 0;
  for (int si = 0; si < scales; si++) {
    report("current", kOf[si], tc + (size_t)si * files, nc[si], diff[si], !solo);
    if (!solo) report("baseline", kOf[si], tb + (size_t)si * files, nc[si], 0, 0);
    anyDiff |= diff[si] != 0;
  }
  printf("read=%d unreadable_or_refused=%d\n", read, bad);
  free(tc); free(tb); free(nc); free(diff);
  return (anyDiff || !read || bad) ? 1 : 0;
}
