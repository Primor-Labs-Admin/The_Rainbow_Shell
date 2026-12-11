#ifndef CT_TE_EXPERIMENTS_H
#define CT_TE_EXPERIMENTS_H
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include "ct_te27_context.h"
#include "ct_te27_page.h"
/* Presentation-only adaptive scale. Timing measured in microseconds.
 * A caller must not use this decision to alter simulation or audio cadence. */
typedef struct { unsigned scale, slow, fast; } CtTePerf;
static inline unsigned CtTePerfSample(CtTePerf* s,unsigned requested,unsigned us){
  if(!s||requested<1||requested>4)return 1;
  if(s->scale<1||s->scale>requested){s->scale=requested;s->slow=s->fast=0;}
  /* R12: discard accumulated pressure at either bound; a later preference
   * increase must earn a fresh run of fast frames. */
  if(s->scale==requested)s->fast=0;
  if(s->scale==1)s->slow=0;
  if(us>12000){s->fast=0;if(s->scale>1&&s->slow<8)s->slow++;
    if(s->slow>=8&&s->scale>1){s->scale--;s->slow=0;}}
  else if(us<5000){s->slow=0;if(s->scale<requested&&s->fast<120)s->fast++;
    if(s->fast>=120&&s->scale<requested){s->scale++;s->fast=0;}}
  else s->slow=s->fast=0;
  return s->scale;
}
/* Per-map discovery. No undiscovered cell data enters the output.
 * Fixture contract only: production needs verified map/era identity and save binding. */
#define CT_TE_MAP_SIDE 64
typedef struct { unsigned era,loc,w,h; uint8_t seen[CT_TE_MAP_SIDE*CT_TE_MAP_SIDE]; } CtTeMap;
static inline int CtTeMapReset(CtTeMap* m,unsigned era,unsigned loc,unsigned w,unsigned h){
  if(!m||era>15||loc>511||w<1||h<1||w>64||h>64)return 0;
  memset(m,0,sizeof *m);m->era=era;m->loc=loc;m->w=w;m->h=h;return 1;
}
static inline int CtTeMapVisit(CtTeMap* m,unsigned era,unsigned loc,unsigned x,unsigned y){
  if(!m||era!=m->era||loc!=m->loc||x>=m->w||y>=m->h||m->w>64||m->h>64)return 0;
  m->seen[y*64+x]=1;return 1;
}
static inline int CtTeMapRender(const CtTeMap* m,const uint8_t* terrain,uint8_t* out,size_t cap){
  if(!m||!terrain||!out||!m->w||!m->h||m->w>64||m->h>64||cap<(size_t)m->w*m->h)return 0;
  for(unsigned y=0;y<m->h;y++)for(unsigned x=0;x<m->w;x++){
    size_t i=(size_t)y*m->w+x;
    out[i]=m->seen[y*64+x]?terrain[i]:0;
  }
  return 1;
}
/* A reviewed event is still required. This prototype joins the existing
 * context and page guards; no built-in dialogue, no gameplay activation. */
static inline int CtTe27ComposeReviewed(char* dst,size_t cap,size_t* len,const char* line,size_t n,
    const CtTe27Key* expected,const CtTe27Key* actual,int reviewed,int party,int visible,int choice){
  if(reviewed!=1||!CtTe27ContextMatches(expected,actual,party,visible,choice))return 0;
  return CtTe27AppendPage(dst,cap,len,line,n,1,choice);
}
#endif
