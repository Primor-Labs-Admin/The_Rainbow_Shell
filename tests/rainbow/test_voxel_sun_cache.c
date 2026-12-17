/* Static shadow cache: exact differential against full rebuild and sweep.
 * All fixtures generated here; no game data. */
#define _POSIX_C_SOURCE 199309L
#include "ct_voxel_diorama.h"
#include <stdio.h>
#include <time.h>
static CtDioScene scene;
static CtDioSun ref, fast;
static CtDioSunCache cache;
static uint32_t state=0x157957a1u;
static unsigned rnd(void) { state=state*1664525u+1013904223u; return state>>8; }
static double now(void) { struct timespec ts; clock_gettime(CLOCK_MONOTONIC,&ts); return ts.tv_sec*1000.0+ts.tv_nsec/1e6; }
typedef struct { float x,y,z; } Column;
static Column cols[4096];
int main(void) {
  const int sizes[][2]={{1,1},{3,7},{16,14},{64,64},{80,79},{79,80}};
  unsigned frames=0; double baseMs=0, fastMs=0, largeBase=0, largeFast=0;
  for(unsigned dim=0;dim<sizeof sizes/sizeof sizes[0];dim++) {
    const int C=sizes[dim][0],R=sizes[dim][1];
    memset(&scene,0,sizeof scene);
    for(int i=0;i<C*R;i++) {
      scene.kind[i]=(uint8_t)(rnd()%4);
      scene.h[i]=(uint8_t)(8+rnd()%57);
    }
    for(int f=0;f<96;f++) {
      CtDioStyle st=CtDioStylePreset(f<48?0:3);
      if(f==16 || f==64) scene.kind[(C*R)/2]=(uint8_t)((scene.kind[(C*R)/2]+1)%4);
      if(f==24 || f==72) scene.h[(C*R)/3]^=16;
      if(f>=80) st.overhang=48;
      /* A disappearing figure, edge/off-map columns, dense overlapping
       * emitters, and empty frames are covered in both sun directions. */
      int n=f%12==0?0:f%12==1?4096:160;
      for(int i=0;i<n;i++) {
        cols[i].x=(float)((int)(rnd()%(C*16+8))-4)+0.5f;
        cols[i].y=(float)((int)(rnd()%(R*16+8))-4)+0.5f;
        cols[i].z=(float)(rnd()%280);
      }
      double t=now();
      if(!CtDioSunBegin(&ref,&scene,C,R,&st))return 1;
      for(int i=0;i<n;i++) CtDioSunColumn(&ref,cols[i].x,cols[i].y,cols[i].z);
      CtDioSunSweep(&ref);
      double b=now()-t;
      CtDioSunDirty dirty;
      t=now();
      if(!CtDioSunCachedBegin(&fast,&scene,C,R,&st,&cache,&dirty))return 2;
      for(int i=0;i<n;i++) CtDioSunCachedColumn(&fast,&dirty,cols[i].x,cols[i].y,cols[i].z);
      CtDioSunCachedSweep(&fast,&dirty);
      double a=now()-t;
      size_t bytes=(size_t)ref.gw*ref.gh*sizeof(float);
      if(ref.gw!=fast.gw||ref.gh!=fast.gh||ref.se!=fast.se||ref.drop!=fast.drop||
         memcmp(ref.occ,fast.occ,bytes)||memcmp(ref.up,fast.up,bytes)) {
        fprintf(stderr,"shadow divergence at %dx%d frame %d\n",C,R,f);return 3;
      }
      baseMs+=b;fastMs+=a; if(C>=64){largeBase+=b;largeFast+=a;}frames++;
    }
  }
  printf("Sun cache: %u exact frames; %u hits, %u misses; %.2f ms full, %.2f ms cached; large maps %.2f ms full, %.2f ms cached; extra storage %zu bytes\n",frames,cache.hits,cache.misses,baseMs,fastMs,largeBase,largeFast,sizeof cache);
  return cache.hits==534 && cache.misses==42?0:4;
}
