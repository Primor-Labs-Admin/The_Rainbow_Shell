#ifndef CT_TE_PHASE_PROBE_H
#define CT_TE_PHASE_PROBE_H
#include "ct_te_dynamic.h"
#include "ct_te_state_store.h"
#if !defined(_WIN32) || defined(CT_WIN_POSIX)
/* Detached recapture; no world/battle tick or module-global installation. */
static inline int CtTeWorldDiagnostic(const CtWorldCam* cam,const CtWorldMover* mover,const CtWorldStream* stream,const uint8_t* ram,unsigned era){
  if(!stream||!ram)return 0;
  CtTeWorldCandidate* c=calloc(1,sizeof *c);CtTeWorldPass* a=calloc(1,sizeof *a),*b=calloc(1,sizeof *b);
  uint8_t *x=NULL,*y=NULL,*p=NULL,*q=NULL;size_t xn=0,yn=0,pn=0,qn=0;int ok=0;
  const uint8_t* ext[2]={stream->ext[0],stream->ext[1]};if(!c||!a||!b)goto done;
  CtTeWorldPassGet(a);
  ok=CtTeWorldCapture(cam,mover,stream,ram,era,&x,&xn)&&CtTeWorldStage(c,x,xn,ram,era,ext)&&
    CtTeWorldCapture(&c->cam,&c->mover,&c->stream,ram,era,&y,&yn)&&xn==yn&&!memcmp(x,y,xn)&&
    CtTeWorldPassPack(a,ram,&p,&pn)&&CtTeWorldPassStage(b,p,pn,ram)&&CtTeWorldPassPack(b,ram,&q,&qn)&&pn==qn&&!memcmp(p,q,pn);
done:free(c);free(a);free(b);free(x);free(y);free(p);free(q);return ok;
}
static inline int CtTeBattleDiagnostic(const CtBattleHost* live){
  if(!live||!live->mem||!live->glb)return 0;
  CtBattleHost* c=calloc(1,sizeof *c);CtTeBattleDma *a=calloc(1,sizeof *a),*b=calloc(1,sizeof *b);CtTeBattleQueues u,v;
  uint8_t *m=malloc(0x10000),*g=malloc(0x200),*x=NULL,*y=NULL,*p=NULL,*q=NULL,*r=NULL,*s=NULL;size_t xn=0,yn=0,pn=0,qn=0,rn=0,sn=0;int ok=0;
  if(!c||!a||!b||!m||!g)goto done;memcpy(m,live->mem,0x10000);memcpy(g,live->glb,0x200);
  ok=CtTeBattleCapture(live,&x,&xn)&&CtTeBattleStage(c,x,xn,m,g)&&CtTeBattleCapture(c,&y,&yn)&&xn==yn&&!memcmp(x,y,xn)&&
    CtTeBattleDmaGet(a)&&CtTeBattleDmaPack(a,m,g,&p,&pn)&&CtTeBattleDmaStage(b,p,pn,m,g)&&CtTeBattleDmaPack(b,m,g,&q,&qn)&&pn==qn&&!memcmp(p,q,pn)&&
    CtTeBattleQueuesGet(&u)&&CtTeBattleQueuesPack(&u,m,g,&r,&rn)&&CtTeBattleQueuesStage(&v,r,rn,m,g)&&CtTeBattleQueuesPack(&v,m,g,&s,&sn)&&rn==sn&&!memcmp(r,s,rn);
done:free(c);free(a);free(b);free(m);free(g);free(x);free(y);free(p);free(q);free(r);free(s);return ok;
}
#endif
#endif
