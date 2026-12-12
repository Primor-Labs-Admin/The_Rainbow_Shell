#ifndef CT_TE_FIELD_CLOCK_H
#define CT_TE_FIELD_CLOCK_H
/* Partial field-host codec. Captures explicitly selected live counters only;
 * no pointers, clock-wall time, animation caches, transition or input state.
 * It cannot authorize a restore. The digest catches accidental corruption. */
#include "ct_te_state_store.h"
#if !defined(_WIN32) || defined(CT_WIN_POSIX)
#define CT_TE_FIELD_CLOCK_SIZE 80u
typedef struct {
  uint32_t frame, idle, rng, blink, anim, lead_hold, lead_shown_plus1, lead_af_plus1, camera_seeded;
} CtTeFieldClock;
static inline int CtTeFieldClockValid(const CtTeFieldClock* s){
  return s&&s->frame<=INT32_MAX&&s->idle<=0x7fffu&&s->blink<=1&&s->anim<=255&&
    s->lead_hold<=1&&s->lead_shown_plus1<=256&&s->lead_af_plus1<=256&&s->camera_seeded<=1;
}
static inline int CtTeFieldClockEncode(const CtTeFieldClock* s,uint8_t out[CT_TE_FIELD_CLOCK_SIZE]){
  if(!out||!CtTeFieldClockValid(s))return 0;
  uint8_t b[CT_TE_FIELD_CLOCK_SIZE]={0};memcpy(b,"TRSCLK01",8);CtTeStatePut32(b+8,1);
  uint32_t v[]={s->frame,s->idle,s->rng,s->blink,s->anim,s->lead_hold,s->lead_shown_plus1,s->lead_af_plus1,s->camera_seeded};
  for(unsigned i=0;i<9;i++)CtTeStatePut32(b+12+4*i,v[i]);
  CtTeSha256(b,48,b+48);memcpy(out,b,sizeof b);return 1;
}
static inline int CtTeFieldClockDecode(const uint8_t* b,size_t n,CtTeFieldClock* out){
  if(!b||!out||n!=CT_TE_FIELD_CLOCK_SIZE||memcmp(b,"TRSCLK01",8)||CtTeStateU32(b+8)!=1)return 0;
  uint8_t hash[32];CtTeSha256(b,48,hash);if(memcmp(hash,b+48,32))return 0;
  CtTeFieldClock s={CtTeStateU32(b+12),CtTeStateU32(b+16),CtTeStateU32(b+20),CtTeStateU32(b+24),CtTeStateU32(b+28),CtTeStateU32(b+32),CtTeStateU32(b+36),CtTeStateU32(b+40),CtTeStateU32(b+44)};
  if(!CtTeFieldClockValid(&s))return 0;*out=s;return 1;
}
#endif
#endif
