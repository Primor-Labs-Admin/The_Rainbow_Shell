/* Synthetic coroutine hand-off: same test on Windows and Linux; no game resources. */
#include "sound/coro.h"
#include <assert.h>
#include <stdio.h>
typedef struct { SndCoro* co; int step; unsigned trace; } State;
static void work(void* p){
  State* s=p;
  for(int i=0;i<10000;i++){s->step++;s->trace=s->trace*33u+(unsigned)i;SndCoroYield(s->co);}
  s->step++;
}
int main(void){
  State a={0},b={0};
  a.co=SndCoroNew(work,&a);b.co=SndCoroNew(work,&b);
  assert(a.co&&b.co);
  unsigned expected=0;
  for(int i=0;i<10000;i++){
    expected=expected*33u+(unsigned)i;
    SndCoroResume(a.co);assert(a.step==i+1&&a.trace==expected&&b.step==i);
    SndCoroResume(b.co);assert(b.step==i+1&&b.trace==expected);
  }
  SndCoroResume(a.co);SndCoroResume(b.co);
  assert(a.step==10001&&b.step==10001);
  SndCoroResume(a.co);assert(a.step==10001);
  SndCoroFree(a.co);SndCoroFree(b.co);
  State c={0};c.co=SndCoroNew(work,&c);assert(c.co);SndCoroResume(c.co);assert(c.step==1);SndCoroFree(c.co);
  puts("R15 CORO PASS: 20000 ordered yields, completion, repeated resume and abandonment");
  return 0;
}
