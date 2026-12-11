#ifndef CT_BATTLE_BALANCE_H
#define CT_BATTLE_BALANCE_H
#include <stdint.h>
#include <stddef.h>
#include <string.h>
/* Prototype: independent, bounded MP overrides by EFFECT index, not combined-tech ID.
 * Never changes an unlisted original. No runtime activation in R01. */
typedef struct {
  uint8_t present[128], cost[128];
} CtBalanceMp;
static inline int CtBalanceMpSet(CtBalanceMp *p,int id,int cost) {
  if(!p || id<1 || id>116 || cost<1 || cost>99 || p->present[id]) return 0;
  p->present[id]=1; p->cost[id]=(uint8_t)cost; return 1;
}
static inline int CtBalanceMpCost(const CtBalanceMp *p,int id,int original,int accessory) {
  int mp=original;
  if(p && id>=1 && id<=116 && p->present[id]) mp=p->cost[id];
  if(accessory==0xA2 || accessory==0xA3) mp=(mp+1)>>1;
  if(accessory==0xA3) mp=(mp+1)>>1;
  return mp;
}
/* Candidate profile rows: effect:expected:replacement; strict, transactional.
 * The caller supplies the exact original cost table. Still not activated in the game. */
static inline int CtBalanceMpParse(CtBalanceMp* out,const char* token,const uint8_t* original,size_t count) {
  if(!out||!token||!original||count<117||strlen(token)>2048)return 0;
  CtBalanceMp staged={{0},{0}};
  const char* p=token;
  while(*p){
    unsigned v[3]={0,0,0};
    for(int i=0;i<3;i++){
      const char* start=p;
      while(*p>='0'&&*p<='9'){
        if(p-start>=3)return 0;
        v[i]=10*v[i]+(unsigned)(*p++-'0');
      }
      if(p==start || (p-start>1&&*start=='0'))return 0;
      if(i<2&&*p++!=':')return 0;
    }
    if(v[0]<1||v[0]>116||v[1]!=original[v[0]]||!CtBalanceMpSet(&staged,(int)v[0],(int)v[2]))return 0;
    if(*p){if(*p++!=';'||!*p)return 0;}
  }
  *out=staged;
  return 1;
}
#endif
