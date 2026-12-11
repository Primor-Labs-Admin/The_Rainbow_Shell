#include "ct_voxel_actors.h"
#include <assert.h>
#include <stdio.h>
static uint8_t texture[32*32*3],shape[4],front[32*32],height[4],out[64*64*3];
static float depth[64*64];
int main(void){
  memset(texture,60,sizeof texture);memset(front,1,sizeof front);
  shape[0]=1;shape[1]=2;shape[2]=1;shape[3]=0;
  for(int y=16;y<32;y++)for(int x=0;x<16;x++)front[y*32+x]=0;
  assert(CtVoxelBuildHeights(shape,4,front,sizeof front,2,2,height,4));
  assert(height[0]==8&&height[1]==0&&height[2]==0&&height[3]==0);
  shape[3]=32;assert(!CtVoxelBuildHeights(shape,4,front,sizeof front,2,2,height,4));assert(height[0]==8&&height[3]==0);shape[3]=0;
  assert(!CtVoxelBuildHeights(shape,4,front,sizeof front-1,2,2,height,4));
  assert(!CtVoxelBuildHeights(shape,4,front,sizeof front,2,2,shape,4));
  CtVoxelSurface s={texture,sizeof texture,height,4,2,2};
  CtVoxelView v={out,sizeof out,depth,64*64,64,64,0,0,0,0};
  assert(CtVoxelViewSetup(&v,&s,16,16,.7f));assert(CtVoxelSurfaceRender(&v,&s));
  uint8_t red[3]={255,0,0};assert(CtVoxelActorPixel(&v,&s,24,24,0,-4,red));
  unsigned n=0;for(size_t i=0;i<64*64;i++)n+=out[i*3]==255;assert(n>0);
  for(size_t i=0;i<64*64;i++)depth[i]=1e20f;
  uint8_t blue[3]={0,0,255};assert(CtVoxelActorPixel(&v,&s,24,24,0,-4,blue));
  for(size_t i=0;i<64*64;i++)assert(out[i*3+2]!=255);
  assert(!CtVoxelActorPixel(&v,&s,32,24,0,-4,red));
  assert(!CtVoxelActorPixel(&v,&s,24,24,273,0,red));
  puts("VOXEL ACTORS PASS: conservative height, source bounds, billboard, depth occlusion");return 0;
}
