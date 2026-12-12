#ifndef CT_TE_FIELD_INPUT_H
#define CT_TE_FIELD_INPUT_H
/* Diagnostic only: transport counters are session-local, never replay them
 * into a new Abalone session. No SDL queue, hardware handles or file markers. */
#include "ct_te_state_store.h"
#if !defined(_WIN32) || defined(CT_WIN_POSIX)
#define CT_TE_INPUT_SIZE 192u
#define CT_TE_INPUT_RAM 0x20000u
typedef struct {
  uint32_t embedded, level, edges, counters[12], pad_now, pad_previous, previous_buttons;
} CtTeFieldInput;
/* Native pad words are reversed serial bits (12 buttons, low nibble zero).
 * Previous button latches: X,B,L,R,A,Y,U,D, in that order. */
static inline int CtTeInputValid(const CtTeFieldInput* s){
  if(!s||s->embedded>1||s->level>4095||s->edges>4095||s->pad_now>65535||s->pad_previous>65535||
     ((s->pad_now|s->pad_previous)&15)||s->previous_buttons>255)return 0;
  if(!s->embedded){if(s->level||s->edges)return 0;for(unsigned i=0;i<12;i++)if(s->counters[i])return 0;}
  return 1;
}
static inline int CtTeInputEncode(const CtTeFieldInput* s,const uint8_t* ram,unsigned loc,unsigned frame,const uint8_t id[32],uint8_t out[CT_TE_INPUT_SIZE]){
  if(!ram||!id||!out||loc>511||frame>INT32_MAX||!CtTeInputValid(s))return 0;
  uint8_t b[CT_TE_INPUT_SIZE]={0};memcpy(b,"TRSINP01",8);CtTeStatePut32(b+8,1);CtTeStatePut32(b+12,CT_TE_INPUT_SIZE);
  CtTeStatePut32(b+16,loc);CtTeStatePut32(b+20,frame);memcpy(b+24,id,32);CtTeSha256(ram,CT_TE_INPUT_RAM,b+56);
  CtTeStatePut32(b+88,s->embedded);CtTeStatePut32(b+92,s->level);CtTeStatePut32(b+96,s->edges);
  for(unsigned i=0;i<12;i++)CtTeStatePut32(b+100+4*i,s->counters[i]);
  CtTeStatePut32(b+148,s->pad_now);CtTeStatePut32(b+152,s->pad_previous);CtTeStatePut32(b+156,s->previous_buttons);
  CtTeSha256(b,160,b+160);memcpy(out,b,sizeof b);return 1;
}
static inline int CtTeInputDecode(const uint8_t* b,size_t n,const uint8_t* ram,unsigned loc,unsigned frame,const uint8_t id[32],CtTeFieldInput* out){
  if(!b||!ram||!id||!out||n!=CT_TE_INPUT_SIZE||loc>511||frame>INT32_MAX||memcmp(b,"TRSINP01",8)||
    CtTeStateU32(b+8)!=1||CtTeStateU32(b+12)!=n||CtTeStateU32(b+16)!=loc||CtTeStateU32(b+20)!=frame||memcmp(b+24,id,32))return 0;
  uint8_t hash[32];CtTeSha256(b,160,hash);if(memcmp(hash,b+160,32))return 0;
  CtTeSha256(ram,CT_TE_INPUT_RAM,hash);if(memcmp(hash,b+56,32))return 0;
  CtTeFieldInput s={0};s.embedded=CtTeStateU32(b+88);s.level=CtTeStateU32(b+92);s.edges=CtTeStateU32(b+96);
  for(unsigned i=0;i<12;i++)s.counters[i]=CtTeStateU32(b+100+4*i);
  s.pad_now=CtTeStateU32(b+148);s.pad_previous=CtTeStateU32(b+152);s.previous_buttons=CtTeStateU32(b+156);
  if(!CtTeInputValid(&s))return 0;*out=s;return 1;
}
static inline int CtTeInputProbe(const CtTeFieldInput* s,const uint8_t* ram,unsigned loc,unsigned frame,const uint8_t id[32]){
  uint8_t b[CT_TE_INPUT_SIZE],r[CT_TE_INPUT_SIZE];CtTeFieldInput next;
  return CtTeInputEncode(s,ram,loc,frame,id,b)&&CtTeInputDecode(b,sizeof b,ram,loc,frame,id,&next)&&
    CtTeInputEncode(&next,ram,loc,frame,id,r)&&!memcmp(b,r,sizeof b);
}
/* The existing probe is restricted further rather than claiming coverage of
 * menu/fade/battle-return states. Nonzero values are conservative blockers. */
typedef struct {int pending, return_hold, return_wait, battle_tail, irq_commit, irq_pre_flip, irq_load_prev,
  field_held, game_over, menu_enter_pending, menu_enter_first, off_main, parked, naming, explore;} CtTeFieldPhase;
static inline int CtTeFieldPhaseEligible(const CtTeFieldPhase* p){
  return p&&!p->pending&&!p->return_hold&&p->return_wait==-1&&!p->battle_tail&&!p->irq_commit&&!p->irq_pre_flip&&
    !p->irq_load_prev&&!p->field_held&&!p->game_over&&!p->menu_enter_pending&&!p->menu_enter_first&&!p->off_main&&
    !p->parked&&p->naming<0&&p->explore==1;
}
#endif
#endif
