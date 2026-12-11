#ifndef CT_TE_FAST_FORWARD_H
#define CT_TE_FAST_FORWARD_H
/* Host pacing only. Unsafe request never arms a later frame. */
typedef struct { int active; } CtTeFastForward;
static inline int CtTeFastUpdate(CtTeFastForward* s,int request,int eligible){
    if(!eligible) s->active=0;
    else if(request) s->active=!s->active;
    return s->active;
}
static inline double CtTeFastFrameMs(const CtTeFastForward* s){return 1000.0/(s->active?120.0:60.0);}
#endif
