/* Original data-free 3D voxel reference rasterizer. Orthographic camera,
 * triangular faces, interpolated depth, no dependencies on game data. */
#ifndef CT_VOXEL_LAB_H
#define CT_VOXEL_LAB_H
#include <stdint.h>
#include <stddef.h>
#include <math.h>
#include <string.h>
typedef struct { float x,y,z; } CtVoxelPoint;
typedef struct { uint8_t x,y,z,w,d,h,r,g,b; } CtVoxelBox;
typedef struct { int w,h; uint8_t* rgb; float* depth; float scale; } CtVoxelTarget;
static inline CtVoxelPoint CtVoxelProject(const CtVoxelTarget* t,float x,float y,float z) {
  return (CtVoxelPoint){t->w*0.5f+(x-y)*t->scale,
    t->h*0.20f+(x+y)*t->scale*0.5f-z*t->scale,
    x+y+z};
}
static inline float CtVoxelEdge(CtVoxelPoint a,CtVoxelPoint b,float x,float y){
  return (b.x-a.x)*(y-a.y)-(b.y-a.y)*(x-a.x);
}
static inline void CtVoxelTriangle(CtVoxelTarget* t,CtVoxelPoint a,CtVoxelPoint b,CtVoxelPoint c,const uint8_t rgb[3]){
  float area=CtVoxelEdge(a,b,c.x,c.y);
  if(fabsf(area)<0.0001f)return;
  int x0=(int)floorf(fminf(a.x,fminf(b.x,c.x))),x1=(int)ceilf(fmaxf(a.x,fmaxf(b.x,c.x)));
  int y0=(int)floorf(fminf(a.y,fminf(b.y,c.y))),y1=(int)ceilf(fmaxf(a.y,fmaxf(b.y,c.y)));
  if(x0<0)x0=0;
  if(y0<0)y0=0;
  if(x1>=t->w)x1=t->w-1;
  if(y1>=t->h)y1=t->h-1;
  for(int y=y0;y<=y1;y++)for(int x=x0;x<=x1;x++){
    float u=CtVoxelEdge(b,c,x+0.5f,y+0.5f)/area;
    float v=CtVoxelEdge(c,a,x+0.5f,y+0.5f)/area;
    float w=1-u-v;
    if(u<0||v<0||w<0)continue;
    float z=u*a.z+v*b.z+w*c.z;
    size_t i=(size_t)y*t->w+x;
    if(z>t->depth[i]){
      t->depth[i]=z;memcpy(t->rgb+i*3,rgb,3);
    }
  }
}
static inline void CtVoxelFace(CtVoxelTarget* t,const CtVoxelPoint p[8],int a,int b,int c,int d,const CtVoxelBox* box,unsigned light){
  uint8_t color[3]={(uint8_t)(box->r*light/100),(uint8_t)(box->g*light/100),(uint8_t)(box->b*light/100)};
  CtVoxelTriangle(t,p[a],p[b],p[c],color);CtVoxelTriangle(t,p[a],p[c],p[d],color);
}
static inline int CtVoxelRender(CtVoxelTarget* t,const CtVoxelBox* boxes,size_t count){
  if(!t||!t->rgb||!t->depth||!boxes||count>4096||t->w<1||t->w>2048||
     t->h<1||t->h>2048||!isfinite(t->scale)||t->scale<1||t->scale>64)return 0;
  for(size_t i=0;i<count;i++){
    const CtVoxelBox* b=boxes+i;
    if(!b->w||!b->d||!b->h||b->x+b->w>64||b->y+b->d>64||b->z+b->h>64)return 0;
  }
  for(size_t i=0;i<(size_t)t->w*t->h;i++){
    t->depth[i]=-1e30f;t->rgb[i*3]=16;t->rgb[i*3+1]=23;t->rgb[i*3+2]=34;
  }
  for(size_t i=0;i<count;i++){
    const CtVoxelBox* b=boxes+i;CtVoxelPoint p[8];
    for(int j=0;j<8;j++)p[j]=CtVoxelProject(t,b->x+((j&1)?b->w:0),b->y+((j&2)?b->d:0),b->z+((j&4)?b->h:0));
    /* Camera looks down toward the origin from +x,+y,+z. */
    CtVoxelFace(t,p,4,5,7,6,b,100);
    CtVoxelFace(t,p,1,3,7,5,b,72);
    CtVoxelFace(t,p,2,3,7,6,b,52);
  }
  return 1;
}
#endif
