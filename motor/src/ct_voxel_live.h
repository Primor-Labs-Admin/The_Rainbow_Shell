#ifndef CT_VOXEL_LIVE_H
#define CT_VOXEL_LIVE_H
#include "ct_voxel_actors.h"
#include "motion.h"
/* Capture is already performed by the original compositor; do not redraw
 * scripts or advance animations. A missing OAM/object association is not
 * permission to invent a world position. Fail the whole presentation back
 * to 2D for unknown objects, stencils or saturated capture. */
static inline int CtVoxelLiveSpritesRegion(CtVoxelView *v,const CtVoxelSurface *s,const CtMotFrame *m,int ox,int oy){
  if(!CtVoxelSurfaceValid(v,s)||!m||m->w!=v->w||!m->valid||m->nspr<0||m->nspr>=CT_MOT_MAXSPR||
     m->nspx<0||m->nspx>=CT_MOT_MAXSPX||m->cW<1||m->cW>CT_VOXEL_MAP_MAX*16||m->cH<1||m->cH>CT_VOXEL_MAP_MAX*16||
     ox<0||oy<0||ox>m->cW-s->cols*16||oy>m->cH-s->rows*16||
     m->camX< -2048||m->camX>2048||m->camY< -2048||m->camY>2048)return 0;
  /* Two passes so rejected inputs do not partially composite a billboard. */
  for(int k=0;k<m->nspx;k++){
    int i=(m->spx[k].own&0x7f)-CT_MOT_SPR;
    if(i<0||i>=m->nspr||m->spx[k].hole||m->sprKey[i]<0||m->sprKey[i]>=64)return 0;
    int wx=m->sprX[i],wy=m->sprY[i];
    if(wx<0||wy<0||wx>=m->cW||wy>=m->cH)return 0;
    int dx=(int)m->spx[k].x+m->camX-wx,dy=(int)m->spx[k].y+m->camY-wy;
    if(dx< -272||dx>272||dy< -272||dy>272)return 0;
  }
  for(int k=0;k<m->nspx;k++){
    int i=(m->spx[k].own&0x7f)-CT_MOT_SPR,wx=m->sprX[i],wy=m->sprY[i];
    int dx=(int)m->spx[k].x+m->camX-wx,dy=(int)m->spx[k].y+m->camY-wy;
    uint8_t color[3]={m->spx[k].r,m->spx[k].g,m->spx[k].b};
    if(wx<ox||wy<oy||wx>=ox+s->cols*16||wy>=oy+s->rows*16)continue;
    if(!CtVoxelActorPixel(v,s,wx-ox,wy-oy,dx,dy,color))return 0;
  }
  return 1;
}
static inline int CtVoxelLiveSprites(CtVoxelView *v,const CtVoxelSurface *s,const CtMotFrame *m){
  if(!CtVoxelSurfaceValid(v,s)||!m||m->cW!=s->cols*16||m->cH!=s->rows*16)return 0;
  return CtVoxelLiveSpritesRegion(v,s,m,0,0);
}
#endif
