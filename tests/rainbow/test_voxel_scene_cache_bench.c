/* R04: identical synthetic 64x64 rooms, compare scene preparation only. */
#define _POSIX_C_SOURCE 199309L
#include "ct_voxel_diorama.h"
#include <stdio.h>
#include <time.h>
#include <assert.h>
#define N 64
static uint8_t rgb[N*16*N*16*3],prio[N*16*N*16],shape[N*N];
static uint8_t xr[CT_DIO_CACHE_TEXELS*3],xp[CT_DIO_CACHE_TEXELS],xs[CT_DIO_CELLS*CT_DIO_CELLS];
static CtDioSceneCache cache;
static CtDioScene scene,ref;
static double now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec*1000.0+t.tv_nsec/1e6;}
int main(void){
  for(size_t i=0;i<sizeof rgb;i++)rgb[i]=(uint8_t)(80+(i*13)%160);
  for(int i=0;i<N*N;i++)shape[i]=(i%7==0);
  CtDioFrameIn in={0};in.rgb=rgb;in.prio=prio;in.shape=shape;in.cols=N;in.rows=N;
  CtDioStyle st=CtDioStylePreset(0);
  CtDioWork wk={0};wk.scene=&scene;wk.xrgb=xr;wk.xprio=xp;wk.xshape=xs;wk.xTexels=sizeof xp;
  CtDioRoom room;int ring=0;
  double t=now();
  for(int i=0;i<120;i++)assert(CtDioSceneFor(&in,&st,&wk,NULL,&room,&ring));
  double fresh=(now()-t)/120;ref=scene;assert(ring==6);
  wk.sceneCache=&cache;t=now();
  for(int i=0;i<120;i++)assert(CtDioSceneFor(&in,&st,&wk,NULL,&room,&ring));
  double cached=(now()-t)/120;
  assert(cache.hits==119&&cache.misses==1&&!memcmp(&scene,&ref,sizeof scene));
  printf("voxel scene prep: fresh %.3f ms, cached %.3f ms (120 frames; %u hits, %u misses; cache %zu bytes)\n",fresh,cached,cache.hits,cache.misses,sizeof cache);
  return 0;
}
