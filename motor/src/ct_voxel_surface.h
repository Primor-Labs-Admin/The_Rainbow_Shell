#ifndef CT_VOXEL_SURFACE_H
#define CT_VOXEL_SURFACE_H
#include <stdint.h>
#include <stddef.h>
#include <math.h>
#include <string.h>
/* Original, CPU-only orthographic diorama. Source is a live, already baked
 * map (RGB24, one 16px tile per grid cell), never the composed game frame.
 * Heights are explicit presentation parameters, not game physics. */
#define CT_VOXEL_CELL 16
#define CT_VOXEL_MAP_MAX 64
#define CT_VOXEL_FRAME_MAX 544
#define CT_VOXEL_FRAME_H 224
typedef struct {
  const uint8_t *rgb; size_t rgb_bytes;
  const uint8_t *height; size_t height_bytes;
  int cols, rows;
} CtVoxelSurface;
typedef struct {
  uint8_t *rgb; size_t rgb_bytes;
  float *depth; size_t depth_count;
  int w,h;
  float cx,cy,zoom,pitch;
} CtVoxelView;
static inline int CtVoxelOverlap(const void *a,size_t an,const void *b,size_t bn){
  uintptr_t x=(uintptr_t)a,y=(uintptr_t)b;
  return x<=y?y-x<an:x-y<bn;
}
static inline float CtVoxelClamp(float v,float lo,float hi){return v<lo?lo:v>hi?hi:v;}
/* The camera looks down toward -Y. X is horizontal, Z is truly vertical.
 * pitch = sin(elevation); defaults are provisional, not an approved style. */
static inline int CtVoxelViewSetup(CtVoxelView *v,const CtVoxelSurface *s,float cx,float cy,float pitch){
  if(!v||!s||s->cols<1||s->cols>CT_VOXEL_MAP_MAX||s->rows<1||s->rows>CT_VOXEL_MAP_MAX||
     v->w<1||v->w>CT_VOXEL_FRAME_MAX||v->h<1||v->h>CT_VOXEL_FRAME_H||
     !isfinite(cx)||!isfinite(cy)||!isfinite(pitch)||pitch<0.5f||pitch>0.9f)return 0;
  float mw=s->cols*CT_VOXEL_CELL,mh=s->rows*CT_VOXEL_CELL;
  float zoom=fmaxf(1.0f,fmaxf(v->w/mw,v->h/(mh*pitch)));
  float hx=fminf(mw*.5f,v->w/(2*zoom)),hy=fminf(mh*.5f,v->h/(2*zoom*pitch));
  v->cx=CtVoxelClamp(cx,hx,mw-hx);v->cy=CtVoxelClamp(cy,hy,mh-hy);
  v->zoom=zoom;v->pitch=pitch;return 1;
}
static inline int CtVoxelSurfaceValid(const CtVoxelView *v,const CtVoxelSurface *s){
  if(!v||!s||!s->rgb||!s->height||!v->rgb||!v->depth||s->cols<1||s->cols>64||s->rows<1||s->rows>64||
     v->w<1||v->w>544||v->h<1||v->h>224||!isfinite(v->cx)||!isfinite(v->cy)||
     !isfinite(v->zoom)||v->zoom<1||v->zoom>64||!isfinite(v->pitch)||v->pitch<.5f||v->pitch>.9f||
     v->cx<0||v->cy<0||v->cx>s->cols*16||v->cy>s->rows*16)return 0;
  size_t cells=(size_t)s->cols*s->rows,src=cells*16*16*3,n=(size_t)v->w*v->h;
  if(s->rgb_bytes<src||s->height_bytes<cells||v->rgb_bytes<n*3||v->depth_count<n||
     CtVoxelOverlap(v->rgb,n*3,s->rgb,src)||CtVoxelOverlap(v->rgb,n*3,s->height,cells)||
     CtVoxelOverlap(v->depth,n*sizeof(float),s->rgb,src)||CtVoxelOverlap(v->depth,n*sizeof(float),s->height,cells)||
     CtVoxelOverlap(v->rgb,n*3,v->depth,n*sizeof(float)))return 0;
  for(size_t i=0;i<cells;i++)if(s->height[i]>16)return 0;
  return 1;
}
static inline float CtVoxelScreenX(const CtVoxelView *v,float x){return v->w*.5f+(x-v->cx)*v->zoom;}
static inline float CtVoxelScreenY(const CtVoxelView *v,float y,float z){return v->h*.5f+((y-v->cy)*v->pitch-z*sqrtf(1-v->pitch*v->pitch))*v->zoom;}
/* Rectangles are exact projected faces for this orthographic camera (yaw 0).
 * Interpolate source UV and Z for each covered pixel. The near face samples
 * the tile's front edge, darkened, and the top samples its complete texture. */
static inline void CtVoxelSurfaceFace(CtVoxelView *v,const CtVoxelSurface *s,int tx,int ty,int top,int front,int bottom){
  float x0=CtVoxelScreenX(v,tx*16),x1=CtVoxelScreenX(v,tx*16+16);
  float wy=ty*16+(front?16:0),y0=CtVoxelScreenY(v,wy,top);
  float y1=CtVoxelScreenY(v,wy+(front?0:16),front?bottom:top);
  if(x1<=x0||y1<=y0||x1<=0||x0>=v->w||y1<=0||y0>=v->h)return;
  int l=(int)fmaxf(0,ceilf(x0-.5f)),r=(int)fminf(v->w,ceilf(x1-.5f));
  int a=(int)fmaxf(0,ceilf(y0-.5f)),b=(int)fminf(v->h,ceilf(y1-.5f));
  float cosPitch=sqrtf(1-v->pitch*v->pitch);int mw=s->cols*16;
  for(int y=a;y<b;y++){
    float t=(y+.5f-y0)/(y1-y0);int sy=front?15:(int)CtVoxelClamp(t*16,0,15);
    float worldY=wy+(front?0:t*16),z=front?top+(bottom-top)*t:top;
    float depth=worldY*cosPitch+z*v->pitch;
    for(int x=l;x<r;x++){
      int sx=(int)CtVoxelClamp((x+.5f-x0)*16/(x1-x0),0,15);
      size_t at=(size_t)y*v->w+x;if(depth<=v->depth[at])continue;
      const uint8_t *p=s->rgb+((size_t)(ty*16+sy)*mw+tx*16+sx)*3;
      v->depth[at]=depth;for(int c=0;c<3;c++)v->rgb[at*3+c]=front?(uint8_t)(p[c]*3/4):p[c];
    }
  }
}
static inline int CtVoxelSurfaceRender(CtVoxelView *v,const CtVoxelSurface *s){
  if(!CtVoxelSurfaceValid(v,s))return 0;
  size_t n=(size_t)v->w*v->h;
  memset(v->rgb,0,n*3);for(size_t i=0;i<n;i++)v->depth[i]=-1e30f;
  /* Render base ground even under raised cells to avoid holes at the map edge.
   * It remains behind all true top/front geometry in the depth buffer. */
  for(int y=0;y<s->rows;y++)for(int x=0;x<s->cols;x++)CtVoxelSurfaceFace(v,s,x,y,0,0,0);
  for(int y=0;y<s->rows;y++)for(int x=0;x<s->cols;x++){
    int z=s->height[y*s->cols+x];if(!z)continue;
    CtVoxelSurfaceFace(v,s,x,y,z,0,0);
    int next=y+1<s->rows?s->height[(y+1)*s->cols+x]:0;
    if(z>next)CtVoxelSurfaceFace(v,s,x,y,z,1,next);
  }
  return 1;
}
#endif
