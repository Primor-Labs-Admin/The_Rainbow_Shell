#ifndef CT_TE_LAB_REWIND_H
#define CT_TE_LAB_REWIND_H
/* DEV05.24: bounded, owned diagnostic history. One location/identity, monotonic
 * frames, explicit branch after a validated detached restore. No SDL or I/O. */
#include "ct_te_lab_checkpoint.h"
#if !defined(_WIN32) || defined(CT_WIN_POSIX)
#define CT_TE_LAB_HISTORY_MAX 120u
typedef struct {uint8_t* bytes;size_t size;unsigned frame;} CtTeLabEntry;
typedef struct {CtTeLabEntry entry[CT_TE_LAB_HISTORY_MAX];size_t used,budget;unsigned count,limit;uint64_t generation;unsigned location;uint8_t identity[32];} CtTeLabHistory;
typedef struct {uint64_t generation;unsigned index,frame;} CtTeLabTicket;
/* h must be zero-initialized, or previously freed. */
static inline int CtTeLabHistoryInit(CtTeLabHistory* h,const CtTeLabContext* c,size_t budget,unsigned limit){
  if(!h||!c||h->limit||h->count||h->used||!budget||budget>CT_TE_STATE_MAX||!limit||limit>CT_TE_LAB_HISTORY_MAX||c->location>511)return 0;
  *h=(CtTeLabHistory){.budget=budget,.limit=limit,.generation=1,.location=c->location};memcpy(h->identity,c->identity,32);return 1;
}
static inline void CtTeLabHistoryFree(CtTeLabHistory* h){if(h){for(unsigned i=0;i<h->count;i++)free(h->entry[i].bytes);memset(h,0,sizeof *h);}}
static inline int CtTeLabHistoryMatches(const CtTeLabHistory* h,const CtTeLabContext* c){return h&&c&&h->limit&&h->location==c->location&&!memcmp(h->identity,c->identity,32);}
static inline int CtTeLabHistoryPush(CtTeLabHistory* h,const CtTeLabContext* c,const uint8_t* b,size_t n){
  if(!CtTeLabHistoryMatches(h,c)||!b||n<CT_TE_JOINT_HEADER||n>h->budget||h->generation==UINT64_MAX)return 0;
  unsigned f=CtTeStateU32(b+20);if(h->count&&f<=h->entry[h->count-1].frame)return 0;
  CtTeFieldJoint* s=CtTeLabStage(c,b,n);if(!s)return 0;CtTeFieldJointFree(s);
  uint8_t* copy=malloc(n);if(!copy)return 0;memcpy(copy,b,n);
  while(h->count&&(h->count>=h->limit||n>h->budget-h->used)){
    h->used-=h->entry[0].size;free(h->entry[0].bytes);--h->count;memmove(h->entry,h->entry+1,h->count*sizeof h->entry[0]);
  }
  h->entry[h->count++]=(CtTeLabEntry){copy,n,f};h->used+=n;h->generation++;return 1;
}
/* Choose the newest sample at/before target, strictly before current frame.
 * No mutation until the owner acknowledges its detached transaction. */
static inline CtTeFieldJoint* CtTeLabHistoryPrepare(const CtTeLabHistory* h,const CtTeLabContext* c,unsigned target,unsigned current,CtTeLabTicket* t){
  if(!t||!CtTeLabHistoryMatches(h,c))return NULL;
  for(unsigned i=h->count;i>0;i--){const CtTeLabEntry* e=&h->entry[i-1];if(e->frame>target||e->frame>=current)continue;
    CtTeFieldJoint* s=CtTeLabStage(c,e->bytes,e->size);if(!s)return NULL;*t=(CtTeLabTicket){h->generation,i-1,e->frame};return s;}
  return NULL;
}
static inline int CtTeLabHistoryBranch(CtTeLabHistory* h,const CtTeLabTicket* t){
  if(!h||!t||h->generation==UINT64_MAX||t->generation!=h->generation||t->index>=h->count||h->entry[t->index].frame!=t->frame)return 0;
  while(h->count>t->index+1){CtTeLabEntry* e=&h->entry[--h->count];h->used-=e->size;free(e->bytes);*e=(CtTeLabEntry){0};}
  h->generation++;return 1;
}
#endif
#endif
