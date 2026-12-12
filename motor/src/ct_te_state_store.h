#ifndef CT_TE_STATE_STORE_H
#define CT_TE_STATE_STORE_H
/* DEV05: disk envelope for future native snapshots. This is deliberately NOT
 * a serializer of the live engine. Only a validated complete serializer may
 * call it from the Start menu. The conventional SRAM is never a target. */
#include "ct_path_abs.h"
#include "ct_te_r14.h"
#if !defined(_WIN32) || defined(CT_WIN_POSIX)
#define CT_TE_STATE_MAX (64u*1024u*1024u)
#define CT_TE_STATE_HEADER 84u
#define CT_TE_STATE_MANUAL_MAX 9999u
/* 0 = reserved resume state; positive = manually selected number. */
static inline int CtTeStatePath(const char* base,unsigned slot,int backup,char* out,size_t cap){
  if(!base||!CT_PATH_IS_ABS(base)||!out||!cap||slot>CT_TE_STATE_MANUAL_MAX)return 0;
  int n=slot?snprintf(out,cap,"%s.manual-%04u.trstate%s",base,slot,backup?".bak":""):
    snprintf(out,cap,"%s.resume.trstate%s",base,backup?".bak":"");
  return n>0&&(size_t)n<cap;
}
static inline uint32_t CtTeStateU32(const uint8_t *p){return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;}
static inline void CtTeStatePut32(uint8_t *p,uint32_t v){for(unsigned i=0;i<4;i++)p[i]=(uint8_t)(v>>(i*8));}
/* Digest covers compatibility identity, slot, length and payload. This is
 * accidental-corruption detection, not authentication of untrusted files. */
static inline int CtTeStateValidate(uint8_t* b,size_t n,unsigned slot,const uint8_t id[32]){
  if(!b||!id||n<=CT_TE_STATE_HEADER||n>CT_TE_STATE_HEADER+CT_TE_STATE_MAX||
     memcmp(b,"TRSSTATE",8)||CtTeStateU32(b+8)!=1||CtTeStateU32(b+12)!=n-CT_TE_STATE_HEADER||
     CtTeStateU32(b+16)!=slot||slot>CT_TE_STATE_MANUAL_MAX||memcmp(b+20,id,32))return 0;
  /* Digest is computed with the digest field zeroed. */
  uint8_t saved[32],hash[32];memcpy(saved,b+52,32);memset(b+52,0,32);
  CtTeSha256(b,n,hash);memcpy(b+52,saved,32);return !memcmp(saved,hash,32);
}
/* 1 valid, 0 absent, -1 invalid/incompatible. Never expose an invalid buffer. */
static inline int CtTeStateRead(const char* p,unsigned slot,const uint8_t id[32],uint8_t** out,size_t* len){
  if(!out||!len)return -1;
  *out=NULL;*len=0;
  if(!p)return -1;
  int fd=open(p,O_RDONLY|O_NOFOLLOW|O_NONBLOCK|O_CLOEXEC);if(fd<0)return errno==ENOENT?0:-1;
  struct stat st;if(fstat(fd,&st)||!S_ISREG(st.st_mode)||st.st_uid!=geteuid()||st.st_size<=CT_TE_STATE_HEADER||
     st.st_size>(off_t)(CT_TE_STATE_HEADER+CT_TE_STATE_MAX)){close(fd);return -1;}
  size_t n=(size_t)st.st_size;uint8_t* b=malloc(n);if(!b){close(fd);return -1;}
  size_t got=0;while(got<n){ssize_t r=read(fd,b+got,n-got);if(r<0&&errno==EINTR)continue;if(r<=0)break;got+=(size_t)r;}
  uint8_t extra;ssize_t tail=read(fd,&extra,1);close(fd);
  if(got!=n||tail!=0||!CtTeStateValidate(b,n,slot,id)){free(b);return -1;}
  *out=b;*len=n;return 1;
}
static inline int CtTeStateSyncDir(const char* path){
  char dir[4096];size_t n=strlen(path);if(n>=sizeof dir)return 0;memcpy(dir,path,n+1);
  char* slash=strrchr(dir,'/');if(!slash)return 0;if(slash==dir)slash[1]=0;else *slash=0;
  int fd=open(dir,O_RDONLY|O_DIRECTORY|O_CLOEXEC);if(fd<0)return 0;int ok=fsync(fd)==0;close(fd);return ok;
}
/* Caller must hold edition lock and explicitly authorize overwriting a manual
 * slot. Resume may always replace its own previous valid state. */
static inline int CtTeStateStore(const char* base,unsigned slot,int overwrite,const uint8_t id[32],const uint8_t* payload,size_t n){
  char path[4096],bak[4096];if(!id||!payload||!n||n>CT_TE_STATE_MAX||
     !CtTeStatePath(base,slot,0,path,sizeof path)||!CtTeStatePath(base,slot,1,bak,sizeof bak))return 0;
  uint8_t *prev=NULL,*oldbak=NULL,*b=NULL;size_t pn=0,bn=0;int ok=0;
  int pr=CtTeStateRead(path,slot,id,&prev,&pn),br=CtTeStateRead(bak,slot,id,&oldbak,&bn);
  if(pr<0||br<0||(slot&&!overwrite&&(pr==1||br==1)))goto done;
  b=calloc(1,CT_TE_STATE_HEADER+n);if(!b)goto done;
  memcpy(b,"TRSSTATE",8);CtTeStatePut32(b+8,1);CtTeStatePut32(b+12,(uint32_t)n);CtTeStatePut32(b+16,slot);
  memcpy(b+20,id,32);memcpy(b+CT_TE_STATE_HEADER,payload,n);uint8_t hash[32];CtTeSha256(b,CT_TE_STATE_HEADER+n,hash);memcpy(b+52,hash,32);
  if(pr==1&&(!CtSramReplace(bak,prev,pn)||!CtTeStateSyncDir(bak)))goto done;
  if(!CtSramReplace(path,b,CT_TE_STATE_HEADER+n)||!CtTeStateSyncDir(path))goto done;
  uint8_t* verify=NULL;size_t vn=0;
  ok=CtTeStateRead(path,slot,id,&verify,&vn)==1&&vn==CT_TE_STATE_HEADER+n&&!memcmp(verify,b,vn);free(verify);
done:free(prev);free(oldbak);free(b);return ok;
}
#endif
#endif
