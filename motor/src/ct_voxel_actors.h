#ifndef CT_VOXEL_ACTORS_H
#define CT_VOXEL_ACTORS_H
#include "ct_voxel_surface.h"
/* The packed collision shape 1 is a full solid block. It is not a height.
 * Extrude only a full solid cell with foreground evidence; this is a
 * provisional presentation heuristic, never a change to the collision map. */
static inline int CtVoxelBuildHeights(const uint8_t *shape,size_t shape_n,const uint8_t *front,size_t front_n,
                                      int cols,int rows,uint8_t *out,size_t out_n){
  if(!shape||!front||!out||cols<1||cols>64||rows<1||rows>64)return 0;
  size_t cells=(size_t)cols*rows,pixels=cells*256;
  if(shape_n<cells||front_n<pixels||out_n<cells||CtVoxelOverlap(out,cells,shape,cells)||CtVoxelOverlap(out,cells,front,pixels))return 0;
  for(size_t i=0;i<cells;i++)if(shape[i]>31)return 0;
  int width=cols*16;
  for(int y=0;y<rows;y++)for(int x=0;x<cols;x++){
    unsigned count=0;size_t i=(size_t)y*cols+x;
    if(shape[i]==1)for(int j=0;j<16;j++)for(int k=0;k<16;k++)
      count+=front[(size_t)(y*16+j)*width+x*16+k]!=0;
    out[i]=(uint8_t)(count>=128?8:0);
  }
  return 1;
}
/* One opaque original sprite pixel, on a camera-facing vertical billboard.
 * wx/wy are the object's foot in map coordinates; dx/dy its pixel offset
 * in the original 2D draw. The caller skips transparent/stencil pixels.
 * Depth is tested against the same geometry buffer, not screen draw order. */
static inline int CtVoxelActorPixel(CtVoxelView *v,const CtVoxelSurface *s,int wx,int wy,int dx,int dy,const uint8_t rgb[3]){
  if(!v||!s||!rgb||!v->rgb||!v->depth||!s->height||s->cols<1||s->cols>64||s->rows<1||s->rows>64||
     wx<0||wy<0||wx>=s->cols*16||wy>=s->rows*16||dx< -272||dx>272||dy< -272||dy>272||
     v->w<1||v->w>544||v->h<1||v->h>224||v->rgb_bytes<(size_t)v->w*v->h*3||v->depth_count<(size_t)v->w*v->h||
     s->height_bytes<(size_t)s->cols*s->rows||!isfinite(v->zoom)||v->zoom<1||v->zoom>64||
     !isfinite(v->cx)||!isfinite(v->cy)||!isfinite(v->pitch)||v->pitch<.5f||v->pitch>.9f)return 0;
  float base=s->height[(wy/16)*s->cols+wx/16];if(base>16)return 0;
  float x0=CtVoxelScreenX(v,wx+dx),x1=x0+v->zoom;
  float y0=CtVoxelScreenY(v,wy,base)+dy*v->zoom,y1=y0+v->zoom;
  if(x1<=0||x0>=v->w||y1<=0||y0>=v->h)return 1;
  int l=(int)fmaxf(0,ceilf(x0-.5f)),r=(int)fminf(v->w,ceilf(x1-.5f));
  int a=(int)fmaxf(0,ceilf(y0-.5f)),b=(int)fminf(v->h,ceilf(y1-.5f));
  float cosPitch=sqrtf(1-v->pitch*v->pitch);
  for(int y=a;y<b;y++){
    float z=base+fmaxf(0,-dy-(y+.5f-y0)/v->zoom)/cosPitch;
    float d=wy*cosPitch+z*v->pitch;
    for(int x=l;x<r;x++){
      size_t i=(size_t)y*v->w+x;if(d<v->depth[i])continue;
      v->depth[i]=d;memcpy(v->rgb+i*3,rgb,3);
    }
  }
  return 1;
}
#endif
