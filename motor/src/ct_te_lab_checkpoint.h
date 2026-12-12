#ifndef CT_TE_LAB_CHECKPOINT_H
#define CT_TE_LAB_CHECKPOINT_H
/* DEV05.22/23: experimental partial FIELD records only. Not a save state.
 * A private directory must already exist. Never use a battery/save prefix.
 * No production callers, no automatic resume, no writes during staging. */
#include "ct_path_abs.h"
#include "ct_te_field_joint.h"
#if !defined(_WIN32) || defined(CT_WIN_POSIX)
enum { CT_TE_LAB_AUTO=0, CT_TE_LAB_QUICK=1 };
typedef struct {const uint8_t* script;int script_len;const CtAudio* audio;unsigned location;uint8_t identity[32];} CtTeLabContext;
static inline CtTeFieldJoint* CtTeLabStage(const CtTeLabContext* c,const uint8_t* b,size_t n){
  if(!c||!b||n<CT_TE_JOINT_HEADER||n>CT_TE_STATE_MAX)return NULL;
  return CtTeFieldJointVerifiedStage(c->script,c->script_len,c->audio,b,n,c->location,CtTeStateU32(b+20),c->identity);
}
static inline int CtTeLabBase(const char* dir,char base[4096]){
  struct stat st;if(!dir||!CT_PATH_IS_ABS(dir)||lstat(dir,&st)||!S_ISDIR(st.st_mode)||st.st_uid!=geteuid()||(st.st_mode&0777)!=0700)return 0;
  int n=snprintf(base,4096,"%s/partial-field-diagnostic",dir);return n>0&&n<4096;
}
static inline int CtTeLabStore(const char* dir,unsigned kind,const CtTeLabContext* c,const uint8_t* b,size_t n){
  char base[4096];if(kind>CT_TE_LAB_QUICK||!CtTeLabBase(dir,base))return 0;
  CtTeFieldJoint* s=CtTeLabStage(c,b,n);if(!s)return 0;CtTeFieldJointFree(s);
  int lock=CtSramLock(base);if(lock<0)return 0;
  /* Do not rotate an internally invalid primary over a good backup. The
   * existing disk writer only checks the outer envelope. Keep both on error. */
  int ok=1;char path[4096];
  for(int k=0;k<2&&ok;k++){
    uint8_t* old=NULL;size_t on=0;
    if(!CtTeStatePath(base,kind,k,path,sizeof path)){ok=0;break;}
    int r=CtTeStateRead(path,kind,c->identity,&old,&on);
    if(r<0)ok=0;
    if(r==1){CtTeFieldJoint* prior=CtTeLabStage(c,old+CT_TE_STATE_HEADER,on-CT_TE_STATE_HEADER);ok=prior!=NULL;CtTeFieldJointFree(prior);}
    free(old);
  }
  if(ok)ok=CtTeStateStore(base,kind,1,c->identity,b,n);close(lock);return ok;
}
/* 1 primary, 2 backup, 0 both absent, -1 none valid/incompatible/locked.
 * Returns a new detached candidate. Never replaces files or live objects. */
static inline int CtTeLabRecover(const char* dir,unsigned kind,const CtTeLabContext* c,CtTeFieldJoint** out){
  if(!out||*out||!c||kind>CT_TE_LAB_QUICK)return -1;
  char base[4096],path[4096];if(!CtTeLabBase(dir,base))return -1;
  int lock=CtSramLock(base);if(lock<0)return -1;int status=0;
  for(int k=0;k<2;k++){
    uint8_t* b=NULL;size_t n=0;
    if(!CtTeStatePath(base,kind,k,path,sizeof path)){status=-1;break;}
    int r=CtTeStateRead(path,kind,c->identity,&b,&n);
    if(r==1){CtTeFieldJoint* s=CtTeLabStage(c,b+CT_TE_STATE_HEADER,n-CT_TE_STATE_HEADER);free(b);if(s){*out=s;status=k+1;break;}status=-1;}
    else if(r<0)status=-1;
  }
  close(lock);return status;
}
/* Frame cadence: caller must supply a validated quiescent capture; no wall
 * clock, no retry loop, no state change on write failure. A new session resets. */
typedef struct {unsigned interval,last;int have;} CtTeLabAuto;
static inline int CtTeLabAutoTick(CtTeLabAuto* a,const char* dir,const CtTeLabContext* c,const uint8_t* b,size_t n){
  if(!a||!a->interval||!b||n<CT_TE_JOINT_HEADER||n>CT_TE_STATE_MAX)return -1;
  unsigned f=CtTeStateU32(b+20);if(f>INT32_MAX||(a->have&&f<a->last))return -1;
  if(a->have&&f-a->last<a->interval)return 0;
  if(!CtTeLabStore(dir,CT_TE_LAB_AUTO,c,b,n))return -1;
  a->last=f;a->have=1;return 1;
}
#endif
#endif
