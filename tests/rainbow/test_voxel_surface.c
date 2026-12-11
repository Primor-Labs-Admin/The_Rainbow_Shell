#include "ct_voxel_surface.h"
#include <assert.h>
#include <stdio.h>
#define W 398
#define H 224
static uint8_t tex[256*256*3],height[16*16],out[W*H*3],again[W*H*3];
static float depth[W*H];
int main(void){
  for(int y=0;y<256;y++)for(int x=0;x<256;x++){
    size_t p=((size_t)y*256+x)*3;tex[p]=(uint8_t)(32+x%16*12);tex[p+1]=(uint8_t)(32+y%16*12);tex[p+2]=80;
  }
  CtVoxelSurface s={tex,sizeof tex,height,sizeof height,16,16};
  CtVoxelView v={out,sizeof out,depth,W*H,W,H,0,0,0,0};
  assert(CtVoxelViewSetup(&v,&s,0,0,.7f));assert(v.cx>0&&v.cy>0);
  assert(CtVoxelSurfaceRender(&v,&s));
  for(size_t i=0;i<W*H;i++)assert(depth[i]>-1e29f&&out[i*3+2]==80);
  memcpy(again,out,sizeof out);assert(CtVoxelSurfaceRender(&v,&s));assert(!memcmp(again,out,sizeof out));
  height[7*16+7]=12;assert(CtVoxelSurfaceRender(&v,&s));assert(memcmp(again,out,sizeof out));
  unsigned side=0,top=0;for(size_t i=0;i<W*H;i++){side+=out[i*3+2]==60;top+=out[i*3+2]==80;}assert(side>0&&top>0);
  memcpy(again,out,sizeof out);height[0]=17;assert(!CtVoxelSurfaceRender(&v,&s));assert(!memcmp(again,out,sizeof out));height[0]=0;
  s.rgb_bytes--;assert(!CtVoxelSurfaceRender(&v,&s));assert(!memcmp(again,out,sizeof out));s.rgb_bytes++;
  v.rgb=tex;assert(!CtVoxelSurfaceRender(&v,&s));v.rgb=out;
  v.w=256;assert(CtVoxelViewSetup(&v,&s,256,256,.7f));assert(CtVoxelSurfaceRender(&v,&s));
  for(size_t i=0;i<256*H;i++)assert(depth[i]>-1e29f);
  s.cols=65;assert(!CtVoxelViewSetup(&v,&s,0,0,.7f));assert(!CtVoxelSurfaceRender(&v,&s));
  puts("VOXEL SURFACE PASS: texture, depth, side, deterministic, 398/256x224, bounds, no writes on invalid input");return 0;
}
