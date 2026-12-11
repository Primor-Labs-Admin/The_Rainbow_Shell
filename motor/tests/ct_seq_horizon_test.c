/* No ROM: historical algorithm from immutable checkout; synthetic VRAM and CTWD. */
#include "scene_art.h"
#include "widext.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
void CtSceneArtEntry3Set(int steam,int own);
int CtSceneArtEntry3(const CtSeqPic*,int,int*,int,int);
static CtSeqPic pic;
static uint16_t planes[5*20*16];
static uint8_t sheets[3][65536],palette[256];
static int expectedLoc=107, requestedLoc=-1, resource=1;
int CtWideExtGet(int loc,CtWideExt* out) {
  requestedLoc=loc;
  if(!resource || loc!=expectedLoc) return 0;
  *out=(CtWideExt){0};
  out->w=20; out->h=16; out->planes=planes;
  out->pageSheet[1]=sheets[0]; out->pageSheet[3]=sheets[1]; out->pageSheet[2]=sheets[2];
  out->steamPal=palette;
  return 1;
}
const uint8_t* CtWideExtImage(const char* n,int* w,int* h) {(void)n;(void)w;(void)h;return NULL;}
void CtWideExtReportUse(int n) {(void)n;}
static unsigned rng=31337;
static unsigned rnd(void) {rng=rng*1664525u+1013904223u;return rng>>16;}
static unsigned checks;
static void compare(int layer,int x,int y,int pri) {
  int a=x,b=x;
  int ref=CtSceneArtEntry3(&pic,layer,&a,y,pri);
  int got=CtSceneHorizon(&pic,layer,&b,y,pri);
  assert(ref==got && a==b);
  ++checks;
}
int main(void) {
  CtSeqHorizon historic={107,2,0,96,106,48,80,32,1,42,79,2};
  for(unsigned i=0;i<32768;++i) pic.vram[i]=(uint16_t)rnd();
  for(unsigned i=0;i<256;++i) {pic.cgram[i]=(uint16_t)(rnd()&0x7fff); palette[i]=(uint8_t)(i&15);}
  for(unsigned i=0;i<sizeof planes/sizeof *planes;++i) planes[i]=(i%9==0)?0:257+(i%16);
  for(unsigned i=0;i<65536;++i) {sheets[0][i]=(i%5==0)?0:42; sheets[1][i]=(i%7==0)?0:17; sheets[2][i]=(uint8_t)(i%127+1);}
  pic.r[7]=0;pic.r[0x0b]=0x21;
  for(int use=0;use<2;++use) for(int frame=0;frame<3;++frame) {
    CtSceneArtEntry3Set(use,1); CtSceneHorizonSet(&historic,use);
    compare(-1,0,0,0);
    for(int y=0;y<224;++y) {
      pic.r[8]=y<70?96:106;
      pic.vofs[1]=(uint16_t)(frame*13+(y<70?0:17));
      pic.hofs[1]=(uint16_t)(frame==2?1019:frame*5);
      compare(-2,y,0,0);
      for(int x=-80;x<336;x+=3) for(int layer=0;layer<3;++layer) for(int pri=0;pri<2;++pri) {
        int hs=pic.hofs[layer]&1023;if(hs>=512)hs-=1024;
        compare(layer,x+hs,(y+pic.vofs[layer])&1023,pri);
      }
    }
    pic.vram[frame*61]^=0x1234;
  }
  CtSeqHorizon alternate=historic;alternate.loc=23;alternate.skySC=100;alternate.src=17;alternate.dst=53;
  expectedLoc=23;CtSceneHorizonSet(&alternate,1);assert(requestedLoc==23);
  int x=-20;pic.r[8]=100;pic.hofs[1]=0;pic.vofs[1]=0;
  CtSceneHorizon(&pic,-1,&x,0,0);CtSceneHorizon(&pic,-2,&x,0,0);
  x=-20;assert(CtSceneHorizon(&pic,1,&x,0,0)==-1 && x==4);
  alternate.loc=512;CtSceneHorizonSet(&alternate,1);
  x=-20;assert(CtSceneHorizon(&pic,1,&x,0,0)==-1 && x==-20);
  printf("Horizon: %u historical callback comparisons; alternate resource and neutral invalid profile OK\n",checks);
  return 0;
}
