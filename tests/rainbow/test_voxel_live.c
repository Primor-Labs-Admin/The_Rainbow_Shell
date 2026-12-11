#include "ct_voxel_live.h"
#include <assert.h>
#include <stdio.h>
#define W 398
#define H 224
#define M 512
static uint8_t tex[M*M*3], height[32*32], out[W*H*3], before[W*H*3];
static float depth[W*H], prior[W*H];
static CtMotFrame frame;
static int checks;
#define CK(x) do { assert(x); checks++; } while(0)
static void unchanged(void){
  CK(!memcmp(out,before,sizeof out)); CK(!memcmp(depth,prior,sizeof depth));
}
int main(void){
  memset(tex,65,sizeof tex);
  CtVoxelSurface s={tex,sizeof tex,height,sizeof height,32,32};
  CtVoxelView v={out,sizeof out,depth,W*H,W,H,0,0,0,0};
  CK(CtVoxelViewSetup(&v,&s,256,256,.75f)); CK(CtVoxelSurfaceRender(&v,&s));
  frame.valid=1;frame.w=W;frame.cW=frame.cH=M;frame.camX=56;frame.camY=144;
  frame.nspr=1;frame.sprKey[0]=2;frame.sprX[0]=frame.sprY[0]=256;
  CtMotSpritePixel(&frame,200,104,255,0,0,CT_MOT_SPR);
  CK(CtVoxelLiveSprites(&v,&s,&frame));
  int red=0;for(size_t i=0;i<W*H;i++)red+=out[i*3]==255;
  CK(red>0); CK(frame.nspx==1 && frame.sprX[0]==256 && frame.camX==56);
  memcpy(before,out,sizeof out);memcpy(prior,depth,sizeof depth);
  CtMotSpriteHole(&frame,201,104,CT_MOT_SPR);
  CK(!CtVoxelLiveSprites(&v,&s,&frame));unchanged();frame.nspx=1;
  frame.sprKey[0]=0x10000;CK(!CtVoxelLiveSprites(&v,&s,&frame));unchanged();frame.sprKey[0]=2;
  frame.spx[0].own=CT_MOT_SPR+1;CK(!CtVoxelLiveSprites(&v,&s,&frame));unchanged();frame.spx[0].own=CT_MOT_SPR;
  frame.nspx=CT_MOT_MAXSPX;CK(!CtVoxelLiveSprites(&v,&s,&frame));unchanged();frame.nspx=1;
  frame.nspr=CT_MOT_MAXSPR;CK(!CtVoxelLiveSprites(&v,&s,&frame));unchanged();frame.nspr=1;
  frame.sprX[0]=M;CK(!CtVoxelLiveSprites(&v,&s,&frame));unchanged();frame.sprX[0]=256;
  frame.w=256;CK(!CtVoxelLiveSprites(&v,&s,&frame));unchanged();frame.w=W;
  frame.cW=256;CK(!CtVoxelLiveSprites(&v,&s,&frame));unchanged();frame.cW=M;
  frame.valid=0;CK(!CtVoxelLiveSprites(&v,&s,&frame));unchanged();frame.valid=1;
  frame.spx[0].x=32767;CK(!CtVoxelLiveSprites(&v,&s,&frame));unchanged();frame.spx[0].x=200;
  s.cols=2147483647;CK(!CtVoxelLiveSprites(&v,&s,&frame));unchanged();s.cols=32;
  CK(CtVoxelViewSetup(&v,&s,500,500,.75f));CK(v.cx<500&&v.cy<500);
  CK(CtVoxelViewSetup(&v,&s,0,0,.75f));CK(v.cx>0&&v.cy>0);
  CK(CtVoxelSurfaceRender(&v,&s));for(size_t i=0;i<W*H;i++)assert(depth[i]>-1e29f);
  /* A backing map may contain other rooms. Feet are in world coordinates. */
  s.cols=s.rows=16;
  CK(CtVoxelViewSetup(&v,&s,128,128,.75f)); CK(CtVoxelSurfaceRender(&v,&s));
  memcpy(before,out,sizeof out);memcpy(prior,depth,sizeof depth);
  CK(CtVoxelLiveSpritesRegion(&v,&s,&frame,0,0));unchanged();
  CK(!CtVoxelLiveSpritesRegion(&v,&s,&frame,257,0));unchanged();
  CK(CtVoxelLiveSpritesRegion(&v,&s,&frame,128,128));
  red=0;for(size_t i=0;i<W*H;i++)red+=out[i*3]==255;
  CK(red>0);
  printf("VOXEL LIVE: %d checks, 0 failures (synthetic motion records)\n",checks);
  return 0;
}
