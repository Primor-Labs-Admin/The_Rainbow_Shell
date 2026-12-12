#ifndef CT_TE_HOST_PHASE_H
#define CT_TE_HOST_PHASE_H
#include "ct_te_state_store.h"
#if !defined(_WIN32) || defined(CT_WIN_POSIX)
/* A diagnostic record, not a restorable menu/transition machine. Only explicit
 * scalars and initialized stash/flag bytes. No pointers, no SRAM operations. */
#define CT_TE_HOST_FIELDS 34u
#define CT_TE_HOST_HEADER (24u+4u*CT_TE_HOST_FIELDS+32u)
#define CT_TE_HOST_STASH_MAX 0x60f8u
#define CT_TE_HOST_FLAGS 0x200u
#define CT_TE_HOST_MAX (CT_TE_HOST_HEADER+CT_TE_HOST_STASH_MAX+CT_TE_HOST_FLAGS)
typedef struct {
  uint32_t in_world,menu_phase,menu_screen,menu_t,shell_f_plus1,shell_p,shell_s0,
    menu_bri,menu_bri_pic,fade_live,reload_w,reload_t,opt,opt_shown,ribbon_wait,
    enter_pending,enter_first,stash_kind,fade,fade_bri,pending,load_hold,load_ramp,has_flags,
    dest,world_plus1,facing,tile_x_plus1,tile_y_plus1,x16_plus1,y16_plus1,world_x,world_y,saved_location;
} CtTeHostPhase;
static inline size_t CtTeHostStashSize(unsigned kind){return kind==1?0x14e0u:kind==2?CT_TE_HOST_STASH_MAX:0;}
/* 0 encodes the spawn sentinel -1; 1..65536 encodes a native fixed-point word. */
static inline int CtTeHostArrivalCoord(double x,uint32_t* out){
  if(!out)return 0;if(x==-1){*out=0;return 1;}
  if(!(x>=0&&x<=65535.0/16.0))return 0;double v=x*16.0;uint32_t u=(uint32_t)v;
  if(v!=(double)u)return 0;*out=u+1;return 1;
}
static inline int CtTeHostPhaseValid(const CtTeHostPhase* s){
  return s&&s->in_world<=1&&s->menu_phase<=5&&
    (s->menu_screen<=7||(s->menu_screen>=11&&s->menu_screen<=14))&&
    s->menu_t<=INT32_MAX&&s->shell_p<=INT32_MAX&&s->shell_s0<=INT32_MAX&&s->shell_f_plus1<=(uint32_t)INT32_MAX+1u&&
    s->menu_bri<=15&&s->menu_bri_pic<=15&&s->fade_live<=1&&s->reload_w<=INT32_MAX&&s->reload_t<=INT32_MAX&&
    s->opt<=5&&s->opt_shown<=5&&s->ribbon_wait<=2&&s->enter_pending<=6&&s->enter_first<=1&&s->stash_kind<=2&&
    s->fade<=3&&s->fade_bri<=15&&s->pending<=3&&s->load_hold<=INT32_MAX&&s->load_ramp<=1&&s->has_flags<=1&&
    (!s->has_flags||s->pending)&&s->dest<=511&&s->world_plus1<=512&&s->facing<=3&&
    s->tile_x_plus1<=256&&s->tile_y_plus1<=256&&s->x16_plus1<=65536&&s->y16_plus1<=65536&&
    s->world_x<=65535&&s->world_y<=65535&&s->saved_location<=1&&
    ((s->pending==1||s->pending==3)?(!s->world_plus1&&!s->world_x&&!s->world_y):
      (!s->dest&&!s->facing&&!s->tile_x_plus1&&!s->tile_y_plus1&&!s->x16_plus1&&!s->y16_plus1))&&
    (s->pending||(!s->world_plus1&&!s->world_x&&!s->world_y&&!s->saved_location));
}
static inline int CtTeHostPhaseEncode(const CtTeHostPhase* s,unsigned frame,const uint8_t* stash,const uint8_t* flags,uint8_t** out,size_t* len){
  if(out)*out=NULL;if(len)*len=0;
  if(!out||!len||frame>INT32_MAX||!CtTeHostPhaseValid(s))return 0;
  size_t sn=CtTeHostStashSize(s->stash_kind),fn=s->has_flags?CT_TE_HOST_FLAGS:0;
  if((sn&&!stash)||(fn&&!flags))return 0;
  size_t n=CT_TE_HOST_HEADER+sn+fn;uint8_t* b=calloc(1,n);if(!b)return 0;
  memcpy(b,"TRSHST01",8);CtTeStatePut32(b+8,1);CtTeStatePut32(b+12,(uint32_t)n);CtTeStatePut32(b+16,frame);CtTeStatePut32(b+20,(uint32_t)sn);
  const uint32_t v[]={s->in_world,s->menu_phase,s->menu_screen,s->menu_t,s->shell_f_plus1,s->shell_p,s->shell_s0,s->menu_bri,s->menu_bri_pic,s->fade_live,s->reload_w,s->reload_t,s->opt,s->opt_shown,s->ribbon_wait,s->enter_pending,s->enter_first,s->stash_kind,s->fade,s->fade_bri,s->pending,s->load_hold,s->load_ramp,s->has_flags,s->dest,s->world_plus1,s->facing,s->tile_x_plus1,s->tile_y_plus1,s->x16_plus1,s->y16_plus1,s->world_x,s->world_y,s->saved_location};
  for(unsigned i=0;i<CT_TE_HOST_FIELDS;i++)CtTeStatePut32(b+24+4*i,v[i]);
  if(sn)memcpy(b+CT_TE_HOST_HEADER,stash,sn);if(fn)memcpy(b+CT_TE_HOST_HEADER+sn,flags,fn);
  CtTeSha256(b,n,b+CT_TE_HOST_HEADER-32);*out=b;*len=n;return 1;
}
/* Return borrowed views into the verified record. No installation. */
static inline int CtTeHostPhaseDecode(const uint8_t* b,size_t n,unsigned frame,CtTeHostPhase* out,const uint8_t** stash,const uint8_t** flags){
  if(!b||!out||!stash||!flags||frame>INT32_MAX||n<CT_TE_HOST_HEADER||n>CT_TE_HOST_MAX||memcmp(b,"TRSHST01",8)||CtTeStateU32(b+8)!=1||CtTeStateU32(b+12)!=n||CtTeStateU32(b+16)!=frame)return 0;
  uint32_t v[CT_TE_HOST_FIELDS];for(unsigned i=0;i<CT_TE_HOST_FIELDS;i++)v[i]=CtTeStateU32(b+24+4*i);
  CtTeHostPhase s={v[0],v[1],v[2],v[3],v[4],v[5],v[6],v[7],v[8],v[9],v[10],v[11],v[12],v[13],v[14],v[15],v[16],v[17],v[18],v[19],v[20],v[21],v[22],v[23],v[24],v[25],v[26],v[27],v[28],v[29],v[30],v[31],v[32],v[33]};
  if(!CtTeHostPhaseValid(&s))return 0;
  size_t sn=CtTeHostStashSize(s.stash_kind),fn=s.has_flags?CT_TE_HOST_FLAGS:0;
  if(CtTeStateU32(b+20)!=sn||n!=CT_TE_HOST_HEADER+sn+fn)return 0;
  uint8_t* c=malloc(n);if(!c)return 0;memcpy(c,b,n);memset(c+CT_TE_HOST_HEADER-32,0,32);uint8_t h[32];CtTeSha256(c,n,h);free(c);
  if(memcmp(h,b+CT_TE_HOST_HEADER-32,32))return 0;
  *out=s;*stash=sn?b+CT_TE_HOST_HEADER:NULL;*flags=fn?b+CT_TE_HOST_HEADER+sn:NULL;return 1;
}
static inline int CtTeHostPhaseProbe(const CtTeHostPhase* s,unsigned frame,const uint8_t* stash,const uint8_t* flags){
  uint8_t *b=NULL,*r=NULL;size_t n=0,rn=0;CtTeHostPhase t;const uint8_t *st=NULL,*fl=NULL;
  int ok=CtTeHostPhaseEncode(s,frame,stash,flags,&b,&n)&&CtTeHostPhaseDecode(b,n,frame,&t,&st,&fl)&&CtTeHostPhaseEncode(&t,frame,st,fl,&r,&rn)&&n==rn&&!memcmp(b,r,n);
  free(b);free(r);return ok;
}
#endif
#endif
