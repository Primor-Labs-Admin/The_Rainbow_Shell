/* External session-only sequence presentation rules. No built-in stage table. */
#ifndef CT_SEQ_RULES_H
#define CT_SEQ_RULES_H
#include "ct_mod_selection.h"
#include <stdio.h>
#include "ct_seq_image.h"
#include "ct_seq_horizon.h"
typedef struct { int stage, skip, modes, art; CtSeqImage image; CtSeqHorizon horizon; } CtSeqRule;
typedef struct { unsigned count; CtSeqRule rows[64]; } CtSeqRules;
static inline int CtSeqRulesLoad(CtSeqRules* out,const char* selection,const char* token,int wide) {
  if (!out) return 0;
  *out=(CtSeqRules){0};
  if ((!selection || !*selection) && (!token || !*token)) return 1;
  if (!wide || !selection || !*selection || strchr(selection,',') || !CtModSelectionValid(selection) ||
      !token || !*token || strlen(token)>12288) return 0;
  CtSeqRules tmp={0};
  const char* p=token;
  while (*p) {
    CtSeqRule r={0}; int n=0;
    if (tmp.count==64 || sscanf(p,"%3d,%2d,%3d,%1d%n",&r.stage,&r.skip,&r.modes,&r.art,&n)!=4 ||
        n<=0 || r.stage<1 || r.stage>255 || r.skip<0 || r.skip>31 ||
        r.modes<0 || r.modes>255 || r.art<0 || r.art>2 || (!r.skip && !r.art) || (r.modes && !r.skip)) return 0;
    char canonical[160];
    int len=snprintf(canonical,sizeof canonical,"%d,%d,%d,%d",r.stage,r.skip,r.modes,r.art);
    if (r.art==1) {
      CtSeqHorizon* h=&r.horizon; int extra=0;
      if (sscanf(p+n,",%3d,%1d,%1d,%3d,%3d,%3d,%3d,%3d,%2d,%3d,%3d,%1d%n",&h->loc,&h->wingPlane,&h->glowPlane,&h->skySC,&h->planetSC,&h->lo,&h->hi,&h->moonEnd,&h->tileShift,&h->src,&h->dst,&h->delta,&extra)!=12 ||
          extra<=0 || !CtSeqHorizonValid(h)) return 0;
      n+=extra;
      len+=snprintf(canonical+len,sizeof canonical-(size_t)len,",%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d",h->loc,h->wingPlane,h->glowPlane,h->skySC,h->planetSC,h->lo,h->hi,h->moonEnd,h->tileShift,h->src,h->dst,h->delta);
    } else if (r.art==2) {
      CtSeqImage* q=&r.image; int extra=0;
      if (sscanf(p+n,",%1d,%3d,%4d,%4d,%4d,%4d,%3d,%63[a-zA-Z0-9_.-]%n",&q->layer,&q->width,&q->right,&q->sy,&q->height,&q->dy,&q->alpha,q->name,&extra)!=8 ||
          extra<=0 || !CtSeqImageValid(q)) return 0;
      n+=extra;
      len+=snprintf(canonical+len,sizeof canonical-(size_t)len,",%d,%d,%d,%d,%d,%d,%d,%s",q->layer,q->width,q->right,q->sy,q->height,q->dy,q->alpha,q->name);
    }
    if (len!=n || (p[n] && p[n]!=';') || memcmp(p,canonical,(size_t)n)) return 0;
    for(unsigned i=0;i<tmp.count;++i) if(tmp.rows[i].stage==r.stage) return 0;
    tmp.rows[tmp.count++]=r;
    p+=n; if (*p==';' && !*++p) return 0;
  }
  *out=tmp;
  return 1;
}
static inline CtSeqRule CtSeqRulesGet(const CtSeqRules* rules,int stage) {
  if(rules) for(unsigned i=0;i<rules->count;++i) if(rules->rows[i].stage==stage) return rules->rows[i];
  return (CtSeqRule){0};
}
#endif
