/* Original synthetic regression: same RGB, depth and overhang buffer with
 * and without broad-phase visibility; no game data. */
#define _POSIX_C_SOURCE 199309L
#include "ct_voxel_diorama.h"
#include <stdio.h>
#include <time.h>
#define N 64
#define MAXP (CT_DIO_W * CT_DIO_H * 4)
static uint8_t tex[N*16*N*16*3], prio[N*16*N*16], shape[N*N];
static uint8_t rgb[2][MAXP*3], over[2][MAXP];
static float depth[2][MAXP];
static CtDioScene scene;
static CtDioSun sun;
static double now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC,&t); return t.tv_sec*1000.0+t.tv_nsec/1e6; }
int main(void) {
  const int widths[]={256,306,340,358,398,448,522,544};
  unsigned checks=0, rejected=0, groups=0;
  double elapsed[2]={0,0};
  for (size_t i=0;i<sizeof tex;i++) tex[i]=(uint8_t)(32+(i*2654435761u>>24)%224);
  for (int y=0;y<N;y++) for(int x=0;x<N;x++) {
    /* Long box runs crossing chunks, isolated blocks, floating canopies. */
    shape[y*N+x]=(x%11==0 && y>2 && y<50) || (x+2*y)%13==0;
    if (!shape[y*N+x] && (x+3*y)%9==0)
      for(int j=0;j<16;j++) memset(prio+(size_t)(16*y+j)*16*N+16*x,1,16);
  }
  CtDioRoom room={tex,prio,shape,NULL,N,N,0,0,0,0};
  for(int style=0;style<5;style++) {
    CtDioStyle st=CtDioStylePreset(style==4?0:style);
    if(style==4) st.stand=1;   /* V7 (on in the presets now; kept explicit): what stands, culled by its card's own bounds */
    if (!CtDioBuildScene(&room,&st,&scene)) return 1;
    if (style==4 && !scene.stands) return 8;
    if (!CtDioSunBegin(&sun,&scene,N,N,&st)) return 2;
    CtDioSunSweep(&sun);
    for(int wi=0;wi<(int)(sizeof widths/sizeof widths[0]);wi++) for(int sc=1;sc<=2;sc++) for(int cam=0;cam<6;cam++) {
      int w=widths[wi]*sc,h=CT_DIO_H*sc;
      size_t n=(size_t)w*h;
      const float xy[][2]={{16,16},{512,512},{980,980},{500,20},{20,980},{1024,500}};
      CtDioView v[2];
      for(int k=0;k<2;k++) {
        v[k]=(CtDioView){.rgb=rgb[k],.depth=depth[k],.rgb_bytes=n*3,.depth_count=n,.w=w,.h=h,.over=over[k],.over_count=n,.scale=sc,.sun=&sun};
        if(!CtDioViewSetup(&v[k],&st,xy[cam][0],xy[cam][1])) return 3;
        double t=now();
        if(!CtDioRenderInternal(&v[k],&room,&scene,&st,k)) return 4;
        elapsed[k]+=now()-t;
      }
      if(memcmp(rgb[0],rgb[1],n*3)||memcmp(depth[0],depth[1],n*sizeof(float))||memcmp(over[0],over[1],n)) {
        fprintf(stderr,"Mismatch style=%d width=%d scale=%d cam=%d\n",style,w,sc,cam); return 5;
      }
      checks++;
      uint8_t visible[CT_DIO_GROUPS][CT_DIO_GROUPS];
      CtDioVisibility(&v[1],&room,&scene,&st,visible);
      for(int y=0;y<N/CT_DIO_GROUP;y++) for(int x=0;x<N/CT_DIO_GROUP;x++) {groups++; rejected+=!visible[y][x];}
      /* Compare the same image when rendered via disjoint bands. */
      for(int b=0;b<4;b++) {
        CtDioView band=v[1]; int y0=h*b/4,y1=h*(b+1)/4; size_t off=(size_t)y0*w;
        band.rgb=rgb[1]+off*3; band.depth=depth[1]+off; band.over=over[1]+off;
        band.fullH=h; band.y0=y0; band.h=y1-y0;
        if(!CtDioRender(&band,&room,&scene,&st)) return 6;
      }
      if(memcmp(rgb[0],rgb[1],n*3)||memcmp(depth[0],depth[1],n*sizeof(float))||memcmp(over[0],over[1],n)) return 7;
      checks++;
    }
  }
  printf("Visibility: %u equal RGB/depth/overhang comparisons; %u/%u groups omitted; render only %.2f ms baseline, %.2f ms candidate\n",checks,rejected,groups,elapsed[0],elapsed[1]);
  return rejected?0:8;
}
