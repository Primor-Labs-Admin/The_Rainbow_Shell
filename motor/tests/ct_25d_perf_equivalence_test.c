/* Synthetic differential test: compile baseline vis25d with renamed public
 * symbols, compare pixels for every profile, aspect and scale. No game data. */
#include "vis25d.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int Baseline25dSelect(const char*,const char*);
int Baseline25dRender(const CtMotFrame*,const uint8_t*,int,int,uint8_t*);
/* R06: the renderer's rows may be handed to helper threads (Ct25dSetParallel). This stand-in runs the ranges on
 * this thread in an unusual order (last first, uneven sizes): if any row depended on another range, or a range were
 * skipped, the picture would differ from the baseline. */
static unsigned g_ranges;
static void scrambled(Ct25dRows fn, void* ctx, int rows) {
  int cut[8], n = 0, r = 0, step = rows / 5 + 1;
  while (r < rows && n < 7) { cut[n++] = r; r += step + (n % 2 ? 3 : -2); }
  cut[n] = rows;
  for (int i = n - 1; i >= 0; i--) if (cut[i] < cut[i + 1]) { fn(ctx, cut[i], cut[i + 1]); g_ranges++; }
}
#ifdef CT_25D_THREADS_TEST
/* Built with -DCT_25D_THREADS_TEST -pthread (CI runs it under ThreadSanitizer): a third pass hands the rows to three
 * real helper threads, with the motor's work sharing (vis25d_paralelo.h, there on SDL threads). */
#include <pthread.h>
#include <semaphore.h>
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
static void threaded(Ct25dRows fn, void* ctx, int rows) {
  g_pool.fn = fn; g_pool.ctx = ctx; g_pool.rows = rows;
  g_pool.chunk = rows / ((g_pool.workers + 1) * 4); if (g_pool.chunk < 2) g_pool.chunk = 2;
  g_pool.next = 0;
  for (int i = 0; i < g_pool.workers; i++) sem_post(&g_pool.go);
  poolWork();
  for (int i = 0; i < g_pool.workers; i++) sem_wait(&g_pool.done);
}
static void poolStart(void) {
  sem_init(&g_pool.go, 0, 0); sem_init(&g_pool.done, 0, 0); pthread_mutex_init(&g_pool.mu, NULL);
  for (int i = 0; i < 3; i++) { pthread_t t; if (!pthread_create(&t, NULL, poolThread, NULL)) { pthread_detach(t); g_pool.workers++; } }
  assert(g_pool.workers == 3);
}
#define PASSES 3
#else
#define PASSES 2
#endif
static CtMotFrame m;
static uint8_t fb[CT_MOT_W*CT_MOT_H*3];
static uint8_t a[sizeof fb*16], b[sizeof fb*16];
int main(void){
  const int widths[]={256,358,398,544};
#ifdef CT_25D_THREADS_TEST
  poolStart();
#endif
  const char *profiles[]={
    "10,12,0,62,22,55,16,200,214,236,45",
    "10,12,0,62,22,55,16,200,214,236,45,30,40,50,60",
    "20,22,240,64,16,75,28,200,214,236,70,90,80,70,60",
    "8,5,55,72,20,25,8,48,62,80,8,8,10,12,12",          // the Abalone's native "leve" (ct_te_native_visual.h)
    "12,8,100,70,20,35,12,45,60,76,12,20,24,25,35"      // ...and "luz"
  };
  unsigned checks=0;
  for(unsigned wi=0;wi<sizeof widths/sizeof *widths;wi++){
    int w=widths[wi];
    memset(&m,0,sizeof m);m.valid=1;m.w=w;m.bright=15;m.scene=wi;
    for(int y=0;y<CT_MOT_H;y++)for(int x=0;x<w;x++){
      size_t i=(size_t)y*w+x;
      m.own[i]=(y<20&&x>=40)?CT_MOT_FIXED:x%53<8?CT_MOT_BG1F:   // (the top-left corner stays map: the perspective's negative coordinates)
        (y>90&&y<110&&x>30&&x<55)?CT_MOT_SPR:
        (y>150&&y<170&&x>w-60&&x<w-20)?CT_MOT_FIXED:        // a screen-fixed box inside the map (a dialogue window)
        (y>120&&y<140&&x>100&&x<118)?CT_MOT_SPR+1:CT_MOT_BG1;
      for(int c=0;c<3;c++)fb[3*i+c]=(uint8_t)((x*13+y*17+c*31)^(x*y));
    }
    for(unsigned p=0;p<sizeof profiles/sizeof *profiles;p++){
      assert(Ct25dSelect("fixture=on",profiles[p]));
      assert(Baseline25dSelect("fixture=on",profiles[p]));
      for(int k=1;k<=4;k++){
        for(int par=0;par<PASSES;par++){
#ifdef CT_25D_THREADS_TEST
          Ct25dSetParallel(par==2?threaded:par?scrambled:NULL);
#else
          Ct25dSetParallel(par?scrambled:NULL);
#endif
          memset(a,0xA5,sizeof a);memset(b,0x5A,sizeof b);
          assert(Ct25dRender(&m,fb,w,k,a));
          assert(Baseline25dRender(&m,fb,w,k,b));
          assert(!memcmp(a,b,(size_t)w*CT_MOT_H*3*k*k));
          checks++;
        }
      }
    }
  }
  Ct25dSetParallel(NULL);
  assert(g_ranges>0);
  printf("25d: %u exact RGB comparisons against baseline (%u row ranges out of order)\n",checks,g_ranges);
  return 0;
}
