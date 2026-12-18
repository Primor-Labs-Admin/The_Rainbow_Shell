// vis25d_paralelo.h -- R06: a small pool of SDL threads that runs the 2.5D renderer's rows in parallel
// (Ct25dSetParallel). Each range of rows is computed by the same code as on one thread, so the picture is the same
// byte for byte; only the time changes. CT_25D_THREADS=N picks the helper threads (0 = everything on the calling
// thread); the default is one less than the processors, at most 3, so 4 threads work on a frame.
#ifndef CT_VIS25D_PARALELO_H
#define CT_VIS25D_PARALELO_H
#include <SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include "vis25d.h"

typedef struct {
  SDL_sem* go; SDL_sem* done;
  int workers;
  Ct25dRows fn; void* ctx; int rows, chunk;
  SDL_atomic_t next;
} Ct25dPool;
static Ct25dPool g_ct25dPool;

static void Ct25dPoolWork(Ct25dPool* p) {
  for (;;) {
    int c = SDL_AtomicAdd(&p->next, 1);           // the previous value: this thread's chunk
    int r0 = c * p->chunk;
    if (r0 >= p->rows) break;
    int r1 = r0 + p->chunk; if (r1 > p->rows) r1 = p->rows;
    p->fn(p->ctx, r0, r1);
  }
}
static int SDLCALL Ct25dPoolThread(void* u) {
  Ct25dPool* p = (Ct25dPool*)u;
  for (;;) { SDL_SemWait(p->go); Ct25dPoolWork(p); SDL_SemPost(p->done); }
  return 0;
}
// Runs fn over [0, rows) on the calling thread and the helpers; returns when every row is done. The semaphores
// order the memory: what the caller wrote before is seen by the helpers, what they wrote is seen after the return.
static void Ct25dPoolRun(Ct25dRows fn, void* ctx, int rows) {
  Ct25dPool* p = &g_ct25dPool;
  p->fn = fn; p->ctx = ctx; p->rows = rows;
  p->chunk = rows / ((p->workers + 1) * 4); if (p->chunk < 2) p->chunk = 2;
  SDL_AtomicSet(&p->next, 0);
  for (int i = 0; i < p->workers; i++) SDL_SemPost(p->go);
  Ct25dPoolWork(p);
  for (int i = 0; i < p->workers; i++) SDL_SemWait(p->done);
}
// Starts the helpers once and hands the pool to the renderer. Returns the number of helper threads (0: none).
static int Ct25dPoolStart(void) {
  static int started = -1;
  if (started >= 0) return started;
  started = 0;
  int n = SDL_GetCPUCount() - 1;
  if (n > 3) n = 3;
  const char* env = getenv("CT_25D_THREADS");
  if (env && *env) { n = atoi(env); if (n > 7) n = 7; }
  if (n <= 0) return 0;
  Ct25dPool* p = &g_ct25dPool;
  p->go = SDL_CreateSemaphore(0); p->done = SDL_CreateSemaphore(0);
  if (!p->go || !p->done) return 0;
  for (int i = 0; i < n; i++) {
    SDL_Thread* t = SDL_CreateThread(Ct25dPoolThread, "trs-25d", p);
    if (!t) break;
    SDL_DetachThread(t);
    p->workers++;
  }
  if (p->workers > 0) Ct25dSetParallel(Ct25dPoolRun);
  started = p->workers;
  return started;
}
#endif
